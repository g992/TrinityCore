/*
 * NorthgateAssist - Role-specific combat strategies (Tank, Healer, DPS)
 */

#include "AssistStrategies.h"
#include "AssistBotAI.h"
#include "AssistSquad.h"
#include "AssistTactics.h"
#include "Creature.h"
#include "Player.h"
#include "ThreatManager.h"
#include <algorithm>

namespace NorthgateAssist::Strategies
{
    void ExecuteTankStrategy(AssistBotAI& bot, AssistSquad& squad, Player* owner, std::vector<Unit*> const& enemies)
    {
        Creature* me = bot.GetBot();
        if (!me || enemies.empty())
            return;

        AssistMember const* selfMember = squad.FindMember(me->GetGUID());
        bool isMainTank = !selfMember || selfMember->isMainTank;

        // 1. Defensive cooldowns if HP drops
        float selfHp = me->GetHealthPct();
        if (AssistSpellDef const* defSpell = bot.FindReadySpell(AssistSpellKind::Defensive, selfHp))
        {
            if (bot.CastAssistSpell(*defSpell, me, &squad))
                return;
        }

        // 2. Aggro rescue: taunt any enemy hitting a non-tank ally (owner, healer, DPS)
        if (AssistSpellDef const* taunt = bot.FindReadySpell(AssistSpellKind::Taunt))
        {
            for (Unit* enemy : enemies)
            {
                if (!enemy || !enemy->IsAlive())
                    continue;

                Unit* victim = enemy->GetVictim();
                if (!victim || victim == me)
                    continue;

                // In Raid mode, don't steal from the other tank unless they are dead
                AssistMember const* victimMember = squad.FindMember(victim->GetGUID());
                bool victimIsTank = victimMember && victimMember->role == AssistRole::Tank;
                if (!victimIsTank && me->IsWithinDistInMap(enemy, taunt->maxRange))
                {
                    if (bot.CastAssistSpell(*taunt, enemy, &squad))
                        return;
                }
            }
        }

        // 3. Interrupt dangerous casts
        if (AssistSpellDef const* kick = bot.FindReadySpell(AssistSpellKind::Interrupt))
        {
            if (Unit* caster = Tactics::FindInterruptibleTarget(me, enemies, kick->maxRange))
            {
                if (bot.CastAssistSpell(*kick, caster, &squad))
                    return;
            }
        }

        // 4. Target selection: Off-tank prioritizes adds (non-boss) if available; Main-tank holds primary target
        Unit* target = nullptr;
        if (!isMainTank && enemies.size() > 1)
        {
            for (Unit* enemy : enemies)
            {
                if (enemy->GetVictim() && enemy->GetVictim() != me)
                {
                    AssistMember const* vMem = squad.FindMember(enemy->GetVictim()->GetGUID());
                    if (!vMem || !vMem->isMainTank)
                    {
                        target = enemy;
                        break;
                    }
                }
            }
        }
        if (!target)
            target = squad.GetPriorityTarget(owner, me);
        if (!target)
            return;

        me->Attack(target, true);
        Tactics::UpdateCombatPositioning(me, target, bot.GetProfile(), bot.GetFormationSlot());

        // Ensure steady baseline threat on our target
        if (target->CanHaveThreatList())
            target->GetThreatManager().AddThreat(me, static_cast<float>(bot.ComputeBasePower()) * 0.35f);

        // 5. AoE threat if 2+ enemies near us, else single-target rotation
        uint32 nearbyCount = Tactics::CountEnemiesNear(me, enemies, 8.0f);
        if (nearbyCount >= 2)
        {
            if (AssistSpellDef const* aoe = bot.FindReadySpell(AssistSpellKind::DamageAoe, 100.0f, nearbyCount))
            {
                if (bot.CastAssistSpell(*aoe, target, &squad))
                    return;
            }
        }

        if (AssistSpellDef const* st = bot.FindReadySpell(AssistSpellKind::DamageSingle, target->GetHealthPct()))
            bot.CastAssistSpell(*st, target, &squad);
    }

    void ExecuteHealerStrategy(AssistBotAI& bot, AssistSquad& squad, Player* owner, std::vector<Unit*> const& allies, std::vector<Unit*> const& enemies)
    {
        Creature* me = bot.GetBot();
        if (!me)
            return;

        squad.PruneExpiredHeals();

        // 0. Out-of-combat resurrection & buffs
        if (enemies.empty())
        {
            if (AssistSpellDef const* res = bot.FindReadySpell(AssistSpellKind::Resurrect))
            {
                for (Unit* ally : allies)
                {
                    if (ally && !ally->IsAlive() && me->IsWithinDistInMap(ally, res->maxRange))
                    {
                        if (bot.CastAssistSpell(*res, ally, &squad))
                            return;
                    }
                }
            }

            if (AssistSpellDef const* buff = bot.FindReadySpell(AssistSpellKind::Buff))
            {
                if (owner && owner->IsAlive() && !owner->HasAura(buff->spellId) && me->IsWithinDistInMap(owner, buff->maxRange))
                {
                    if (bot.CastAssistSpell(*buff, owner, &squad))
                        return;
                }
            }
        }

        AssistMember const* selfMember = squad.FindMember(me->GetGUID());
        bool preferTank = selfMember && selfMember->isTankHealer && squad.GetMode() == AssistMode::Raid;

        // Evaluate effective HP (actual HP + incoming heals from other healers)
        Unit* lowestAlly = nullptr;
        float lowestEffPct = 100.0f;
        uint32 injuredCount = 0;

        for (Unit* ally : allies)
        {
            if (!ally || !ally->IsAlive() || !me->IsWithinDistInMap(ally, 40.0f))
                continue;

            uint32 maxHp = std::max<uint32>(1, ally->GetMaxHealth());
            uint32 incHeal = squad.GetIncomingHeal(ally->GetGUID(), me->GetGUID());
            float effPct = std::min(100.0f, (static_cast<float>(ally->GetHealth() + incHeal) * 100.0f) / static_cast<float>(maxHp));

            // Slight priority bias for owner and tanks
            float scorePct = effPct;
            if (ally == owner)
                scorePct -= 5.0f;
            else if (AssistMember const* m = squad.FindMember(ally->GetGUID()))
            {
                if (m->role == AssistRole::Tank)
                    scorePct -= preferTank ? 12.0f : 6.0f;
            }

            if (effPct < 80.0f)
                ++injuredCount;

            if (scorePct < lowestEffPct)
            {
                lowestEffPct = scorePct;
                lowestAlly = ally;
            }
        }

        // 1. Emergency heal (< 40%)
        if (lowestAlly && lowestAlly->GetHealthPct() < 40.0f)
        {
            if (AssistSpellDef const* emerg = bot.FindReadySpell(AssistSpellKind::HealEmergency, lowestAlly->GetHealthPct()))
            {
                if (bot.CastAssistSpell(*emerg, lowestAlly, &squad))
                    return;
            }
        }

        // 2. Dispel harmful magic/disease/poison/curse
        if (AssistSpellDef const* dispel = bot.FindReadySpell(AssistSpellKind::Dispel))
        {
            if (Unit* dispTarget = Tactics::FindDispellableAlly(me, allies, dispel->maxRange))
            {
                if (bot.CastAssistSpell(*dispel, dispTarget, &squad))
                    return;
            }
        }

        // 3. AoE heal if 3+ allies are injured
        if (injuredCount >= 3 && lowestAlly)
        {
            if (AssistSpellDef const* aoeHeal = bot.FindReadySpell(AssistSpellKind::HealAoe, 80.0f, injuredCount))
            {
                if (bot.CastAssistSpell(*aoeHeal, lowestAlly, &squad))
                    return;
            }
        }

        // 4. Direct heal (< 85%)
        if (lowestAlly && lowestAlly->GetHealthPct() < 85.0f)
        {
            if (AssistSpellDef const* direct = bot.FindReadySpell(AssistSpellKind::HealDirect, lowestAlly->GetHealthPct()))
            {
                if (bot.CastAssistSpell(*direct, lowestAlly, &squad))
                    return;
            }
        }

        // 5. HoT maintenance on owner or injured ally (< 95%)
        if (lowestAlly && lowestAlly->GetHealthPct() < 95.0f)
        {
            if (AssistSpellDef const* hot = bot.FindReadySpell(AssistSpellKind::HealHot, lowestAlly->GetHealthPct()))
            {
                if (!lowestAlly->HasAura(hot->spellId) && bot.CastAssistSpell(*hot, lowestAlly, &squad))
                    return;
            }
        }

        // 6. Idle combat GCD -> assist with light DPS & maintain safe ranged position
        if (!enemies.empty())
        {
            if (Unit* target = squad.GetPriorityTarget(owner, me))
            {
                Tactics::UpdateCombatPositioning(me, target, bot.GetProfile(), bot.GetFormationSlot());
                if (AssistSpellDef const* nuke = bot.FindReadySpell(AssistSpellKind::DamageSingle, target->GetHealthPct()))
                    bot.CastAssistSpell(*nuke, target, &squad);
            }
        }
    }

    void ExecuteDpsStrategy(AssistBotAI& bot, AssistSquad& squad, Player* owner, std::vector<Unit*> const& enemies)
    {
        Creature* me = bot.GetBot();
        if (!me || enemies.empty())
            return;

        // 1. Self defensive if low HP
        if (AssistSpellDef const* defSpell = bot.FindReadySpell(AssistSpellKind::Defensive, me->GetHealthPct()))
        {
            if (bot.CastAssistSpell(*defSpell, me, &squad))
                return;
        }

        // 2. Interrupt priority casts
        if (AssistSpellDef const* kick = bot.FindReadySpell(AssistSpellKind::Interrupt))
        {
            if (Unit* caster = Tactics::FindInterruptibleTarget(me, enemies, kick->maxRange))
            {
                if (bot.CastAssistSpell(*kick, caster, &squad))
                    return;
            }
        }

        // 3. Pick priority target & position properly
        Unit* target = squad.GetPriorityTarget(owner, me);
        if (!target)
            return;

        if (bot.GetProfile().role == AssistRole::MeleeDps)
            me->Attack(target, true);

        Tactics::UpdateCombatPositioning(me, target, bot.GetProfile(), bot.GetFormationSlot());

        // 4. AoE rotation on 3+ clustered enemies
        uint32 clusterCount = Tactics::CountEnemiesNear(target, enemies, 10.0f);
        if (clusterCount >= 3)
        {
            if (AssistSpellDef const* aoe = bot.FindReadySpell(AssistSpellKind::DamageAoe, 100.0f, clusterCount))
            {
                if (bot.CastAssistSpell(*aoe, target, &squad))
                    return;
            }
        }

        // 5. Single-target rotation (includes execute spells with low hpThresholdPct)
        if (AssistSpellDef const* st = bot.FindReadySpell(AssistSpellKind::DamageSingle, target->GetHealthPct()))
            bot.CastAssistSpell(*st, target, &squad);
    }
}
