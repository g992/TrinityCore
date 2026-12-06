#include "AssistSummons.h"
#include "Creature.h"
#include "DatabaseEnv.h"
#include "DB2Stores.h"
#include "GameTime.h"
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
#include "TerrainMgr.h"
#include <algorithm>
#include <atomic>
#include <map>
#include <tuple>
#include <unordered_set>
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
            PhaseShift const* phase = nullptr;
            bool exotic = false;
        };

        using ZoneKey = std::tuple<uint32, uint32, Difficulty, uint32>;
        using SpawnPhaseKey = std::tuple<uint8, uint16, uint32, int32>;
        std::map<SpawnPhaseKey, PhaseShift> SpawnPhases;
        std::map<ZoneKey, std::vector<ZoneBeast>> ZoneBeasts;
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

        ZoneBeast PickBeast(Player const& owner, uint32 zone, uint32 terrain, bool allowExotic, uint32 previous, ObjectGuid::LowType keep)
        {
            auto itr = ZoneBeasts.find({ owner.GetMapId(), zone, owner.GetMap()->GetDifficultyID(), terrain });
            if (itr != ZoneBeasts.end())
            {
                std::vector<ZoneBeast const*> eligible;
                for (ZoneBeast const& beast : itr->second)
                {
                    if ((beast.exotic && !allowExotic) || !owner.InSamePhase(*beast.phase))
                        continue;
                    if (beast.spawn == keep)
                        return beast;
                    // Entries are sorted. Filter phase first, then weight each species once.
                    if (eligible.empty() || eligible.back()->entry != beast.entry)
                        eligible.push_back(&beast);
                }

                if (!eligible.empty())
                {
                    uint64 seed = owner.GetGUID().GetCounter() * 11400714819323198485ull;
                    seed ^= (uint64(owner.GetMapId()) << 32) | zone;
                    size_t index = seed % eligible.size();
                    if (eligible.size() > 1 && eligible[index]->entry == previous)
                        index = (index + 1) % eligible.size();
                    return *eligible[index];
                }
            }
            return { DefaultBeast(owner), 0 };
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

    void BuildAssistZonePetIndex()
    {
        // Event relationships are not in CreatureData. The sentinel distinguishes an empty table from a failed read.
        QueryResult events = WorldDatabase.Query("SELECT 0 UNION SELECT guid FROM game_event_creature");
        if (!events)
        {
            TC_LOG_ERROR("server.loading", "NorthgateAssist: cannot read creature events; using hunter defaults");
            return;
        }

        std::unordered_set<ObjectGuid::LowType> eventSpawns;
        do
            eventSpawns.insert(events->Fetch()[0].GetUInt64());
        while (events->NextRow());

        size_t eligibleSpawns = 0;
        for (auto const& [guid, spawn] : sObjectMgr->GetAllCreatureData())
        {
            if (!spawn.dbData || spawn.poolId || spawn.spawnTrackingData || eventSpawns.contains(guid) ||
                !spawn.spawnGroupData || !(spawn.spawnGroupData->flags & SPAWNGROUP_FLAG_SYSTEM))
                continue;

            CreatureTemplate const* source = sObjectMgr->GetCreatureTemplate(spawn.id);
            if (!source || source->type != CREATURE_TYPE_BEAST || !std::ranges::any_of(spawn.spawnDifficulties,
                [&](Difficulty difficulty) { return IsSafeBeast(*source, difficulty, true); }))
                continue;

            SpawnPhaseKey key{ spawn.phaseUseFlags, uint16(spawn.phaseId), spawn.phaseGroup, spawn.terrainSwapMap };
            auto [phase, inserted] = SpawnPhases.try_emplace(key);
            if (inserted)
            {
                PhasingHandler::InitDbPhaseShift(phase->second, spawn.phaseUseFlags, uint16(spawn.phaseId), spawn.phaseGroup);
                PhasingHandler::InitDbVisibleMapId(phase->second, spawn.terrainSwapMap);
            }
            // Personal phases need the actual viewer's spawned object to establish provenance.
            if (phase->second.HasPersonalPhase())
                continue;
            // CreatureData omits zoneId, and many world rows have a zero or stale value.
            uint32 terrain = spawn.terrainSwapMap >= 0 ? uint32(spawn.terrainSwapMap) : spawn.mapId;
            uint32 zone = sTerrainMgr.GetZoneId(phase->second, spawn.mapId, spawn.spawnPoint);
            if (!zone)
                continue;

            ++eligibleSpawns;
            for (Difficulty difficulty : spawn.spawnDifficulties)
                if (IsSafeBeast(*source, difficulty, true))
                    ZoneBeasts[{ spawn.mapId, zone, difficulty, terrain }].push_back({
                        spawn.id, guid, &phase->second, source->IsExotic(source->GetDifficulty(difficulty)) });
        }

        size_t candidates = 0;
        for (auto& [key, beasts] : ZoneBeasts)
        {
            std::ranges::sort(beasts, {}, [](ZoneBeast const& beast) { return std::pair(beast.entry, beast.spawn); });
            std::unordered_set<PhaseShift const*> phases;
            uint32 previousEntry = 0;
            auto duplicates = std::ranges::remove_if(beasts, [&](ZoneBeast const& beast)
            {
                if (beast.entry != previousEntry)
                {
                    previousEntry = beast.entry;
                    phases.clear();
                }
                return !phases.insert(beast.phase).second;
            });
            beasts.erase(duplicates.begin(), duplicates.end());
            beasts.shrink_to_fit();
            candidates += beasts.size();
        }
        TC_LOG_INFO("server.loading", "NorthgateAssist: indexed {} hunter candidates from {} spawns in {} map/zone/difficulty/terrain buckets",
            candidates, eligibleSpawns, ZoneBeasts.size());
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
        _petEntry = 0;
        _secondBeastEntry = 0;
        _retryMs = 0;
        _secondRetryMs = 0;
        _zone = 0;
        _terrain = 0;
        _petSpawn = 0;
        _secondBeastSpawn = 0;
        _ownerPhase.reset();
    }

    void AssistSummons::Tick(uint32 diff)
    {
        auto tick = [diff](uint32& timer) { timer -= std::min(timer, diff); };
        tick(_retryMs);
        tick(_secondRetryMs);
        tick(_petSwingMs);
        tick(_guardianSwingMs);
    }

    Creature* AssistSummons::Summon(Player const& owner, uint32 entry, uint32 durationMs)
    {
        CreatureTemplate const* source = sObjectMgr->GetCreatureTemplate(entry);
        CreatureTemplate const* proxy = sObjectMgr->GetCreatureTemplate(ASSIST_SUMMON_ENTRY);
        if (!source || !proxy || !IsAssistSummonSourceAvailable(entry) || !VisibleModel(*proxy) ||
            sObjectMgr->GetScriptName(proxy->ScriptID) != "npc_northgate_assist_summon")
            return nullptr;

        TempSummon* summon = _companion->SummonCreature(ASSIST_SUMMON_ENTRY, _companion->GetNearPosition(1.5f, 2.4f),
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
            uint32 terrain = PhasingHandler::GetTerrainMapId(owner.GetPhaseShift(), owner.GetMapId(), owner.GetMap()->GetTerrain(),
                owner.GetPositionX(), owner.GetPositionY());
            bool zoneChanged = _zone != zone || _terrain != terrain;
            // Exotic Beasts (53270) is a level-10 Beast Mastery specialization grant.
            bool allowExotic = profile.spec == AssistSpec::HunterBeastMastery && _companion->GetLevel() >= 10;
            bool eligibilityChanged = zoneChanged || phaseChanged || _allowExotic != allowExotic;
            if (eligibilityChanged || !_petEntry)
            {
                uint32 previous = std::exchange(_previousBeast, 0);
                if (!previous && zoneChanged)
                    previous = _petEntry;
                ZoneBeast choice = PickBeast(owner, zone, terrain, allowExotic, previous, zoneChanged ? 0 : _petSpawn);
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
                _terrain = terrain;
                _allowExotic = allowExotic;
            }

            // Beastly Companion uses the secondary slot for a second local beast.
            if (profile.secondarySummonLevel && _companion->GetLevel() >= profile.secondarySummonLevel)
            {
                if (eligibilityChanged || !_secondBeastEntry)
                {
                    bool keepSecond = !zoneChanged && _secondBeastEntry != _petEntry;
                    ZoneBeast choice = PickBeast(owner, zone, terrain, allowExotic, _petEntry, keepSecond ? _secondBeastSpawn : 0);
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
            return true;
        }
        return false;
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
