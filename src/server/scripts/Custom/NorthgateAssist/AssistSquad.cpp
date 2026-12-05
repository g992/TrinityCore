/*
 * NorthgateAssist - Squad coordination & shared tactical state
 */

#include "AssistSquad.h"
#include "AssistBotAI.h"
#include "AssistManager.h"
#include "CombatManager.h"
#include "Creature.h"
#include "GameTime.h"
#include "ChatPackets.h"
#include "DB2Structure.h"
#include "Group.h"
#include "GroupMgr.h"
#include "LFG.h"
#include "Loot.h"
#include "PartyPackets.h"
#include "PhasingHandler.h"
#include "StringFormat.h"
#include "Map.h"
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

    Creature* AssistSquad::AddBot(Player* owner, AssistSpec spec)
    {
        if (!owner || !owner->IsInWorld())
            return nullptr;

        CleanupInvalidMembers(owner);

        if (_members.size() >= GetMaxAllowedBots(owner))
            return nullptr;

        AssistSpecProfile const& profile = GetSpecProfile(spec);

        TempSummon* summon = SummonBot(owner, spec, static_cast<uint8>(_members.size()));
        if (!summon)
            return nullptr;

        AssistMember member;
        member.guid = summon->GetGUID();
        member.spec = spec;
        member.role = profile.role;
        member.formationSlot = static_cast<uint8>(_members.size());
        _members.push_back(member);

        if (auto* botAI = dynamic_cast<AssistBotAI*>(summon->AI()))
        {
            botAI->BindToSquad(_ownerGuid, spec, member.formationSlot);
            botAI->SyncWithOwner(owner);
        }

        RebalanceRoles();
        _partyDirty = true;
        return summon;
    }

    TempSummon* AssistSquad::SummonBot(Player* owner, AssistSpec spec, uint8 slot)
    {
        AssistSpecProfile const& profile = GetSpecProfile(spec);

        float angleOffset = static_cast<float>(M_PI) + (static_cast<float>(slot) - 1.5f) * 0.45f;
        Position spawnPos = owner->GetNearPosition(3.0f, angleOffset);

        TempSummon* summon = owner->SummonCreature(profile.creatureEntry, spawnPos, TEMPSUMMON_MANUAL_DESPAWN);
        if (!summon)
            return nullptr;

        summon->SetFaction(owner->GetFaction());
        summon->SetOwnerGUID(owner->GetGUID());
        summon->SetCreatorGUID(owner->GetGUID());
        summon->SetReactState(REACT_PASSIVE); // Full AI control via AssistBotAI
        return summon;
    }

    void AssistSquad::ProcessRespawns(Player* owner)
    {
        if (!owner || !owner->IsInWorld())
            return;

        uint32 now = GameTime::GetGameTimeMS();
        uint32 delayMs = AssistManager::Instance().GetConfig().respawnSeconds * IN_MILLISECONDS;

        for (AssistMember& member : _members)
        {
            Creature* bot = ObjectAccessor::GetCreature(*owner, member.guid);
            bool alive = bot && bot->IsInWorld() && bot->IsAlive();

            if (alive)
            {
                member.respawnAt = 0; // resurrected by a healer in the meantime
                continue;
            }

            if (!member.respawnAt)
            {
                member.respawnAt = now + delayMs;
                _partyDirty = true;
                continue;
            }

            if (now < member.respawnAt || !owner->IsAlive())
                continue;

            // Time is up: remove the corpse and bring a fresh bot next to the owner
            if (bot && bot->IsInWorld())
            {
                ClearVirtualParty(owner);
                bot->DespawnOrUnsummon();
            }

            TempSummon* summon = SummonBot(owner, member.spec, member.formationSlot);
            if (!summon)
                continue;

            ClearVirtualParty(owner);
            member.guid = summon->GetGUID();
            member.respawnAt = 0;
            if (auto* botAI = dynamic_cast<AssistBotAI*>(summon->AI()))
            {
                botAI->BindToSquad(_ownerGuid, member.spec, member.formationSlot);
                botAI->SyncWithOwner(owner);
            }
            _partyDirty = true;
        }
    }

    void AssistSquad::DismissAll()
    {
        Player* owner = ObjectAccessor::FindConnectedPlayer(_ownerGuid);
        ClearVirtualParty(owner);
        if (Map* map = owner ? owner->FindMap() : nullptr)
        {
            for (AssistMember const& member : _members)
                if (Creature* bot = map->GetCreature(member.guid))
                    bot->DespawnOrUnsummon();
        }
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
        ClearVirtualParty(owner);
        if (Map* map = owner ? owner->FindMap() : nullptr)
        {
            if (Creature* bot = map->GetCreature(itr->guid))
                bot->DespawnOrUnsummon();
        }

        _members.erase(itr);
        RebalanceRoles();
        _partyDirty = true;
        UpdateVirtualParty(owner);
        return true;
    }

    void AssistSquad::CleanupInvalidMembers(Player* owner)
    {
        if (!owner)
            return;

        auto oldSize = _members.size();
        _members.erase(
            std::remove_if(_members.begin(), _members.end(), [&](AssistMember const& m)
            {
                if (m.respawnAt)
                    return false; // waiting for respawn, corpse may already be gone
                Creature* bot = ObjectAccessor::GetCreature(*owner, m.guid);
                return !bot || !bot->IsInWorld();
            }),
            _members.end());

        if (_members.size() != oldSize)
        {
            RebalanceRoles();
            _partyDirty = true;
        }
    }

    void AssistSquad::SyncAllWithOwner(Player* owner)
    {
        if (!owner)
            return;

        CleanupInvalidMembers(owner);
        for (AssistMember const& member : _members)
        {
            if (Creature* bot = ObjectAccessor::GetCreature(*owner, member.guid))
            {
                bot->SetFaction(owner->GetFaction());
                if (auto* botAI = dynamic_cast<AssistBotAI*>(bot->AI()))
                    botAI->SyncWithOwner(owner);
            }
        }
    }

    void AssistSquad::RelocateToOwner(Player* owner)
    {
        if (!owner || !owner->IsInWorld())
            return;

        // Preserve specs and respawn cleanly on the new map
        std::vector<AssistSpec> specs;
        specs.reserve(_members.size());
        for (AssistMember const& m : _members)
            specs.push_back(m.spec);

        DismissAll();
        _stayInPlace = false;

        // Auto-adjust mode when entering/leaving dungeons or raids
        if (Map const* map = owner->GetMap())
        {
            if (map->IsRaid() && _mode != AssistMode::Passive)
                _mode = AssistMode::Raid;
            else if (map->IsDungeon() && _mode == AssistMode::Slave)
                _mode = AssistMode::Dungeon;
            else if (!map->IsDungeon() && !map->IsRaid() && _mode == AssistMode::Dungeon)
                _mode = AssistMode::Slave;
        }

        for (AssistSpec spec : specs)
            AddBot(owner, spec);
        UpdateVirtualParty(owner);
    }

    void AssistSquad::RecallToOwner(Player* owner)
    {
        if (!owner)
            return;

        _stayInPlace = false;
        _forcedTargetGuid.Clear();
        CleanupInvalidMembers(owner);

        for (AssistMember const& member : _members)
        {
            if (Creature* bot = ObjectAccessor::GetCreature(*owner, member.guid))
            {
                bot->CombatStop(true);
                bot->GetThreatManager().ClearAllThreat();
                if (!bot->IsAlive())
                    bot->Respawn(true);
                bot->SetFullHealth();

                float angleOffset = static_cast<float>(M_PI) + (static_cast<float>(member.formationSlot) - 1.5f) * 0.45f;
                Position pos = owner->GetNearPosition(3.0f, angleOffset);
                bot->NearTeleportTo(pos.GetPositionX(), pos.GetPositionY(), pos.GetPositionZ(), owner->GetOrientation());
            }
        }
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
                if (Creature* bot = ObjectAccessor::GetCreature(*owner, m.guid))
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
            if (unit && unit->IsInWorld() && unit->GetMapId() == owner->GetMapId() && seen.insert(unit->GetGUID()).second)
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
            if (Creature* bot = ObjectAccessor::GetCreature(*owner, member.guid))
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
        auto collectFrom = [&](Unit const* ally)
        {
            if (!ally)
                return;

            for (auto const& [guid, ref] : ally->GetCombatManager().GetPvECombatRefs())
            {
                if (!ref)
                    continue;
                Unit* enemy = ref->GetOther(ally);
                if (enemy && enemy->IsAlive() && enemy->IsInWorld() && owner->IsValidAttackTarget(enemy))
                {
                    if (seen.insert(enemy->GetGUID()).second)
                        enemies.push_back(enemy);
                }
            }
        };

        // In Slave mode, only engage enemies already in combat with the owner (or explicitly forced target)
        collectFrom(owner);

        if (_mode != AssistMode::Slave)
        {
            for (AssistMember const& member : _members)
            {
                if (Creature* bot = ObjectAccessor::GetCreature(*owner, member.guid))
                    collectFrom(bot);
            }
        }

        if (!_forcedTargetGuid.IsEmpty())
        {
            if (Unit* forced = ObjectAccessor::GetUnit(*owner, _forcedTargetGuid))
            {
                if (forced->IsAlive() && owner->IsValidAttackTarget(forced) && seen.insert(forced->GetGUID()).second)
                    enemies.push_back(forced);
            }
        }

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
        if (_mode != AssistMode::Slave)
        {
            for (AssistMember const& member : _members)
            {
                if (Creature* bot = ObjectAccessor::GetCreature(*owner, member.guid))
                    if (bot->IsInCombat())
                        return true;
            }
        }
        return false;
    }

    Unit* AssistSquad::GetPriorityTarget(Player* owner, Creature const* requester) const
    {
        if (!owner || _mode == AssistMode::Passive)
            return nullptr;

        // 1. Explicit forced target (.assist attack)
        if (!_forcedTargetGuid.IsEmpty())
        {
            if (Unit* forced = ObjectAccessor::GetUnit(*owner, _forcedTargetGuid))
            {
                if (forced->IsAlive() && owner->IsValidAttackTarget(forced))
                    return forced;
            }
        }

        std::vector<Unit*> enemies = GetCombatEnemies(owner);
        if (enemies.empty())
            return nullptr;

        // 2. Owner's currently selected hostile target (if in combat list)
        if (Unit* ownerTarget = owner->GetSelectedUnit())
        {
            if (std::find(enemies.begin(), enemies.end(), ownerTarget) != enemies.end())
                return ownerTarget;
        }

        // 3. Main Tank's current victim
        for (AssistMember const& member : _members)
        {
            if (member.isMainTank)
            {
                if (Creature* tank = ObjectAccessor::GetCreature(*owner, member.guid))
                {
                    if (Unit* tankVictim = tank->GetVictim())
                    {
                        if (std::find(enemies.begin(), enemies.end(), tankVictim) != enemies.end())
                            return tankVictim;
                    }
                }
            }
        }

        // 4. Closest combat enemy to requester (or owner)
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

        ProcessRespawns(owner);
        CleanupInvalidMembers(owner);
        UpdateVirtualParty(owner);

        if (pushAddonState)
            SendAddonState(owner);
    }

    void AssistSquad::UpdateVirtualParty(Player* owner)
    {
        if (!owner || !owner->IsInWorld())
            return;

        AssistConfig const& cfg = AssistManager::Instance().GetConfig();
        bool wantVirtualParty = cfg.virtualParty && !_members.empty() && !owner->GetGroup();

        if (wantVirtualParty)
        {
            // A real group's update (or its destruction) overrides ours on the client: resend when needed
            if (_partyDirty || !_virtualPartyActive)
                SendVirtualParty(owner);
            if (_virtualPartyActive)
                SendVirtualMemberStates(owner);
        }
        else
            ClearVirtualParty(owner);

        _partyDirty = false;
    }

    void AssistSquad::SendVirtualParty(Player* owner)
    {
        if (_virtualPartyGuid.IsEmpty())
            _virtualPartyGuid = ObjectGuid::Create<HighGuid::Party>(sGroupMgr->GenerateGroupId());

        bool isRaid = _members.size() + 1 > MAX_GROUP_SIZE;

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

        uint8 index = 1;
        for (AssistMember const& member : _members)
        {
            Creature* bot = ObjectAccessor::GetCreature(*owner, member.guid);
            if (!bot || !bot->IsInWorld())
                continue;

            AssistSpecProfile const& profile = GetSpecProfile(member.spec);
            WorldPackets::Party::PartyPlayerInfo& info = partyUpdate.PlayerList.emplace_back();
            info.GUID = bot->GetGUID();
            info.Name = bot->GetName();
            info.Class = profile.unitClass;
            info.FactionGroup = partyUpdate.LeaderFactionGroup;
            info.Connected = true;
            info.Subgroup = isRaid ? static_cast<uint8>(index / MAX_GROUP_SIZE) : 0;
            info.RolesAssigned = RoleToLfgRole(member.role);
            ++index;
        }

        if (partyUpdate.PlayerList.size() == 1)
        {
            ClearVirtualParty(owner);
            return;
        }

        // No LootSettings: the client prints a loot-threshold notice every time it receives them
        partyUpdate.DifficultySettings.emplace();
        partyUpdate.DifficultySettings->DungeonDifficultyID = owner->GetDungeonDifficultyID();
        partyUpdate.DifficultySettings->RaidDifficultyID = owner->GetRaidDifficultyID();
        partyUpdate.DifficultySettings->LegacyRaidDifficultyID = owner->GetLegacyRaidDifficultyID();

        owner->SendDirectMessage(partyUpdate.Write());
        _virtualPartyActive = true;
    }

    void AssistSquad::SendVirtualMemberStates(Player* owner)
    {
        for (AssistMember const& member : _members)
        {
            Creature* bot = ObjectAccessor::GetCreature(*owner, member.guid);
            if (!bot || !bot->IsInWorld())
                continue;

            WorldPackets::Party::PartyMemberFullState state;
            state.MemberGuid = bot->GetGUID();
            state.MemberStats.Status = MEMBER_STATUS_ONLINE | (bot->IsAlive() ? 0 : MEMBER_STATUS_DEAD);
            state.MemberStats.Level = bot->GetLevel();
            state.MemberStats.CurrentHealth = static_cast<int32>(bot->GetHealth());
            state.MemberStats.MaxHealth = static_cast<int32>(bot->GetMaxHealth());
            state.MemberStats.PowerType = bot->GetPowerType();
            state.MemberStats.CurrentPower = static_cast<uint16>(std::min<int32>(bot->GetPower(bot->GetPowerType()), 0xFFFF));
            state.MemberStats.MaxPower = static_cast<uint16>(std::min<int32>(bot->GetMaxPower(bot->GetPowerType()), 0xFFFF));
            state.MemberStats.ZoneID = static_cast<uint16>(bot->GetZoneId());
            state.MemberStats.PositionX = static_cast<int16>(bot->GetPositionX());
            state.MemberStats.PositionY = static_cast<int16>(bot->GetPositionY());
            state.MemberStats.PositionZ = static_cast<int16>(bot->GetPositionZ());
            PhasingHandler::FillPartyMemberPhase(&state.MemberStats.Phases, bot->GetPhaseShift());
            owner->SendDirectMessage(state.Write());
        }
    }

    void AssistSquad::ClearVirtualParty(Player* owner)
    {
        if (!owner || !_virtualPartyActive || owner->GetGroup())
        {
            _virtualPartyActive = false;
            return;
        }

        WorldPackets::Party::PartyUpdate partyUpdate;
        partyUpdate.PartyFlags = GROUP_FLAG_DESTROYED;
        partyUpdate.PartyIndex = GROUP_CATEGORY_HOME;
        partyUpdate.PartyType = GROUP_TYPE_NONE;
        partyUpdate.PartyGUID = _virtualPartyGuid;
        partyUpdate.MyIndex = -1;
        partyUpdate.SequenceNum = owner->NextGroupUpdateSequenceNumber(GROUP_CATEGORY_HOME);
        owner->SendDirectMessage(partyUpdate.Write());

        _virtualPartyActive = false;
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
            Creature* bot = ObjectAccessor::GetCreature(*owner, member.guid);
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
