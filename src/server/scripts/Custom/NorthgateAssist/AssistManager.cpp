/*
 * NorthgateAssist - Global manager & PlayerScript/WorldScript hooks
 */

#include "AssistManager.h"
#include "AssistPairing.h"
#include "Chat.h"
#include "Creature.h"
#include "ObjectAccessor.h"
#include "Config.h"
#include "DB2Structure.h"
#include "Log.h"
#include "Map.h"
#include "Player.h"
#include "ScriptMgr.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "StringFormat.h"
#include "WorldSession.h"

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
        _config.maxWorldBots   = sConfigMgr->GetIntDefault("NorthgateAssist.MaxWorldBots", 1);
        _config.autoWorldCompanion = sConfigMgr->GetBoolDefault("NorthgateAssist.AutoWorldCompanion", true);
        _config.virtualParty   = sConfigMgr->GetBoolDefault("NorthgateAssist.VirtualParty", true);
        _config.soloKillSeconds = sConfigMgr->GetFloatDefault("NorthgateAssist.SoloKillSeconds", 22.0f);
        _config.stateUpdateMs  = sConfigMgr->GetIntDefault("NorthgateAssist.StateUpdateMs", 1000);
        _config.respawnSeconds = sConfigMgr->GetIntDefault("NorthgateAssist.RespawnSeconds", 90);
        _config.maxDungeonBots = sConfigMgr->GetIntDefault("NorthgateAssist.MaxDungeonBots", 4);
        _config.maxRaidBots    = sConfigMgr->GetIntDefault("NorthgateAssist.MaxRaidBots", 19);
        _config.reactionMs     = sConfigMgr->GetIntDefault("NorthgateAssist.ReactionMs", 200);
        _config.gcdMs          = sConfigMgr->GetIntDefault("NorthgateAssist.GcdMs", 1500);

        TC_LOG_INFO("server.loading", ">> Loaded NorthgateAssist config (Enabled={}, DmgScale={}, HealScale={}, SoloKillSeconds={}, AutoWorldCompanion={}, VirtualParty={})",
            _config.enabled, _config.damageScale, _config.healScale, _config.soloKillSeconds, _config.autoWorldCompanion, _config.virtualParty);

        AssistPairing::Instance().LoadPairings();
        AssistPairing::Instance().LoadAppearances();
        LoadAssistRotations();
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
        // DismissAll can invoke bot despawn callbacks that look up their squad.
        (void)_squads.extract(ownerGuid);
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
        squad->UpdateVirtualParty(owner);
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
        squad->UpdateVirtualParty(owner);
        return spawned;
    }

    bool AssistManager::IsOpenWorld(Player const* owner) const
    {
        Map const* map = owner ? owner->GetMap() : nullptr;
        return map && !map->IsDungeon() && !map->IsRaid() && !map->IsBattlegroundOrArena();
    }

    Creature* AssistManager::EnsureWorldCompanion(Player* owner)
    {
        if (!owner || !_config.enabled || !_config.autoWorldCompanion || !IsOpenWorld(owner))
            return nullptr;

        if (AssistPairing::Instance().GetChoice(owner->GetGUID()).disabled)
            return nullptr;

        AssistSquad* squad = GetOrCreateSquad(owner);
        squad->CleanupInvalidMembers(owner);
        if (squad->GetMemberCount() > 0)
            return nullptr;

        squad->SetMode(AssistMode::Slave);
        Creature* companion = squad->AddBot(owner, AssistPairing::Instance().ResolveCompanion(owner));
        squad->UpdateVirtualParty(owner);
        return companion;
    }

    void AssistManager::Update(uint32 diff)
    {
        if (_updateTimer > diff)
        {
            _updateTimer -= diff;
            return;
        }
        _updateTimer = std::max<uint32>(250, _config.stateUpdateMs);

        for (auto itr = _squads.begin(); itr != _squads.end(); )
        {
            Player* owner = ObjectAccessor::FindConnectedPlayer(itr->first);
            if (!owner)
            {
                itr = _squads.erase(itr);
                continue;
            }

            if (owner->IsInWorld())
            {
                // Spec changed while on an automatic open-world companion -> re-pair
                uint32 specId = AsUnderlyingType(owner->GetPrimarySpecialization());
                auto [specItr, inserted] = _lastOwnerSpec.try_emplace(owner->GetGUID(), specId);
                if (!inserted && specItr->second != specId)
                {
                    specItr->second = specId;
                    AssistSquad* squad = itr->second.get();
                    if (IsOpenWorld(owner) && squad->GetMemberCount() == 1 && !AssistPairing::Instance().GetChoice(owner->GetGUID()).spec)
                    {
                        AssistSpec wanted = AssistPairing::Instance().ResolveDefault(owner);
                        if (squad->GetMembers().front().spec != wanted)
                            squad->ReplaceAll(owner, wanted);
                    }
                }

                itr->second->UpdateClientState(owner, IsUiSubscriber(owner->GetGUID()));
            }
            ++itr;
        }
    }

    void AssistManager::OnPlayerLogin(Player* player)
    {
        if (!player)
            return;
        AssistPairing::Instance().LoadPlayer(player);
        EnsureWorldCompanion(player);
    }

    void AssistManager::OnPlayerLogout(Player* player)
    {
        if (!player)
            return;
        RemoveSquad(player->GetGUID());
        _uiSubscribers.erase(player->GetGUID());
        _lastOwnerSpec.erase(player->GetGUID());
        AssistPairing::Instance().ForgetPlayer(player->GetGUID());
    }

    void AssistManager::OnPlayerMapChanged(Player* player)
    {
        if (!player)
            return;

        AssistSquad* squad = GetSquad(player->GetGUID());
        if (squad && squad->GetMemberCount() > 0)
        {
            // Coming back to the open world from a dungeon/raid: shrink back to the single companion
            if (IsOpenWorld(player) && squad->GetMemberCount() > _config.maxWorldBots)
            {
                squad->DismissAll();
                EnsureWorldCompanion(player);
                return;
            }
            squad->RelocateToOwner(player);
            return;
        }

        EnsureWorldCompanion(player);
    }

    void AssistManager::OnPlayerLevelChanged(Player* player, uint8 oldLevel)
    {
        if (!player)
            return;

        AssistSquad* squad = GetSquad(player->GetGUID());
        if (!squad)
            return;

        squad->SyncAllWithOwner(player);
        uint8 newLevel = player->GetLevel();
        if (newLevel <= oldLevel || !player->GetSession())
            return;

        LocaleConstant locale = player->GetSession()->GetSessionDbcLocale();
        ChatHandler chat(player->GetSession());
        for (AssistMember const& member : squad->GetMembers())
        {
            auto rotation = GetAssistRotation(member.spec);
            std::unordered_set<uint32> learned;
            // A spell may have several priority rows, such as a stealth opener and a normal attack.
            for (AssistSpellDef const& def : *rotation)
                if (def.minLevel <= oldLevel)
                    learned.insert(def.spellId);

            Creature const* bot = ObjectAccessor::GetCreature(*player, member.guid);
            std::string companionName = bot ? bot->GetName() : GetSpecProfile(member.spec).displayName;
            for (AssistSpellDef const& def : *rotation)
            {
                if (def.minLevel > newLevel || !learned.insert(def.spellId).second)
                    continue;

                SpellInfo const* info = sSpellMgr->GetSpellInfo(def.spellId, DIFFICULTY_NONE);
                if (!info || !info->SpellName)
                    continue;

                char const* name = info->SpellName->Str[locale];
                if (!name || !*name)
                    name = info->SpellName->Str[DEFAULT_LOCALE];
                if (!name || !*name)
                    continue;

                chat.SendSysMessage(Trinity::StringFormat("[Спутники] {} освоил: {}", companionName, name));
                SendAssistAddonMessage(player, Trinity::StringFormat("U\t{}\t{}", def.spellId, name));
            }
        }
    }

    void AssistManager::OnPlayerRepop(Player* player)
    {
        if (!player)
            return;
        if (AssistSquad* squad = GetSquad(player->GetGUID()))
            squad->RecallToOwner(player);
    }
}
