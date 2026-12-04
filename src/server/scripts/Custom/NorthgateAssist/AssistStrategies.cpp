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
    namespace
    {
        // Gap closers (Charge, Heroic Throw, Shadowstep): only when the target is out of melee and inside the spell range
        bool TryGapCloser(AssistBotAI& bot, AssistSquad& squad, Unit* target)
        {
            Creature* me = bot.GetBot();
            if (!target)
                return false;

            float dist = me->GetDistance(target);
            if (dist < 8.0f)
                return false;

            for (AssistSpellDef const& def : bot.GetProfile().spells)
            {
                if (def.kind != AssistSpellKind::GapCloser || !bot.IsSpellReady(def.spellId))
                    continue;
                if (dist < def.minRange || dist > def.maxRange)
                    continue;
                if (bot.CastAssistSpell(def, target, &squad))
                    return true;
            }
            return false;
        }

        // Offensive cooldowns (Avatar, Recklessness, Icy Veins...) used when the fight is worth it
        bool TryCooldown(AssistBotAI& bot, AssistSquad& squad, Unit* target, uint32 enemyCount)
        {
            Creature* me = bot.GetBot();
            if (!target || (target->GetHealthPct() < 35.0f && enemyCount < 2))
                return false;

            for (AssistSpellDef const& def : bot.GetProfile().spells)
            {
                if (def.kind != AssistSpellKind::Cooldown || !bot.IsSpellReady(def.spellId))
                    continue;
                if (enemyCount < def.minTargets)
                    continue;
                if (def.maxRange > 0.0f && !me->IsWithinDistInMap(target, def.maxRange))
                    continue;
                if (bot.CastAssistSpell(def, me, &squad))
                    return true;
            }
            return false;
        }

        bool IsTankMember(AssistSquad const& squad, Unit const* unit)
        {
            AssistMember const* member = unit ? squad.FindMember(unit->GetGUID()) : nullptr;
            return member && member->role == AssistRole::Tank;
        }

        // Enemies that are not attacking a tank, the most dangerous first (hitting the healer / owner)
        std::vector<Unit*> FindLooseEnemies(Creature* me, AssistSquad const& squad, Player* owner, std::vector<Unit*> const& enemies)
        {
            std::vector<std::pair<int32, Unit*>> loose;
            for (Unit* enemy : enemies)
            {
                if (!enemy || !enemy->IsAlive())
                    continue;
                Unit* victim = enemy->GetVictim();
                if (!victim || victim == me || IsTankMember(squad, victim))
                    continue;

                int32 priority = 1;
                if (AssistMember const* m = squad.FindMember(victim->GetGUID()))
                    priority = m->role == AssistRole::Healer ? 3 : 1;
                else if (victim == owner)
                    priority = 2;

                loose.emplace_back(priority, enemy);
            }

            std::stable_sort(loose.begin(), loose.end(), [](auto const& a, auto const& b) { return a.first > b.first; });

            std::vector<Unit*> result;
            for (auto const& [prio, unit] : loose)
                result.push_back(unit);
            return result;
        }
    }

    void ExecuteTankStrategy(AssistBotAI& bot, AssistSquad& squad, Player* owner, std::vector<Unit*> const& enemies)
    {
        Creature* me = bot.GetBot();
        if (!me || enemies.empty())
            return;

        AssistMember const* selfMember = squad.FindMember(me->GetGUID());
        bool isMainTank = !selfMember || selfMember->isMainTank;

        uint32 attackersOnMe = 0;
        for (Unit* enemy : enemies)
            if (enemy && enemy->GetVictim() == me)
                ++attackersOnMe;

        // 1. Defensives: Last Stand / Shield Wall when low, Ignore Pain / Shield Block kept up while tanking
        float selfHp = me->GetHealthPct();
        if (attackersOnMe > 0 || selfHp < 50.0f)
        {
            if (AssistSpellDef const* defSpell = bot.FindReadySpell(AssistSpellKind::Defensive, selfHp))
            {
                if (bot.CastAssistSpell(*defSpell, me, &squad))
                    return;
            }
        }

        // 2. Aggro control: pick up every enemy that is not on a tank (healer first, then owner, then others)
        std::vector<Unit*> loose = FindLooseEnemies(me, squad, owner, enemies);
        Unit* target = nullptr;
        if (!loose.empty())
        {
            if (AssistSpellDef const* taunt = bot.FindReadySpell(AssistSpellKind::Taunt))
            {
                for (Unit* enemy : loose)
                {
                    if (me->IsWithinDistInMap(enemy, taunt->maxRange) && bot.CastAssistSpell(*taunt, enemy, &squad))
                        return;
                }
            }

            // Taunt on cooldown: run to the loose enemy and hit it (tank damage carries extra threat)
            target = loose.front();
            if (TryGapCloser(bot, squad, target))
                return;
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

        // 4. Target selection: off-tank takes adds the main tank does not hold; main tank holds the priority target
        if (!target && !isMainTank && enemies.size() > 1)
        {
            for (Unit* enemy : enemies)
            {
                Unit* victim = enemy->GetVictim();
                AssistMember const* vMem = victim ? squad.FindMember(victim->GetGUID()) : nullptr;
                if (!vMem || !vMem->isMainTank)
                {
                    target = enemy;
                    break;
                }
            }
        }
        if (!target)
            target = squad.GetPriorityTarget(owner, me);
        if (!target)
            return;

        me->Attack(target, true);
        Tactics::UpdateCombatPositioning(me, target, bot.GetProfile(), bot.GetFormationSlot());

        if (TryGapCloser(bot, squad, target))
            return;

        // 5. Offensive cooldowns (Avatar, Demoralizing Shout on packs)
        uint32 nearbyCount = Tactics::CountEnemiesNear(me, enemies, 8.0f);
        if (TryCooldown(bot, squad, target, nearbyCount))
            return;

        // 6. AoE threat when 2+ enemies are around us (Thunder Clap, Revenge)
        if (nearbyCount >= 2)
        {
            if (AssistSpellDef const* aoe = bot.FindReadySpell(AssistSpellKind::DamageAoe, 100.0f, nearbyCount))
            {
                if (bot.CastAssistSpell(*aoe, target, &squad))
                    return;
            }
        }

        // 7. Single target rotation: Shield Slam > Execute > Thunder Clap > Revenge > Devastate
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
        {
            me->Attack(target, true);
            if (TryGapCloser(bot, squad, target))
                return;
        }

        Tactics::UpdateCombatPositioning(me, target, bot.GetProfile(), bot.GetFormationSlot());

        if (TryCooldown(bot, squad, target, Tactics::CountEnemiesNear(target, enemies, 10.0f)))
            return;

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
