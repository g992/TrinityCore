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


#include "darkmaul_citadel.h"
#include "InstanceScript.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "ScriptMgr.h"
#include "../northgate_exiles_reach_locale.h"
#include "TemporarySummon.h"

namespace
{
constexpr uint32 ShadowBolt = 308459;
constexpr uint32 NecroticBreath = 324787;
constexpr uint32 Ritual = 297277;
constexpr uint32 Visage = 298537;

enum FinaleActions
{
    StartDragon = 1,
    ResetRitual
};

struct boss_northgate_gorgroth : ScriptedAI
{
    explicit boss_northgate_gorgroth(Creature* creature)
        : ScriptedAI(creature), _instance(creature->GetInstanceScript()), _corpses(creature) { }

    void Reset() override
    {
        _sacrificed = false;
        _events.Reset();
        _corpses.DespawnAll();
        if (_instance->GetBossState(DATA_KALECGOS) != DONE)
        {
            me->RemoveAurasDueToSpell(Ritual);
            me->RemoveUnitFlag(UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_UNINTERACTIBLE);
            me->SetStandState(UNIT_STAND_STATE_STAND);
            me->SetReactState(REACT_AGGRESSIVE);
        }
        else
            Sacrifice();
    }

    void JustEngagedWith(Unit* victim) override
    {
        if (_instance->GetBossState(DATA_TUNK) != DONE || _instance->GetBossState(DATA_KALECGOS) == DONE)
        {
            EnterEvadeMode(EvadeReason::Other);
            return;
        }

        _instance->SetBossState(DATA_KALECGOS, IN_PROGRESS);
        _instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me);
        Talk(0);
        _events.ScheduleEvent(1, 2s);
        for (float angle : { 0.0f, 2.0944f, 4.1888f })
            if (Creature* corpse = me->SummonCreature(166262, me->GetNearPosition(6.0f, angle),
                TEMPSUMMON_TIMED_DESPAWN_OUT_OF_COMBAT, 45s))
            {
                _corpses.Summon(corpse);
                corpse->AI()->AttackStart(victim);
            }
    }

    void DamageTaken(Unit* attacker, uint32& damage, DamageEffectType, SpellInfo const*) override
    {
        if (_sacrificed || _instance->GetBossState(DATA_TUNK) != DONE)
        {
            damage = 0;
            return;
        }

        if (me->HealthBelowPctDamaged(40, damage))
        {
            Creature* kalecgos = _instance->GetCreature(DATA_KALECGOS);
            if (!kalecgos || !kalecgos->IsAlive())
            {
                damage = 0;
                return;
            }

            damage = 0;
            Talk(1);
            Sacrifice();
            kalecgos->AI()->DoAction(StartDragon);
            kalecgos->AI()->AttackStart(attacker);
        }
    }

    void DoAction(int32 action) override
    {
        if (action == ResetRitual)
            EnterEvadeMode(EvadeReason::Other);
    }

    void EnterEvadeMode(EvadeReason reason) override
    {
        if (!_sacrificed || _instance->GetBossState(DATA_KALECGOS) == FAIL)
        {
            _instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
            if (_instance->GetBossState(DATA_KALECGOS) == IN_PROGRESS)
                _instance->SetBossState(DATA_KALECGOS, FAIL);
            ScriptedAI::EnterEvadeMode(reason);
        }
    }

    void UpdateAI(uint32 diff) override
    {
        if (_sacrificed || !UpdateVictim())
            return;

        _events.Update(diff);
        if (!me->HasUnitState(UNIT_STATE_CASTING) && _events.ExecuteEvent())
        {
            DoCastVictim(ShadowBolt);
            _events.Repeat(4s, 6s);
        }
    }

private:
    void Sacrifice()
    {
        _sacrificed = true;
        _events.Reset();
        me->InterruptNonMeleeSpells(true);
        me->CombatStop();
        me->SetReactState(REACT_PASSIVE);
        me->SetUnitFlag(UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_UNINTERACTIBLE);
        me->SetStandState(UNIT_STAND_STATE_DEAD);
        me->CastSpell(me, Ritual, true);
        _instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
    }

    InstanceScript* _instance;
    SummonList _corpses;
    EventMap _events;
    bool _sacrificed = false;
};

struct npc_northgate_ritual_kalecgos : ScriptedAI
{
    explicit npc_northgate_ritual_kalecgos(Creature* creature)
        : ScriptedAI(creature), _instance(creature->GetInstanceScript()), _faction(creature->GetFaction()) { }

    void Reset() override
    {
        _events.Reset();
        _fighting = false;
        me->SetReactState(REACT_PASSIVE);
        if (_instance->GetBossState(DATA_KALECGOS) == DONE)
        {
            SetVisage();
            return;
        }

        me->SetFaction(_faction);
        me->RemoveNpcFlag(UNIT_NPC_FLAG_GOSSIP);
        me->SetUnitFlag(UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_UNINTERACTIBLE);
        me->SetStandState(UNIT_STAND_STATE_SLEEP);
    }

    void DoAction(int32 action) override
    {
        if (action != StartDragon || _fighting || _instance->GetBossState(DATA_KALECGOS) != IN_PROGRESS)
            return;

        _fighting = true;
        me->SetStandState(UNIT_STAND_STATE_STAND);
        me->RemoveUnitFlag(UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_UNINTERACTIBLE);
        me->SetFaction(14);
        me->SetReactState(REACT_AGGRESSIVE);
        DoZoneInCombat();
        _instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me);
        Talk(0);
        _events.ScheduleEvent(1, 5s);
    }

    void DamageTaken(Unit*, uint32& damage, DamageEffectType, SpellInfo const*) override
    {
        if (!_fighting)
        {
            damage = 0;
            return;
        }

        if (!me->HealthBelowPctDamaged(15, damage))
            return;

        damage = 0;
        _fighting = false;
        _events.Reset();
        me->InterruptNonMeleeSpells(true);
        me->CombatStop(true);
        _instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);

        // Encounter 2326 drives the two retail ritual criteria and LFG completion.
        _instance->SetBossState(DATA_KALECGOS, DONE);
        SetVisage();
        Talk(1);
    }

    void EnterEvadeMode(EvadeReason reason) override
    {
        if (!_fighting)
            return;

        _instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        _instance->SetBossState(DATA_KALECGOS, FAIL);
        if (Creature* gorgroth = _instance->GetCreature(DATA_GORGROTH))
            gorgroth->AI()->DoAction(ResetRitual);
        ScriptedAI::EnterEvadeMode(reason);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!_fighting || !UpdateVictim())
            return;

        _events.Update(diff);
        if (!me->HasUnitState(UNIT_STATE_CASTING) && _events.ExecuteEvent())
        {
            DoCastVictim(NecroticBreath);
            _events.Repeat(12s);
        }
    }

    bool OnGossipHello(Player* player) override
    {
        InitGossipMenuFor(player, 0);
        if (_instance->GetBossState(DATA_KALECGOS) != DONE)
            return true;

        AddGossipItemFor(player, GossipOptionNpc::None, NgLoc(player, "I'm ready to leave Darkmaul Citadel.", "Я готов покинуть цитадель Мрачной Утробы."), GOSSIP_SENDER_MAIN, 0);
        SendGossipMenuFor(player, DEFAULT_GOSSIP_MESSAGE, me->GetGUID());
        return true;
    }

    bool OnGossipSelect(Player* player, uint32 menu, uint32 option) override
    {
        if (menu != 0 || option != 0 || _instance->GetBossState(DATA_KALECGOS) != DONE)
            return false;

        bool alliance = player->GetTeamId() == TEAM_ALLIANCE;
        uint32 quest = alliance ? 55992 : 59984;
        if (player->GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE)
        {
            if (QuestObjective const* objective = sObjectMgr->GetQuestObjective(alliance ? 394065 : 397381))
                player->KillCreditCriteriaTreeObjective(*objective);
            player->KilledMonsterCredit(alliance ? 161350 : 167663);
        }

        CloseGossipMenuFor(player);
        player->TeleportTo(2175, 716.2f, -1865.7f, 187.0f, 3.6f);
        return true;
    }

private:
    void SetVisage()
    {
        me->SetReactState(REACT_PASSIVE);
        me->SetFaction(35);
        me->SetUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
        me->RemoveUnitFlag(UNIT_FLAG_UNINTERACTIBLE);
        me->SetStandState(UNIT_STAND_STATE_STAND);
        if (CreatureTemplate const* kalecgos = sObjectMgr->GetCreatureTemplate(244389))
            if (CreatureModel const* model = kalecgos->GetRandomValidModel())
                me->SetDisplayId(model->CreatureDisplayID);
        me->CastSpell(me, Visage, true);
        me->SetNpcFlag(UNIT_NPC_FLAG_GOSSIP);
    }

    InstanceScript* _instance;
    uint32 _faction;
    EventMap _events;
    bool _fighting = false;
};
}

void AddSC_boss_northgate_gorgroth()
{
    RegisterDarkmaulCitadelCreatureAI(boss_northgate_gorgroth);
    RegisterDarkmaulCitadelCreatureAI(npc_northgate_ritual_kalecgos);
}