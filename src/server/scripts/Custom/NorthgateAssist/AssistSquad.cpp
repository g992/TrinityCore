/*
 * NorthgateAssist - Squad coordination & shared tactical state
 */

#include "AssistSquad.h"
#include "AssistBotAI.h"
#include "AssistManager.h"
#include "AssistTactics.h"
#include "CombatManager.h"
#include "Creature.h"
#include "GameTime.h"
#include "ChatPackets.h"
#include "DB2Structure.h"
#include "Group.h"
#include "GroupMgr.h"
#include "LFG.h"
#include "Log.h"
#include "Loot.h"
#include "PartyPackets.h"
#include "StringFormat.h"
#include "Map.h"
#include "MapManager.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "TemporarySummon.h"
#include <algorithm>
#include <cmath>
#include <unordered_set>

namespace NorthgateAssist
{
    AssistSquad::AssistSquad(ObjectGuid ownerGuid)
        : _ownerGuid(ownerGuid)
    {
    }

    AssistSquad::~AssistSquad()
    {
        DismissAll();
    }

    void AssistSquad::SetMode(AssistMode mode)
    {
        _mode = mode;
        if (_mode == AssistMode::Passive)
            _forcedTargetGuid.Clear();
    }

    uint32 AssistSquad::GetMaxAllowedBots(Player* owner) const
    {
        AssistConfig const& cfg = AssistManager::Instance().GetConfig();
        if (!owner)
            return cfg.maxWorldBots;

        if (_mode == AssistMode::Raid || (owner->GetMap() && owner->GetMap()->IsRaid()))
            return cfg.maxRaidBots;

        if (_mode == AssistMode::Dungeon || (owner->GetMap() && owner->GetMap()->IsDungeon()))
            return cfg.maxDungeonBots;

        return cfg.maxWorldBots;
    }

    Creature* AssistSquad::AddBot(Player* owner, AssistSpec spec, uint32 previousBeast)
    {
        if (!owner || !owner->IsInWorld() || !owner->IsAlive() || owner->IsBeingTeleported())
            return nullptr;

        if (!_members.empty() && !IsRosterMap(owner->GetMap()))
            RelocateToOwner(owner);

        if (_members.size() >= GetMaxAllowedBots(owner))
            return nullptr;

        AssistSpecProfile const& profile = GetSpecProfile(spec);

        AssistMember member;
        member.spec = spec;
        member.role = profile.role;
        member.formationSlot = static_cast<uint8>(_members.size());
        member.hunterPetEntry = previousBeast;
        Creature* summon = SpawnMember(owner, member);
        if (!summon)
            return nullptr;

        _members.push_back(member);
        RebalanceRoles();
        _partyDirty = true;
        return summon;
    }

    TempSummon* AssistSquad::SummonBot(Player* owner, AssistSpec spec, uint8 slot)
    {
        AssistSpecProfile const& profile = GetSpecProfile(spec);
        if (GetSpecProfileIssue(profile))
            return nullptr;

        float angleOffset = static_cast<float>(M_PI) + (static_cast<float>(slot) - 1.5f) * 0.45f;
        Position spawnPos = owner->GetNearPosition(3.0f, angleOffset);

        return owner->SummonCreature(profile.creatureEntry, spawnPos, TEMPSUMMON_MANUAL_DESPAWN);
    }

    Creature* AssistSquad::SpawnMember(Player* owner, AssistMember& member)
    {
        TempSummon* summon = SummonBot(owner, member.spec, member.formationSlot);
        if (!summon)
            return nullptr;

        auto* ai = dynamic_cast<AssistBotAI*>(summon->AI());
        if (!ai || ai->GetOwnerGuid() != _ownerGuid)
        {
            summon->UnSummon();
            return nullptr;
        }

        _mapId = owner->GetMapId();
        _instanceId = owner->GetMap()->GetInstanceId();
        member.guid = summon->GetGUID();
        member.respawnAt = 0;
        ai->BindToSquad(member.formationSlot, member.hunterPetEntry);
        _partyDirty = true;
        return summon;
    }

    bool AssistSquad::IsRosterMap(Map const* map) const
    {
        return map && map->GetId() == _mapId && map->GetInstanceId() == _instanceId;
    }

    Creature* AssistSquad::GetMemberCreature(Player const& owner, ObjectGuid guid) const
    {
        if (guid.IsEmpty() || !IsRosterMap(owner.FindMap()))
            return nullptr;
        Creature* bot = ObjectAccessor::GetCreature(owner, guid);
        return bot && bot->IsInWorld() && !bot->IsDestroyedObject() ? bot : nullptr;
    }

    void AssistSquad::OnMemberDied(Creature const& bot)
    {
        if (IsRosterMap(bot.FindMap()))
            if (AssistMember* member = FindMember(bot.GetGUID()))
            {
                member->respawnAt = GameTime::GetGameTimeMS() +
                    AssistManager::Instance().GetConfig().respawnSeconds * IN_MILLISECONDS;
                _partyDirty = true;
            }
    }

    void AssistSquad::MaintainMembers(Player* owner)
    {
        uint32 now = GameTime::GetGameTimeMS();
        if (!owner->IsAlive() || now < _nextMaintenance || _members.empty())
            return;
        _nextMaintenance = now + 2000;

        if (!IsRosterMap(owner->GetMap()))
        {
            RelocateToOwner(owner);
            return;
        }

        for (AssistMember& member : _members)
        {
            Creature* bot = GetMemberCreature(*owner, member.guid);
            if (bot)
            {
                Tactics::SyncPhase(*bot, *owner);
                if (bot->IsAlive())
                {
                    member.respawnAt = 0; // A squad healer may have resurrected it.
                    bool withinLeash = bot->IsWithinDistInMap(owner, 60.0f);
                    if (withinLeash ? owner->HaveAtClient(bot) || owner->GetViewpoint() : _stayInPlace)
                        continue;
                }
                else if (!member.respawnAt)
                    OnMemberDied(*bot);
            }

            if (now < member.respawnAt)
                continue;

            ObjectGuid previous = member.guid;
            uint64 health = bot && bot->IsAlive() ? bot->GetHealth() : 0;
            if (Creature* replacement = SpawnMember(owner, member))
            {
                if (health)
                    replacement->SetHealth(std::min(health, replacement->GetMaxHealth()));
                DespawnBots(owner, { previous });
            }
        }
    }

    void AssistSquad::DespawnBots(Player* owner, std::vector<ObjectGuid> guids) const
    {
        if (guids.empty())
            return;

        auto despawn = [guids = std::move(guids)](Map* map)
        {
            for (ObjectGuid const& guid : guids)
                if (Creature* bot = map->GetCreature(guid); bot && !bot->IsDestroyedObject())
                {
                    if (auto* ai = dynamic_cast<AssistBotAI*>(bot->AI()))
                        ai->ClearSummons();
                    bot->DespawnOrUnsummon();
                }
        };

        Map* current = owner ? owner->FindMap() : nullptr;
        if (IsRosterMap(current))
            despawn(current);
        else if (Map* previous = sMapMgr->FindMap(_mapId, _instanceId))
            previous->AddFarSpellCallback(std::move(despawn)); // Remove on the map that owns these GUIDs.
    }

    void AssistSquad::DismissAll()
    {
        Player* owner = ObjectAccessor::FindConnectedPlayer(_ownerGuid);
        ClearVirtualParty(owner);
        std::vector<ObjectGuid> guids;
        guids.reserve(_members.size());
        for (AssistMember const& member : _members)
            guids.push_back(member.guid);
        DespawnBots(owner, std::move(guids));
        _members.clear();
        _incomingHeals.clear();
        _forcedTargetGuid.Clear();
        _partyDirty = true;
    }

    void AssistSquad::ReplaceAll(Player* owner, AssistSpec spec)
    {
        DismissAll();
        AddBot(owner, spec);
        UpdateVirtualParty(owner);
    }

    bool AssistSquad::DismissBot(ObjectGuid botGuid)
    {
        auto itr = std::find_if(_members.begin(), _members.end(),
            [&](AssistMember const& m) { return m.guid == botGuid; });
        if (itr == _members.end())
            return false;

        Player* owner = ObjectAccessor::FindConnectedPlayer(_ownerGuid);
        _members.erase(itr);
        RebalanceRoles();
        _partyDirty = true;
        UpdateVirtualParty(owner);

        DespawnBots(owner, { botGuid });
        return true;
    }

    void AssistSquad::SyncAllWithOwner(Player* owner)
    {
        if (!owner)
            return;

        for (AssistMember const& member : _members)
        {
            if (Creature* bot = GetMemberCreature(*owner, member.guid))
            {
                bot->SetFaction(owner->GetFaction());
                if (auto* botAI = dynamic_cast<AssistBotAI*>(bot->AI()))
                    botAI->SyncWithOwner(owner);
            }
        }
    }

    void AssistSquad::OnOwnerZoneChanged(Player& owner, uint32 zone)
    {
        if (!owner.IsAlive() || owner.IsBeingTeleported())
            return;

        for (AssistMember const& member : _members)
            if (Creature* bot = GetMemberCreature(owner, member.guid))
            {
                Tactics::SyncPhase(*bot, owner);
                if (auto* ai = dynamic_cast<AssistBotAI*>(bot->AI()))
                    ai->OnOwnerZoneChanged(owner, zone);
            }
    }

    void AssistSquad::RelocateToOwner(Player* owner)
    {
        if (!owner || !owner->IsInWorld() || !owner->IsAlive() || owner->IsBeingTeleported())
            return;

        if (IsRosterMap(owner->GetMap()))
        {
            _nextMaintenance = 0;
            return;
        }

        ClearVirtualParty(owner);
        std::vector<ObjectGuid> previous;
        previous.reserve(_members.size());
        for (AssistMember& member : _members)
        {
            previous.push_back(member.guid);
            member.guid.Clear();
        }
        DespawnBots(owner, std::move(previous));
        _mapId = owner->GetMapId();
        _instanceId = owner->GetMap()->GetInstanceId();
        _stayInPlace = false;
        _forcedTargetGuid.Clear();
        _incomingHeals.clear();

        if (_mode != AssistMode::Passive)
        {
            if (owner->GetMap()->IsRaid())
                _mode = AssistMode::Raid;
            else if (owner->GetMap()->IsDungeon())
                _mode = AssistMode::Dungeon;
            else
                _mode = AssistMode::Slave;
        }

        // Dead members retain their respawn deadline across map and instance changes.
        if (_members.size() > GetMaxAllowedBots(owner))
        {
            _members.resize(GetMaxAllowedBots(owner));
            RebalanceRoles();
        }
        _nextMaintenance = 0;
        MaintainMembers(owner);
    }

    void AssistSquad::RecallToOwner(Player* owner)
    {
        if (!owner || !owner->IsInWorld() || !owner->IsAlive() || owner->IsBeingTeleported())
            return;

        _stayInPlace = false;
        _forcedTargetGuid.Clear();

        for (AssistMember const& member : _members)
        {
            if (Creature* bot = GetMemberCreature(*owner, member.guid))
            {
                bot->CombatStop(true);
                bot->GetThreatManager().ClearAllThreat();
                if (!bot->IsAlive())
                {
                    auto* ai = dynamic_cast<AssistBotAI*>(bot->AI());
                    if (!ai || !ai->Revive())
                        continue;
                }
                bot->SetFullHealth();
                Tactics::SyncPhase(*bot, *owner);

                float angleOffset = static_cast<float>(M_PI) + (static_cast<float>(member.formationSlot) - 1.5f) * 0.45f;
                Position pos = owner->GetNearPosition(3.0f, angleOffset);
                bot->NearTeleportTo(pos.GetPositionX(), pos.GetPositionY(), pos.GetPositionZ(), owner->GetOrientation());
            }
        }
    }

    AssistMember* AssistSquad::FindMember(ObjectGuid botGuid)
    {
        return const_cast<AssistMember*>(std::as_const(*this).FindMember(botGuid));
    }

    AssistMember const* AssistSquad::FindMember(ObjectGuid botGuid) const
    {
        for (AssistMember const& member : _members)
            if (member.guid == botGuid)
                return &member;
        return nullptr;
    }

    void AssistSquad::RebalanceRoles()
    {
        bool assignedMainTank = false;
        bool assignedTankHealer = false;

        for (uint8 i = 0; i < _members.size(); ++i)
        {
            AssistMember& m = _members[i];
            m.formationSlot = i;
            m.isMainTank = false;
            m.isTankHealer = false;

            if (Player* owner = ObjectAccessor::FindPlayer(_ownerGuid))
                if (Creature* bot = GetMemberCreature(*owner, m.guid))
                    if (auto* botAI = dynamic_cast<AssistBotAI*>(bot->AI()))
                        botAI->SetFormationSlot(i);

            if (m.role == AssistRole::Tank && !assignedMainTank)
            {
                m.isMainTank = true;
                assignedMainTank = true;
            }
            else if (m.role == AssistRole::Healer && !assignedTankHealer)
            {
                m.isTankHealer = true;
                assignedTankHealer = true;
            }
        }
    }

    std::vector<Unit*> AssistSquad::GetAllies(Player* owner) const
    {
        std::vector<Unit*> allies;
        if (!owner)
            return allies;

        std::unordered_set<ObjectGuid> seen;
        auto tryAdd = [&](Unit* unit)
        {
            if (unit && owner->IsInMap(unit) && owner->InSamePhase(unit) && seen.insert(unit->GetGUID()).second)
                allies.push_back(unit);
        };

        tryAdd(owner);

        if (Group const* group = owner->GetGroup())
        {
            for (Group::MemberSlot const& slot : group->GetMemberSlots())
            {
                if (Player* member = ObjectAccessor::FindPlayer(slot.guid))
                    tryAdd(member);
            }
        }

        for (AssistMember const& member : _members)
        {
            if (Creature* bot = GetMemberCreature(*owner, member.guid))
                tryAdd(bot);
        }

        return allies;
    }

    bool AssistSquad::IsAlly(ObjectGuid guid, Player* owner) const
    {
        if (!owner)
            return false;
        if (guid == owner->GetGUID())
            return true;
        if (FindMember(guid) != nullptr)
            return true;
        if (Group const* group = owner->GetGroup())
            return group->IsMember(guid);
        return false;
    }

    std::vector<Unit*> AssistSquad::GetCombatEnemies(Player* owner) const
    {
        std::vector<Unit*> enemies;
        if (!owner || _mode == AssistMode::Passive)
            return enemies;

        std::unordered_set<ObjectGuid> seen;
        auto add = [&](Unit* enemy)
        {
            if (enemy && enemy->IsAlive() && owner->IsInMap(enemy) && owner->InSamePhase(enemy) &&
                owner->IsValidAttackTarget(enemy) && seen.insert(enemy->GetGUID()).second)
                enemies.push_back(enemy);
        };
        auto collectFrom = [&](Unit const* ally)
        {
            if (!ally || !ally->IsAlive() || !owner->InSamePhase(ally))
                return;
            for (auto const& [guid, ref] : ally->GetCombatManager().GetPvECombatRefs())
                add(ref->GetOther(ally));
            for (Unit* attacker : ally->getAttackers())
                if (!attacker->GetAffectingPlayer())
                    add(attacker);
        };

        collectFrom(owner);
        if (Unit* victim = owner->GetVictim(); victim && !victim->GetAffectingPlayer())
            add(victim);
        for (AssistMember const& member : _members)
            collectFrom(GetMemberCreature(*owner, member.guid));

        if (!_forcedTargetGuid.IsEmpty())
            add(ObjectAccessor::GetUnit(*owner, _forcedTargetGuid));

        return enemies;
    }

    bool AssistSquad::IsOwnerOrSquadInCombat(Player* owner) const
    {
        if (!owner)
            return false;
        if (owner->IsInCombat())
            return true;
        if (!_forcedTargetGuid.IsEmpty())
        {
            if (Unit* forced = ObjectAccessor::GetUnit(*owner, _forcedTargetGuid))
                if (forced->IsAlive() && owner->IsValidAttackTarget(forced))
                    return true;
        }
        for (AssistMember const& member : _members)
            if (Creature* bot = GetMemberCreature(*owner, member.guid); bot && bot->IsInCombat() && owner->InSamePhase(bot))
                return true;
        return false;
    }

    Unit* AssistSquad::GetPriorityTarget(Player* owner, Creature const* requester, std::vector<Unit*> const& enemies) const
    {
        if (!owner || _mode == AssistMode::Passive)
            return nullptr;

        // 1. Explicit forced target (.assist attack)
        if (!_forcedTargetGuid.IsEmpty())
        {
            if (Unit* forced = ObjectAccessor::GetUnit(*owner, _forcedTargetGuid))
            {
                if (std::ranges::find(enemies, forced) != enemies.end())
                    return forced;
            }
        }

        if (enemies.empty())
            return nullptr;

        if (Unit* victim = owner->GetVictim(); std::ranges::find(enemies, victim) != enemies.end())
            return victim;

        // 2. Owner's currently selected hostile target (if in combat list)
        if (Unit* ownerTarget = owner->GetSelectedUnit())
        {
            if (std::find(enemies.begin(), enemies.end(), ownerTarget) != enemies.end())
                return ownerTarget;
        }

        // 3. Closest combat enemy to requester (or owner)
        WorldObject const* refObj = requester ? static_cast<WorldObject const*>(requester) : static_cast<WorldObject const*>(owner);
        Unit* best = nullptr;
        float bestDist = 1e9f;
        for (Unit* enemy : enemies)
        {
            float d = refObj->GetDistance(enemy);
            if (d < bestDist)
            {
                bestDist = d;
                best = enemy;
            }
        }

        return best;
    }

    void AssistSquad::RegisterIncomingHeal(ObjectGuid targetGuid, ObjectGuid casterGuid, uint32 amount, uint32 durationMs)
    {
        uint32 now = GameTime::GetGameTimeMS();
        auto& list = _incomingHeals[targetGuid];
        list.push_back({ casterGuid, amount, now + durationMs });
    }

    uint32 AssistSquad::GetIncomingHeal(ObjectGuid targetGuid, ObjectGuid excludeCaster) const
    {
        auto itr = _incomingHeals.find(targetGuid);
        if (itr == _incomingHeals.end())
            return 0;

        uint32 now = GameTime::GetGameTimeMS();
        uint32 total = 0;
        for (IncomingHealEntry const& entry : itr->second)
        {
            if (entry.expiresAt > now && entry.casterGuid != excludeCaster)
                total += entry.amount;
        }
        return total;
    }

    void AssistSquad::PruneExpiredHeals()
    {
        uint32 now = GameTime::GetGameTimeMS();
        for (auto itr = _incomingHeals.begin(); itr != _incomingHeals.end(); )
        {
            auto& vec = itr->second;
            vec.erase(
                std::remove_if(vec.begin(), vec.end(), [now](IncomingHealEntry const& e) { return e.expiresAt <= now; }),
                vec.end());

            if (vec.empty())
                itr = _incomingHeals.erase(itr);
            else
                ++itr;
        }
    }

    // ------------------------------------------------------------------
    // Client presentation
    // ------------------------------------------------------------------

    namespace
    {
        constexpr char const* ADDON_PREFIX = "NGAssist";

        uint8 RoleToLfgRole(AssistRole role)
        {
            switch (role)
            {
                case AssistRole::Tank:   return lfg::PLAYER_ROLE_TANK;
                case AssistRole::Healer: return lfg::PLAYER_ROLE_HEALER;
                default:                 return lfg::PLAYER_ROLE_DAMAGE;
            }
        }

        uint8 OwnerLfgRole(Player const* owner)
        {
            if (ChrSpecializationEntry const* spec = owner->GetPrimarySpecializationEntry())
            {
                switch (spec->GetRole())
                {
                    case ChrSpecializationRole::Tank:   return lfg::PLAYER_ROLE_TANK;
                    case ChrSpecializationRole::Healer: return lfg::PLAYER_ROLE_HEALER;
                    default: break;
                }
            }
            return lfg::PLAYER_ROLE_DAMAGE;
        }

        char RoleChar(AssistRole role)
        {
            switch (role)
            {
                case AssistRole::Tank:   return 'T';
                case AssistRole::Healer: return 'H';
                case AssistRole::MeleeDps: return 'M';
                default:                 return 'R';
            }
        }
    }

    void SendAssistAddonMessage(Player* player, std::string_view message)
    {
        if (!player || !player->GetSession())
            return;

        WorldPackets::Chat::Chat chat;
        chat.Initialize(CHAT_MSG_WHISPER, LANG_ADDON, player, player, message, 0, "", LOCALE_enUS, ADDON_PREFIX);
        player->SendDirectMessage(chat.Write());
    }

    void AssistSquad::UpdateClientState(Player* owner, bool pushAddonState)
    {
        if (!owner || !owner->IsInWorld())
            return;

        MaintainMembers(owner);
        UpdateVirtualParty(owner);

        if (pushAddonState)
            SendAddonState(owner);
    }

    void AssistSquad::UpdateVirtualParty(Player* owner)
    {
        UpdateVirtualParty(owner, ObjectGuid::Empty);
    }

    void AssistSquad::RemoveVirtualPartyMember(Player* owner, ObjectGuid botGuid)
    {
        if (std::ranges::find(_virtualPartyMembers, botGuid) != _virtualPartyMembers.end())
            UpdateVirtualParty(owner, botGuid);
    }

    void AssistSquad::UpdateVirtualParty(Player* owner, ObjectGuid excludedGuid)
    {
        if (!owner || !owner->IsInWorld())
            return;

        if (!owner->IsAlive() || !AssistManager::Instance().GetConfig().virtualParty || owner->GetGroup())
        {
            ClearVirtualParty(owner);
            return;
        }

        struct VisibleMember
        {
            AssistMember const* Member;
            Creature const* Bot;
        };
        std::vector<VisibleMember> roster;
        for (AssistMember const& member : _members)
        {
            if (member.guid == excludedGuid)
                continue;

            Creature const* bot = GetMemberCreature(*owner, member.guid);
            if (bot && bot->IsAlive() && owner->HaveAtClient(bot))
                roster.push_back({ &member, bot });
        }

        // A creature has no offline player identity. Dead and absent companions stay in the addon roster.
        if (roster.empty())
        {
            ClearVirtualParty(owner);
            return;
        }

        if (!_partyDirty && std::ranges::equal(roster, _virtualPartyMembers, {}, [](VisibleMember const& member) { return member.Member->guid; }))
            return;

        if (_virtualPartyGuid.IsEmpty())
        {
            _virtualPartyGuid = ObjectGuid::Create<HighGuid::Party>(sGroupMgr->GenerateGroupId());
            owner->ResetGroupUpdateSequenceIfNeeded(GROUP_CATEGORY_HOME, _virtualPartyGuid);
        }

        bool isRaid = roster.size() + 1 > MAX_GROUP_SIZE;

        WorldPackets::Party::PartyUpdate partyUpdate;
        partyUpdate.PartyFlags = isRaid ? GROUP_FLAG_RAID : GROUP_FLAG_NONE;
        partyUpdate.PartyIndex = GROUP_CATEGORY_HOME;
        partyUpdate.PartyType = GROUP_TYPE_NORMAL;
        partyUpdate.PartyGUID = _virtualPartyGuid;
        partyUpdate.LeaderGUID = owner->GetGUID();
        partyUpdate.LeaderFactionGroup = Player::GetFactionGroupForRace(owner->GetRace());
        partyUpdate.SequenceNum = owner->NextGroupUpdateSequenceNumber(GROUP_CATEGORY_HOME);
        partyUpdate.MyIndex = 0;

        WorldPackets::Party::PartyPlayerInfo& self = partyUpdate.PlayerList.emplace_back();
        self.GUID = owner->GetGUID();
        self.Name = owner->GetName();
        self.Class = owner->GetClass();
        self.FactionGroup = partyUpdate.LeaderFactionGroup;
        self.Connected = true;
        self.Subgroup = 0;
        self.RolesAssigned = OwnerLfgRole(owner);

        _virtualPartyMembers.clear();
        uint8 index = 1;
        for (auto const& [member, bot] : roster)
        {
            AssistSpecProfile const& profile = GetSpecProfile(member->spec);
            WorldPackets::Party::PartyPlayerInfo& info = partyUpdate.PlayerList.emplace_back();
            info.GUID = member->guid;
            info.Name = bot->GetName();
            info.Class = profile.unitClass;
            info.FactionGroup = partyUpdate.LeaderFactionGroup;
            info.Connected = true;
            info.Subgroup = isRaid ? static_cast<uint8>(index / MAX_GROUP_SIZE) : 0;
            info.RolesAssigned = RoleToLfgRole(member->role);
            _virtualPartyMembers.push_back(info.GUID);
            ++index;
        }

        // No LootSettings: the client prints a loot-threshold notice every time it receives them
        partyUpdate.DifficultySettings.emplace();
        partyUpdate.DifficultySettings->DungeonDifficultyID = owner->GetDungeonDifficultyID();
        partyUpdate.DifficultySettings->RaidDifficultyID = owner->GetRaidDifficultyID();
        partyUpdate.DifficultySettings->LegacyRaidDifficultyID = owner->GetLegacyRaidDifficultyID();

        // In-range units already have object updates. Full member state describes a Player.
        owner->SendDirectMessage(partyUpdate.Write());
        TC_LOG_DEBUG("scripts.northgateassist", "NorthgateAssist virtual party: publish {} sequence {} companions {}",
            _virtualPartyGuid.ToString(), partyUpdate.SequenceNum, _virtualPartyMembers.size());
        _partyDirty = false;
    }

    void AssistSquad::ClearVirtualParty(Player* owner)
    {
        if (_virtualPartyGuid.IsEmpty())
            return;

        // A real home group owns this party index once it is present.
        if (owner && !owner->GetGroup(GROUP_CATEGORY_HOME))
        {
            WorldPackets::Party::PartyUpdate partyUpdate;
            partyUpdate.PartyFlags = GROUP_FLAG_DESTROYED;
            partyUpdate.PartyIndex = GROUP_CATEGORY_HOME;
            partyUpdate.PartyType = GROUP_TYPE_NONE;
            partyUpdate.PartyGUID = _virtualPartyGuid;
            partyUpdate.MyIndex = -1;
            partyUpdate.SequenceNum = owner->NextGroupUpdateSequenceNumber(GROUP_CATEGORY_HOME);
            owner->SendDirectMessage(partyUpdate.Write());
            TC_LOG_DEBUG("scripts.northgateassist", "NorthgateAssist virtual party: destroy {} sequence {}",
                _virtualPartyGuid.ToString(), partyUpdate.SequenceNum);
        }

        _virtualPartyGuid.Clear();
        _virtualPartyMembers.clear();
    }

    void AssistSquad::SendAddonState(Player* owner)
    {
        // S <mode> <stay> <count>
        SendAssistAddonMessage(owner, Trinity::StringFormat("S\t{}\t{}\t{}", static_cast<uint32>(_mode), _stayInPlace ? 1 : 0, _members.size()));

        uint32 idx = 0;
        uint32 now = GameTime::GetGameTimeMS();
        uint32 respawnTotal = AssistManager::Instance().GetConfig().respawnSeconds;
        for (AssistMember const& member : _members)
        {
            Creature* bot = GetMemberCreature(*owner, member.guid);
            bool alive = bot && bot->IsAlive();
            uint32 respawnLeft = member.respawnAt > now ? (member.respawnAt - now + 999) / 1000 : 0;
            std::string name = bot ? bot->GetName() : GetSpecProfile(member.spec).displayName;

            // M <idx> <spec> <role> <hp%> <alive> <mainTank> <respawnLeftSec> <respawnTotalSec> <name>
            SendAssistAddonMessage(owner, Trinity::StringFormat("M\t{}\t{}\t{}\t{}\t{}\t{}\t{}\t{}\t{}",
                ++idx, GetSpecProfile(member.spec).shortName, RoleChar(member.role),
                alive ? static_cast<uint32>(bot->GetHealthPct() + 0.5f) : 0, alive ? 1 : 0, member.isMainTank ? 1 : 0,
                respawnLeft, respawnTotal, name));
        }

        SendAssistAddonMessage(owner, "E");
    }
}
