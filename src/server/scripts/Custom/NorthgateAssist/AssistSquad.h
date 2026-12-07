/*
 * NorthgateAssist - Squad coordination & shared tactical state
 */

#ifndef NORTHGATE_ASSIST_SQUAD_H
#define NORTHGATE_ASSIST_SQUAD_H

#include "AssistTypes.h"
#include "ObjectGuid.h"
#include <string_view>
#include <unordered_map>
#include <vector>

class Creature;
class Map;
class TempSummon;
class Player;
class Unit;

namespace NorthgateAssist
{
    // Server -> NorthgateAssist addon message (prefix "NGAssist")
    void SendAssistAddonMessage(Player* player, std::string_view message);

    struct AssistMember
    {
        ObjectGuid guid;
        AssistSpec spec      = AssistSpec::WarriorFury;
        AssistRole role      = AssistRole::MeleeDps;
        bool isMainTank      = false;
        bool isTankHealer    = false;
        uint8 formationSlot  = 0;
        uint32 hunterPetEntry  = 0;
        uint32 respawnAt     = 0;   // GameTime ms when a dead bot comes back (0 = alive)
    };

    struct IncomingHealEntry
    {
        ObjectGuid casterGuid;
        uint32 amount    = 0;
        uint32 expiresAt = 0;
    };

    class AssistSquad
    {
    public:
        explicit AssistSquad(ObjectGuid ownerGuid);
        ~AssistSquad();

        ObjectGuid GetOwnerGuid() const { return _ownerGuid; }
        AssistMode GetMode() const { return _mode; }
        void SetMode(AssistMode mode);

        bool IsStaying() const { return _stayInPlace; }
        void SetStaying(bool stay) { _stayInPlace = stay; }

        ObjectGuid GetForcedTarget() const { return _forcedTargetGuid; }
        void SetForcedTarget(ObjectGuid targetGuid) { _forcedTargetGuid = targetGuid; }
        void ClearForcedTarget() { _forcedTargetGuid.Clear(); }

        Creature* AddBot(Player* owner, AssistSpec spec, uint32 previousBeast = 0);
        void DismissAll();
        void ReplaceAll(Player* owner, AssistSpec spec); // open-world companion swap
        bool DismissBot(ObjectGuid botGuid);

        void SyncAllWithOwner(Player* owner);
        void OnOwnerZoneChanged(Player& owner, uint32 zone);
        void RelocateToOwner(Player* owner);
        void RecallToOwner(Player* owner);
        void OnMemberDied(Creature const& bot);

        std::vector<AssistMember> const& GetMembers() const { return _members; }
        size_t GetMemberCount() const { return _members.size(); }
        AssistMember* FindMember(ObjectGuid botGuid);
        AssistMember const* FindMember(ObjectGuid botGuid) const;

        // Shared tactical queries
        std::vector<Unit*> GetAllies(Player* owner) const;
        std::vector<Unit*> GetCombatEnemies(Player* owner) const;
        Unit* GetPriorityTarget(Player* owner, Creature const* requester, std::vector<Unit*> const& enemies) const;
        bool IsOwnerOrSquadInCombat(Player* owner) const;
        bool IsAlly(ObjectGuid guid, Player* owner) const;

        // Coordinated healing tracker
        void RegisterIncomingHeal(ObjectGuid targetGuid, ObjectGuid casterGuid, uint32 amount, uint32 durationMs);
        uint32 GetIncomingHeal(ObjectGuid targetGuid, ObjectGuid excludeCaster = ObjectGuid::Empty) const;
        void PruneExpiredHeals();

        // Client presentation: bots in the owner's party frames + state for the NorthgateAssist addon
        void UpdateClientState(Player* owner, bool pushAddonState);
        void UpdateVirtualParty(Player* owner);
        void RemoveVirtualPartyMember(Player* owner, ObjectGuid botGuid);
        void MarkDirty() { _partyDirty = true; }

    private:
        TempSummon* SummonBot(Player* owner, AssistSpec spec, uint8 slot);
        Creature* SpawnMember(Player* owner, AssistMember& member);
        void MaintainMembers(Player* owner);
        bool IsRosterMap(Map const* map) const;
        Creature* GetMemberCreature(Player const& owner, ObjectGuid guid) const;
        void UpdateVirtualParty(Player* owner, ObjectGuid excludedGuid);
        void ClearVirtualParty(Player* owner);
        void DespawnBots(Player* owner, std::vector<ObjectGuid> guids) const;
        void SendAddonState(Player* owner);
        void RebalanceRoles();
        uint32 GetMaxAllowedBots(Player* owner) const;

        ObjectGuid _ownerGuid;
        uint32 _mapId = 0;
        uint32 _instanceId = 0;
        uint32 _nextMaintenance = 0;
        AssistMode _mode = AssistMode::Slave;
        ObjectGuid _forcedTargetGuid;
        bool _stayInPlace = false;
        std::vector<AssistMember> _members;
        std::unordered_map<ObjectGuid, std::vector<IncomingHealEntry>> _incomingHeals;

        ObjectGuid _virtualPartyGuid;
        std::vector<ObjectGuid> _virtualPartyMembers;
        bool _partyDirty = true;
    };
}

#endif // NORTHGATE_ASSIST_SQUAD_H
