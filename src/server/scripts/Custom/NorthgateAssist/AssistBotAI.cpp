/*
 * NorthgateAssist - Core CreatureAI implementation
 *
 * Balance model
 * -------------
 * Bots do NOT use the real damage/heal effects of player spells (those scale with creature
 * spell power in unpredictable ways and previously stacked with a scripted bonus = double damage).
 * Instead every damage/heal ability:
 *   - plays the real spell visual and shows up in the combat log under the real spell name,
 *   - deals a deterministic amount derived from ExpectedStat tables for the owner's level:
 *       one DPS bot alone kills a normal mob of the owner's level in NorthgateAssist.SoloKillSeconds,
 *   - heals a share of the target's max health.
 * Utility spells (taunt, interrupt, defensives, buffs) are still cast for real.
 */

#include "AssistBotAI.h"
#include "AssistManager.h"
#include "AssistSquad.h"
#include "AssistStrategies.h"
#include "AssistTactics.h"
#include "Creature.h"
#include "DB2Stores.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "SpellAuras.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "ThreatManager.h"
#include <algorithm>

namespace NorthgateAssist
{
    namespace
    {
        constexpr uint32 SPELL_GENERIC_COMPANION_STEALTH = 1784; // used when the companion has no own stealth (any companion keeps the owner hidden)

        float GetRoleDamageFactor(AssistSpecProfile const& profile)
        {
            switch (profile.role)
            {
                case AssistRole::Tank:      return 0.55f;
                case AssistRole::Healer:    return profile.atonementPct > 0.0f ? 0.65f : 0.40f;
                default:                    return 1.0f;
            }
        }

        bool UsesMeleeAutoAttack(AssistSpecProfile const& profile)
        {
            return profile.role == AssistRole::Tank || profile.role == AssistRole::MeleeDps;
        }
    }

    AssistBotAI::AssistBotAI(Creature* creature)
        : ScriptedAI(creature)
    {
    }

    void AssistBotAI::BindToSquad(ObjectGuid ownerGuid, AssistSpec spec, uint8 formationSlot)
    {
        _ownerGuid = ownerGuid;
        _spec = spec;
        _formationSlot = formationSlot;
        _spellCooldowns.clear();
    }

    void AssistBotAI::SyncWithOwner(Player* owner)
    {
        if (!owner || !me)
            return;

        AssistConfig const& cfg = AssistManager::Instance().GetConfig();
        AssistSpecProfile const& profile = GetProfile();

        uint8 level = owner->GetLevel();
        me->SetLevel(level);

        // Health: a share of the owner's health, so bots die about as fast as a player would
        uint64 ownerMaxHp = std::max<uint64>(100, owner->GetMaxHealth());
        uint64 botMaxHp = static_cast<uint64>(static_cast<double>(ownerMaxHp) * profile.healthMultiplier * cfg.healthScale);
        me->SetCreateHealth(static_cast<uint32>(std::max<uint64>(100, botMaxHp)));
        me->SetMaxHealth(std::max<uint64>(100, botMaxHp));
        if (!me->IsInCombat() && me->IsAlive())
            me->SetFullHealth();

        // Damage: one DPS bot alone kills a normal mob of the owner's level in cfg.soloKillSeconds
        float refMobHealth = sDB2Manager.EvaluateExpectedStat(ExpectedStatType::CreatureHealth, level, -2, 0, CLASS_WARRIOR, 0);
        if (refMobHealth <= 1.0f)
            refMobHealth = static_cast<float>(ownerMaxHp) * 0.6f;

        float botDps = refMobHealth / std::max(5.0f, cfg.soloKillSeconds) * cfg.damageScale * GetRoleDamageFactor(profile);
        float gcdSec = static_cast<float>(cfg.gcdMs) / 1000.0f;

        if (UsesMeleeAutoAttack(profile))
        {
            // 75% of the damage comes from abilities, 25% from auto-attacks
            _abilityDamage = std::max(1.0f, botDps * 0.75f * gcdSec);

            float attackSec = static_cast<float>(std::max<uint32>(1000, me->GetBaseAttackTime(BASE_ATTACK))) / 1000.0f;
            float swing = std::max(1.0f, botDps * 0.25f * attackSec);
            me->SetBaseWeaponDamage(BASE_ATTACK, MINDAMAGE, swing * 0.9f);
            me->SetBaseWeaponDamage(BASE_ATTACK, MAXDAMAGE, swing * 1.1f);
        }
        else
        {
            _abilityDamage = std::max(1.0f, botDps * gcdSec);
            me->SetBaseWeaponDamage(BASE_ATTACK, MINDAMAGE, 1.0f);
            me->SetBaseWeaponDamage(BASE_ATTACK, MAXDAMAGE, 1.0f);
        }
        me->UpdateDamagePhysical(BASE_ATTACK);
    }

    void AssistBotAI::Reset()
    {
        _spellCooldowns.clear();
        _gcdTimer = 0;
        _reactionTimer = 200;
    }

    void AssistBotAI::TickCooldowns(uint32 diff)
    {
        auto tick = [diff](uint32& timer) { timer = timer > diff ? timer - diff : 0; };
        tick(_gcdTimer);
        tick(_avoidTimer);
        tick(_moveTimer);

        for (auto itr = _spellCooldowns.begin(); itr != _spellCooldowns.end(); )
        {
            if (itr->second > diff)
            {
                itr->second -= diff;
                ++itr;
            }
            else
                itr = _spellCooldowns.erase(itr);
        }
    }

    bool AssistBotAI::IsSpellReady(uint32 spellId) const
    {
        return _spellCooldowns.find(spellId) == _spellCooldowns.end();
    }

    AssistSpellDef const* AssistBotAI::FindReadySpell(AssistSpellKind kind, float targetHpPct, uint32 enemyCount) const
    {
        for (AssistSpellDef const& def : GetProfile().spells)
        {
            if (def.kind != kind)
                continue;
            if (def.opener && !_stealthed)
                continue;
            if (!IsSpellReady(def.spellId))
                continue;
            if (targetHpPct > def.hpThresholdPct)
                continue;
            if (enemyCount < def.minTargets)
                continue;
            return &def;
        }
        return nullptr;
    }

    uint32 AssistBotAI::EstimateHealAmount(AssistSpellDef const& def, Unit const* target) const
    {
        AssistConfig const& cfg = AssistManager::Instance().GetConfig();
        // An average heal restores ~13% of the target's health (like a mid-geared player's Flash Heal)
        uint64 maxHp = target ? target->GetMaxHealth() : me->GetMaxHealth();
        return std::max<uint32>(1, static_cast<uint32>(static_cast<double>(maxHp) * 0.13 * def.powerMultiplier * cfg.healScale));
    }

    uint32 AssistBotAI::EstimateDamageAmount(AssistSpellDef const& def) const
    {
        return std::max<uint32>(1, static_cast<uint32>(_abilityDamage * def.powerMultiplier * frand(0.9f, 1.1f)));
    }

    void AssistBotAI::PlaySpellVisual(SpellInfo const* spellInfo, Unit* target, bool melee)
    {
        if (melee)
            me->HandleEmoteCommand(EMOTE_ONESHOT_ATTACK1H);

        if (!spellInfo || !target)
            return;

        uint32 xVisualId = spellInfo->GetSpellXSpellVisualId(me);
        if (SpellXSpellVisualEntry const* xVisual = sSpellXSpellVisualStore.LookupEntry(xVisualId))
            me->SendPlaySpellVisual(target, xVisual->SpellVisualID, 0, 0, spellInfo->Speed > 0.0f ? spellInfo->Speed : 0.0f);
    }

    uint32 AssistBotAI::DealScaledDamage(Unit* target, uint32 amount, SpellInfo const* spellInfo)
    {
        if (!target || !target->IsAlive())
            return 0;

        if (!spellInfo)
        {
            Unit::DealDamage(me, target, amount, nullptr, SPELL_DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
            return amount;
        }

        SpellNonMeleeDamage damageInfo(me, target, spellInfo, { spellInfo->GetSpellXSpellVisualId(me), 0 }, spellInfo->GetSchoolMask());
        me->CalculateSpellDamageTaken(&damageInfo, static_cast<int32>(amount), spellInfo);
        Unit::DealDamageMods(damageInfo.attacker, damageInfo.target, damageInfo.damage, &damageInfo.absorb);
        uint32 dealt = damageInfo.damage;
        me->SendSpellNonMeleeDamageLog(&damageInfo);
        me->DealSpellDamage(&damageInfo, true);
        return dealt;
    }

    void AssistBotAI::DealScaledHeal(Unit* target, uint32 amount, SpellInfo const* spellInfo, AssistSquad* squad)
    {
        if (!target || !target->IsAlive())
            return;

        AssistConfig const& cfg = AssistManager::Instance().GetConfig();
        if (squad)
            squad->RegisterIncomingHeal(target->GetGUID(), me->GetGUID(), amount, cfg.gcdMs);

        HealInfo healInfo(me, target, amount, spellInfo, spellInfo ? spellInfo->GetSchoolMask() : SPELL_SCHOOL_MASK_HOLY);
        me->HealBySpell(healInfo);
    }

    void AssistBotAI::ApplyAtonement(uint32 damageDone, AssistSquad* squad)
    {
        AssistSpecProfile const& profile = GetProfile();
        if (profile.atonementPct <= 0.0f || damageDone == 0 || !squad)
            return;

        Player* owner = ObjectAccessor::FindPlayer(_ownerGuid);
        if (!owner)
            return;

        // Atonement: the most injured ally in range receives a share of the damage dealt as healing
        Unit* lowest = nullptr;
        float lowestPct = 100.0f;
        for (Unit* ally : squad->GetAllies(owner))
        {
            if (!ally || !ally->IsAlive() || !me->IsWithinDistInMap(ally, 40.0f))
                continue;
            float pct = ally->GetHealthPct();
            if (pct < lowestPct)
            {
                lowestPct = pct;
                lowest = ally;
            }
        }

        if (!lowest)
            return;

        // Atonement healing is capped so it never replaces real heals in emergencies
        uint32 heal = static_cast<uint32>(static_cast<float>(damageDone) * profile.atonementPct * AssistManager::Instance().GetConfig().healScale);
        uint32 cap = static_cast<uint32>(lowest->GetMaxHealth() * 0.12f);
        SpellInfo const* atonementInfo = sSpellMgr->GetSpellInfo(81751 /*Atonement heal*/, DIFFICULTY_NONE);
        DealScaledHeal(lowest, std::min(heal, cap), atonementInfo, squad);
    }

    void AssistBotAI::EnterStealth()
    {
        if (_stealthed)
            return;

        uint32 spellId = GetProfile().stealthSpell ? GetProfile().stealthSpell : SPELL_GENERIC_COMPANION_STEALTH;
        if (!me->AddAura(spellId, me) && spellId != SPELL_GENERIC_COMPANION_STEALTH)
            me->AddAura(SPELL_GENERIC_COMPANION_STEALTH, me);

        _stealthed = true;
    }

    void AssistBotAI::LeaveStealth()
    {
        if (!_stealthed)
            return;

        me->RemoveAurasByType(SPELL_AURA_MOD_STEALTH);
        _stealthed = false;
    }

    // Returns true when the bot must stay hidden this tick (no combat actions)
    bool AssistBotAI::UpdateStealth(Player* owner, bool ownerEngaged)
    {
        bool ownerHidden = owner->HasStealthAura() || owner->HasInvisibilityAura();

        if (ownerHidden && !ownerEngaged)
        {
            if (me->IsInCombat())
                return false; // already fighting - can't vanish

            EnterStealth();
            return true;
        }

        if (!_stealthed)
            return false;

        // Owner opened the fight: stealth companions keep stealth until their opener lands
        bool hasOwnStealth = GetProfile().stealthSpell != 0;
        if (ownerEngaged && hasOwnStealth)
            return false;

        LeaveStealth();
        return false;
    }

    bool AssistBotAI::CastAssistSpell(AssistSpellDef const& def, Unit* target, AssistSquad* squad)
    {
        if (!me || !target || IsOnGcd() || !IsSpellReady(def.spellId))
            return false;

        if (def.maxRange > 0.0f && target != me && !me->IsWithinDistInMap(target, def.maxRange))
            return false;

        if (target != me && !me->IsWithinLOSInMap(target))
            return false;

        SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(def.spellId, DIFFICULTY_NONE);
        AssistConfig const& cfg = AssistManager::Instance().GetConfig();
        CastSpellExtraArgs utilityArgs(TRIGGERED_FULL_MASK);
        bool melee = def.maxRange <= 8.0f;

        if (target != me)
            me->SetFacingToObject(target);

        switch (def.kind)
        {
            case AssistSpellKind::Taunt:
            {
                if (spellInfo)
                    me->CastSpell(target, def.spellId, utilityArgs);
                if (target->CanHaveThreatList())
                {
                    float topThreat = 0.0f;
                    if (Unit* curVictim = target->GetVictim())
                        topThreat = target->GetThreatManager().GetThreat(curVictim);
                    target->GetThreatManager().AddThreat(me, topThreat * 1.1f + _abilityDamage * 4.0f + 100.0f);
                }
                break;
            }
            case AssistSpellKind::Interrupt:
            {
                if (spellInfo)
                    me->CastSpell(target, def.spellId, utilityArgs);
                target->InterruptNonMeleeSpells(false);
                break;
            }
            case AssistSpellKind::Dispel:
            {
                PlaySpellVisual(spellInfo, target, false);
                for (auto const& [sid, aurApp] : target->GetAppliedAuras())
                {
                    if (!aurApp || aurApp->IsPositive())
                        continue;
                    if (Aura const* aura = aurApp->GetBase())
                    {
                        uint32 d = aura->GetSpellInfo()->Dispel;
                        if (d == DISPEL_MAGIC || d == DISPEL_DISEASE || d == DISPEL_POISON || d == DISPEL_CURSE)
                        {
                            target->RemoveAura(sid);
                            break;
                        }
                    }
                }
                break;
            }
            case AssistSpellKind::Resurrect:
            {
                PlaySpellVisual(spellInfo, target, false);
                if (Creature* deadBot = target->ToCreature())
                {
                    deadBot->Respawn(true);
                    deadBot->SetFullHealth();
                }
                break;
            }
            case AssistSpellKind::HealDirect:
            case AssistSpellKind::HealEmergency:
            case AssistSpellKind::HealHot:
            {
                PlaySpellVisual(spellInfo, target, false);
                DealScaledHeal(target, EstimateHealAmount(def, target), spellInfo, squad);
                break;
            }
            case AssistSpellKind::HealAoe:
            {
                PlaySpellVisual(spellInfo, target, false);
                if (squad)
                {
                    if (Player* owner = ObjectAccessor::FindPlayer(_ownerGuid))
                    {
                        for (Unit* ally : squad->GetAllies(owner))
                            if (ally && ally->IsAlive() && target->IsWithinDistInMap(ally, 20.0f))
                                DealScaledHeal(ally, EstimateHealAmount(def, ally), spellInfo, squad);
                    }
                }
                break;
            }
            case AssistSpellKind::Defensive:
            {
                if (spellInfo)
                    me->CastSpell(me, def.spellId, utilityArgs);
                // Scripted part of the defensive: a modest self-heal so it matters at any gear level
                HealInfo healInfo(me, me, static_cast<uint32>(me->GetMaxHealth() * 0.15f), spellInfo, SPELL_SCHOOL_MASK_NORMAL);
                me->HealBySpell(healInfo);
                break;
            }
            case AssistSpellKind::Buff:
            {
                if (spellInfo)
                    me->CastSpell(target, def.spellId, utilityArgs);
                break;
            }
            case AssistSpellKind::DamageSingle:
            {
                PlaySpellVisual(spellInfo, target, melee);
                uint32 dealt = DealScaledDamage(target, EstimateDamageAmount(def), spellInfo);
                ApplyAtonement(dealt, squad);
                break;
            }
            case AssistSpellKind::DamageAoe:
            {
                PlaySpellVisual(spellInfo, target, melee);
                uint32 perTarget = EstimateDamageAmount(def);
                uint32 total = 0;
                if (squad)
                {
                    if (Player* owner = ObjectAccessor::FindPlayer(_ownerGuid))
                    {
                        for (Unit* enemy : squad->GetCombatEnemies(owner))
                            if (enemy && enemy->IsAlive() && target->IsWithinDistInMap(enemy, 10.0f))
                                total += DealScaledDamage(enemy, perTarget, spellInfo);
                    }
                }
                else
                    total = DealScaledDamage(target, perTarget, spellInfo);
                ApplyAtonement(total, squad);
                break;
            }
        }

        // Any hostile action breaks stealth (an opener is the first thing a stealthed bot does)
        if (_stealthed && (def.kind == AssistSpellKind::DamageSingle || def.kind == AssistSpellKind::DamageAoe ||
            def.kind == AssistSpellKind::Taunt || def.kind == AssistSpellKind::Interrupt))
            LeaveStealth();

        if (def.cooldownMs > 0)
            _spellCooldowns[def.spellId] = def.cooldownMs;

        // Small human-like jitter on the GCD
        _gcdTimer = cfg.gcdMs + urand(0, 250);
        return true;
    }

    void AssistBotAI::UpdateAI(uint32 diff)
    {
        TickCooldowns(diff);

        if (!me->IsAlive())
            return;

        if (_reactionTimer > diff)
        {
            _reactionTimer -= diff;
            return;
        }

        AssistConfig const& cfg = AssistManager::Instance().GetConfig();
        _reactionTimer = std::max<uint32>(100, cfg.reactionMs);

        Player* owner = ObjectAccessor::FindPlayer(_ownerGuid);
        if (!owner || !owner->IsInWorld() || owner->GetMapId() != me->GetMapId())
        {
            me->DespawnOrUnsummon();
            return;
        }

        AssistSquad* squad = AssistManager::Instance().GetSquad(_ownerGuid);
        if (!squad || !squad->FindMember(me->GetGUID()))
        {
            me->DespawnOrUnsummon();
            return;
        }

        // 1. Tactical survival: step out of hostile AreaTriggers (void zones)
        if (_avoidTimer == 0 && Tactics::TryAvoidHostileAreaTrigger(me, owner))
        {
            _avoidTimer = 1200;
            return;
        }

        // 2. Passive mode: cease combat and follow owner
        if (squad->GetMode() == AssistMode::Passive)
        {
            if (me->IsInCombat())
            {
                me->CombatStop(true);
                me->GetThreatManager().ClearAllThreat();
            }
            Tactics::UpdateFollowFormation(me, owner, _formationSlot, squad->IsStaying());
            return;
        }

        std::vector<Unit*> enemies = squad->GetCombatEnemies(owner);
        std::vector<Unit*> allies  = squad->GetAllies(owner);

        // 3. Stealth sync: never reveal a stealthed / invisible owner
        if (UpdateStealth(owner, !enemies.empty() || owner->IsInCombat()))
        {
            Tactics::UpdateFollowFormation(me, owner, _formationSlot, squad->IsStaying());
            return;
        }

        // 4. Out of combat: healers can res/buff, everyone else maintains formation
        if (enemies.empty())
        {
            if (me->IsInCombat())
                me->CombatStop(true);

            if (GetProfile().role == AssistRole::Healer && !IsOnGcd())
                Strategies::ExecuteHealerStrategy(*this, *squad, owner, allies, enemies);

            Tactics::UpdateFollowFormation(me, owner, _formationSlot, squad->IsStaying());
            return;
        }

        // 5. In combat: execute role-specific strategy
        if (!IsOnGcd())
        {
            switch (GetProfile().role)
            {
                case AssistRole::Tank:
                    Strategies::ExecuteTankStrategy(*this, *squad, owner, enemies);
                    break;
                case AssistRole::Healer:
                    Strategies::ExecuteHealerStrategy(*this, *squad, owner, allies, enemies);
                    break;
                case AssistRole::MeleeDps:
                case AssistRole::RangedDps:
                    Strategies::ExecuteDpsStrategy(*this, *squad, owner, enemies);
                    break;
            }
        }
    }
}
