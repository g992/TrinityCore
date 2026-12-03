/*
 * NorthgateAssist - Chat commands & TrinityCore ScriptMgr registration
 */

#include "AssistBotAI.h"
#include "AssistManager.h"
#include "AssistSquad.h"
#include "AssistTypes.h"
#include "Chat.h"
#include "ChatCommand.h"
#include "Creature.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "RBAC.h"
#include "ScriptMgr.h"
#include <algorithm>
#include <cctype>
#include <string>

using namespace Trinity::ChatCommands;
using namespace NorthgateAssist;

namespace
{
    class northgate_assist_worldscript : public WorldScript
    {
    public:
        northgate_assist_worldscript() : WorldScript("northgate_assist_worldscript") { }

        void OnConfigLoad(bool /*reload*/) override
        {
            AssistManager::Instance().LoadConfig();
        }
    };

    class northgate_assist_playerscript : public PlayerScript
    {
    public:
        northgate_assist_playerscript() : PlayerScript("northgate_assist_playerscript") { }

        void OnLogout(Player* player) override
        {
            AssistManager::Instance().OnPlayerLogout(player);
        }

        void OnMapChanged(Player* player) override
        {
            AssistManager::Instance().OnPlayerMapChanged(player);
        }

        void OnLevelChanged(Player* player, uint8 /*oldLevel*/) override
        {
            AssistManager::Instance().OnPlayerLevelChanged(player);
        }

        void OnPlayerRepop(Player* player) override
        {
            AssistManager::Instance().OnPlayerRepop(player);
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
                handler->SendSysMessage("Использование: .assist add <tank|heal|melee|ranged|prot|holy|fury|frost|bm>");
                return true;
            }

            AssistSquad* squad = AssistManager::Instance().GetOrCreateSquad(player);
            Creature* bot = squad->AddBot(player, *spec);
            if (!bot)
            {
                handler->SendSysMessage("Не удалось призвать ассистента (достигнут лимит отряда или отсутствует creature_template 950000-950004 в БД).");
                return true;
            }

            handler->PSendSysMessage("Призван ассистент: {} (режим: {}, всего в отряде: {}).",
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
                handler->SendSysMessage("Не удалось собрать группу ассистентов. Проверьте наличие шаблонов 950000-950004 в таблице creature_template.");
                return true;
            }

            AssistSquad* squad = AssistManager::Instance().GetSquad(player->GetGUID());
            handler->PSendSysMessage("Собрана группа из {} ассистентов под вашу роль (режим: {}).",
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
                handler->SendSysMessage("Не удалось собрать рейд ассистентов. Проверьте наличие шаблонов 950000-950004 в БД.");
                return true;
            }

            handler->PSendSysMessage("Собран рейд из {} ассистентов (целевой размер: {}, режим: Raid).", count, size);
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
                    handler->PSendSysMessage("Выбранный ассистент распущен. Осталось в отряде: {}.", squad->GetMemberCount());
                    return true;
                }
            }

            squad->DismissAll();
            handler->SendSysMessage("Все ассистенты распущены.");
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
            handler->PSendSysMessage("Режим отряда переключён на: {}.", ModeToString(mode));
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
            handler->PSendSysMessage("Отряд атакует цель: {}.", target->GetName());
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
            handler->PSendSysMessage("=== NorthgateAssist | Режим: {} | Состав: {} ===",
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

                handler->PSendSysMessage(" - [{}] {} | HP: {:.0f}%{}",
                    RoleToString(member.role),
                    SpecToString(member.spec),
                    hpPct,
                    alive ? "" : " (Мёртв)");
            }
            return true;
        }
    };
}

void AddSC_northgate_assist()
{
    new northgate_assist_worldscript();
    new northgate_assist_playerscript();
    new npc_northgate_assist();
    new northgate_assist_commandscript();
}
