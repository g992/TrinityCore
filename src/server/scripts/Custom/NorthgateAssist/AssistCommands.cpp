/*
 * NorthgateAssist - Chat commands & TrinityCore ScriptMgr registration
 */

#include "AssistBotAI.h"
#include "AssistManager.h"
#include "AssistPairing.h"
#include "AssistSquad.h"
#include "AssistSummons.h"
#include "AssistTypes.h"
#include "Chat.h"
#include "ChatCommand.h"
#include "Creature.h"
#include "ThreatManager.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "RBAC.h"
#include "ScriptMgr.h"
#include "SpellAuras.h"
#include <algorithm>
#include <cctype>
#include <limits>
#include <string>
#include "StringFormat.h"

using namespace Trinity::ChatCommands;
using namespace NorthgateAssist;

namespace
{
    class northgate_assist_worldscript : public WorldScript
    {
    public:
        northgate_assist_worldscript() : WorldScript("northgate_assist_worldscript") { }

        void OnConfigLoad(bool reload) override
        {
            AssistManager::Instance().LoadConfig(reload);
        }

        void OnStartup() override
        {
            LogAssistCatalog(AssistPairing::Instance().CountMissingPairings());
            StartAssistZonePetIndex();
        }

        void OnUpdate(uint32 diff) override
        {
            UpdateAssistZonePetIndex();
            AssistManager::Instance().Update(diff);
        }
    };

    class northgate_assist_playerscript : public PlayerScript
    {
    public:
        northgate_assist_playerscript() : PlayerScript("northgate_assist_playerscript") { }

        void OnLogin(Player* player, bool /*firstLogin*/) override
        {
            AssistManager::Instance().OnPlayerLogin(player);
        }

        void OnLogout(Player* player) override
        {
            AssistManager::Instance().OnPlayerLogout(player);
        }

        void OnMapChanged(Player* player) override
        {
            AssistManager::Instance().OnPlayerMapChanged(player);
        }

        void OnUpdateZone(Player* player, uint32 zone, uint32 /*area*/) override
        {
            if (AssistSquad* squad = AssistManager::Instance().GetSquad(player->GetGUID()))
                squad->OnOwnerZoneChanged(*player, zone);
        }

        void OnLevelChanged(Player* player, uint8 oldLevel) override
        {
            AssistManager::Instance().OnPlayerLevelChanged(player, oldLevel);
        }

        void OnPlayerRepop(Player* player) override
        {
            AssistManager::Instance().OnPlayerRepop(player);
        }
    };

    AssistBotAI* GetAssistAI(Unit* unit)
    {
        Creature* creature = unit ? unit->ToCreature() : nullptr;
        if (!creature)
            return nullptr;

        AssistBotAI* ai = dynamic_cast<AssistBotAI*>(creature->AI());
        return ai && !ai->GetOwnerGuid().IsEmpty() ? ai : nullptr;
    }

    // Replaces the numbers of real spell casts by balanced amounts and gives tanks their threat
    class northgate_assist_unitscript : public UnitScript
    {
    public:
        northgate_assist_unitscript() : UnitScript("northgate_assist_unitscript") { }

        void ModifySpellDamageTaken(Unit* target, Unit* attacker, int32& damage, SpellInfo const* spellInfo) override
        {
            if (AssistBotAI* ai = GetAssistAI(attacker))
                ai->ResolveSpellDamage(target, spellInfo, damage);
        }

        void ModifyPeriodicDamageAurasTick(Unit* /*target*/, Unit* attacker, uint32& damage) override
        {
            if (AssistBotAI* ai = GetAssistAI(attacker))
                ai->ResolvePeriodicDamage(damage);
        }

        void OnHeal(Unit* healer, Unit* receiver, uint32& gain) override
        {
            if (AssistBotAI* ai = GetAssistAI(healer))
                ai->ResolveHeal(receiver, gain);
        }

        void OnDamage(Unit* attacker, Unit* victim, uint32& damage) override
        {
            if (!damage)
                return;
            if (AssistBotAI* ai = GetAssistAI(attacker))
            {
                float modifier = ai->GetPassiveModifiers().damageDone;
                if (modifier != 1.0f)
                    damage = static_cast<uint32>(std::clamp<double>(damage * static_cast<double>(modifier), 1.0, std::numeric_limits<uint32>::max()));

                // Tank stance: every point of tank damage is worth 4x threat.
                if (ai->IsTank() && victim && attacker != victim && victim->CanHaveThreatList())
                    victim->GetThreatManager().AddThreat(attacker, static_cast<float>(damage) * 3.0f, nullptr, true, true);
            }

            if (attacker && victim && attacker != victim && !victim->IsControlledByPlayer() &&
                attacker->HasAuraType(SPELL_AURA_MOD_SUPPORT_STAT))
                if (Aura const* aura = attacker->GetAura(AugmentationEbonMight))
                    if (AssistBotAI* evoker = GetAssistAI(aura->GetCaster()))
                        evoker->RecordEbonMightDamage(*attacker, *victim, uint32(std::min<uint64>(damage, victim->GetHealth())));
        }
    };

    class npc_northgate_assist : public CreatureScript
    {
    public:
        npc_northgate_assist() : CreatureScript("npc_northgate_assist") { }

        CreatureAI* GetAI(Creature* creature) const override
        {
            return new AssistBotAI(creature);
        }
    };

    class northgate_assist_commandscript : public CommandScript
    {
    public:
        northgate_assist_commandscript() : CommandScript("northgate_assist_commandscript") { }

        std::span<ChatCommandBuilder const> GetCommands() const override
        {
            static ChatCommandTable assistSubTable =
            {
                { "add",     HandleAssistAdd,     rbac::RBAC_PERM_COMMAND_HELP, Console::No },
                { "party",   HandleAssistParty,   rbac::RBAC_PERM_COMMAND_HELP, Console::No },
                { "raid",    HandleAssistRaid,    rbac::RBAC_PERM_COMMAND_HELP, Console::No },
                { "dismiss", HandleAssistDismiss, rbac::RBAC_PERM_COMMAND_HELP, Console::No },
                { "mode",    HandleAssistMode,    rbac::RBAC_PERM_COMMAND_HELP, Console::No },
                { "attack",  HandleAssistAttack,  rbac::RBAC_PERM_COMMAND_HELP, Console::No },
                { "follow",  HandleAssistFollow,  rbac::RBAC_PERM_COMMAND_HELP, Console::No },
                { "stay",    HandleAssistStay,    rbac::RBAC_PERM_COMMAND_HELP, Console::No },
                { "status",  HandleAssistStatus,  rbac::RBAC_PERM_COMMAND_HELP, Console::No },
                { "petindex", HandleAssistPetIndex, rbac::RBAC_ROLE_GAMEMASTER, Console::No },
                { "swap",    HandleAssistSwap,    rbac::RBAC_PERM_COMMAND_HELP, Console::No },
                { "auto",    HandleAssistAuto,    rbac::RBAC_PERM_COMMAND_HELP, Console::No },
                { "specs",   HandleAssistSpecs,   rbac::RBAC_PERM_COMMAND_HELP, Console::No },
                { "ui",      HandleAssistUi,      rbac::RBAC_PERM_COMMAND_HELP, Console::No },
                { "reload",  HandleAssistReload,  rbac::RBAC_PERM_COMMAND_RELOAD, Console::Yes },
            };

            static ChatCommandTable commandTable =
            {
                { "assist", assistSubTable }
            };

            return commandTable;
        }

        static bool HandleAssistAdd(ChatHandler* handler, std::string_view specToken)
        {
            Player* player = handler->GetPlayer();
            if (!player)
                return false;

            if (!AssistManager::Instance().GetConfig().enabled)
            {
                handler->SendSysMessage("NorthgateAssist отключён в конфигурации сервера.");
                return true;
            }

            std::optional<AssistSpec> spec = ParseSpecOrRole(specToken);
            if (!spec)
            {
                handler->SendSysMessage("Использование: .assist add <спек>. Список: .assist specs");
                return true;
            }

            AssistSquad* squad = AssistManager::Instance().GetOrCreateSquad(player);
            AssistPairing::Instance().SetDisabled(player, false);
            Creature* bot = squad->AddBot(player, *spec);
            if (!bot)
            {
                AssistSpecProfile const& profile = GetSpecProfile(*spec);
                if (char const* issue = GetSpecProfileIssue(profile))
                    handler->PSendSysMessage("NorthgateAssist: %s (creature_template %u): %s.", profile.shortName, profile.creatureEntry, issue);
                else
                    handler->SendSysMessage("Не удалось призвать ассистента. Проверьте лимит отряда или используйте .assist swap.");
                return true;
            }

            handler->PSendSysMessage("Призван ассистент: %s (режим: %s, всего в отряде: %zu).",
                SpecToString(*spec), ModeToString(squad->GetMode()), squad->GetMemberCount());
            return true;
        }

        static bool HandleAssistParty(ChatHandler* handler)
        {
            Player* player = handler->GetPlayer();
            if (!player)
                return false;

            uint32 count = AssistManager::Instance().SpawnDungeonParty(player);
            if (count == 0)
            {
                handler->SendSysMessage("Не удалось собрать группу ассистентов. Проверьте шаблоны через .assist specs.");
                return true;
            }

            AssistSquad* squad = AssistManager::Instance().GetSquad(player->GetGUID());
            handler->PSendSysMessage("Собрана группа из %u ассистентов под вашу роль (режим: %s).",
                count, squad ? ModeToString(squad->GetMode()) : "Slave");
            return true;
        }

        static bool HandleAssistRaid(ChatHandler* handler, Optional<uint8> sizeArg)
        {
            Player* player = handler->GetPlayer();
            if (!player)
                return false;

            uint8 size = sizeArg.value_or(10);
            if (size < 5)
                size = 10;
            if (size > 20)
                size = 20;

            uint32 count = AssistManager::Instance().SpawnRaidTeam(player, size);
            if (count == 0)
            {
                handler->SendSysMessage("Не удалось собрать рейд ассистентов. Проверьте шаблоны через .assist specs.");
                return true;
            }

            handler->PSendSysMessage("Собран рейд из %u ассистентов (целевой размер: %u, режим: Raid).", count, uint32(size));
            return true;
        }

        static bool HandleAssistDismiss(ChatHandler* handler)
        {
            Player* player = handler->GetPlayer();
            if (!player)
                return false;

            AssistSquad* squad = AssistManager::Instance().GetSquad(player->GetGUID());
            if (!squad || squad->GetMemberCount() == 0)
            {
                handler->SendSysMessage("У вас нет активных ассистентов.");
                return true;
            }

            if (Unit* selected = player->GetSelectedUnit())
            {
                if (squad->DismissBot(selected->GetGUID()))
                {
                    if (squad->GetMemberCount() == 0 && AssistManager::Instance().IsOpenWorld(player))
                        AssistPairing::Instance().SetDisabled(player, true);
                    handler->PSendSysMessage("Выбранный ассистент распущен. Осталось в отряде: %zu.", squad->GetMemberCount());
                    return true;
                }
            }

            squad->DismissAll();
            if (AssistManager::Instance().IsOpenWorld(player))
                AssistPairing::Instance().SetDisabled(player, true);
            handler->SendSysMessage("Все ассистенты распущены. Вернуть спутника: .assist auto или .assist swap <спек>.");
            return true;
        }

        static bool HandleAssistMode(ChatHandler* handler, std::string_view modeToken)
        {
            Player* player = handler->GetPlayer();
            if (!player)
                return false;

            std::string lower(modeToken);
            std::transform(lower.begin(), lower.end(), lower.begin(),
                [](unsigned char c) { return static_cast<char>(std::tolower(c)); });

            AssistMode mode = AssistMode::Slave;
            if (lower == "slave" || lower == "quest" || lower == "world")
                mode = AssistMode::Slave;
            else if (lower == "dungeon" || lower == "party" || lower == "active")
                mode = AssistMode::Dungeon;
            else if (lower == "raid")
                mode = AssistMode::Raid;
            else if (lower == "passive" || lower == "stop")
                mode = AssistMode::Passive;
            else
            {
                handler->SendSysMessage("Использование: .assist mode <slave|dungeon|raid|passive>");
                return true;
            }

            AssistSquad* squad = AssistManager::Instance().GetOrCreateSquad(player);
            squad->SetMode(mode);
            handler->PSendSysMessage("Режим отряда переключён на: %s.", ModeToString(mode));
            return true;
        }

        static bool HandleAssistAttack(ChatHandler* handler)
        {
            Player* player = handler->GetPlayer();
            if (!player)
                return false;

            AssistSquad* squad = AssistManager::Instance().GetSquad(player->GetGUID());
            if (!squad || squad->GetMemberCount() == 0)
            {
                handler->SendSysMessage("Сначала призовите ассистентов (.assist add / .assist party).");
                return true;
            }

            Unit* target = player->GetSelectedUnit();
            if (!target || !target->IsAlive() || !player->IsValidAttackTarget(target))
            {
                handler->SendSysMessage("Выберите живую враждебную цель.");
                return true;
            }

            if (squad->GetMode() == AssistMode::Passive)
                squad->SetMode(AssistMode::Slave);

            squad->SetStaying(false);
            squad->SetForcedTarget(target->GetGUID());
            handler->PSendSysMessage("Отряд атакует цель: %s.", target->GetName().c_str());
            return true;
        }

        static bool HandleAssistFollow(ChatHandler* handler)
        {
            Player* player = handler->GetPlayer();
            if (!player)
                return false;

            AssistSquad* squad = AssistManager::Instance().GetSquad(player->GetGUID());
            if (!squad || squad->GetMemberCount() == 0)
            {
                handler->SendSysMessage("У вас нет активных ассистентов.");
                return true;
            }

            squad->RecallToOwner(player);
            handler->SendSysMessage("Ассистенты возвращены и следуют за вами.");
            return true;
        }

        static bool HandleAssistStay(ChatHandler* handler)
        {
            Player* player = handler->GetPlayer();
            if (!player)
                return false;

            AssistSquad* squad = AssistManager::Instance().GetSquad(player->GetGUID());
            if (!squad || squad->GetMemberCount() == 0)
            {
                handler->SendSysMessage("У вас нет активных ассистентов.");
                return true;
            }

            bool nextStay = !squad->IsStaying();
            squad->SetStaying(nextStay);
            handler->SendSysMessage(nextStay ? "Ассистенты удерживают текущую позицию." : "Ассистенты снова следуют за вами.");
            return true;
        }

        static bool HandleAssistPetIndex(ChatHandler* handler)
        {
            Player const* player = handler->GetPlayer();
            if (!player)
                return false;

            AssistZonePetIndexStatus status = GetAssistZonePetIndexStatus(*player);
            handler->PSendSysMessage("NorthgateAssist pet index: %s | rows %llu/%llu | candidates %zu | buckets %zu | elapsed %lld ms",
                status.state, status.rows, status.totalRows, status.candidates, status.buckets, status.elapsedMs);
            if (status.failure)
                handler->PSendSysMessage("Failure: %s", status.failure);

            handler->PSendSysMessage("Zone %u: %zu distinct candidate entries for this map, difficulty and terrain",
                player->GetZoneId(), status.zoneEntries);
            for (uint32 entry : status.sampleEntries)
                if (entry)
                    if (CreatureTemplate const* creature = sObjectMgr->GetCreatureTemplate(entry))
                        handler->PSendSysMessage(" - %s (%u)", creature->Name.c_str(), entry);

            return true;
        }

        static bool HandleAssistStatus(ChatHandler* handler)
        {
            Player* player = handler->GetPlayer();
            if (!player)
                return false;

            AssistSquad* squad = AssistManager::Instance().GetSquad(player->GetGUID());
            if (!squad || squad->GetMemberCount() == 0)
            {
                handler->SendSysMessage("Отряд ассистентов пуст. Используйте .assist party или .assist add <tank|heal|melee|ranged>.");
                return true;
            }

            squad->CleanupInvalidMembers(player);
            handler->PSendSysMessage("=== NorthgateAssist | Режим: %s | Состав: %zu ===",
                ModeToString(squad->GetMode()), squad->GetMemberCount());

            for (AssistMember const& member : squad->GetMembers())
            {
                float hpPct = 0.0f;
                bool alive = false;
                if (Creature* bot = ObjectAccessor::GetCreature(*player, member.guid))
                {
                    alive = bot->IsAlive();
                    hpPct = bot->GetHealthPct();
                }

                handler->PSendSysMessage(" - [%s] %s | HP: %.0f%%%s",
                    RoleToString(member.role),
                    SpecToString(member.spec),
                    hpPct,
                    alive ? "" : " (Мёртв)");
            }
            return true;
        }

        // .assist swap <spec|auto> - pick any companion spec for the open world (persisted per character)
        static bool HandleAssistSwap(ChatHandler* handler, std::string_view specToken)
        {
            Player* player = handler->GetPlayer();
            if (!player)
                return false;

            std::string lower(specToken);
            std::transform(lower.begin(), lower.end(), lower.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });

            std::optional<AssistSpec> spec;
            if (lower != "auto" && lower != "default")
            {
                spec = ParseSpecOrRole(specToken);
                if (!spec)
                {
                    handler->SendSysMessage("Использование: .assist swap <спек|auto>. Список спеков: .assist specs");
                    return true;
                }
            }

            AssistSpec finalSpec = spec.value_or(AssistPairing::Instance().ResolveDefault(player));
            AssistSpecProfile const& profile = GetSpecProfile(finalSpec);
            if (char const* issue = GetSpecProfileIssue(profile))
            {
                handler->PSendSysMessage("NorthgateAssist: %s (creature_template %u): %s.", profile.shortName, profile.creatureEntry, issue);
                return true;
            }

            AssistPairing::Instance().SetChoice(player, spec);

            AssistSquad* squad = AssistManager::Instance().GetOrCreateSquad(player);
            if (AssistManager::Instance().IsOpenWorld(player))
            {
                squad->SetMode(AssistMode::Slave);
                squad->ReplaceAll(player, finalSpec);
            }

            handler->PSendSysMessage("Спутник: %s%s.", SpecToString(finalSpec), spec ? "" : " (автоподбор под ваш спек)");
            if (!AssistManager::Instance().IsOpenWorld(player))
                handler->SendSysMessage("Выбор сохранён и применится в открытом мире. В подземелье/рейде используйте .assist add / .assist party.");
            return true;
        }

        // .assist auto - back to the automatic pairing and re-enable the companion
        static bool HandleAssistAuto(ChatHandler* handler)
        {
            return HandleAssistSwap(handler, "auto");
        }

        static bool HandleAssistSpecs(ChatHandler* handler)
        {
            Player* player = handler->GetPlayer();
            handler->SendSysMessage("Доступные спутники (.assist swap <код>):");
            for (AssistSpecProfile const& profile : GetAllSpecProfiles())
            {
                if (char const* issue = GetSpecProfileIssue(profile))
                    handler->PSendSysMessage(" - %s (%u): %s", profile.shortName, profile.creatureEntry, issue);
                else
                    handler->PSendSysMessage(" - %s : %s", profile.shortName, profile.displayName);
            }

            if (player)
            {
                CompanionChoice choice = AssistPairing::Instance().GetChoice(player->GetGUID());
                handler->PSendSysMessage("По умолчанию для вашего спека: %s. Текущий выбор: %s%s.",
                    SpecToString(AssistPairing::Instance().ResolveDefault(player)),
                    choice.spec ? SpecToString(*choice.spec) : "авто",
                    choice.disabled ? " (спутник выключен)" : "");
            }
            return true;
        }

        // .assist ui - called by the NorthgateAssist addon on load: subscribe to state pushes and send the spec catalog
        static bool HandleAssistUi(ChatHandler* handler)
        {
            Player* player = handler->GetPlayer();
            if (!player)
                return false;

            AssistManager::Instance().SubscribeUi(player->GetGUID());

            AssistManager::Instance().SendUiCatalog(player);

            if (AssistSquad* squad = AssistManager::Instance().GetSquad(player->GetGUID()))
                squad->MarkDirty();
            return true;
        }

        static bool HandleAssistReload(ChatHandler* handler)
        {
            AssistManager::Instance().LoadConfig();
            handler->SendSysMessage("NorthgateAssist: конфиг перечитан. Результаты загрузки таблиц в журнале сервера.");
            return true;
        }
    };
}

void AddSC_northgate_assist()
{
    new northgate_assist_worldscript();
    new northgate_assist_playerscript();
    new npc_northgate_assist();
    AddSC_northgate_assist_summon();
    RegisterEvokerSpells();
    new northgate_assist_unitscript();
    new northgate_assist_commandscript();
}
