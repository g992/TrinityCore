/*
 * NorthgateAssist - Role-specific combat strategies (Tank, Healer, DPS)
 */

#include "AssistStrategies.h"
#include "AssistBotAI.h"
#include "AssistSquad.h"
#include "AssistTactics.h"
#include "Creature.h"
#include "MotionMaster.h"
#include "Player.h"
#include "SpellAuraEffects.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "ThreatManager.h"
#include <algorithm>

namespace NorthgateAssist::Strategies
{
    namespace
    {
        bool TrySpell(AssistBotAI& bot, AssistSquad& squad, std::vector<AssistSpellDef> const& rotation,
            AssistSpellKind kind, Unit* target, uint32 enemyCount)
        {
            if (!target)
                return false;

            for (AssistSpellDef const& def : rotation)
            {
                if (def.kind != kind)
                    continue;
                bool tracksRefresh = std::ranges::any_of(def.conditions, [](AssistCondition const& condition)
                {
                    return condition.kind == AssistConditionKind::TargetAuraRefresh;
                });
                if ((kind == AssistSpellKind::Buff || kind == AssistSpellKind::HealHot) && !tracksRefresh &&
                    target->HasAura(def.spellId, bot.GetProfile().dataBacked ? bot.GetBot()->GetGUID() : ObjectGuid::Empty))
                    continue;
                if (bot.CastAssistSpell(def, target, &squad, enemyCount))
                    return true;
            }
            return false;
        }

        // Gap closers are only used when the target is out of melee.
        bool TryGapCloser(AssistBotAI& bot, AssistSquad& squad, std::vector<AssistSpellDef> const& rotation, Unit* target, uint32 enemyCount)
        {
            return target && bot.GetBot()->GetDistance(target) >= 8.0f &&
                TrySpell(bot, squad, rotation, AssistSpellKind::GapCloser, target, enemyCount);
        }

        // Offensive cooldowns (Avatar, Recklessness, Icy Veins...) used when the fight is worth it
        bool TryCooldown(AssistBotAI& bot, AssistSquad& squad, std::vector<AssistSpellDef> const& rotation, Unit* target, uint32 enemyCount)
        {
            return (target->GetHealthPct() >= 35.0f || enemyCount >= 2) &&
                TrySpell(bot, squad, rotation, AssistSpellKind::Cooldown, target, enemyCount);
        }

        bool TryDamage(AssistBotAI& bot, AssistSquad& squad, std::vector<AssistSpellDef> const& rotation,
            Unit* target, uint32 enemyCount, bool openersOnly = false)
        {
            for (AssistSpellDef const& def : rotation)
            {
                if (def.kind != AssistSpellKind::DamageSingle && def.kind != AssistSpellKind::DamageAoe)
                    continue;
                if (openersOnly && !def.opener)
                    continue;
                if (bot.CastAssistSpell(def, target, &squad, enemyCount))
                    return true;
            }
            return false;
        }

        using FindUtilityTarget = Unit* (*)(Creature const*, std::vector<Unit*> const&, float);

        bool TryUtility(AssistBotAI& bot, AssistSquad& squad, std::vector<AssistSpellDef> const& rotation, AssistSpellKind kind,
            std::vector<Unit*> const& candidates, uint32 enemyCount, FindUtilityTarget findTarget)
        {
            for (AssistSpellDef const& def : rotation)
                if (def.kind == kind)
                    if (bot.CastAssistSpell(def, findTarget(bot.GetBot(), candidates, def.maxRange), &squad, enemyCount))
                        return true;
            return false;
        }

        bool IsTankMember(AssistSquad const& squad, Unit const* unit)
        {
            AssistMember const* member = unit ? squad.FindMember(unit->GetGUID()) : nullptr;
            return member && member->role == AssistRole::Tank;
        }

        bool TryHealerDispel(AssistBotAI& bot, AssistSquad& squad, std::vector<AssistSpellDef> const& rotation,
            std::vector<Unit*> const& allies, uint32 enemyCount)
        {
            Creature const* caster = bot.GetBot();
            for (AssistSpellDef const& def : rotation)
            {
                if (def.kind != AssistSpellKind::Dispel || caster->GetLevel() < def.minLevel)
                    continue;
                SpellInfo const* info = sSpellMgr->GetSpellInfo(def.spellId, DIFFICULTY_NONE);
                if (!info)
                    continue;
                uint32 mask = 0;
                for (SpellEffectInfo const& effect : info->GetEffects())
                    if (effect.Effect == SPELL_EFFECT_DISPEL)
                        mask |= SpellInfo::GetDispelMask(DispelType(effect.MiscValue));
                for (Unit* ally : allies)
                {
                    if (!ally || !ally->IsAlive() || !caster->IsWithinDistInMap(ally, def.maxRange) ||
                        !caster->IsWithinLOSInMap(ally) || !caster->IsValidAssistTarget(ally, info))
                        continue;
                    DispelChargesList dispellable;
                    ally->GetDispellableAuraList(caster, mask, dispellable);
                    if (!dispellable.empty() && bot.CastAssistSpell(def, ally, &squad, enemyCount))
                        return true;
                }
            }
            return false;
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

        auto rotation = GetAssistRotation(bot.GetSpec(), me->GetLevel());
        uint32 nearbyCount = Tactics::CountEnemiesNear(me, enemies, 8.0f);

        // 1. Defensives: Last Stand / Shield Wall when low, Ignore Pain / Shield Block kept up while tanking
        if ((!me->getAttackers().empty() || me->GetHealthPct() < 50.0f) &&
            TrySpell(bot, squad, *rotation, AssistSpellKind::Defensive, me, nearbyCount))
            return;

        if (bot.GetSpec() == AssistSpec::PaladinProtection && me->GetHealthPct() <= 35.0f &&
            TrySpell(bot, squad, *rotation, AssistSpellKind::HealEmergency, me, nearbyCount))
            return;

        // 2. Chase loose enemies while the tank's taunt recovers.
        std::vector<Unit*> loose = FindLooseEnemies(me, squad, owner, enemies);
        Unit* target = nullptr;
        if (!loose.empty())
        {
            target = loose.front();
            if (TryGapCloser(bot, squad, *rotation, target, nearbyCount))
                return;
        }

        // 3. Interrupt dangerous casts
        if (TryUtility(bot, squad, *rotation, AssistSpellKind::Interrupt, enemies, nearbyCount, Tactics::FindInterruptibleTarget))
            return;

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
            target = squad.GetPriorityTarget(owner, me, enemies);
        if (!target)
            return;

        me->Attack(target, true);
        Tactics::UpdateCombatPositioning(me, target, bot.GetProfile(), bot.GetFormationSlot());

        if (TryGapCloser(bot, squad, *rotation, target, nearbyCount))
            return;

        // 5. Offensive cooldowns (Avatar, Demoralizing Shout on packs)
        if (TryCooldown(bot, squad, *rotation, target, nearbyCount))
            return;

        TryDamage(bot, squad, *rotation, target, nearbyCount);
    }

    void ExecuteHealerStrategy(AssistBotAI& bot, AssistSquad& squad, Player* owner, std::vector<Unit*> const& allies, std::vector<Unit*> const& enemies)
    {
        Creature* me = bot.GetBot();
        if (!me)
            return;

        squad.PruneExpiredHeals();
        auto rotation = GetAssistRotation(bot.GetSpec(), me->GetLevel());
        uint32 enemyCount = static_cast<uint32>(enemies.size());
        bool holyPaladin = bot.GetSpec() == AssistSpec::PaladinHoly;
        bool stageFour = UsesStageFourCombat(bot.GetSpec());
        float triageRange = bot.GetSpec() == AssistSpec::EvokerPreservation ? 25.0f : 40.0f;

        // 0. Out-of-combat resurrection & buffs
        if (enemies.empty())
        {
            for (AssistSpellDef const& def : *rotation)
                if (def.kind == AssistSpellKind::Resurrect)
                    for (Unit* ally : allies)
                        if (ally && !ally->IsAlive() && bot.CastAssistSpell(def, ally, &squad, 0))
                            return;

            if (!holyPaladin && owner && owner->IsAlive() && TrySpell(bot, squad, *rotation, AssistSpellKind::Buff, owner, 0))
                return;
        }
        else if (TrySpell(bot, squad, *rotation, AssistSpellKind::Defensive, me, enemyCount))
            return;

        AssistMember const* selfMember = squad.FindMember(me->GetGUID());
        bool preferTank = selfMember && selfMember->isTankHealer && squad.GetMode() == AssistMode::Raid;

        // Evaluate effective HP (actual HP + incoming heals from other healers)
        Unit* lowestAlly = nullptr;
        float lowestEffPct = 100.0f;
        uint32 injuredCount = 0;
        std::vector<std::pair<float, Unit*>> injured;

        for (Unit* ally : allies)
        {
            if (!ally || !ally->IsAlive() || !me->IsWithinDistInMap(ally, triageRange) ||
                (stageFour && (!me->IsWithinLOSInMap(ally) || !me->IsValidAssistTarget(ally))))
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
            if (stageFour && effPct < 95.0f)
                injured.emplace_back(scorePct, ally);

            if (scorePct < lowestEffPct && (!stageFour || effPct < 95.0f))
            {
                lowestEffPct = scorePct;
                lowestAlly = ally;
            }
        }

        // 1. Emergency heal
        if (lowestAlly && lowestAlly->GetHealthPct() < 40.0f &&
            TrySpell(bot, squad, *rotation, AssistSpellKind::HealEmergency, lowestAlly, enemyCount))
            return;
        if (stageFour && lowestAlly && !enemies.empty() &&
            TrySpell(bot, squad, *rotation, AssistSpellKind::Buff, lowestAlly, enemyCount))
            return;

        // 2. Dispel harmful magic/disease/poison/curse
        if (stageFour ? TryHealerDispel(bot, squad, *rotation, allies, enemyCount) :
            TryUtility(bot, squad, *rotation, AssistSpellKind::Dispel, allies, enemyCount, Tactics::FindDispellableAlly))
            return;

        // 3. AoE heal if 3+ allies are injured
        if (injuredCount >= 3)
        {
            Unit* groupTarget = lowestAlly;
            if (stageFour)
            {
                uint32 bestCluster = 2;
                groupTarget = nullptr;
                for (auto const& [score, candidate] : injured)
                {
                    uint32 cluster = 0;
                    for (auto const& [allyScore, ally] : injured)
                        if (ally->GetHealthPct() < 80.0f && candidate->IsWithinDistInMap(ally, 15.0f))
                            ++cluster;
                    if (cluster > bestCluster)
                    {
                        bestCluster = cluster;
                        groupTarget = candidate;
                    }
                }
            }
            if (TrySpell(bot, squad, *rotation, AssistSpellKind::HealAoe, groupTarget, enemyCount))
                return;
        }

        if (stageFour && (!lowestAlly || lowestAlly->GetHealthPct() >= 65.0f))
        {
            std::stable_sort(injured.begin(), injured.end(), [](auto const& a, auto const& b) { return a.first < b.first; });
            for (auto const& [score, ally] : injured)
                if (TrySpell(bot, squad, *rotation, AssistSpellKind::HealHot, ally, enemyCount))
                    return;
        }

        // 4. Direct heal (< 85%)
        if (lowestAlly && lowestAlly->GetHealthPct() < 85.0f &&
            TrySpell(bot, squad, *rotation, AssistSpellKind::HealDirect, lowestAlly, enemyCount))
            return;

        // 5. HoT maintenance on owner or injured ally (< 95%)
        if (!stageFour && lowestAlly && lowestAlly->GetHealthPct() < 95.0f &&
            TrySpell(bot, squad, *rotation, AssistSpellKind::HealHot, lowestAlly, enemyCount))
            return;

        if (holyPaladin)
        {
            Unit* beacon = owner && owner->IsAlive() ? owner : nullptr;
            for (Unit* ally : allies)
                if (ally && ally != me && ally->IsAlive() && me->IsWithinDistInMap(ally, 40.0f) &&
                    me->IsWithinLOSInMap(ally) && IsTankMember(squad, ally))
                {
                    beacon = ally;
                    break;
                }

            if (TrySpell(bot, squad, *rotation, AssistSpellKind::Buff, beacon, enemyCount))
                return;
        }

        // 6. Idle combat GCD -> assist with light DPS & maintain safe ranged position
        if (!enemies.empty())
        {
            if (Unit* target = squad.GetPriorityTarget(owner, me))
            {
                if ((holyPaladin && me->GetLevel() < 5) || bot.GetSpec() == AssistSpec::MonkMistweaver)
                {
                    if (!me->IsWithinMeleeRange(target))
                        me->GetMotionMaster()->MoveChase(target);
                }
                else
                    Tactics::UpdateCombatPositioning(me, target, bot.GetProfile(), bot.GetFormationSlot());
                TryDamage(bot, squad, *rotation, target, Tactics::CountEnemiesNear(target, enemies, 10.0f));
            }
        }
    }

    void ExecuteDpsStrategy(AssistBotAI& bot, AssistSquad& squad, Player* owner, std::vector<Unit*> const& enemies)
    {
        Creature* me = bot.GetBot();
        if (!me || enemies.empty())
            return;

        auto rotation = GetAssistRotation(bot.GetSpec(), me->GetLevel());
        Unit* target = squad.GetPriorityTarget(owner, me);
        bool melee = bot.GetProfile().role == AssistRole::MeleeDps;
        uint32 nearbyCount = Tactics::CountEnemiesNear(me, enemies, 8.0f);
        uint32 clusterCount = melee ? nearbyCount : Tactics::CountEnemiesNear(target, enemies, 10.0f);

        // Give stealth openers the first opportunity to land before an interrupt or normal attack.
        if (bot.IsStealthed() && target && TryDamage(bot, squad, *rotation, target, clusterCount, true))
            return;

        if (bot.IsStealthed() && target && melee && bot.GetProfile().dataBacked &&
            !me->IsWithinMeleeRange(target) && std::ranges::any_of(*rotation, [me](AssistSpellDef const& def)
            { return def.opener && me->GetLevel() >= def.minLevel; }))
        {
            Tactics::UpdateCombatPositioning(me, target, bot.GetProfile(), bot.GetFormationSlot());
            return;
        }

        // 1. Self defensive if low HP
        if (TrySpell(bot, squad, *rotation, AssistSpellKind::Defensive, me, nearbyCount))
            return;

        // 2. Interrupt priority casts
        if (TryUtility(bot, squad, *rotation, AssistSpellKind::Interrupt, enemies, nearbyCount, Tactics::FindInterruptibleTarget))
            return;

        if (!target)
            return;

        if (melee)
        {
            me->Attack(target, true);
            if (TryGapCloser(bot, squad, *rotation, target, clusterCount))
                return;
        }

        if (bot.WantsCloseRange(clusterCount))
        {
            if (me->GetLevel() < 10)
                me->Attack(target, true);
            if (!me->IsWithinDistInMap(target, 5.0f))
                me->GetMotionMaster()->MoveChase(target, 3.0f);
        }
        else
            Tactics::UpdateCombatPositioning(me, target, bot.GetProfile(), bot.GetFormationSlot());

        if (TryCooldown(bot, squad, *rotation, target, clusterCount))
            return;

        TryDamage(bot, squad, *rotation, target, clusterCount);
    }
}
