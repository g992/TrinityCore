/*
 * This file is part of the TrinityCore Project. See AUTHORS file for Copyright information
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the
 * Free Software Foundation; either version 2 of the License, or (at your
 * option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for
 * more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program. If not, see <http://www.gnu.org/licenses/>.
 */

/* ScriptData
Name: quest_commandscript
%Complete: 100
Comment: All quest related commands
Category: commandscripts
EndScriptData */

#include "ScriptMgr.h"
#include "Chat.h"
#include "ChatCommand.h"
#include "DatabaseEnv.h"
#include "DB2Stores.h"
#include "DisableMgr.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "RBAC.h"
#include "ReputationMgr.h"
#include "World.h"

using namespace Trinity::ChatCommands;

class quest_commandscript : public CommandScript
{
public:
    quest_commandscript() : CommandScript("quest_commandscript") { }

    std::span<ChatCommandBuilder const> GetCommands() const override
    {
        static ChatCommandTable objectiveCommandTable =
        {
            { "complete", HandleQuestObjectiveComplete, rbac::RBAC_PERM_COMMAND_QUEST_OBJECTIVE_COMPLETE, Console::No }
        };
        static ChatCommandTable questCommandTable =
        {
            { "add",        HandleQuestAdd,         rbac::RBAC_PERM_COMMAND_QUEST_ADD,      Console::No },
            { "complete",   HandleQuestComplete,    rbac::RBAC_PERM_COMMAND_QUEST_COMPLETE, Console::No },
            { "objective",  objectiveCommandTable },
            { "remove",     HandleQuestRemove,      rbac::RBAC_PERM_COMMAND_QUEST_REMOVE,   Console::No },
            { "reward",     HandleQuestReward,      rbac::RBAC_PERM_COMMAND_QUEST_REWARD,   Console::No },
            { "sim",        HandleQuestSim,         rbac::RBAC_PERM_COMMAND_QUEST_ADD,      Console::No },
        };
        static ChatCommandTable commandTable =
        {
            { "quest", questCommandTable }
        };
        return commandTable;
    }

    static char const* SimObjectiveTypeName(uint8 type)
    {
        switch (type)
        {
            case QUEST_OBJECTIVE_MONSTER:               return "MONSTER";
            case QUEST_OBJECTIVE_ITEM:                  return "ITEM";
            case QUEST_OBJECTIVE_GAMEOBJECT:            return "GAMEOBJECT";
            case QUEST_OBJECTIVE_TALKTO:                return "TALKTO";
            case QUEST_OBJECTIVE_CURRENCY:              return "CURRENCY";
            case QUEST_OBJECTIVE_LEARNSPELL:            return "LEARNSPELL";
            case QUEST_OBJECTIVE_MIN_REPUTATION:        return "MIN_REPUTATION";
            case QUEST_OBJECTIVE_MAX_REPUTATION:        return "MAX_REPUTATION";
            case QUEST_OBJECTIVE_MONEY:                 return "MONEY";
            case QUEST_OBJECTIVE_PLAYERKILLS:           return "PLAYERKILLS";
            case QUEST_OBJECTIVE_AREATRIGGER:           return "AREATRIGGER";
            case QUEST_OBJECTIVE_WINPETBATTLEAGAINSTNPC:return "WINPETBATTLE";
            case QUEST_OBJECTIVE_DEFEATBATTLEPET:       return "DEFEATBATTLEPET";
            case QUEST_OBJECTIVE_CRITERIA_TREE:         return "CRITERIA_TREE";
            case QUEST_OBJECTIVE_PROGRESS_BAR:          return "PROGRESS_BAR";
            case QUEST_OBJECTIVE_HAVE_CURRENCY:         return "HAVE_CURRENCY";
            case QUEST_OBJECTIVE_OBTAIN_CURRENCY:       return "OBTAIN_CURRENCY";
            case QUEST_OBJECTIVE_INCREASE_REPUTATION:   return "INCREASE_REPUTATION";
            case QUEST_OBJECTIVE_KILL_WITH_LABEL:       return "KILL_WITH_LABEL";
            default:                                    return "OTHER";
        }
    }

    using SimSpawnCounts = std::unordered_map<uint32, std::pair<uint32, uint32>>;

    static std::pair<uint32, uint32> GetSimSpawnCount(SimSpawnCounts const& counts, uint32 entry)
    {
        auto itr = counts.find(entry);
        return itr != counts.end() ? itr->second : std::pair<uint32, uint32>(0, 0);
    }

    static void BuildSimSpawnIndexes(uint32 mapId, SimSpawnCounts& creatures, SimSpawnCounts& gameObjects)
    {
        for (auto const& pair : sObjectMgr->GetAllCreatureData())
        {
            std::pair<uint32, uint32>& counts = creatures[pair.second.id];
            ++counts.first;
            if (pair.second.mapId == mapId)
                ++counts.second;
        }

        for (auto const& pair : sObjectMgr->GetAllGameObjectData())
        {
            std::pair<uint32, uint32>& counts = gameObjects[pair.second.id];
            ++counts.first;
            if (pair.second.mapId == mapId)
                ++counts.second;
        }
    }

    static bool SimulateQuestObjectives(ChatHandler* handler, Player* player, Quest const* quest)
    {
        uint32 questId = quest->GetQuestId();

        QuestStatus oldStatus = player->GetQuestStatus(questId);
        if (oldStatus != QUEST_STATUS_NONE)
        {
            handler->PSendSysMessage("[qsim] %u: quest already in log (status %u), simulation skipped", questId, uint32(oldStatus));
            return false;
        }

        if (!player->CanAddQuest(quest, false))
        {
            handler->PSendSysMessage("[qsim] %u: CanAddQuest = false, server would refuse to give this quest", questId);
            return false;
        }

        bool hasStoringObjective = false;
        for (QuestObjective const& objective : quest->GetObjectives())
            if (objective.IsStoringValue())
                hasStoringObjective = true;

        if (!hasStoringObjective)
        {
            handler->PSendSysMessage("[qsim] %u: no accumulating objectives (scripted or auto-complete quest)", questId);
            return true;
        }

        player->AddQuestAndCheckCompletion(quest, nullptr);

        bool ok = true;
        for (QuestObjective const& objective : quest->GetObjectives())
        {
            if (!objective.IsStoringValue())
                continue;

            int32 before = player->GetQuestObjectiveData(objective);
            player->UpdateQuestObjectiveProgress(QuestObjectiveType(objective.Type), objective.ObjectID, int64(objective.Amount));
            int32 after = player->GetQuestObjectiveData(objective);

            bool credited = after > before;
            if (!credited)
                ok = false;

            handler->PSendSysMessage("[qsim] %u obj %u %s target=%d amount=%d credit=%d->%d %s",
                questId, objective.ID, SimObjectiveTypeName(objective.Type), objective.ObjectID, objective.Amount,
                before, after, credited ? "CREDIT_OK" : "CREDIT_FAIL");
        }

        player->RemoveActiveQuest(questId, false);

        return ok;
    }

    static bool HandleQuestSim(ChatHandler* handler, uint32 questId)
    {
        Player* player = handler->getSelectedPlayerOrSelf();
        if (!player)
        {
            handler->SendSysMessage(LANG_NO_CHAR_SELECTED);
            handler->SetSentErrorMessage(true);
            return false;
        }

        Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
        if (!quest)
        {
            handler->PSendSysMessage("[qsim] quest %u not found in quest_template", questId);
            handler->SetSentErrorMessage(true);
            return false;
        }

        SimSpawnCounts creatureSpawns;
        SimSpawnCounts gameObjectSpawns;
        BuildSimSpawnIndexes(player->GetMapId(), creatureSpawns, gameObjectSpawns);

        handler->PSendSysMessage("[qsim] %u \"%s\" zoneOrSort=%d map=%u player=%s",
            questId, quest->GetLogTitle().c_str(), quest->GetZoneOrSort(), player->GetMapId(), player->GetName().c_str());

        bool broken = false;
        QuestObjectives const& objectives = quest->GetObjectives();
        if (objectives.empty())
            handler->PSendSysMessage("[qsim] %u: no objectives in quest_template (scripted quest)", questId);

        for (QuestObjective const& objective : objectives)
        {
            if (objective.Type == QUEST_OBJECTIVE_MONSTER || objective.Type == QUEST_OBJECTIVE_TALKTO || objective.Type == QUEST_OBJECTIVE_KILL_WITH_LABEL)
            {
                CreatureTemplate const* creatureTemplate = sObjectMgr->GetCreatureTemplate(uint32(objective.ObjectID));
                std::pair<uint32, uint32> counts = GetSimSpawnCount(creatureSpawns, uint32(objective.ObjectID));
                bool bad = !creatureTemplate || counts.first == 0;
                if (bad)
                    broken = true;

                handler->PSendSysMessage("[qsim] %u obj %u %s entry=%d \"%s\" amount=%d spawns=%u onMap=%u %s",
                    questId, objective.ID, SimObjectiveTypeName(objective.Type), objective.ObjectID,
                    creatureTemplate ? creatureTemplate->Name.c_str() : "MISSING_TEMPLATE", objective.Amount,
                    counts.first, counts.second, bad ? "BROKEN" : "ok");
            }
            else if (objective.Type == QUEST_OBJECTIVE_GAMEOBJECT)
            {
                GameObjectTemplate const* gameObjectTemplate = sObjectMgr->GetGameObjectTemplate(uint32(objective.ObjectID));
                std::pair<uint32, uint32> counts = GetSimSpawnCount(gameObjectSpawns, uint32(objective.ObjectID));
                bool bad = !gameObjectTemplate || counts.first == 0;
                if (bad)
                    broken = true;

                handler->PSendSysMessage("[qsim] %u obj %u GAMEOBJECT entry=%d \"%s\" amount=%d spawns=%u onMap=%u %s",
                    questId, objective.ID, objective.ObjectID,
                    gameObjectTemplate ? gameObjectTemplate->name.c_str() : "MISSING_TEMPLATE", objective.Amount,
                    counts.first, counts.second, bad ? "BROKEN" : "ok");
            }
            else if (objective.Type == QUEST_OBJECTIVE_ITEM)
            {
                ItemTemplate const* itemTemplate = sObjectMgr->GetItemTemplate(uint32(objective.ObjectID));
                if (!itemTemplate)
                    broken = true;

                handler->PSendSysMessage("[qsim] %u obj %u ITEM entry=%d \"%s\" amount=%d %s",
                    questId, objective.ID, objective.ObjectID,
                    itemTemplate ? itemTemplate->GetName(handler->GetSessionDbcLocale()) : "MISSING_TEMPLATE", objective.Amount,
                    itemTemplate ? "ok" : "BROKEN");
            }
            else
            {
                handler->PSendSysMessage("[qsim] %u obj %u %s target=%d amount=%d (no spawn check for this type)",
                    questId, objective.ID, SimObjectiveTypeName(objective.Type), objective.ObjectID, objective.Amount);
            }
        }

        uint32 creatureGivers = 0;
        uint32 creatureGiversSpawned = 0;
        auto creatureGiverBounds = sObjectMgr->GetCreatureQuestInvolvedRelationReverseBounds(questId);
        for (auto itr = creatureGiverBounds.begin(); itr != creatureGiverBounds.end(); ++itr)
        {
            ++creatureGivers;
            if (GetSimSpawnCount(creatureSpawns, itr->second).first != 0)
                ++creatureGiversSpawned;
        }

        uint32 gameObjectGivers = 0;
        uint32 gameObjectGiversSpawned = 0;
        auto gameObjectGiverBounds = sObjectMgr->GetGOQuestInvolvedRelationReverseBounds(questId);
        for (auto itr = gameObjectGiverBounds.begin(); itr != gameObjectGiverBounds.end(); ++itr)
        {
            ++gameObjectGivers;
            if (GetSimSpawnCount(gameObjectSpawns, itr->second).first != 0)
                ++gameObjectGiversSpawned;
        }

        if (creatureGivers == 0 && gameObjectGivers == 0)
            handler->PSendSysMessage("[qsim] %u: no quest giver relations (creature_queststarter/ender, gameobject_queststarter/ender)", questId);
        else
            handler->PSendSysMessage("[qsim] %u givers: npc=%u spawned=%u go=%u spawned=%u",
                questId, creatureGivers, creatureGiversSpawned, gameObjectGivers, gameObjectGiversSpawned);

        bool simulated = SimulateQuestObjectives(handler, player, quest);

        handler->PSendSysMessage("[qsim] VERDICT %u: %s", questId, (broken || !simulated) ? "FAIL" : "PASS");
        return true;
    }

    static bool HandleQuestAdd(ChatHandler* handler, Quest const* quest)
    {
        Player* player = handler->getSelectedPlayerOrSelf();
        if (!player)
        {
            handler->SendSysMessage(LANG_NO_CHAR_SELECTED);
            handler->SetSentErrorMessage(true);
            return false;
        }

        if (DisableMgr::IsDisabledFor(DISABLE_TYPE_QUEST, quest->GetQuestId(), nullptr))
        {
            handler->PSendSysMessage(LANG_COMMAND_QUEST_NOTFOUND, quest->GetQuestId());
            handler->SetSentErrorMessage(true);
            return false;
        }

        // check item starting quest (it can work incorrectly if added without item in inventory)
        ItemTemplateContainer const& itc = sObjectMgr->GetItemTemplateStore();
        auto itr = std::find_if(std::begin(itc), std::end(itc), [quest](ItemTemplateContainer::value_type const& value)
        {
            return value.second.GetStartQuest() == quest->GetQuestId();
        });

        if (itr != std::end(itc))
        {
            handler->PSendSysMessage(LANG_COMMAND_QUEST_STARTFROMITEM, quest->GetQuestId(), itr->first);
            handler->SetSentErrorMessage(true);
            return false;
        }

        if (player->IsActiveQuest(quest->GetQuestId()))
            return false;

        // ok, normal (creature/GO starting) quest
        if (player->CanAddQuest(quest, true))
            player->AddQuestAndCheckCompletion(quest, nullptr);

        return true;
    }

    static bool HandleQuestRemove(ChatHandler* handler, Quest const* quest)
    {
        Player* player = handler->getSelectedPlayer();
        if (!player)
        {
            handler->SendSysMessage(LANG_NO_CHAR_SELECTED);
            handler->SetSentErrorMessage(true);
            return false;
        }

        QuestStatus oldStatus = player->GetQuestStatus(quest->GetQuestId());

        if (oldStatus != QUEST_STATUS_NONE)
        {
            player->RemoveActiveQuest(quest->GetQuestId(), false);

            // remove all quest entries for 'entry' from quest log
            if (oldStatus != QUEST_STATUS_REWARDED)
            {
                // we ignore unequippable quest items in this case, its' still be equipped
                player->TakeQuestSourceItem(quest->GetQuestId(), false);

                if (quest->HasFlag(QUEST_FLAGS_FLAGS_PVP))
                {
                    player->pvpInfo.IsHostile = player->pvpInfo.IsInHostileArea || player->HasPvPForcingQuest();
                    player->UpdatePvPState();
                }
            }
            player->RemoveRewardedQuest(quest->GetQuestId());
            player->DespawnPersonalSummonsForQuest(quest->GetQuestId());

            sScriptMgr->OnQuestStatusChange(player, quest->GetQuestId());
            sScriptMgr->OnQuestStatusChange(player, quest, oldStatus, QUEST_STATUS_NONE);

            handler->SendSysMessage(LANG_COMMAND_QUEST_REMOVED);
            return true;
        }
        else
        {
            handler->PSendSysMessage(LANG_COMMAND_QUEST_NOTFOUND, quest->GetQuestId());
            handler->SetSentErrorMessage(true);
            return false;
        }
    }

    static void CompleteObjective(Player* player, QuestObjective const& obj)
    {
        switch (obj.Type)
        {
            case QUEST_OBJECTIVE_ITEM:
            {
                uint32 curItemCount = player->GetItemCount(obj.ObjectID, true);
                ItemPosCountVec dest;
                uint8 msg = player->CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, obj.ObjectID, obj.Amount - curItemCount);
                if (msg == EQUIP_ERR_OK)
                {
                    Item* item = player->StoreNewItem(dest, obj.ObjectID, true);
                    player->SendNewItem(item, obj.Amount - curItemCount, true, false);
                }
                break;
            }
            case QUEST_OBJECTIVE_CURRENCY:
            {
                player->ModifyCurrency(obj.ObjectID, obj.Amount, CurrencyGainSource::Cheat);
                break;
            }
            case QUEST_OBJECTIVE_MIN_REPUTATION:
            {
                uint32 curRep = player->GetReputationMgr().GetReputation(obj.ObjectID);
                if (curRep < uint32(obj.Amount))
                    if (FactionEntry const* factionEntry = sFactionStore.LookupEntry(obj.ObjectID))
                        player->GetReputationMgr().SetReputation(factionEntry, obj.Amount);
                break;
            }
            case QUEST_OBJECTIVE_MAX_REPUTATION:
            {
                uint32 curRep = player->GetReputationMgr().GetReputation(obj.ObjectID);
                if (curRep > uint32(obj.Amount))
                    if (FactionEntry const* factionEntry = sFactionStore.LookupEntry(obj.ObjectID))
                        player->GetReputationMgr().SetReputation(factionEntry, obj.Amount);
                break;
            }
            case QUEST_OBJECTIVE_MONEY:
            {
                player->ModifyMoney(obj.Amount);
                break;
            }
            case QUEST_OBJECTIVE_PROGRESS_BAR:
                // do nothing
                break;
            default:
                player->UpdateQuestObjectiveProgress(static_cast<QuestObjectiveType>(obj.Type), obj.ObjectID, obj.Amount);
                break;
        }
    }

    static bool HandleQuestComplete(ChatHandler* handler, Quest const* quest)
    {
        Player* player = handler->getSelectedPlayerOrSelf();
        if (!player)
        {
            handler->SendSysMessage(LANG_NO_CHAR_SELECTED);
            handler->SetSentErrorMessage(true);
            return false;
        }

        // If player doesn't have the quest
        if ((player->GetQuestStatus(quest->GetQuestId()) == QUEST_STATUS_NONE && !quest->HasFlag(QUEST_FLAGS_TRACKING_EVENT))
            || DisableMgr::IsDisabledFor(DISABLE_TYPE_QUEST, quest->GetQuestId(), nullptr))
        {
            handler->PSendSysMessage(LANG_COMMAND_QUEST_NOTFOUND, quest->GetQuestId());
            handler->SetSentErrorMessage(true);
            return false;
        }

        for (QuestObjective const& obj : quest->Objectives)
            CompleteObjective(player, obj);

        if (sWorld->getBoolConfig(CONFIG_QUEST_ENABLE_QUEST_TRACKER)) // check if Quest Tracker is enabled
        {
            // prepare Quest Tracker datas
            CharacterDatabasePreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_UPD_QUEST_TRACK_GM_COMPLETE);
            stmt->setUInt32(0, quest->GetQuestId());
            stmt->setUInt64(1, player->GetGUID().GetCounter());

            // add to Quest Tracker
            CharacterDatabase.Execute(stmt);
        }

        player->CompleteQuest(quest->GetQuestId());
        return true;
    }

    static bool HandleQuestObjectiveComplete(ChatHandler* handler, uint32 objectiveId)
    {
        Player* player = handler->getSelectedPlayerOrSelf();
        if (!player)
        {
            handler->SendSysMessage(LANG_NO_CHAR_SELECTED);
            handler->SetSentErrorMessage(true);
            return false;
        }

        QuestObjective const* obj = sObjectMgr->GetQuestObjective(objectiveId);
        if (!obj)
        {
            handler->SendSysMessage(LANG_COMMAND_QUEST_OBJECTIVE_NOTFOUND);
            handler->SetSentErrorMessage(true);
            return false;
        }

        CompleteObjective(player, *obj);
        return true;
    }

    static bool HandleQuestReward(ChatHandler* handler, Quest const* quest)
    {
        Player* player = handler->getSelectedPlayer();
        if (!player)
        {
            handler->SendSysMessage(LANG_NO_CHAR_SELECTED);
            handler->SetSentErrorMessage(true);
            return false;
        }

        // If player doesn't have the quest
        if (player->GetQuestStatus(quest->GetQuestId()) != QUEST_STATUS_COMPLETE
            || DisableMgr::IsDisabledFor(DISABLE_TYPE_QUEST, quest->GetQuestId(), nullptr))
        {
            handler->PSendSysMessage(LANG_COMMAND_QUEST_NOTFOUND, quest->GetQuestId());
            handler->SetSentErrorMessage(true);
            return false;
        }

        player->RewardQuest(quest, LootItemType::Item, 0, player);
        return true;
    }
};

void AddSC_quest_commandscript()
{
    new quest_commandscript();
}
