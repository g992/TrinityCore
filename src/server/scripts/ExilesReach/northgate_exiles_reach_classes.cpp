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
#include "CreatureAI.h"
#include "GameObject.h"
#include "GameObjectAI.h"
#include "Item.h"
#include "MotionMaster.h"
#include "Map.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Pet.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "SpawnData.h"
#include "Spell.h"
#include "SpellHistory.h"
#include "SpellInfo.h"
#include "TemporarySummon.h"
#include "WorldSession.h"

namespace
{
constexpr uint32 Island = 2175;
constexpr uint32 FreezingTrapOverride = 321163;
constexpr uint32 Meditation = 115288;
constexpr uint32 DivineShield = 642;
constexpr uint32 Resurrection = 2006;
constexpr uint32 Polymorph = 118;
constexpr uint32 TouchOfDeath = 322109;
constexpr uint32 PlainsDoe = 165727;

uint32 Side(Player const* player, uint32 alliance, uint32 horde)
{
    return player->GetTeamId() == TEAM_ALLIANCE ? alliance : horde;
}

bool Active(Player const* player, uint32 quest)
{
    return player->GetMapId() == Island && player->GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE;
}

bool Progress(Player const* player, uint32 quest, uint32 objective)
{
    return player->GetQuestObjectiveData(quest, objective) != 0;
}

void CriteriaCredit(Player* player, uint32 id)
{
    if (QuestObjective const* objective = sObjectMgr->GetQuestObjective(id))
        player->KillCreditCriteriaTreeObjective(*objective);
}

Creature* OwnedActor(Player* player, uint32 entry)
{
    std::list<Creature*> actors;
    player->GetCreatureListWithEntryInGrid(actors, entry, 60.0f);
    for (Creature* actor : actors)
        if (actor->GetPrivateObjectOwner() == player->GetGUID())
            return actor;
    return nullptr;
}

// The same breeds appear on the faction ships. Use a native tameable
// Plains Doe when a race has no ship animal or the template cannot be tamed.
uint32 PracticePetEntry(Player const* player)
{
    uint32 entry = 0;
    switch (player->GetRace())
    {
        case RACE_HUMAN: entry = 167345; break;
        case RACE_DWARF: entry = 167375; break;
        case RACE_NIGHTELF: entry = 167347; break;
        case RACE_GNOME: entry = 167337; break;
        case RACE_DRAENEI: entry = 167342; break;
        case RACE_WORGEN: entry = 167352; break;
        case RACE_ORC: entry = 167346; break;
        case RACE_BLOODELF: entry = 167343; break;
        case RACE_GOBLIN: entry = 167344; break;
        case RACE_TAUREN: entry = 167349; break;
        case RACE_TROLL: entry = 167350; break;
        case RACE_UNDEAD_PLAYER: entry = 167351; break;
        case RACE_PANDAREN_ALLIANCE:
        case RACE_PANDAREN_HORDE: entry = 167348; break;
        default: break;
    }

    if (CreatureTemplate const* animal = sObjectMgr->GetCreatureTemplate(entry))
        if (animal->IsTameable(player->CanTameExoticPets(), animal->GetDifficulty(DIFFICULTY_NONE)))
            return entry;
    return PlainsDoe;
}

void CallActor(Player* player, Creature* trainer, uint32 entry)
{
    if (!OwnedActor(player, entry))
        player->SummonCreature(entry, trainer->GetNearPosition(4.0f, 0.0f), TEMPSUMMON_TIMED_DESPAWN, 3min, 0, 0, player->GetGUID());
}

void CallVoidwalker(Player* player)
{
    uint32 tutor = Side(player, 163246, 167481);
    if (OwnedActor(player, tutor) || player->SummonCreature(tutor, player->GetNearPosition(3.0f, 0.0f),
        TEMPSUMMON_TIMED_DESPAWN, 3min, 0, 0, player->GetGUID()))
        player->KilledMonsterCredit(Side(player, 163218, 167482));
}

struct LessonGossip
{
    uint32 Entry;
    uint32 Quest;
    uint32 Objective;
    char const* Option;
    char const* OptionRu;
};

constexpr LessonGossip Lessons[] =
{
    { 164907, 59350, 396388, "Show me how to commune with the Druid Stone.", "Покажи, как общаться с камнем друидов." },
    { 167473, 59951, 397298, "Show me how to commune with the Druid Stone.", "Покажи, как общаться с камнем друидов." },
    { 156886, 59355, 396411, "May I have an ice mote for my trap?", "Можно мне частицу льда для ловушки?" },
    { 167309, 59952, 397302, "May I have an ice mote for my trap?", "Можно мне частицу льда для ловушки?" },
    { 156886, 59354, 396405, "I'm ready to practice Polymorph.", "Я готов попрактиковаться в превращении." },
    { 167309, 59955, 397312, "I'm ready to practice Polymorph.", "Я готов попрактиковаться в превращении." },
    { 164835, 59347, 396372, "I'm ready to meditate.", "Я готов медитировать." },
    { 167308, 59956, 397314, "I'm ready to meditate.", "Я готов медитировать." },
    { 164835, 59349, 396379, "I'm ready to spar.", "Я готов к спаррингу." },
    { 167537, 59957, 397316, "I'm ready to spar.", "Я готов к спаррингу." },
    { 162998, 58923, 395132, "What happened here?", "Что здесь произошло?" },
    { 167179, 59958, 397318, "What happened here?", "Что здесь произошло?" },
    { 162998, 58946, 395180, "Can you restore my Divine Shield?", "Можешь восстановить мой Божественный щит?" },
    { 167179, 60174, 397770, "Can you restore my Divine Shield?", "Можешь восстановить мой Божественный щит?" },
    { 163108, 58953, 395197, "What happened to these recruits?", "Что случилось с этими новобранцами?" },
    { 167188, 59961, 397321, "What happened to these recruits?", "Что случилось с этими новобранцами?" },
    { 163024, 58917, 395113, "What happened to you?", "Что с тобой случилось?" },
    { 167586, 59967, 397326, "What happened to you?", "Что с тобой случилось?" },
    { 163209, 58962, 395230, "Investigate the fallen warlock.", "Осмотреть павшего чернокнижника." },
    { 167478, 59970, 397341, "Investigate the fallen warlock.", "Осмотреть павшего чернокнижника." },
    { 162943, 58915, 395100, "I'm ready for your final duel.", "Я готов к последнему поединку." },
    { 162943, 59972, 397345, "I'm ready for your final duel.", "Я готов к последнему поединку." },
    { 161666, 60168, 397753, "Let's practice taming and talk about the stables.", "Давай потренируемся в приручении и поговорим о стойлах." },
    { 167215, 60162, 397734, "Let's practice taming and talk about the stables.", "Давай потренируемся в приручении и поговорим о стойлах." }
};

struct npc_northgate_class_lesson : ScriptedAI
{
    using ScriptedAI::ScriptedAI;

    bool CanUse(Player const* player, LessonGossip const& lesson) const
    {
        if (lesson.Entry != me->GetEntry() || player->GetMapId() != Island)
            return false;

        if ((lesson.Quest == 58962 || lesson.Quest == 59970) && player->GetQuestStatus(lesson.Quest) == QUEST_STATUS_COMPLETE)
            return true;
        if (!Active(player, lesson.Quest))
            return false;

        // Divine Shield can be reset during practice or after destroying the altar.
        if (lesson.Quest == 58946 || lesson.Quest == 60174)
            return true;

        return !player->IsQuestObjectiveComplete(lesson.Quest, lesson.Objective);
    }

    bool OnGossipHello(Player* player) override
    {
        InitGossipMenuFor(player, 0);
        player->PrepareQuestMenu(me->GetGUID());
        for (uint32 index = 0; index < std::size(Lessons); ++index)
            if (CanUse(player, Lessons[index]))
            {
                LessonGossip const& lesson = Lessons[index];
                char const* text = player->GetQuestStatus(lesson.Quest) == QUEST_STATUS_COMPLETE
                    ? NgLoc(player, "Call back the Voidwalker.", "Призвать демона Бездны обратно.") : NgLoc(player, lesson.Option, lesson.OptionRu);
                AddGossipItemFor(player, GossipOptionNpc::None, text, GOSSIP_SENDER_MAIN, index);
            }
        SendGossipMenuFor(player, DEFAULT_GOSSIP_MESSAGE, me->GetGUID());
        return true;
    }

    bool OnGossipSelect(Player* player, uint32, uint32 orderIndex) override
    {
        uint32 action = player->PlayerTalkClass->GetGossipOptionAction(orderIndex);
        if (action >= std::size(Lessons) || !CanUse(player, Lessons[action]))
            return false;

        uint32 quest = Lessons[action].Quest;
        CloseGossipMenuFor(player);
        switch (quest)
        {
            case 59350:
            case 59951:
                if (player->GetDistance(323.0f, -2052.0f, 113.0f) < 14.0f)
                    player->KilledMonsterCredit(174832);
                break;
            case 59355:
            case 59952:
                player->CastSpell(player, 321160, true);
                break;
            case 59354:
            case 59955:
                player->KilledMonsterCredit(me->GetEntry());
                CallActor(player, me, Side(player, 156801, 167216));
                break;
            case 59347:
            case 59956:
                player->SetStandState(UNIT_STAND_STATE_SIT);
                me->HandleEmoteCommand(EMOTE_ONESHOT_BOW);
                player->m_Events.AddEventAtOffset([player, quest, map = me->GetMapId(), origin = me->GetPosition()]
                {
                    if (Active(player, quest) && player->GetMapId() == map &&
                        player->GetStandState() == UNIT_STAND_STATE_SIT && player->GetExactDist(&origin) < 12.0f)
                    {
                        player->KilledMonsterCredit(164835);
                        player->SetStandState(UNIT_STAND_STATE_STAND);
                    }
                }, 3s);
                break;
            case 59349:
            case 59957:
                CallActor(player, me, 164865);
                break;
            case 58917:
            case 59967:
                // The turn-in NPCs are separate entries from the quest's talk credit.
                if (QuestObjective const* objective = sObjectMgr->GetQuestObjective(Lessons[action].Objective))
                    player->KilledMonsterCredit(objective->ObjectID, me->GetGUID());
                break;
            case 58946:
            case 60174:
                player->GetSpellHistory()->ResetCooldown(DivineShield, true);
                if (player->IsQuestObjectiveComplete(quest, Side(player, 395177, 397769)))
                    player->KilledMonsterCredit(me->GetEntry());
                break;
            case 58915:
            case 59972:
                CallActor(player, me, 162947);
                break;
            case 58962:
            case 59970:
                if (player->GetQuestStatus(quest) == QUEST_STATUS_COMPLETE)
                    CallVoidwalker(player);
                else
                    player->KilledMonsterCredit(me->GetEntry());
                break;
            case 60168:
            case 60162:
                if (Progress(player, quest, Side(player, 397752, 397733)))
                {
                    player->KilledMonsterCredit(me->GetEntry());
                    player->SetStableMaster(me->GetGUID());
                }
                else if (!player->GetPet() && Progress(player, quest, Side(player, 397751, 397732)))
                    CallActor(player, me, PracticePetEntry(player));
                else
                    player->GetSession()->SendNotification(NgLoc(player, "Dismiss your pet before calling the practice animal.", "Отпустите питомца, прежде чем звать тренировочного зверя."));
                break;
            default:
                player->KilledMonsterCredit(me->GetEntry());
                break;
        }

        return true;
    }

    void IsSummonedBy(WorldObject* summoner) override
    {
        if (Player* owner = summoner->ToPlayer())
            if (me->GetEntry() == 156801 || me->GetEntry() == 167216)
                if (Active(owner, Side(owner, 59354, 59955)))
                {
                    me->RemoveNpcFlag(UNIT_NPC_FLAG_GOSSIP | UNIT_NPC_FLAG_QUESTGIVER);
                    me->SetFaction(14);
                    me->SetReactState(REACT_PASSIVE);
                }
    }

    void DamageTaken(Unit*, uint32& damage, DamageEffectType, SpellInfo const*) override
    {
        if (me->IsPrivateObject() && (me->GetEntry() == 156801 || me->GetEntry() == 167216))
            damage = 0;
    }

    void SpellHit(WorldObject* caster, SpellInfo const* info) override
    {
        if (Player* player = caster->ToPlayer())
        {
            if (me->GetPrivateObjectOwner() == player->GetGUID() && Active(player, Side(player, 59354, 59955))
                && (me->GetEntry() == 156801 || me->GetEntry() == 167216)
                && info->GetFirstRankSpell()->Id == Polymorph)
            {
                player->KilledMonsterCredit(164974);
                me->DespawnOrUnsummon(4s);
            }
        }
    }
};

struct npc_northgate_class_duel : ScriptedAI
{
    using ScriptedAI::ScriptedAI;

    void IsSummonedBy(WorldObject* summoner) override
    {
        if (Player* player = summoner->ToPlayer())
        {
            _owner = player->GetGUID();
            me->SetFaction(14);
            me->SetReactState(REACT_AGGRESSIVE);
            AttackStart(player);
        }
    }

    void DamageTaken(Unit* attacker, uint32& damage, DamageEffectType, SpellInfo const* spell) override
    {
        Player* player = attacker->ToPlayer();
        bool monk = me->GetEntry() == 164865;
        if (!player || player->GetGUID() != _owner || !Active(player, monk ? Side(player, 59349, 59957) : Side(player, 58915, 59972)))
        {
            damage = 0;
            return;
        }

        uint32 floor = std::max(1u, uint32(me->CountPctFromMaxHealth(12)));
        if (spell && me->HealthBelowPct(21))
        {
            uint32 rank = spell->GetFirstRankSpell()->Id;
            if ((monk && (rank == TouchOfDeath || rank == 115080)) ||
                (!monk && (rank == 280849 || rank == 163558 || rank == 260798 || rank == 163201 || rank == 281000)))
            {
                damage = 0;
                player->KilledMonsterCredit(monk ? 164865 : 174978);
                me->CombatStop();
                me->SetFaction(35);
                me->DespawnOrUnsummon(1s);
                return;
            }
        }
        damage = std::min<uint32>(damage, me->GetHealth() > floor ? uint32(me->GetHealth() - floor) : 0);
    }

    void DamageDealt(Unit* victim, uint32& damage, DamageEffectType) override
    {
        if (victim->GetGUID() == _owner && victim->HealthBelowPctDamaged(25, damage))
        {
            damage = 0;
            me->CombatStop();
            me->DespawnOrUnsummon();
        }
    }

private:
    ObjectGuid _owner;
};

struct npc_northgate_class_recruit : ScriptedAI
{
    using ScriptedAI::ScriptedAI;

    void InitializeAI() override
    {
        ScriptedAI::InitializeAI();
        me->SetReactState(REACT_PASSIVE);
        if (me->IsSummon())
            return;
        me->SetStandState(UNIT_STAND_STATE_DEAD);
        me->SetCorpseDelay(7 * DAY, true);
        me->setDeathState(JUST_DIED);
        // These bodies are static quest targets. Don't let a corpse respawn
        // record suppress them when the grid or worldserver reloads.
        me->GetMap()->RemoveRespawnTime(SPAWN_TYPE_CREATURE, me->GetSpawnId(), nullptr, true);
        me->SetRespawnTime(0);
        me->SetHealth(0);
    }
};

struct npc_northgate_ghost_wolf : ScriptedAI
{
    using ScriptedAI::ScriptedAI;

    bool OnGossipHello(Player* player) override
    {
        SpawnMetadata const* meta = sObjectMgr->GetSpawnMetadata(SPAWN_TYPE_CREATURE, me->GetSpawnId());
        if (Active(player, 59002) && player->IsQuestObjectiveComplete(59002, 395317)
            && meta && meta->spawnTrackingData
            && player->GetSpawnTrackingStateByObjective(meta->spawnTrackingData->SpawnTrackingId, 395318) == SpawnTrackingState::Active)
            player->KilledMonsterCredit(163338, me->GetGUID());
        return true;
    }
};

void GrantLessonItem(Player* player, uint32 quest, uint32 objective, uint32 item, GameObject* object)
{
    if (!Active(player, quest) || player->IsQuestObjectiveComplete(quest, objective))
        return;
    int32 progress = player->GetQuestObjectiveData(quest, objective);
    bool stored = player->AddItem(item, 1);
    if (stored || player->GetQuestObjectiveData(quest, objective) > progress)
        object->DespawnForPlayer(player, 45s);
}

struct go_northgate_class_lesson : GameObjectAI
{
    using GameObjectAI::GameObjectAI;

    bool OnGossipHello(Player* player) override
    {
        if (me->GetMapId() != Island)
            return false;

        switch (me->GetEntry())
        {
            case 346113:
                if (Active(player, Side(player, 59350, 59951)))
                    player->KilledMonsterCredit(174832);
                break;
            case 325908:
                GrantLessonItem(player, Side(player, 59352, 59954), Side(player, 396396, 397308), Side(player, 175975, 178229), me);
                break;
            case 351427:
                GrantLessonItem(player, Side(player, 59355, 59952), Side(player, 396412, 397303), 175981, me);
                break;
            case 346277:
                GrantLessonItem(player, Side(player, 59355, 59952), Side(player, 396413, 397304), 175980, me);
                break;
            case 325914:
                GrantLessonItem(player, Side(player, 58917, 59967), Side(player, 395148, 397327), 174916, me);
                break;
            case 342366:
                GrantLessonItem(player, 59002, 395312, 174968, me);
                break;
            case 342365:
                if (Active(player, 59002) && player->IsQuestObjectiveComplete(59002, 395312))
                    player->KillCreditGO(342365, me->GetGUID());
                break;
            case 342068:
            case 351423:
                if (player->HasAura(DivineShield))
                {
                    if (me->GetEntry() == 342068 && Active(player, 58946))
                        player->KilledMonsterCredit(174956);
                    else if (me->GetEntry() == 351423 && Active(player, 60174))
                        player->KillCreditGO(351423, me->GetGUID());
                }
                break;
            case 350998:
                GrantLessonItem(player, Side(player, 58962, 59970), Side(player, 395234, 397342), 174947, me);
                break;
            default:
                return false;
        }
        return true;
    }
};

void UpgradeShamanQuest(Player* player)
{
    constexpr uint32 OldQuest = 59969;
    constexpr uint32 SharedQuest = 59002;
    QuestStatus status = player->GetQuestStatus(OldQuest);
    if (status != QUEST_STATUS_INCOMPLETE && status != QUEST_STATUS_COMPLETE)
        return;

    Quest const* quest = sObjectMgr->GetQuestTemplate(SharedQuest);
    if (!quest || !player->CanTakeQuest(quest, false))
        return;

    // The old quest stored its blossoms, campfire and wolf counters in the quest log.
    int32 blossoms = player->GetQuestObjectiveData(OldQuest, 397335);
    int32 campfire = player->GetQuestObjectiveData(OldQuest, 397336);
    int32 wolves = player->GetQuestObjectiveData(OldQuest, 397337);
    player->RemoveActiveQuest(OldQuest);
    player->AddQuest(quest, nullptr);
    for (QuestObjective const& objective : quest->GetObjectives())
    {
        switch (objective.ID)
        {
            case 395312: player->SetQuestObjectiveData(objective, blossoms); break;
            case 395317: player->SetQuestObjectiveData(objective, campfire); break;
            case 395318: player->SetQuestObjectiveData(objective, wolves); break;
        }
    }
    if (player->CanCompleteQuest(SharedQuest))
        player->CompleteQuest(SharedQuest);
}

class player_northgate_class_lessons : public PlayerScript
{
public:
    player_northgate_class_lessons() : PlayerScript("player_northgate_class_lessons") { }

    void OnLogin(Player* player, bool) override
    {
        UpgradeShamanQuest(player);
        UpdateTrapOverride(player);
    }
    void OnMapChanged(Player* player) override { UpdateTrapOverride(player); }

    static void UpdateTrapOverride(Player* player)
    {
        if (Active(player, Side(player, 59356, 59953)))
        {
            if (!player->HasAura(FreezingTrapOverride))
                player->CastSpell(player, FreezingTrapOverride, true);
        }
        else
            player->RemoveAurasDueToSpell(FreezingTrapOverride);
    }

    void OnSpellCast(Player* player, Spell* spell, bool) override
    {
        if (player->GetMapId() != Island)
            return;
        uint32 rank = spell->GetSpellInfo()->GetFirstRankSpell()->Id;
        if (rank == Resurrection)
            if (Creature* recruit = spell->m_targets.GetUnitTarget() ? spell->m_targets.GetUnitTarget()->ToCreature() : nullptr)
            {
                uint32 quest = Side(player, 58960, 59965);
                uint32 entry = Side(player, 163137, 167592);
                uint32 objective = Side(player, 395224, 397323);
                if (Active(player, quest) && recruit->GetEntry() == entry &&
                    player->IsWithinDistInMap(recruit, 40.0f))
                    if (SpawnMetadata const* meta = sObjectMgr->GetSpawnMetadata(SPAWN_TYPE_CREATURE, recruit->GetSpawnId());
                        meta && meta->spawnTrackingData && player->GetSpawnTrackingStateByObjective(meta->spawnTrackingData->SpawnTrackingId, objective) == SpawnTrackingState::Active)
                    {
                        player->KilledMonsterCredit(entry, recruit->GetGUID());
                        if (Creature* survivor = player->SummonCreature(entry, recruit->GetPosition(),
                            TEMPSUMMON_TIMED_DESPAWN, 6s, 0, 0, player->GetGUID()))
                            survivor->GetMotionMaster()->MovePoint(1, survivor->GetNearPosition(4.0f, 0.0f));
                    }
            }

        uint32 tameQuest = Side(player, 60168, 60162);
        if (Active(player, tameQuest) && spell->GetSpellInfo()->HasEffect(SPELL_EFFECT_TAMECREATURE))
            if (Creature* animal = spell->m_targets.GetUnitTarget() ? spell->m_targets.GetUnitTarget()->ToCreature() : nullptr)
                if (animal->GetPrivateObjectOwner() == player->GetGUID() && animal->ToTempSummon() &&
                    animal->GetEntry() == PracticePetEntry(player))
                {
                    ObjectGuid guid = animal->GetGUID();
                    uint32 entry = animal->GetEntry();
                    player->m_Events.AddEventAtOffset([player, guid, entry, tameQuest]
                    {
                        if (Active(player, tameQuest) && player->GetPet() && player->GetPet()->GetEntry() == entry &&
                            !ObjectAccessor::GetCreature(*player, guid))
                            CriteriaCredit(player, Side(player, 397752, 397733));
                    }, 1s);
                }

        if (spell->m_castItemEntry == 174947 && Active(player, Side(player, 58962, 59970)))
        {
            uint32 quest = Side(player, 58962, 59970);
            player->m_Events.AddEventAtOffset([player, quest]
            {
                if (!Active(player, quest))
                    return;
                CallVoidwalker(player);
            }, 250ms);
        }
    }
};

class quest_northgate_hunting_stalker : public QuestScript
{
public:
    quest_northgate_hunting_stalker() : QuestScript("quest_northgate_hunting_stalker") { }
    void OnQuestStatusChange(Player* player, Quest const*, QuestStatus, QuestStatus) override
    {
        player_northgate_class_lessons::UpdateTrapOverride(player);
    }
};

struct npc_northgate_freezing_trap : ScriptedAI
{
    using ScriptedAI::ScriptedAI;
    void IsSummonedBy(WorldObject* summoner) override
    {
        Player* player = summoner->ToPlayer();
        if (!player || !Active(player, Side(player, 59356, 59953)))
            return;

        _owner = player->GetGUID();
        me->SetReactState(REACT_PASSIVE);
        me->DespawnOrUnsummon(55s);
        _events.ScheduleEvent(1, 3s);
    }

    void UpdateAI(uint32 diff) override
    {
        Player* player = ObjectAccessor::GetPlayer(*me, _owner);
        if (!player || !Active(player, Side(player, 59356, 59953)) ||
            me->GetDistance(222.0f, -2293.0f, 81.0f) > 75.0f)
            return;

        _events.Update(diff);
        if (!_events.ExecuteEvent() || OwnedActor(player, 164990))
            return;

        Position spawn = me->GetFirstCollisionPosition(25.0f, 0.0f);
        if (Creature* stalker = player->SummonCreature(164990, spawn, TEMPSUMMON_TIMED_DESPAWN, 45s, 0, 321176, player->GetGUID()))
        {
            if (CreatureTemplate const* pet = sObjectMgr->GetCreatureTemplate(PracticePetEntry(player)))
                if (CreatureModel const* model = pet->GetRandomValidModel())
                    stalker->SetDisplayId(model->CreatureDisplayID);
            stalker->AI()->SetGUID(me->GetGUID(), 0);
            stalker->GetMotionMaster()->MovePoint(1, me->GetPosition(), true, {}, 3.25f);
        }
    }

private:
    ObjectGuid _owner;
    EventMap _events;
};

struct npc_northgate_stalking_prowler : ScriptedAI
{
    using ScriptedAI::ScriptedAI;

    void SetGUID(ObjectGuid const& guid, int32) override { _trap = guid; }
    void MovementInform(uint32 type, uint32 id) override
    {
        if (type != POINT_MOTION_TYPE || id != 1)
            return;
        Player* owner = ObjectAccessor::GetPlayer(*me, me->GetPrivateObjectOwner());
        Creature* trap = ObjectAccessor::GetCreature(*me, _trap);
        if (owner && owner->IsAlive() && Active(owner, Side(owner, 59356, 59953)) && trap && me->GetExactDist(trap) < 2.0f)
        {
            me->CastSpell(me, 321177, true);
            owner->KilledMonsterCredit(164990);
            trap->DespawnOrUnsummon(3s);
            me->DespawnOrUnsummon(7s);
        }
    }

private:
    ObjectGuid _trap;
};
}

void AddSC_northgate_exiles_reach_classes()
{
    RegisterCreatureAI(npc_northgate_class_lesson);
    RegisterCreatureAI(npc_northgate_class_duel);
    RegisterCreatureAI(npc_northgate_class_recruit);
    RegisterCreatureAI(npc_northgate_ghost_wolf);
    RegisterCreatureAI(npc_northgate_freezing_trap);
    RegisterCreatureAI(npc_northgate_stalking_prowler);
    RegisterGameObjectAI(go_northgate_class_lesson);
    new player_northgate_class_lessons();
    new quest_northgate_hunting_stalker();
}
