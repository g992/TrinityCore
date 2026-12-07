/*
 * NorthgateAssist - Global manager & PlayerScript/WorldScript hooks
 */

#include "AssistManager.h"
#include "AssistOutfit.h"
#include "AssistSummons.h"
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

    void AssistManager::LoadConfig(bool reportCatalog)
    {
        _config.enabled        = sConfigMgr->GetBoolDefault("NorthgateAssist.Enabled", true);
        _config.damageScale    = sConfigMgr->GetFloatDefault("NorthgateAssist.DamageScale", 0.85f);
        _config.healScale      = sConfigMgr->GetFloatDefault("NorthgateAssist.HealScale", 0.95f);
        _config.healthScale    = sConfigMgr->GetFloatDefault("NorthgateAssist.HealthScale", 1.00f);
        _config.maxWorldBots   = sConfigMgr->GetIntDefault("NorthgateAssist.MaxWorldBots", 1);
        _config.autoWorldCompanion = sConfigMgr->GetBoolDefault("NorthgateAssist.AutoWorldCompanion", true);
        _config.virtualParty   = sConfigMgr->GetBoolDefault("NorthgateAssist.VirtualParty", false);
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
        LoadAssistPassives();
        LoadAssistDefaultPets();

        if (reportCatalog)
        {
            LoadAssistOutfits();
            LogAssistCatalog(AssistPairing::Instance().CountMissingPairings());
        }

        for (ObjectGuid guid : _uiSubscribers)
            if (Player* player = ObjectAccessor::FindConnectedPlayer(guid))
                SendUiCatalog(player);
    }

    void AssistManager::SendUiCatalog(Player* player) const
    {
        SendAssistAddonMessage(player, "LB");
        for (AssistSpecProfile const& profile : GetAllSpecProfiles())
        {
            if (GetSpecProfileIssue(profile))
                continue;
            std::string message = Trinity::StringFormat("L\t{}\t{}\t{}\t{}\t{}", profile.shortName, RoleToString(profile.role),
                profile.displayName, profile.unitClass, static_cast<uint32>(profile.specialization));
            if (message.size() <= 255)
                SendAssistAddonMessage(player, message);
            else
                TC_LOG_ERROR("server.loading", "NorthgateAssist: catalog row {} exceeds the addon payload limit", profile.shortName);
        }
        SendAssistAddonMessage(player, "LE");

        AssistPairing const& pairing = AssistPairing::Instance();
        CompanionChoice choice = pairing.GetChoice(player->GetGUID());
        SendAssistAddonMessage(player, Trinity::StringFormat("C\t{}\t{}\t{}",
            choice.spec ? GetSpecProfile(*choice.spec).shortName : "auto",
            GetSpecProfile(pairing.ResolveDefault(player)).shortName, choice.disabled ? 1 : 0));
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
        if (!owner || !owner->IsInWorld() || !owner->IsAlive() || !_config.enabled || !IsOpenWorld(owner))
            return nullptr;

        AssistPairing const& pairing = AssistPairing::Instance();
        CompanionChoice choice = pairing.GetChoice(owner->GetGUID());
        if (choice.disabled || (!_config.autoWorldCompanion && !choice.spec))
            return nullptr;

        AssistSquad* squad = GetOrCreateSquad(owner);
        if (squad->GetMemberCount() > 0)
            return nullptr;

        squad->SetMode(AssistMode::Slave);
        Creature* companion = squad->AddBot(owner, pairing.ResolveCompanion(owner));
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

        for (auto itr = _pendingWorldRestore.begin(); itr != _pendingWorldRestore.end(); )
        {
            Player* owner = ObjectAccessor::FindConnectedPlayer(*itr);
            if (owner && (!owner->IsInWorld() || !owner->IsAlive() || owner->GetSession()->PlayerLoading() || owner->IsBeingTeleported()))
            {
                ++itr;
                continue;
            }

            itr = _pendingWorldRestore.erase(itr);
            if (owner)
                RestoreOnMap(owner);
        }

        for (auto itr = _squads.begin(); itr != _squads.end(); )
        {
            Player* owner = ObjectAccessor::FindConnectedPlayer(itr->first);
            if (!owner)
            {
                itr = _squads.erase(itr);
                continue;
            }

            if (owner->IsInWorld() && !owner->IsBeingTeleported() && !owner->GetSession()->PlayerLoading())
            {
                if (!owner->IsAlive() || _pendingWorldRestore.contains(owner->GetGUID()))
                {
                    if (!owner->IsAlive())
                        itr->second->UpdateClientState(owner, IsUiSubscriber(owner->GetGUID()));
                    ++itr;
                    continue;
                }

                AssistPairing const& pairing = AssistPairing::Instance();
                AssistSpec wanted = pairing.ResolveDefault(owner);
                auto current = std::pair(owner->GetPrimarySpecialization(), wanted);
                auto [specItr, inserted] = _lastAutoPairing.try_emplace(owner->GetGUID(), current);
                if (!inserted && specItr->second != current && IsOpenWorld(owner))
                {
                    specItr->second = current;
                    AssistSquad* squad = itr->second.get();
                    CompanionChoice choice = pairing.GetChoice(owner->GetGUID());
                    if (_config.enabled && squad->GetMemberCount() == 1 && !choice.spec && !choice.disabled &&
                        squad->GetMembers().front().spec != wanted && !GetSpecProfileIssue(GetSpecProfile(wanted)))
                        squad->ReplaceAll(owner, wanted);

                    if (IsUiSubscriber(owner->GetGUID()))
                        SendAssistAddonMessage(owner, Trinity::StringFormat("C\t{}\t{}\t{}",
                            choice.spec ? GetSpecProfile(*choice.spec).shortName : "auto", GetSpecProfile(wanted).shortName, choice.disabled ? 1 : 0));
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
        _lastAutoPairing[player->GetGUID()] = { player->GetPrimarySpecialization(), AssistPairing::Instance().ResolveDefault(player) };
        _pendingWorldRestore.insert(player->GetGUID());
    }

    void AssistManager::OnPlayerLogout(Player* player)
    {
        if (!player)
            return;
        RemoveSquad(player->GetGUID());
        _pendingWorldRestore.erase(player->GetGUID());
        _uiSubscribers.erase(player->GetGUID());
        _lastAutoPairing.erase(player->GetGUID());
        AssistPairing::Instance().ForgetPlayer(player->GetGUID());
    }

    void AssistManager::OnPlayerMapChanged(Player* player)
    {
        // Map entry also runs during login, before the session finishes populating
        // the player and before the saved companion choice has been loaded.
        if (player && !player->GetSession()->PlayerLoading())
            _pendingWorldRestore.insert(player->GetGUID());
    }

    void AssistManager::RestoreOnMap(Player* player)
    {
        if (!_config.enabled)
            return;

        AssistSquad* squad = GetSquad(player->GetGUID());
        if (squad && squad->GetMemberCount() > 0)
        {
            if (IsOpenWorld(player))
            {
                CompanionChoice choice = AssistPairing::Instance().GetChoice(player->GetGUID());
                if (choice.disabled || squad->GetMemberCount() > _config.maxWorldBots)
                {
                    squad->DismissAll();
                    EnsureWorldCompanion(player);
                    return;
                }

                AssistSpec wanted = AssistPairing::Instance().ResolveCompanion(player);
                if ((choice.spec || _config.autoWorldCompanion) && squad->GetMemberCount() == 1 &&
                    squad->GetMembers().front().spec != wanted && !GetSpecProfileIssue(GetSpecProfile(wanted)))
                {
                    squad->SetMode(AssistMode::Slave);
                    squad->ReplaceAll(player, wanted);
                    return;
                }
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
            auto previousRotation = GetAssistRotation(member.spec, oldLevel);
            auto rotation = GetAssistRotation(member.spec, newLevel);
            std::unordered_set<uint32> learned;
            // Include the starter kit and duplicate spell IDs with separate priority rows.
            for (AssistSpellDef const& def : *previousRotation)
                if (def.minLevel <= oldLevel)
                    learned.insert(def.spellId);

            Creature const* bot = ObjectAccessor::GetCreature(*player, member.guid);
            std::string companionName = bot ? bot->GetName() : GetSpecProfile(member.spec).displayName;
            auto announce = [&](uint32 spellId)
            {
                if (!learned.insert(spellId).second)
                    return;

                SpellInfo const* info = sSpellMgr->GetSpellInfo(spellId, DIFFICULTY_NONE);
                if (!info || !info->SpellName)
                    return;

                char const* name = info->SpellName->Str[locale];
                if (!name || !*name)
                    name = info->SpellName->Str[DEFAULT_LOCALE];
                if (!name || !*name)
                    return;

                chat.SendSysMessage(Trinity::StringFormat("[Спутники] {} освоил: {}", companionName, name));
                SendAssistAddonMessage(player, Trinity::StringFormat("U\t{}\t{}", spellId, name));
            };

            for (AssistSpellDef const& def : *rotation)
                if (def.minLevel <= newLevel)
                    announce(def.spellId);
            AssistSpecProfile const& profile = GetSpecProfile(member.spec);
            if (profile.petSpell && profile.petLevel > oldLevel && profile.petLevel <= newLevel)
                announce(profile.petSpell);
            if (member.spec == AssistSpec::HunterBeastMastery && profile.secondarySummonLevel > oldLevel &&
                profile.secondarySummonLevel <= newLevel)
                announce(386870); // Beastly Companion
        }
    }

    void AssistManager::OnPlayerRepop(Player* player)
    {
        // Release runs before the graveyard teleport. Restore when the player is alive and settled.
        if (player)
            _pendingWorldRestore.insert(player->GetGUID());
    }
}
