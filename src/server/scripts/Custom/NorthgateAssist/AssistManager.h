/*
 * NorthgateAssist - Global manager & PlayerScript/WorldScript hooks
 */

#ifndef NORTHGATE_ASSIST_MANAGER_H
#define NORTHGATE_ASSIST_MANAGER_H

#include "AssistSquad.h"
#include "AssistTypes.h"
#include "ObjectGuid.h"
#include <memory>
#include <unordered_map>
#include <unordered_set>
#include <utility>

class Creature;

class Player;

namespace NorthgateAssist
{
    class AssistManager
    {
    public:
        static AssistManager& Instance();

        void LoadConfig(bool reportCatalog = true);
        void SendUiCatalog(Player* player) const;
        AssistConfig const& GetConfig() const { return _config; }

        AssistSquad* GetSquad(ObjectGuid ownerGuid);
        AssistSquad* GetOrCreateSquad(Player* owner);
        void RemoveSquad(ObjectGuid ownerGuid);

        uint32 SpawnDungeonParty(Player* owner);
        uint32 SpawnRaidTeam(Player* owner, uint8 totalSize);

        bool IsOpenWorld(Player const* owner) const;

        void Update(uint32 diff);
        void SubscribeUi(ObjectGuid guid) { _uiSubscribers.insert(guid); }
        bool IsUiSubscriber(ObjectGuid guid) const { return _uiSubscribers.count(guid) != 0; }

        void OnPlayerLogin(Player* player);
        void OnPlayerLogout(Player* player);
        void OnPlayerMapChanged(Player* player);
        void OnPlayerLevelChanged(Player* player, uint8 oldLevel);
        void OnPlayerRepop(Player* player);

    private:
        AssistManager() = default;
        Creature* EnsureWorldCompanion(Player* owner);
        void RestoreOnMap(Player* player);

        AssistConfig _config;
        std::unordered_map<ObjectGuid, std::unique_ptr<AssistSquad>> _squads;
        std::unordered_set<ObjectGuid> _uiSubscribers;
        std::unordered_set<ObjectGuid> _pendingWorldRestore;
        std::unordered_map<ObjectGuid, std::pair<ChrSpecialization, AssistSpec>> _lastAutoPairing;
        uint32 _updateTimer = 0;
    };
}

#endif // NORTHGATE_ASSIST_MANAGER_H
