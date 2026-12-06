#include "AssistSummons.h"
#include "Creature.h"
#include "DatabaseEnv.h"
#include "DB2Stores.h"
#include "GameTime.h"
#include "GridDefines.h"
#include "Hash.h"
#include "Log.h"
#include "Map.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "SpellMgr.h"
#include "PhasingHandler.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "ScriptMgr.h"
#include "TemporarySummon.h"
#include <algorithm>
#include <atomic>
#include <chrono>
#include <exception>
#include <limits>
#include <map>
#include <ranges>
#include <tuple>
#include <unordered_map>
#include <utility>

namespace NorthgateAssist
{
    namespace
    {
        constexpr uint32 SWING_MS = 2000;
        constexpr uint32 RESPAWN_MS = 8000;
        constexpr float LEASH = 35.0f;

        struct ZoneBeast
        {
            uint32 entry;
            ObjectGuid::LowType spawn;
            bool exotic = false;
        };

        constexpr auto ZonePetBuildBudget = std::chrono::milliseconds(1);
        constexpr auto ZonePetQueryTimeout = std::chrono::seconds(60);
        constexpr auto ZonePetIndexTimeout = std::chrono::minutes(2);
        using ZonePetClock = std::chrono::steady_clock;

        enum class ZonePetIndexState
        {
            NotStarted,
            Querying,
            Indexing,
            Ready,
            Failed
        };

        // Zone IDs and grid IDs occupy separate ranges within a map.
        constexpr uint64 GridLocationOffset = uint64(1) << 32;
        using ZoneKey = std::tuple<uint32, uint64, Difficulty, uint32>;
        using SpawnPhaseKey = std::tuple<uint8, uint16, uint32, int32>;
        struct TupleHash
        {
            template <typename... T>
            size_t operator()(std::tuple<T...> const& key) const
            {
                size_t hash = 0;
                std::apply([&](auto const&... field) { (Trinity::hash_combine(hash, field), ...); }, key);
                return hash;
            }
        };

        using BeastSpecies = std::unordered_map<PhaseShift const*, ZoneBeast>;
        using BeastBucket = std::unordered_map<uint32, BeastSpecies>;
        // The world tick builds the index after the map workers have joined their update.
        std::unordered_map<SpawnPhaseKey, PhaseShift, TupleHash> SpawnPhases;
        std::unordered_map<ZoneKey, BeastBucket, TupleHash> ZoneBeasts;
        std::optional<QueryCallback> ZonePetQuery;
        QueryResult ZonePetRows;
        ZonePetIndexState ZonePetState = ZonePetIndexState::NotStarted;
        ZonePetClock::time_point ZonePetBuildStarted;
        ZonePetClock::time_point ZonePetStageDeadline;
        ZonePetClock::time_point ZonePetBuildFinished;
        char const* ZonePetFailure = nullptr;
        uint64 ZonePetRowsProcessed = 0;
        uint64 ZonePetRowsTotal = 0;
        size_t ZonePetCandidates = 0;
        size_t ZonePetBuckets = 0;
        using DefaultPets = std::map<std::pair<uint8, uint8>, uint32>;
        std::atomic<std::shared_ptr<DefaultPets const>> Defaults;

        CreatureModel const* VisibleModel(CreatureTemplate const& source)
        {
            CreatureModel const* model = source.GetFirstVisibleModel();
            return source.GetModelWithDisplayId(model->CreatureDisplayID) &&
                sCreatureDisplayInfoStore.LookupEntry(model->CreatureDisplayID) ? model : nullptr;
        }

        bool IsSafeBeast(CreatureTemplate const& source, Difficulty difficulty, bool allowExotic = false)
        {
            CreatureDifficulty const* data = source.GetDifficulty(difficulty);
            return data && source.IsTameable(allowExotic, data) && !source.VehicleId &&
                !(source.flags_extra & (CREATURE_FLAG_EXTRA_DUNGEON_BOSS | CREATURE_FLAG_EXTRA_WORLDEVENT)) &&
                !(data->TypeFlags & CREATURE_TYPE_FLAG_BOSS_MOB) &&
                (source.Classification == CreatureClassifications::Normal || source.Classification == CreatureClassifications::Rare) &&
                VisibleModel(source);
        }

        uint32 DefaultBeast(Player const& owner)
        {
            if (auto pets = Defaults.load())
                for (uint8 race : { owner.GetRace(), uint8(0) })
                    if (auto itr = pets->find({ owner.GetTeamId(), race }); itr != pets->end())
                        return itr->second;

            // Built-in faction rows also cover a missing table or invalid database overrides.
            return owner.GetTeamId() == TEAM_HORDE ? 3098 : 299;
        }

        bool SamePhase(PhaseShift const& left, PhaseShift const& right)
        {
            auto sameFlags = [](PhaseShift::PhaseRef const& lhs, PhaseShift::PhaseRef const& rhs)
            {
                return lhs.Id == rhs.Id && lhs.Flags == rhs.Flags;
            };
            auto mapId = [](auto const& map) { return map.first; };
            return left.GetPersonalGuid() == right.GetPersonalGuid() &&
                left.CanSee(PhasingHandler::GetEmptyPhaseShift()) == right.CanSee(PhasingHandler::GetEmptyPhaseShift()) &&
                std::ranges::equal(left.GetPhases(), right.GetPhases(), sameFlags) &&
                std::ranges::equal(left.GetVisibleMapIds(), right.GetVisibleMapIds(), {}, mapId, mapId);
        }

        uint32 GetZonePetTerrain(Player const& player)
        {
            return PhasingHandler::GetTerrainMapId(player.GetPhaseShift(), player.GetMapId(), player.GetMap()->GetTerrain(),
                player.GetPositionX(), player.GetPositionY());
        }

        BeastBucket const* FindZonePetBucket(Player const& player, uint64 location, uint32 terrain)
        {
            auto itr = ZoneBeasts.find({ player.GetMapId(), location, player.GetMap()->GetDifficultyID(), terrain });
            return itr != ZoneBeasts.end() ? &itr->second : nullptr;
        }

        ZoneBeast PickBeastInBucket(Player const& owner, uint64 location, uint32 terrain, bool allowExotic,
            uint32 previous, ObjectGuid::LowType keep, size_t seed)
        {
            BeastBucket const* bucket = FindZonePetBucket(owner, location, terrain);
            if (!bucket)
                return {};

            ZoneBeast best{};
            ZoneBeast previousBeast{};
            size_t bestScore = 0;
            for (auto const& [entry, species] : *bucket)
            {
                ZoneBeast const* visible = nullptr;
                for (auto const& [phase, beast] : species)
                {
                    if ((beast.exotic && !allowExotic) || !owner.InSamePhase(*phase))
                        continue;
                    if (beast.spawn == keep)
                        return beast;
                    if (!visible || beast.spawn < visible->spawn)
                        visible = &beast;
                }
                if (!visible)
                    continue;
                if (entry == previous)
                {
                    previousBeast = *visible;
                    continue;
                }

                // Score each visible species once, regardless of how many spawns or phases it has.
                size_t score = seed;
                Trinity::hash_combine(score, entry);
                if (!best.entry || std::pair(score, entry) < std::pair(bestScore, best.entry))
                {
                    best = *visible;
                    bestScore = score;
                }
            }
            return best.entry ? best : previousBeast;
        }

        ZoneBeast PickBeast(Player const& owner, uint32 zone, uint32 grid, uint32 terrain, bool allowExotic,
            uint32 previous, ObjectGuid::LowType keep)
        {
            if (ZonePetState == ZonePetIndexState::Ready)
            {
                size_t seed = owner.GetGUID().GetCounter();
                Trinity::hash_combine(seed, owner.GetMapId());
                Trinity::hash_combine(seed, zone);

                if (zone)
                    if (ZoneBeast beast = PickBeastInBucket(owner, zone, terrain, allowExotic, previous, keep, seed); beast.entry)
                        return beast;
                if (ZoneBeast beast = PickBeastInBucket(owner, GridLocationOffset + grid, terrain, allowExotic, previous, keep, seed); beast.entry)
                    return beast;
            }
            return { DefaultBeast(owner), 0 };
        }

        uint32 StoredSpawnZone(uint16 zoneId, uint16 areaId, uint32 map, uint32 terrain)
        {
            auto areaOnMap = [&](uint32 id) -> AreaTableEntry const*
            {
                if (!id)
                    return nullptr;
                AreaTableEntry const* area = sAreaTableStore.LookupEntry(id);
                return area && (area->ContinentID == map || area->ContinentID == terrain) ? area : nullptr;
            };

            if (AreaTableEntry const* zone = areaOnMap(zoneId))
                return zone->ID;
            if (AreaTableEntry const* area = areaOnMap(areaId))
            {
                // Match the zone assignment used for the player's cached zone ID.
                if (area->ParentAreaID && area->GetFlags().HasFlag(AreaFlags::IsSubzone))
                    return areaOnMap(area->ParentAreaID) ? area->ParentAreaID : 0;
                return area->ID;
            }
            return 0;
        }

        void IndexZonePetSpawn(Field const* row)
        {
            ObjectGuid::LowType guid = row[0].GetUInt64();
            CreatureData const* spawn = sObjectMgr->GetCreatureData(guid);
            if (!spawn || !spawn->dbData || spawn->poolId || spawn->spawnTrackingData ||
                !spawn->spawnGroupData || !(spawn->spawnGroupData->flags & SPAWNGROUP_FLAG_SYSTEM))
                return;

            CreatureTemplate const* source = sObjectMgr->GetCreatureTemplate(spawn->id);
            if (!source || source->type != CREATURE_TYPE_BEAST || !std::ranges::any_of(spawn->spawnDifficulties,
                [&](Difficulty difficulty) { return IsSafeBeast(*source, difficulty, true); }))
                return;

            uint32 terrain = spawn->terrainSwapMap >= 0 ? uint32(spawn->terrainSwapMap) : spawn->mapId;
            uint64 location = StoredSpawnZone(row[1].GetUInt16(), row[2].GetUInt16(), spawn->mapId, terrain);
            if (!location)
            {
                float x = spawn->spawnPoint.GetPositionX();
                float y = spawn->spawnPoint.GetPositionY();
                if (!Trinity::IsValidMapCoord(x, y))
                    return;
                location = GridLocationOffset + Trinity::ComputeGridCoord(x, y).GetId();
            }

            SpawnPhaseKey key{ spawn->phaseUseFlags, uint16(spawn->phaseId), spawn->phaseGroup, spawn->terrainSwapMap };
            auto [phase, inserted] = SpawnPhases.try_emplace(key);
            if (inserted)
                PhasingHandler::InitDbPhaseShift(phase->second, spawn->phaseUseFlags, uint16(spawn->phaseId), spawn->phaseGroup);
            // Personal phases need the actual viewer's spawned object to establish provenance.
            if (phase->second.HasPersonalPhase())
                return;

            for (Difficulty difficulty : spawn->spawnDifficulties)
            {
                if (!IsSafeBeast(*source, difficulty, true))
                    continue;

                auto& species = ZoneBeasts[{ spawn->mapId, location, difficulty, terrain }][spawn->id];
                auto [beast, first] = species.try_emplace(&phase->second,
                    ZoneBeast{ spawn->id, guid, source->IsExotic(source->GetDifficulty(difficulty)) });
                if (first)
                    ++ZonePetCandidates;
                else
                    beast->second.spawn = std::min(beast->second.spawn, guid);
            }
        }

        char const* GetZonePetStateName()
        {
            switch (ZonePetState)
            {
                case ZonePetIndexState::NotStarted: return "not started";
                case ZonePetIndexState::Querying:   return "querying";
                case ZonePetIndexState::Indexing:   return "indexing";
                case ZonePetIndexState::Ready:      return "ready";
                case ZonePetIndexState::Failed:     return "failed";
            }
            return "unknown";
        }

        int64 GetZonePetElapsedMs()
        {
            if (ZonePetState == ZonePetIndexState::NotStarted)
                return 0;

            auto end = ZonePetState == ZonePetIndexState::Ready || ZonePetState == ZonePetIndexState::Failed
                ? ZonePetBuildFinished : ZonePetClock::now();
            return std::chrono::duration_cast<std::chrono::milliseconds>(end - ZonePetBuildStarted).count();
        }

        void FailZonePetIndex(char const* reason, char const* detail = "")
        {
            char const* stage = GetZonePetStateName();
            ZonePetBuildFinished = ZonePetClock::now();
            ZonePetBuckets = ZoneBeasts.size();
            ZonePetFailure = reason;
            ZonePetState = ZonePetIndexState::Failed;
            TC_LOG_ERROR("server.worldserver",
                "NorthgateAssist: hunter pet index failed while {} after {} ms ({} of {} rows, {} candidates, {} buckets): {}{}{}",
                stage, GetZonePetElapsedMs(), ZonePetRowsProcessed, ZonePetRowsTotal, ZonePetCandidates,
                ZonePetBuckets, reason, *detail ? ": " : "", detail);
            ZonePetQuery.reset();
            ZonePetRows.reset();
            ZoneBeasts.clear();
            SpawnPhases.clear();
        }

        void StartAssistZonePetIndex()
        {
            ZonePetBuildStarted = ZonePetClock::now();
            ZonePetStageDeadline = ZonePetBuildStarted + ZonePetQueryTimeout;
            ZonePetState = ZonePetIndexState::Querying;
            // CreatureData omits zone/area and event membership. Read them on a DB worker.
            ZonePetQuery.emplace(WorldDatabase.AsyncQuery(
                "SELECT c.guid, c.zoneId, c.areaId FROM creature c "
                "JOIN creature_template ct ON ct.entry = c.id AND ct.type = 1 "
                "WHERE NOT EXISTS (SELECT 1 FROM game_event_creature e WHERE e.guid = c.guid)")
                .WithCallback([](QueryResult result) { ZonePetRows = std::move(result); }));
            TC_LOG_INFO("server.worldserver", "NorthgateAssist: querying world database for hunter pet spawns");
        }

        uint32 GetRangedStrike(uint32 entry)
        {
            switch (entry)
            {
                case 416: return 3110;      // Imp Firebolt
                case 78116: return 31707;   // Waterbolt
                case 103673: return 205231; // Darkglare Eye Beam
                case 135002: return 270481; // Tyrant Demonfire
                default: return 0;
            }
        }

        // The controller drives movement and swings. The proxy has no independent combat behavior.
        class AssistSummonAI : public ScriptedAI
        {
        public:
            using ScriptedAI::ScriptedAI;

            void UpdateAI(uint32 /*diff*/) override { }
            void MoveInLineOfSight(Unit* /*who*/) override { }
            void AttackStart(Unit* /*who*/) override { }

            void Configure(uint32 entry) { _strikeSpell = GetRangedStrike(entry); }
            void CancelStrike() { _strikeTarget.Clear(); }

            void DamageDealt(Unit* victim, uint32& damage, DamageEffectType type) override
            {
                DamageEffectType expectedType = _strikeSpell ? SPELL_DIRECT_DAMAGE : DIRECT_DAMAGE;
                TempSummon const* summon = me->ToTempSummon();
                Creature const* companion = summon ? summon->GetSummonerCreatureBase() : nullptr;
                Unit const* owner = companion ? companion->GetOwner() : nullptr;
                if (type != expectedType || victim->GetGUID() != _strikeTarget || !damage ||
                    getMSTimeDiff(_strikeAt, GameTime::GetGameTimeMS()) >= SWING_MS ||
                    !companion || !companion->IsAlive() || !owner || !owner->IsAlive() || !me->IsInMap(owner) ||
                    !me->InSamePhase(owner) || !me->InSamePhase(victim) ||
                    !companion->IsWithinDistInMap(victim, LEASH))
                    damage = 0;
                else
                {
                    damage = std::min(damage, _strikeCap);
                    CancelStrike();
                }
            }

            bool CanStrike(Unit const& target) const
            {
                return (_strikeSpell ? me->IsWithinDistInMap(&target, 25.0f) : me->IsWithinMeleeRange(&target)) &&
                    me->IsWithinLOSInMap(&target);
            }

            void Chase(Unit* target)
            {
                CancelStrike();
                me->Attack(target, false);
                if (_strikeSpell)
                    me->GetMotionMaster()->MoveChase(target, ChaseRange(20.0f));
                else
                    me->GetMotionMaster()->MoveChase(target);
            }

            void Strike(Unit* target, float amount)
            {
                _strikeCap = std::max<uint32>(1, static_cast<uint32>(amount));
                _strikeTarget = target->GetGUID();
                _strikeAt = GameTime::GetGameTimeMS();
                me->SetFacingToObject(target);
                if (_strikeSpell)
                {
                    auto flags = TriggerCastFlags(TRIGGERED_FULL_MASK & ~TRIGGERED_IGNORE_TARGET_CHECK);
                    me->CastSpell(target, _strikeSpell, CastSpellExtraArgs(flags).AddSpellMod(SPELLVALUE_BASE_POINT0, _strikeCap));
                    return;
                }
                me->SetBaseWeaponDamage(BASE_ATTACK, MINDAMAGE, amount);
                me->SetBaseWeaponDamage(BASE_ATTACK, MAXDAMAGE, amount);
                me->UpdateDamagePhysical(BASE_ATTACK);
                me->AttackerStateUpdate(target, BASE_ATTACK);
                CancelStrike();
            }

        private:
            ObjectGuid _strikeTarget;
            uint32 _strikeAt = 0;
            uint32 _strikeCap = 0;
            uint32 _strikeSpell = 0;
        };

        bool CanAssist(Creature const& companion, Creature const& summon, Unit const* target)
        {
            return target && target->IsAlive() && !target->GetCharmerOrOwnerPlayerOrPlayerItself() &&
                companion.IsWithinDistInMap(target, LEASH) && summon.IsWithinDistInMap(&companion, LEASH) &&
                companion.IsValidAttackTarget(target) && summon.IsValidAttackTarget(target) && summon.InSamePhase(target);
        }

        void Follow(Creature* summon, Creature* companion, float offset)
        {
            if (summon->IsInCombat() || summon->GetVictim())
                summon->CombatStop(true);
            if (!summon->HasUnitState(UNIT_STATE_FOLLOW))
                summon->GetMotionMaster()->MoveFollow(companion, 2.0f, offset);
        }
    }

    void UpdateAssistZonePetIndex()
    {
        if (ZonePetState == ZonePetIndexState::Ready || ZonePetState == ZonePetIndexState::Failed)
            return;

        try
        {
            if (ZonePetState == ZonePetIndexState::NotStarted)
                StartAssistZonePetIndex();

            if (ZonePetState == ZonePetIndexState::Querying)
            {
                // Poll the DB worker's future here so a timeout can also discard its callback.
                if (!ZonePetQuery->InvokeIfReady())
                {
                    if (ZonePetClock::now() >= ZonePetStageDeadline)
                        FailZonePetIndex("world database query timed out");
                    return;
                }

                ZonePetQuery.reset();
                if (!ZonePetRows)
                {
                    // The ad hoc query API returns null for both SQL errors and empty results.
                    FailZonePetIndex("world database query failed or returned no spawn rows");
                    return;
                }

                ZonePetRowsTotal = ZonePetRows->GetRowCount();
                ZonePetState = ZonePetIndexState::Indexing;
                ZonePetStageDeadline = ZonePetClock::now() + ZonePetIndexTimeout;
                TC_LOG_INFO("server.worldserver", "NorthgateAssist: indexing {} hunter pet spawn rows", ZonePetRowsTotal);
            }

            auto now = ZonePetClock::now();
            if (now >= ZonePetStageDeadline)
            {
                FailZonePetIndex("indexing spawn rows timed out");
                return;
            }

            // Start the slice after the query handoff and process at least one row per tick.
            auto sliceDeadline = now + ZonePetBuildBudget;
            do
            {
                IndexZonePetSpawn(ZonePetRows->Fetch());
                ++ZonePetRowsProcessed;
                if (!ZonePetRows->NextRow())
                {
                    ZonePetRows.reset();
                    break;
                }
            } while (ZonePetClock::now() < sliceDeadline);

            if (ZonePetRows)
                return;

            if (ZonePetRowsProcessed != ZonePetRowsTotal)
            {
                FailZonePetIndex("world database result ended before all spawn rows were read");
                return;
            }

            ZonePetBuildFinished = ZonePetClock::now();
            ZonePetState = ZonePetIndexState::Ready;
            TC_LOG_INFO("server.worldserver", "NorthgateAssist: indexed {} hunter candidates in {} zone/grid buckets in {} ms ({} rows){}",
                ZonePetCandidates, ZoneBeasts.size(), GetZonePetElapsedMs(), ZonePetRowsProcessed,
                ZonePetCandidates ? "" : " (using hunter defaults)");
        }
        catch (std::exception const& error)
        {
            FailZonePetIndex("exception during pet index build", error.what());
        }
        catch (...)
        {
            FailZonePetIndex("unknown exception during pet index build");
        }
    }

    AssistZonePetIndexStatus GetAssistZonePetIndexStatus(Player const& player)
    {
        AssistZonePetIndexStatus status{ GetZonePetStateName(), ZonePetFailure, ZonePetRowsProcessed, ZonePetRowsTotal,
            ZonePetCandidates, ZonePetState == ZonePetIndexState::Failed ? ZonePetBuckets : ZoneBeasts.size(), GetZonePetElapsedMs() };

        if (uint32 zone = player.GetZoneId())
        {
            if (BeastBucket const* bucket = FindZonePetBucket(player, zone, GetZonePetTerrain(player)))
            {
                status.zoneEntries = bucket->size();
                std::ranges::partial_sort_copy(*bucket | std::views::keys, status.sampleEntries);
            }
        }
        return status;
    }

    void LoadAssistDefaultPets()
    {
        QueryResult rows = WorldDatabase.Query("SELECT Team, Race, CreatureEntry FROM northgate_assist_default_pet");
        if (!rows)
            return;

        auto pets = std::make_shared<DefaultPets>();
        do
        {
            Field* row = rows->Fetch();
            uint8 team = row[0].GetUInt8();
            uint8 race = row[1].GetUInt8();
            uint32 entry = row[2].GetUInt32();
            CreatureTemplate const* source = sObjectMgr->GetCreatureTemplate(entry);
            if (team > TEAM_NEUTRAL || (race && !sChrRacesStore.LookupEntry(race)) || !source || !IsSafeBeast(*source, DIFFICULTY_NONE))
            {
                TC_LOG_ERROR("server.loading", "NorthgateAssist: invalid default pet {} for team {} race {}", entry, team, race);
                return;
            }
            pets->emplace(std::pair(team, race), entry);
        }
        while (rows->NextRow());
        Defaults.store(std::move(pets));
    }

    bool IsAssistSummonSourceAvailable(uint32 entry)
    {
        CreatureTemplate const* source = sObjectMgr->GetCreatureTemplate(entry);
        return source && VisibleModel(*source) &&
            (!GetRangedStrike(entry) || sSpellMgr->GetSpellInfo(GetRangedStrike(entry), DIFFICULTY_NONE));
    }

    bool HasAssistSummonProxy()
    {
        CreatureTemplate const* proxy = sObjectMgr->GetCreatureTemplate(ASSIST_SUMMON_ENTRY);
        return proxy && VisibleModel(*proxy) && sObjectMgr->GetScriptName(proxy->ScriptID) == "npc_northgate_assist_summon";
    }

    Creature* AssistSummons::Get(ObjectGuid guid) const
    {
        if (guid.IsEmpty() || !_companion->FindMap())
            return nullptr;

        Creature* summon = ObjectAccessor::GetCreature(*_companion, guid);
        return summon && summon->IsInWorld() && !summon->IsDestroyedObject() ? summon : nullptr;
    }

    void AssistSummons::Remove(ObjectGuid& guid)
    {
        Creature* summon = Get(guid);
        guid.Clear();
        if (summon)
        {
            static_cast<AssistSummonAI*>(summon->AI())->CancelStrike();
            summon->CombatStop(true);
            summon->DespawnOrUnsummon();
        }
    }

    void AssistSummons::Clear()
    {
        Remove(_pet);
        Remove(_guardian);
        ClearTimed();
        _petEntry = 0;
        _secondBeastEntry = 0;
        _retryMs = 0;
        _secondRetryMs = 0;
        _zone = 0;
        _grid = 0;
        _map = 0;
        _terrain = 0;
        _zonePetIndexReady = false;
        _petSpawn = 0;
        _secondBeastSpawn = 0;
        _ownerPhase.reset();
    }

    void AssistSummons::ClearTimed()
    {
        if (_timedGuardian)
            Remove(_guardian);
        _timedGuardian = false;
        Remove(_stationary);
        _pulseSpell = 0;
        _pulseTimer = 0;
        _pulseInterval = 0;
    }

    void AssistSummons::Tick(uint32 diff)
    {
        auto tick = [diff](uint32& timer) { timer -= std::min(timer, diff); };
        tick(_retryMs);
        tick(_secondRetryMs);
        tick(_petSwingMs);
        tick(_guardianSwingMs);
        tick(_pulseTimer);
    }

    Creature* AssistSummons::Summon(Player const& owner, uint32 entry, uint32 durationMs, Unit* anchor)
    {
        CreatureTemplate const* source = sObjectMgr->GetCreatureTemplate(entry);
        if (!source || !IsAssistSummonSourceAvailable(entry) || !HasAssistSummonProxy())
            return nullptr;

        Position position = (anchor ? anchor : _companion)->GetNearPosition(1.5f, 2.4f);
        TempSummon* summon = _companion->SummonCreature(ASSIST_SUMMON_ENTRY, position,
            durationMs ? TEMPSUMMON_TIMED_DESPAWN : TEMPSUMMON_MANUAL_DESPAWN, Milliseconds(durationMs));
        if (!summon)
            return nullptr;
        auto* ai = dynamic_cast<AssistSummonAI*>(summon->AI());
        if (!ai)
        {
            summon->UnSummon();
            return nullptr;
        }

        ai->Configure(entry);
        summon->SetReactState(REACT_PASSIVE);
        summon->SetNoCallAssistance(true);
        summon->SetCanHaveLoot(false);
        summon->SetFaction(_companion->GetFaction());
        summon->SetCreatorGUID(_companion->GetGUID());
        summon->SetOwnerGUID(_companion->GetGUID());
        // TempSummon owns the lifetime relationship without registering a player pet slot.
        summon->SetName(source->Name);
        summon->SetDisplayId(VisibleModel(*source)->CreatureDisplayID, true);
        summon->SetLevel(_companion->GetLevel());
        uint64 hp = std::max<uint64>(100, _companion->GetMaxHealth() / 2);
        summon->SetCreateHealth(static_cast<uint32>(hp));
        summon->SetMaxHealth(hp);
        summon->SetFullHealth();
        PhasingHandler::InheritPhaseShift(summon, &owner);
        summon->UpdateObjectVisibility();
        return summon;
    }

    void AssistSummons::Refresh(Player const& owner, AssistSpecProfile const& profile, uint32 zone)
    {
        bool zoneBeast = profile.petPolicy == AssistPetPolicy::ZoneBeast;
        if (!owner.IsAlive() || !_companion->IsAlive() || !_companion->IsInMap(&owner))
        {
            Clear();
            return;
        }
        if (profile.petPolicy == AssistPetPolicy::None || _companion->GetLevel() < profile.petLevel)
        {
            if (!_pet.IsEmpty() || !_guardian.IsEmpty())
                Clear();
            return;
        }

        bool phaseChanged = !_ownerPhase || !SamePhase(*_ownerPhase, owner.GetPhaseShift());
        if (phaseChanged)
        {
            _ownerPhase = owner.GetPhaseShift();
            if (!SamePhase(_companion->GetPhaseShift(), owner.GetPhaseShift()))
            {
                PhasingHandler::InheritPhaseShift(_companion, &owner);
                _companion->UpdateObjectVisibility();
            }
            for (ObjectGuid guid : { _pet, _guardian })
                if (Creature* summon = Get(guid))
                {
                    static_cast<AssistSummonAI*>(summon->AI())->CancelStrike();
                    PhasingHandler::InheritPhaseShift(summon, &owner);
                    summon->UpdateObjectVisibility();
                }
        }

        if (zoneBeast)
        {
            uint32 terrain = GetZonePetTerrain(owner);
            uint32 grid = Trinity::ComputeGridCoord(owner.GetPositionX(), owner.GetPositionY()).GetId();
            bool zoneChanged = _map != owner.GetMapId() || _zone != zone || _terrain != terrain;
            // Exotic Beasts (53270) is a level-10 Beast Mastery specialization grant.
            bool allowExotic = profile.spec == AssistSpec::HunterBeastMastery && _companion->GetLevel() >= 10;
            bool indexReady = ZonePetState == ZonePetIndexState::Ready;
            bool eligibilityChanged = zoneChanged || phaseChanged || _allowExotic != allowExotic ||
                _grid != grid || _zonePetIndexReady != indexReady;
            if (eligibilityChanged || !_petEntry)
            {
                uint32 previous = indexReady ? std::exchange(_previousBeast, 0) : 0;
                if (!previous && zoneChanged)
                    previous = _petEntry;
                ZoneBeast choice = PickBeast(owner, zone, grid, terrain, allowExotic, previous, zoneChanged ? 0 : _petSpawn);
                if (zoneChanged || _petEntry != choice.entry || _petSpawn != choice.spawn)
                {
                    Remove(_pet);
                    _retryMs = 0;
                    _petEntry = choice.entry;
                    _petSpawn = choice.spawn;
                    TC_LOG_DEBUG("scripts.northgateassist", "NorthgateAssist hunter {} map {} zone {} beast {} source spawn {}",
                        owner.GetGUID().ToString(), owner.GetMapId(), zone, _petEntry, _petSpawn);
                }
                _zone = zone;
                _grid = grid;
                _map = owner.GetMapId();
                _terrain = terrain;
                _allowExotic = allowExotic;
                _zonePetIndexReady = indexReady;
            }

            // Beastly Companion uses the secondary slot for a second local beast.
            if (profile.secondarySummonLevel && _companion->GetLevel() >= profile.secondarySummonLevel)
            {
                if (eligibilityChanged || !_secondBeastEntry)
                {
                    bool keepSecond = !zoneChanged && _secondBeastEntry != _petEntry;
                    ZoneBeast choice = PickBeast(owner, zone, grid, terrain, allowExotic, _petEntry, keepSecond ? _secondBeastSpawn : 0);
                    if (zoneChanged || _secondBeastEntry != choice.entry || _secondBeastSpawn != choice.spawn)
                    {
                        Remove(_guardian);
                        _secondRetryMs = 0;
                        _secondBeastEntry = choice.entry;
                        _secondBeastSpawn = choice.spawn;
                        TC_LOG_DEBUG("scripts.northgateassist", "NorthgateAssist hunter {} map {} zone {} second beast {} source spawn {}",
                            owner.GetGUID().ToString(), owner.GetMapId(), zone, _secondBeastEntry, _secondBeastSpawn);
                    }
                }
                MaintainPet(owner, _guardian, _secondBeastEntry, _secondRetryMs);
            }
            else if (_secondBeastEntry)
            {
                Remove(_guardian);
                _secondBeastEntry = 0;
                _secondBeastSpawn = 0;
                _secondRetryMs = 0;
            }
        }
        else
            _petEntry = profile.petEntry;

        MaintainPet(owner, _pet, _petEntry, _retryMs);
    }

    void AssistSummons::MaintainPet(Player const& owner, ObjectGuid& guid, uint32 entry, uint32& retryMs)
    {
        if (Creature* pet = Get(guid); pet && pet->IsAlive())
        {
            if (_companion->IsWithinDistInMap(pet, LEASH) && pet->InSamePhase(&owner) && pet->GetLevel() == _companion->GetLevel())
                return;
            Remove(guid);
        }
        else if (!guid.IsEmpty())
        {
            Remove(guid);
            retryMs = RESPAWN_MS;
        }

        if (!retryMs)
        {
            if (Creature* pet = Summon(owner, entry, 0))
                guid = pet->GetGUID();
            else
            {
                TC_LOG_DEBUG("scripts.northgateassist", "NorthgateAssist companion {} failed to summon source {} on map {}",
                    _companion->GetGUID().ToString(), entry, owner.GetMapId());
                retryMs = RESPAWN_MS;
            }
        }
    }

    bool AssistSummons::SummonGuardian(Player const& owner, uint32 entry, uint32 durationMs)
    {
        if (!durationMs || !_companion->IsInMap(&owner) || !owner.IsAlive())
            return false;
        if (Creature* summon = Summon(owner, entry, durationMs))
        {
            Remove(_guardian);
            _guardian = summon->GetGUID();
            _timedGuardian = true;
            return true;
        }
        return false;
    }

    bool AssistSummons::SummonStationary(Player const& owner, Unit& anchor, uint32 entry, uint32 durationMs, uint32 pulseSpell,
        uint32 firstPulseMs, uint32 intervalMs)
    {
        if (!owner.IsAlive() || !_companion->IsInMap(&owner) || !_companion->IsWithinDistInMap(&anchor, LEASH) ||
            !_companion->InSamePhase(&anchor) || !_companion->IsWithinLOSInMap(&anchor))
            return false;

        if (Creature* summon = Summon(owner, entry, durationMs, &anchor))
        {
            Remove(_stationary);
            _stationary = summon->GetGUID();
            _pulseSpell = pulseSpell;
            _pulseTimer = firstPulseMs;
            _pulseInterval = intervalMs;
            return true;
        }
        return false;
    }

    void AssistSummons::ValidateTimed(Player const& owner)
    {
        auto validate = [&](ObjectGuid& guid)
        {
            if (Creature* summon = Get(guid); !summon || !summon->IsAlive() || !owner.IsAlive() ||
                !SamePhase(summon->GetPhaseShift(), owner.GetPhaseShift()) || !_companion->IsWithinDistInMap(summon, LEASH))
                Remove(guid);
        };
        if (_timedGuardian)
            validate(_guardian);
        if (!_stationary.IsEmpty())
            validate(_stationary);
    }

    bool AssistSummons::HasGuardian() const
    {
        Creature* summon = Get(_guardian);
        return summon && summon->IsAlive();
    }

    bool AssistSummons::HasPulse(uint32 spellId) const
    {
        Creature* summon = spellId == _pulseSpell ? Get(_stationary) : nullptr;
        return summon && summon->IsAlive();
    }

    std::optional<AssistSummonPulse> AssistSummons::TakePulse()
    {
        if (_pulseTimer || _stationary.IsEmpty())
            return std::nullopt;
        Creature* summon = Get(_stationary);
        if (!summon || !summon->IsAlive())
            return std::nullopt;
        if (!_pulseInterval)
            _pulseTimer = std::numeric_limits<uint32>::max(); // One-shot utility totem.
        else
            _pulseTimer = _pulseInterval;
        return AssistSummonPulse{ summon, _pulseSpell };
    }

    void AssistSummons::SetDamage(float petSwing, float guardianSwing)
    {
        _petSwing = petSwing;
        _guardianSwing = guardianSwing;
    }

    void AssistSummons::Assist(Unit* target)
    {
        auto drive = [&](ObjectGuid guid, uint32& swingMs, float damage, float offset)
        {
            Creature* summon = Get(guid);
            if (!summon || !summon->IsAlive())
                return;
            auto* ai = static_cast<AssistSummonAI*>(summon->AI());
            if (!CanAssist(*_companion, *summon, target))
            {
                ai->CancelStrike();
                Follow(summon, _companion, offset);
                return;
            }
            if (summon->GetVictim() != target)
                ai->Chase(target);
            if (!swingMs && damage > 0.0f && ai->CanStrike(*target))
            {
                swingMs = SWING_MS;
                ai->Strike(target, damage);
            }
        };
        drive(_pet, _petSwingMs, _petSwing, 2.4f);
        drive(_guardian, _guardianSwingMs, _guardianSwing, 3.8f);
    }

    bool AssistSummons::CommandAttack(Unit* target)
    {
        Creature* pet = Get(_pet);
        if (!pet || !pet->IsAlive() || _petSwing <= 0.0f || _petSwingMs > SWING_MS || !CanAssist(*_companion, *pet, target))
            return false;

        auto* ai = static_cast<AssistSummonAI*>(pet->AI());
        if (!ai->CanStrike(*target))
            return false;
        // The command can deliver the next swing early. The next swing then
        // waits the remaining time plus a full interval.
        _petSwingMs += SWING_MS;
        ai->Strike(target, _petSwing);
        return true;
    }

    class AssistSummonScript : public CreatureScript
    {
    public:
        AssistSummonScript() : CreatureScript("npc_northgate_assist_summon") { }

        CreatureAI* GetAI(Creature* creature) const override { return new AssistSummonAI(creature); }
    };
}

void AddSC_northgate_assist_summon()
{
    new NorthgateAssist::AssistSummonScript();
}
