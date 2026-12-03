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

class Player;

namespace NorthgateAssist
{
    class AssistManager
    {
    public:
        static AssistManager& Instance();

        void LoadConfig();
        AssistConfig const& GetConfig() const { return _config; }

        AssistSquad* GetSquad(ObjectGuid ownerGuid);
        AssistSquad* GetOrCreateSquad(Player* owner);
        void RemoveSquad(ObjectGuid ownerGuid);

        uint32 SpawnDungeonParty(Player* owner);
        uint32 SpawnRaidTeam(Player* owner, uint8 totalSize);

        void OnPlayerLogout(Player* player);
        void OnPlayerMapChanged(Player* player);
        void OnPlayerLevelChanged(Player* player);
        void OnPlayerRepop(Player* player);

    private:
        AssistManager() = default;

        AssistConfig _config;
        std::unordered_map<ObjectGuid, std::unique_ptr<AssistSquad>> _squads;
    };
}

#endif // NORTHGATE_ASSIST_MANAGER_H
