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


#include "ScriptMgr.h"
#include "northgate_exiles_reach_locale.h"
#include "CollectionMgr.h"
#include "Containers.h"
#include "DB2Stores.h"
#include "GameObject.h"
#include "GameObjectAI.h"
#include "Group.h"
#include "Map.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "PhasingHandler.h"
#include "Player.h"
#include "SceneMgr.h"
#include "TemporarySummon.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "SpawnData.h"
#include "Spell.h"
#include "SpellAuraEffects.h"
#include "SpellInfo.h"
#include "SpellScript.h"
#include "WorldSession.h"

namespace
{
constexpr uint32 Island = 2175;
constexpr uint32 DragonIsles = 2444;
constexpr uint32 OgreDisguise = 298241;
constexpr uint32 EscapeScene = 2379;
constexpr uint32 TempestUnleashed = 970;
constexpr uint32 LearnApprenticeRiding = 33389;
constexpr uint16 ApprenticeRidingSkill = 75;
constexpr Position CitadelEntrance = { 791.0f, -1822.5f, 181.5f, 5.9f };

bool Alliance(Player const* player)
{
    return player->GetTeamId() == TEAM_ALLIANCE;
}

bool Active(Player const* player, uint32 quest)
{
    return player->GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE;
}

bool CanEscapePit(Player const* player)
{
    bool alliance = Alliance(player);
    uint32 quest = alliance ? 55639 : 59949;
    return player->GetMapId() == Island && player->IsAlive() && Active(player, quest)
        && player->GetQuestObjectiveData(quest, alliance ? 391939 : 397290) >= 5
        && player->GetQuestObjectiveData(quest, alliance ? 391940 : 397291)
        && !player->GetQuestObjectiveData(quest, alliance ? 393740 : 397292);
}

void LandOutsidePit(Player* player)
{
    if (CanEscapePit(player) && player->GetPositionZ() < 0.0f)
        player->CastSpell(player, 312548, true);
}

struct npc_northgate_pit_escape : ScriptedAI
{
    using ScriptedAI::ScriptedAI;

    bool OnGossipHello(Player* player) override
    {
        InitGossipMenuFor(player, 0);
        if (!CanEscapePit(player) || me->GetEntry() != (Alliance(player) ? 156929u : 167254u))
            return true;

        AddGossipItemFor(player, GossipOptionNpc::None, NgLoc(player, "I'm ready. Get us out of here!", "Я готов. Вытащи нас отсюда!"), GOSSIP_SENDER_MAIN, 0);
        SendGossipMenuFor(player, DEFAULT_GOSSIP_MESSAGE, me->GetGUID());
        return true;
    }

    bool OnGossipSelect(Player* player, uint32 menu, uint32 option) override
    {
        if (menu != 0 || option != 0 || !CanEscapePit(player)
            || me->GetEntry() != (Alliance(player) ? 156929u : 167254u))
            return false;

        CloseGossipMenuFor(player);
        SceneMgr& scenes = player->GetSceneMgr();
        if (scenes.GetActiveSceneCount(2775))
            return true;

        if (!scenes.PlayScene(EscapeScene))
            LandOutsidePit(player);
        else
            player->m_Events.AddEventAtOffset([player] { LandOutsidePit(player); }, 45s);
        return true;
    }
};

class scene_northgate_pit_escape : public SceneScript
{
public:
    scene_northgate_pit_escape() : SceneScript("scene_northgate_pit_escape") { }

    void OnSceneComplete(Player* player, uint32, SceneTemplate const*) override { LandOutsidePit(player); }
    void OnSceneCancel(Player* player, uint32, SceneTemplate const*) override { LandOutsidePit(player); }
};

struct TrackedObject
{
    uint32 Entry;
    uint32 Quest;
    uint32 Objective;
};

constexpr TrackedObject TrackedObjects[] =
{
    { 339568, 55639, 391939 }, { 350796, 59949, 397290 },
    { 326651, 55989, 389991 }, { 351477, 59980, 397369 },
    { 339865, 55990, 394292 }, { 351476, 59981, 397379 },
    { 326716, 54933, 390022 }, { 326717, 54933, 390023 },
    { 326718, 54933, 390024 }, { 326719, 54933, 390025 }
};

// The client stores ward stones as bound quest counters. The hidden
// stalker objective shares the same three credits and gates the runes.
bool SyncWardStones(Player* player)
{
    bool alliance = Alliance(player);
    uint32 quest = alliance ? 55990 : 59981;
    uint32 firstStone = alliance ? 389994 : 397375;
    uint32 counter = alliance ? 394291 : 397378;
    int32 stones = 0;
    for (uint32 objective = firstStone; objective < firstStone + 3; ++objective)
        if (player->IsQuestObjectiveComplete(quest, objective))
            ++stones;

    for (int32 progress = player->GetQuestObjectiveData(quest, counter); progress < stones; ++progress)
        player->KilledMonsterCredit(161300);
    return stones == 3;
}

struct go_northgate_island_object : GameObjectAI
{
    using GameObjectAI::GameObjectAI;

    bool OnGossipHello(Player* player) override
    {
        InitGossipMenuFor(player, 0);
        if (me->GetMapId() != Island)
            return false;

        for (TrackedObject const& object : TrackedObjects)
        {
            if (object.Entry != me->GetEntry())
                continue;

            if (!Active(player, object.Quest))
                return true;

            if ((object.Entry == 339865 || object.Entry == 351476) && !SyncWardStones(player))
                return true;

            SpawnMetadata const* metadata = sObjectMgr->GetSpawnMetadata(SPAWN_TYPE_GAMEOBJECT, me->GetSpawnId());
            if (!metadata || !metadata->spawnTrackingData ||
                player->GetSpawnTrackingStateByObjective(metadata->spawnTrackingData->SpawnTrackingId, object.Objective) != SpawnTrackingState::Active)
                return true;

            if (!player->IsQuestObjectiveCompletable(object.Quest, object.Objective))
                return true;
            player->KillCreditGO(object.Entry, me->GetGUID());

            if (object.Entry == 339568 || object.Entry == 350796)
            {
                uint32 summonSpell = object.Entry == 339568 ? 313324 : 325524;
                player->CastSpell(player, summonSpell, CastSpellExtraArgs(true)
                    .SetCustomArg(WorldLocation(Island, me->GetPosition())));
            }
            else if (me->GetGoType() == GAMEOBJECT_TYPE_GOOBER)
                if (uint32 spell = me->GetGOInfo()->goober.spell)
                    player->CastSpell(player, spell, true);
            return true;
        }

        return false;
    }
};

// Adapted from TrinityCore #32185. The goober script owns the native credit
// and can pass this cast's position without changing generic GameObjectAI.
class spell_northgate_freed_expedition_member : public SpellScript
{
    bool Load() override
    {
        return GetCaster()->IsPlayer() && GetCaster()->GetMapId() == Island &&
            std::any_cast<WorldLocation>(&GetSpell()->m_customArg);
    }

    void SetPacketDestination()
    {
        if (WorldLocation const* destination = std::any_cast<WorldLocation>(&GetSpell()->m_customArg))
            GetSpell()->m_targets.SetDst(SpellDestination(*destination));
    }

    void SetSummonDestination(SpellEffIndex)
    {
        if (WorldLocation const* destination = std::any_cast<WorldLocation>(&GetSpell()->m_customArg))
            if (WorldLocation* hit = GetHitDest())
                *hit = *destination;
    }

    void Register() override
    {
        OnCast += SpellCastFn(spell_northgate_freed_expedition_member::SetPacketDestination);
        OnEffectLaunch += SpellEffectFn(spell_northgate_freed_expedition_member::SetSummonDestination, EFFECT_0, SPELL_EFFECT_SUMMON);
    }
};

// PR #32186 captures the beam endpoint. Use a local caster target for
// selection, then send the visual to the captured sky position.
class spell_northgate_camp_beam : public SpellScript
{
    void SelectDestination(SpellDestination& destination)
    {
        if (GetCaster()->GetMapId() == Island)
            destination = SpellDestination(WorldLocation(Island, 846.48956f, -1609.89587f, 593.677f, 0.0f));
    }

    void Register() override
    {
        OnDestinationTargetSelect += SpellDestinationTargetSelectFn(spell_northgate_camp_beam::SelectDestination,
            EFFECT_0, TARGET_DEST_NEARBY_ENTRY);
    }
};

bool DisguiseActive(Player const* player)
{
    return player->GetMapId() == Island && Active(player, Alliance(player) ? 55981 : 59978);
}

struct npc_northgate_disguise_mage : ScriptedAI
{
    using ScriptedAI::ScriptedAI;

    bool CanDisguise(Player const* player) const
    {
        return DisguiseActive(player) && me->GetEntry() == (Alliance(player) ? 156943u : 167598u);
    }

    bool OnGossipHello(Player* player) override
    {
        InitGossipMenuFor(player, 0);
        if (!CanDisguise(player))
            return true;

        AddGossipItemFor(player, GossipOptionNpc::None, NgLoc(player, "I'm ready for the ogre disguise.", "Я готов переодеться огром."), GOSSIP_SENDER_MAIN, 0);
        SendGossipMenuFor(player, DEFAULT_GOSSIP_MESSAGE, me->GetGUID());
        return true;
    }

    bool OnGossipSelect(Player* player, uint32 menu, uint32 option) override
    {
        if (menu != 0 || option != 0 || !CanDisguise(player))
            return false;

        CloseGossipMenuFor(player);
        player->CastSpell(player, OgreDisguise, true);
        player->KilledMonsterCredit(me->GetEntry());
        return true;
    }
};

void DisguiseAreaCredit(Player* player, uint32 quest, uint32 objectiveId)
{
    if (player->GetQuestObjectiveData(quest, objectiveId) ||
        !player->IsQuestObjectiveCompletable(quest, objectiveId))
        return;

    if (QuestObjective const* objective = sObjectMgr->GetQuestObjective(objectiveId))
    {
        player->SetQuestObjectiveData(*objective, 1);
        player->SendQuestUpdateAddCreditSimple(*objective);
        PhasingHandler::OnConditionChange(player);
        if (player->CanCompleteQuest(quest))
            player->CompleteQuest(quest);
    }
}

class DisguiseRouteEvent : public BasicEvent
{
public:
    explicit DisguiseRouteEvent(Player* player) : _player(player) { }

    bool Execute(uint64 time, uint32) override
    {
        if (!DisguiseActive(_player))
            return true;

        if (_player->IsAlive())
        {
            bool alliance = Alliance(_player);
            uint32 quest = alliance ? 55981 : 59978;
            if (!_player->HasAura(OgreDisguise) &&
                _player->GetQuestObjectiveData(quest, alliance ? 390131 : 397352))
                _player->CastSpell(_player, OgreDisguise, true);
            if (_player->HasAura(OgreDisguise))
                CheckLocations(_player, quest, alliance);
        }

        _player->m_Events.AddEvent(this, Milliseconds(time) + 500ms, false);
        return false;
    }

private:
    static void CheckLocations(Player* player, uint32 quest, bool alliance)
    {
        // The objective IDs are retail. Build 70077's base AreaTrigger
        // extract does not contain their legacy client trigger records.
        if (player->GetDistance(427.0f, -2065.0f, 129.0f) < 36.0f)
            DisguiseAreaCredit(player, quest, alliance ? 390204 : 397353);
        if (player->GetDistance(590.0f, -2061.0f, 160.0f) < 26.0f)
            DisguiseAreaCredit(player, quest, alliance ? 390205 : 397354);
        if (player->GetDistance(695.0f, -1897.0f, 185.0f) < 22.0f &&
            player->GetQuestObjectiveData(quest, alliance ? 389971 : 397355))
            DisguiseAreaCredit(player, quest, alliance ? 389973 : 397356);
    }

    Player* _player;
};

void ScheduleDisguiseRoute(Player* player)
{
    if (!DisguiseActive(player))
        return;
    for (auto const& [time, event] : player->m_Events.GetEvents())
        if (dynamic_cast<DisguiseRouteEvent const*>(event))
            return;
    player->m_Events.AddEventAtOffset(new DisguiseRouteEvent(player), 500ms);
}

void FinishDeparture(Player* player)
{
    if (player->GetMapId() != Island || !player->IsAlive() ||
        player->GetDistance(713.0f, -1867.0f, 187.0f) > 30.0f)
        return;
    uint32 quest = Alliance(player) ? 55991 : 59985;
    QuestStatus status = player->GetQuestStatus(quest);
    if (status != QUEST_STATUS_INCOMPLETE && status != QUEST_STATUS_COMPLETE)
        return;

    player->KilledMonsterCredit(244389);
    if (Alliance(player))
        player->TeleportTo(DragonIsles, 3696.7f, -1883.5f, 4.2f, 5.2f);
    else
        player->TeleportTo(DragonIsles, 3877.6f, -1829.0f, 3.2f, 0.8f);
}

void ScheduleCoastTutorial(Player* player);

void TeachCoastRiding(Player* player)
{
    if (player->GetPureSkillValue(SKILL_RIDING) < ApprenticeRidingSkill)
        player->CastSpell(player, LearnApprenticeRiding, true);
}

void RestoreCoastRewards(Player* player)
{
    bool alliance = Alliance(player);
    if (player->GetQuestStatus(alliance ? 87547 : 90840) != QUEST_STATUS_REWARDED)
        return;

    TeachCoastRiding(player);

    // Characters who finished the previous version never received the mount item.
    uint32 mountSpell = alliance ? 32235 : 32243;
    CollectionMgr* collection = player->GetSession()->GetCollectionMgr();
    if (!collection->GetAccountMounts().contains(mountSpell) && !player->HasItemCount(alliance ? 25470 : 25474, 1, true))
        collection->AddMount(mountSpell, MOUNT_NEEDS_FANFARE);
}

class player_northgate_island : public PlayerScript
{
public:
    player_northgate_island() : PlayerScript("player_northgate_island") { }

    void OnTextEmote(Player* player, uint32 emote, uint32, ObjectGuid target) override
    {
        if (!DisguiseActive(player) || !player->HasAura(OgreDisguise))
            return;

        bool alliance = Alliance(player);
        uint32 quest = alliance ? 55981 : 59978;
        if (!player->GetQuestObjectiveData(quest, alliance ? 390204 : 397353))
            return;

        Creature const* creature = ObjectAccessor::GetCreature(*player, target);
        uint32 objective = 0;
        if (emote == TEXT_EMOTE_POINT && alliance && creature && creature->GetEntry() == 149899
            && player->IsWithinDistInMap(creature, 20.0f))
            objective = 389970;
        else if (player->GetQuestObjectiveData(quest, alliance ? 390205 : 397354))
        {
            if (emote == TEXT_EMOTE_WAVE && creature && creature->GetEntry() == (alliance ? 153580u : 167628u)
                && player->IsWithinDistInMap(creature, 25.0f))
                objective = alliance ? 389971 : 397355;
            else if (emote == TEXT_EMOTE_DANCE && player->GetDistance(592.0f, -2057.0f, 161.0f) < 27.0f)
                objective = alliance ? 389972 : 397357;
        }

        if (objective && !player->GetQuestObjectiveData(quest, objective))
            if (QuestObjective const* data = sObjectMgr->GetQuestObjective(objective))
                player->KillCreditCriteriaTreeObjective(*data);
    }

    void OnLogin(Player* player, bool) override
    {
        RestoreCoastRewards(player);
        RestoreDisguise(player);
    }
    void OnMapChanged(Player* player) override { RestoreDisguise(player); }
    void OnMovieComplete(Player* player, uint32 movie) override
    {
        if (movie == TempestUnleashed)
            FinishDeparture(player);
    }

private:
    static void RestoreDisguise(Player* player)
    {
        bool alliance = Alliance(player);
        if (DisguiseActive(player) && player->GetQuestObjectiveData(alliance ? 55981 : 59978, alliance ? 390131 : 397352))
            player->CastSpell(player, OgreDisguise, true);
        else if (player->GetMapId() != Island)
            player->RemoveAurasDueToSpell(OgreDisguise);

        ScheduleDisguiseRoute(player);
        ScheduleCoastTutorial(player);
    }
};

class quest_northgate_disguise : public QuestScript
{
public:
    quest_northgate_disguise() : QuestScript("quest_northgate_disguise") { }

    void OnQuestStatusChange(Player* player, Quest const*, QuestStatus, QuestStatus status) override
    {
        if (status == QUEST_STATUS_INCOMPLETE)
            ScheduleDisguiseRoute(player);
        else
            player->RemoveAurasDueToSpell(OgreDisguise);
    }
};

struct npc_northgate_ward_keeper : ScriptedAI
{
    using ScriptedAI::ScriptedAI;

    void JustDied(Unit* killer) override
    {
        Player* player = killer ? killer->GetCharmerOrOwnerPlayerOrPlayerItself() : nullptr;
        if (!player || me->GetMapId() != Island)
            return;

        uint32 item = me->GetEntry() == 153583 ? 168599 : (me->GetEntry() == 153582 ? 168600 : 168601);
        auto giveStone = [item, this](Player* recipient)
        {
            if (!recipient || !recipient->IsAtGroupRewardDistance(me))
                return;

            bool alliance = Alliance(recipient);
            uint32 quest = alliance ? 55990 : 59981;
            uint32 objective = (alliance ? 389994 : 397375) + (item - 168599);
            if (Active(recipient, quest) && !recipient->IsQuestObjectiveComplete(quest, objective))
            {
                recipient->AddItem(item, 1);
                SyncWardStones(recipient);
            }
        };

        if (Group* group = player->GetGroup())
            for (GroupReference const& member : group->GetMembers())
                giveStone(member.GetSource());
        else
            giveStone(player);
    }
};

void MarchActor(Player* player, uint32 entry, Position const& destination)
{
    if (Creature* actor = player->FindNearestCreature(entry, 32.0f))
        if (Creature* clone = actor->SummonPersonalClone(actor->GetPosition(), TEMPSUMMON_TIMED_DESPAWN, 80s, 0, 0, player))
        {
            clone->RemoveNpcFlag(UNIT_NPC_FLAG_GOSSIP | UNIT_NPC_FLAG_QUESTGIVER);
            clone->SetReactState(REACT_PASSIVE);
            clone->GetMotionMaster()->MovePoint(1, destination);
        }
}

class quest_northgate_darkmaul_march : public QuestScript
{
public:
    quest_northgate_darkmaul_march() : QuestScript("quest_northgate_darkmaul_march") { }

    void OnQuestStatusChange(Player* player, Quest const*, QuestStatus before, QuestStatus after) override
    {
        if (player->GetMapId() != Island || before != QUEST_STATUS_NONE ||
            (after != QUEST_STATUS_INCOMPLETE && after != QUEST_STATUS_COMPLETE) ||
            player->GetDistance(186.0f, -2289.0f, 82.0f) > 45.0f)
            return;

        bool alliance = Alliance(player);
        MarchActor(player, alliance ? 156807 : 167212, { 317.8f, -2172.1f, 106.1f });
        MarchActor(player, alliance ? 156886 : 167309, { 324.3f, -2176.8f, 106.3f });
    }
};

class quest_northgate_harpy_return_horde : public QuestScript
{
public:
    quest_northgate_harpy_return_horde() : QuestScript("quest_northgate_harpy_return_horde") { }

    void OnQuestStatusChange(Player* player, Quest const*, QuestStatus before, QuestStatus after) override
    {
        if (player->GetMapId() != Island || before != QUEST_STATUS_NONE ||
            (after != QUEST_STATUS_INCOMPLETE && after != QUEST_STATUS_COMPLETE) ||
            player->GetDistance(393.0f, -2441.0f, 125.0f) > 35.0f)
            return;
        MarchActor(player, 167290, { 186.0f, -2283.0f, 81.9f });
        MarchActor(player, 167291, { 188.0f, -2278.0f, 81.9f });
        MarchActor(player, 167182, { 182.0f, -2282.0f, 81.9f });
    }
};

struct npc_northgate_citadel_entrance : ScriptedAI
{
    using ScriptedAI::ScriptedAI;

    bool OnGossipHello(Player* player) override
    {
        InitGossipMenuFor(player, 0);
        player->PrepareQuestMenu(me->GetGUID());
        if (me->GetMapId() == Island && Active(player, Alliance(player) ? 55992 : 59984) && !player->GetGroup())
            AddGossipItemFor(player, GossipOptionNpc::None, NgLoc(player, "Enter Darkmaul Citadel on my own.", "Войти в цитадель Мрачной Утробы в одиночку."), GOSSIP_SENDER_MAIN, 0);
        SendGossipMenuFor(player, DEFAULT_GOSSIP_MESSAGE, me->GetGUID());
        return true;
    }

    bool OnGossipSelect(Player* player, uint32 menu, uint32 option) override
    {
        if (menu != 0 || option != 0 || me->GetMapId() != Island ||
            !Active(player, Alliance(player) ? 55992 : 59984) || player->GetGroup())
            return false;

        CloseGossipMenuFor(player);
        player->TeleportTo(WorldLocation(2236, CitadelEntrance));
        return true;
    }
};

struct npc_northgate_wild_coast_innkeeper : ScriptedAI
{
    using ScriptedAI::ScriptedAI;

    bool OnGossipHello(Player* player) override
    {
        InitGossipMenuFor(player, 0);
        if (player->GetMapId() != DragonIsles || Alliance(player))
            return true;

        AddGossipItemFor(player, GossipOptionNpc::Binder, NgLoc(player, "Make this inn my home.", "Я хочу остановиться в этой таверне."), GOSSIP_SENDER_MAIN, 0);
        SendGossipMenuFor(player, DEFAULT_GOSSIP_MESSAGE, me->GetGUID());
        return true;
    }
};

struct npc_northgate_kalecgos_travel : ScriptedAI
{
    using ScriptedAI::ScriptedAI;

    bool OnGossipHello(Player* player) override
    {
        InitGossipMenuFor(player, 0);
        if (me->GetMapId() == Island)
        {
            QuestStatus status = player->GetQuestStatus(Alliance(player) ? 55991 : 59985);
            if (status != QUEST_STATUS_INCOMPLETE && status != QUEST_STATUS_COMPLETE)
                return true;
            AddGossipItemFor(player, GossipOptionNpc::None, NgLoc(player, "Take me to the Wild Coast.", "Отправь меня на Дикое побережье."), GOSSIP_SENDER_MAIN, 0,
                NgLoc(player, "Travel to the Dragon Isles?", "Отправиться на Драконьи острова?"), 0, false);
        }
        else if (me->GetMapId() == DragonIsles)
        {
            if (me->GetEntry() != (Alliance(player) ? 238913u : 244496u))
                return true;
            player->PrepareQuestMenu(me->GetGUID());
            uint32 hearthQuest = Alliance(player) ? 87555 : 90842;
            if (player->GetQuestStatus(hearthQuest) == QUEST_STATUS_REWARDED)
                AddGossipItemFor(player, GossipOptionNpc::None, Alliance(player) ? NgLoc(player, "Take me to Stormwind.", "Отправь меня в Штормград.") : NgLoc(player, "Take me to Orgrimmar.", "Отправь меня в Оргриммар."),
                    GOSSIP_SENDER_MAIN, 1);
        }
        else
            return false;

        SendGossipMenuFor(player, DEFAULT_GOSSIP_MESSAGE, me->GetGUID());
        return true;
    }

    bool OnGossipSelect(Player* player, uint32 menu, uint32 orderIndex) override
    {
        if (menu != 0)
            return false;

        uint32 option = GetGossipActionFor(player, orderIndex);
        if (option == 0 && me->GetMapId() == Island)
        {
            QuestStatus status = player->GetQuestStatus(Alliance(player) ? 55991 : 59985);
            if (status != QUEST_STATUS_INCOMPLETE && status != QUEST_STATUS_COMPLETE)
                return false;

            CloseGossipMenuFor(player);
            if (player->GetMovie() == TempestUnleashed)
                return true;
            if (!sMovieStore.LookupEntry(TempestUnleashed))
                FinishDeparture(player);
            else
            {
                player->SendMovieStart(TempestUnleashed);
                player->m_Events.AddEventAtOffset([player]
                {
                    if (player->GetMovie() == TempestUnleashed)
                    {
                        player->SetMovie(0);
                        FinishDeparture(player);
                    }
                }, 3min);
            }
            return true;
        }

        if (option == 1 && me->GetMapId() == DragonIsles && me->GetEntry() == (Alliance(player) ? 238913u : 244496u)
            && player->GetQuestStatus(Alliance(player) ? 87555 : 90842) == QUEST_STATUS_REWARDED)
        {
            CloseGossipMenuFor(player);
            if (Alliance(player))
                player->TeleportTo(0, -8641.0f, 1331.0f, 5.2f, 0.25f);
            else
                player->TeleportTo(1, 1432.8f, -4365.4f, 25.2f, 1.7f);
            return true;
        }

        return false;
    }
};

void UpdateCoastTutorial(Player* player)
{
    if (player->GetMapId() != DragonIsles
        || player->GetQuestStatus(Alliance(player) ? 55991 : 59985) != QUEST_STATUS_REWARDED)
        return;

    if (Active(player, Alliance(player) ? 87547 : 90840) && player->GetPrimarySpecializationEntry())
        player->KilledMonsterCredit(163033);

    if (Active(player, Alliance(player) ? 87555 : 90842))
    {
        for (AuraEffect const* effect : player->GetAuraEffectsByType(SPELL_AURA_MOUNTED))
            if (sDB2Manager.GetMount(effect->GetId()))
            {
                player->KilledMonsterCredit(239009);
                break;
            }

        if (player->m_homebind.GetMapId() == DragonIsles)
        {
            Position const inn = Alliance(player) ? Position(3675.5f, -1833.0f, 2.8f) : Position(3893.0f, -1761.0f, 5.0f);
            if (player->m_homebind.GetExactDist2d(&inn) < 25.0f)
                player->KilledMonsterCredit(163160);
        }
    }
};

bool HasCoastTutorial(Player const* player)
{
    return player->GetMapId() == DragonIsles && (Alliance(player)
        ? Active(player, 87547) || Active(player, 87555)
        : Active(player, 90840) || Active(player, 90842));
}

class CoastTutorialEvent : public BasicEvent
{
public:
    explicit CoastTutorialEvent(Player* player) : _player(player) { }

    bool Execute(uint64 time, uint32) override
    {
        if (!HasCoastTutorial(_player))
            return true;

        UpdateCoastTutorial(_player);
        _player->m_Events.AddEvent(this, Milliseconds(time) + 1s, false);
        return false;
    }

private:
    Player* _player;
};

void ScheduleCoastTutorial(Player* player)
{
    if (!HasCoastTutorial(player))
        return;

    for (auto const& [time, event] : player->m_Events.GetEvents())
        if (dynamic_cast<CoastTutorialEvent const*>(event))
            return;

    player->m_Events.AddEventAtOffset(new CoastTutorialEvent(player), 1s);
}

class quest_northgate_wild_coast_tutorial : public QuestScript
{
public:
    quest_northgate_wild_coast_tutorial() : QuestScript("quest_northgate_wild_coast_tutorial") { }

    void OnQuestStatusChange(Player* player, Quest const* quest, QuestStatus, QuestStatus status) override
    {
        if (status == QUEST_STATUS_INCOMPLETE)
            ScheduleCoastTutorial(player);
        else if (status == QUEST_STATUS_REWARDED && quest->GetQuestId() == (Alliance(player) ? 87547u : 90840u))
            TeachCoastRiding(player);
    }
};
}

void AddSC_northgate_exiles_reach_progression()
{
    RegisterCreatureAI(npc_northgate_pit_escape);
    new scene_northgate_pit_escape();
    RegisterGameObjectAI(go_northgate_island_object);
    RegisterSpellScript(spell_northgate_freed_expedition_member);
    RegisterSpellScript(spell_northgate_camp_beam);
    RegisterCreatureAI(npc_northgate_disguise_mage);
    new quest_northgate_darkmaul_march();
    new quest_northgate_harpy_return_horde();
    RegisterCreatureAI(npc_northgate_citadel_entrance);
    new player_northgate_island();
    new quest_northgate_disguise();
    RegisterCreatureAI(npc_northgate_ward_keeper);
    RegisterCreatureAI(npc_northgate_kalecgos_travel);
    RegisterCreatureAI(npc_northgate_wild_coast_innkeeper);
    new quest_northgate_wild_coast_tutorial();
}
