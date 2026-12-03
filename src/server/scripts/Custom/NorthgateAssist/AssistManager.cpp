/*
 * NorthgateAssist - Global manager & PlayerScript/WorldScript hooks
 */

#include "AssistManager.h"
#include "Config.h"
#include "DB2Structure.h"
#include "Log.h"
#include "Map.h"
#include "Player.h"
#include "ScriptMgr.h"

namespace NorthgateAssist
{
    AssistManager& AssistManager::Instance()
    {
        static AssistManager instance;
        return instance;
    }

    void AssistManager::LoadConfig()
    {
        _config.enabled        = sConfigMgr->GetBoolDefault("NorthgateAssist.Enabled", true);
        _config.damageScale    = sConfigMgr->GetFloatDefault("NorthgateAssist.DamageScale", 0.85f);
        _config.healScale      = sConfigMgr->GetFloatDefault("NorthgateAssist.HealScale", 0.95f);
        _config.healthScale    = sConfigMgr->GetFloatDefault("NorthgateAssist.HealthScale", 1.00f);
        _config.maxWorldBots   = sConfigMgr->GetIntDefault("NorthgateAssist.MaxWorldBots", 4);
        _config.maxDungeonBots = sConfigMgr->GetIntDefault("NorthgateAssist.MaxDungeonBots", 4);
        _config.maxRaidBots    = sConfigMgr->GetIntDefault("NorthgateAssist.MaxRaidBots", 19);
        _config.reactionMs     = sConfigMgr->GetIntDefault("NorthgateAssist.ReactionMs", 200);
        _config.gcdMs          = sConfigMgr->GetIntDefault("NorthgateAssist.GcdMs", 1500);

        TC_LOG_INFO("server.loading", ">> Loaded NorthgateAssist config (Enabled={}, DmgScale={}, HealScale={})",
            _config.enabled, _config.damageScale, _config.healScale);
    }

    AssistSquad* AssistManager::GetSquad(ObjectGuid ownerGuid)
    {
        auto itr = _squads.find(ownerGuid);
        return itr != _squads.end() ? itr->second.get() : nullptr;
    }

    AssistSquad* AssistManager::GetOrCreateSquad(Player* owner)
    {
        if (!owner)
            return nullptr;

        auto& ptr = _squads[owner->GetGUID()];
        if (!ptr)
        {
            ptr = std::make_unique<AssistSquad>(owner->GetGUID());
            if (Map const* map = owner->GetMap())
            {
                if (map->IsRaid())
                    ptr->SetMode(AssistMode::Raid);
                else if (map->IsDungeon())
                    ptr->SetMode(AssistMode::Dungeon);
                else
                    ptr->SetMode(AssistMode::Slave);
            }
        }
        return ptr.get();
    }

    void AssistManager::RemoveSquad(ObjectGuid ownerGuid)
    {
        _squads.erase(ownerGuid);
    }

    uint32 AssistManager::SpawnDungeonParty(Player* owner)
    {
        if (!owner || !_config.enabled)
            return 0;

        AssistSquad* squad = GetOrCreateSquad(owner);
        squad->DismissAll();

        if (owner->GetMap() && owner->GetMap()->IsDungeon())
            squad->SetMode(AssistMode::Dungeon);
        else
            squad->SetMode(AssistMode::Slave);

        // Determine owner's current specialization role: 0 = Tank, 1 = Healer, 2 = DPS
        uint8 ownerRole = 2;
        if (ChrSpecializationEntry const* specEntry = owner->GetPrimarySpecializationEntry())
            ownerRole = specEntry->Role;

        std::vector<AssistSpec> partySpecs;
        if (ownerRole == 0) // Player is Tank -> 1 Healer + 3 DPS
        {
            partySpecs = {
                AssistSpec::PriestHoly,
                AssistSpec::WarriorFury,
                AssistSpec::MageFrost,
                AssistSpec::HunterBeastMastery
            };
        }
        else if (ownerRole == 1) // Player is Healer -> 1 Tank + 3 DPS
        {
            partySpecs = {
                AssistSpec::WarriorProtection,
                AssistSpec::WarriorFury,
                AssistSpec::MageFrost,
                AssistSpec::HunterBeastMastery
            };
        }
        else // Player is DPS -> 1 Tank + 1 Healer + 2 DPS
        {
            partySpecs = {
                AssistSpec::WarriorProtection,
                AssistSpec::PriestHoly,
                AssistSpec::MageFrost,
                AssistSpec::WarriorFury
            };
        }

        uint32 spawned = 0;
        for (AssistSpec spec : partySpecs)
        {
            if (squad->AddBot(owner, spec))
                ++spawned;
        }
        return spawned;
    }

    uint32 AssistManager::SpawnRaidTeam(Player* owner, uint8 totalSize)
    {
        if (!owner || !_config.enabled)
            return 0;

        uint8 desiredBots = totalSize > 1 ? static_cast<uint8>(std::min<uint32>(totalSize - 1, _config.maxRaidBots)) : 9;

        AssistSquad* squad = GetOrCreateSquad(owner);
        squad->DismissAll();
        squad->SetMode(AssistMode::Raid);

        uint8 ownerRole = 2;
        if (ChrSpecializationEntry const* specEntry = owner->GetPrimarySpecializationEntry())
            ownerRole = specEntry->Role;

        uint8 tanksNeeded   = (ownerRole == 0) ? 1 : 2;
        uint8 healersNeeded = (desiredBots >= 14) ? (ownerRole == 1 ? 3 : 4) : (ownerRole == 1 ? 1 : 2);

        std::vector<AssistSpec> specs;
        specs.reserve(desiredBots);

        for (uint8 i = 0; i < tanksNeeded && specs.size() < desiredBots; ++i)
            specs.push_back(AssistSpec::WarriorProtection);

        for (uint8 i = 0; i < healersNeeded && specs.size() < desiredBots; ++i)
            specs.push_back(AssistSpec::PriestHoly);

        static constexpr std::array<AssistSpec, 3> dpsCycle = {
            AssistSpec::MageFrost,
            AssistSpec::WarriorFury,
            AssistSpec::HunterBeastMastery
        };

        uint32 dpsIdx = 0;
        while (specs.size() < desiredBots)
        {
            specs.push_back(dpsCycle[dpsIdx % dpsCycle.size()]);
            ++dpsIdx;
        }

        uint32 spawned = 0;
        for (AssistSpec spec : specs)
        {
            if (squad->AddBot(owner, spec))
                ++spawned;
        }
        return spawned;
    }

    void AssistManager::OnPlayerLogout(Player* player)
    {
        if (player)
            RemoveSquad(player->GetGUID());
    }

    void AssistManager::OnPlayerMapChanged(Player* player)
    {
        if (!player)
            return;
        if (AssistSquad* squad = GetSquad(player->GetGUID()))
            squad->RelocateToOwner(player);
    }

    void AssistManager::OnPlayerLevelChanged(Player* player)
    {
        if (!player)
            return;
        if (AssistSquad* squad = GetSquad(player->GetGUID()))
            squad->SyncAllWithOwner(player);
    }

    void AssistManager::OnPlayerRepop(Player* player)
    {
        if (!player)
            return;
        if (AssistSquad* squad = GetSquad(player->GetGUID()))
            squad->RecallToOwner(player);
    }
}
