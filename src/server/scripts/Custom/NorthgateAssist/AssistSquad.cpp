/*
 * NorthgateAssist - Squad coordination & shared tactical state
 */

#include "AssistSquad.h"
#include "AssistBotAI.h"
#include "AssistManager.h"
#include "CombatManager.h"
#include "Creature.h"
#include "GameTime.h"
#include "Group.h"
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

        float angleOffset = static_cast<float>(M_PI) + (static_cast<float>(_members.size()) - 1.5f) * 0.45f;
        Position spawnPos = owner->GetNearPosition(3.0f, angleOffset);

        TempSummon* summon = owner->SummonCreature(profile.creatureEntry, spawnPos, TEMPSUMMON_MANUAL_DESPAWN);
        if (!summon)
            return nullptr;

        summon->SetFaction(owner->GetFaction());
        summon->SetOwnerGUID(owner->GetGUID());
        summon->SetCreatorGUID(owner->GetGUID());
        summon->SetReactState(REACT_PASSIVE); // Full AI control via AssistBotAI

        AssistMember member;
        member.guid = summon->GetGUID();
        member.spec = spec;
        member.role = profile.role;
        member.formationSlot = static_cast<uint8>(_members.size());
        _members.push_back(member);

        RebalanceRoles();

        if (auto* botAI = dynamic_cast<AssistBotAI*>(summon->AI()))
        {
            botAI->BindToSquad(_ownerGuid, spec, member.formationSlot);
            botAI->SyncWithOwner(owner);
        }

        return summon;
    }

    void AssistSquad::DismissAll()
    {
        Player* owner = ObjectAccessor::FindPlayer(_ownerGuid);
        for (AssistMember const& member : _members)
        {
            if (owner)
            {
                if (Creature* bot = ObjectAccessor::GetCreature(*owner, member.guid))
                    bot->DespawnOrUnsummon();
            }
        }
        _members.clear();
        _incomingHeals.clear();
        _forcedTargetGuid.Clear();
    }

    bool AssistSquad::DismissBot(ObjectGuid botGuid)
    {
        Player* owner = ObjectAccessor::FindPlayer(_ownerGuid);
        auto itr = std::find_if(_members.begin(), _members.end(),
            [&](AssistMember const& m) { return m.guid == botGuid; });
        if (itr == _members.end())
            return false;

        if (owner)
        {
            if (Creature* bot = ObjectAccessor::GetCreature(*owner, itr->guid))
                bot->DespawnOrUnsummon();
        }

        _members.erase(itr);
        RebalanceRoles();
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
                Creature* bot = ObjectAccessor::GetCreature(*owner, m.guid);
                return !bot || !bot->IsInWorld();
            }),
            _members.end());

        if (_members.size() != oldSize)
            RebalanceRoles();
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
}
