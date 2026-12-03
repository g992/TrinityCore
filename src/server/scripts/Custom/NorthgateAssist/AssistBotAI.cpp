/*
 * NorthgateAssist - Core CreatureAI implementation
 */

#include "AssistBotAI.h"
#include "AssistManager.h"
#include "AssistSquad.h"
#include "AssistStrategies.h"
#include "AssistTactics.h"
#include "Creature.h"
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

        uint64 ownerMaxHp = std::max<uint64>(100, owner->GetMaxHealth());
        uint64 botMaxHp = static_cast<uint64>(static_cast<double>(ownerMaxHp) * profile.healthMultiplier * cfg.healthScale);
        botMaxHp = std::max<uint64>(100, botMaxHp);

        me->SetMaxHealth(botMaxHp);
        if (!me->IsInCombat() && me->IsAlive())
            me->SetFullHealth();

        // Balanced baseline power: scales smoothly with owner's HP & item level so bots feel like average players
        float ilvlFactor = std::clamp(owner->GetAverageItemLevel() / 100.0f, 0.5f, 10.0f);
        _basePower = std::max<uint32>(25, static_cast<uint32>((static_cast<double>(ownerMaxHp) * 0.045) + (static_cast<double>(level) * 4.0 * ilvlFactor)));

        float meleeMin = std::max(5.0f, static_cast<float>(_basePower) * 0.35f * cfg.damageScale);
        float meleeMax = meleeMin * 1.25f;
        me->SetBaseWeaponDamage(BASE_ATTACK, MINDAMAGE, meleeMin);
        me->SetBaseWeaponDamage(BASE_ATTACK, MAXDAMAGE, meleeMax);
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
        if (_gcdTimer > diff)
            _gcdTimer -= diff;
        else
            _gcdTimer = 0;

        if (_avoidTimer > diff)
            _avoidTimer -= diff;
        else
            _avoidTimer = 0;

        if (_moveTimer > diff)
            _moveTimer -= diff;
        else
            _moveTimer = 0;

        for (auto itr = _spellCooldowns.begin(); itr != _spellCooldowns.end(); )
        {
            if (itr->second > diff)
            {
                itr->second -= diff;
                ++itr;
            }
            else
            {
                itr = _spellCooldowns.erase(itr);
            }
        }
    }

    bool AssistBotAI::IsSpellReady(uint32 spellId) const
    {
        return _spellCooldowns.find(spellId) == _spellCooldowns.end();
    }

    AssistSpellDef const* AssistBotAI::FindReadySpell(AssistSpellKind kind, float targetHpPct, uint32 enemyCount) const
    {
        AssistSpecProfile const& profile = GetProfile();
        for (AssistSpellDef const& def : profile.spells)
        {
            if (def.kind != kind)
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

    uint32 AssistBotAI::EstimateHealAmount(AssistSpellDef const& def) const
    {
        AssistConfig const& cfg = AssistManager::Instance().GetConfig();
        return std::max<uint32>(20, static_cast<uint32>(static_cast<float>(_basePower) * 2.1f * def.powerMultiplier * cfg.healScale));
    }

    uint32 AssistBotAI::EstimateDamageAmount(AssistSpellDef const& def) const
    {
        AssistConfig const& cfg = AssistManager::Instance().GetConfig();
        return std::max<uint32>(10, static_cast<uint32>(static_cast<float>(_basePower) * 1.15f * def.powerMultiplier * cfg.damageScale));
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

        me->SetFacingToObject(target);

        switch (def.kind)
        {
            case AssistSpellKind::Taunt:
            {
                if (spellInfo)
                    me->CastSpell(target, def.spellId, CastSpellExtraArgs(TRIGGERED_IGNORE_POWER_COST | TRIGGERED_IGNORE_CASTER_AURAS));
                if (target->CanHaveThreatList())
                {
                    float topThreat = 0.0f;
                    if (Unit* curVictim = target->GetVictim())
                        topThreat = target->GetThreatManager().GetThreat(curVictim);
                    target->GetThreatManager().AddThreat(me, topThreat + static_cast<float>(_basePower) * 4.0f + 500.0f);
                }
                break;
            }
            case AssistSpellKind::Interrupt:
            {
                if (spellInfo)
                    me->CastSpell(target, def.spellId, CastSpellExtraArgs(TRIGGERED_IGNORE_POWER_COST | TRIGGERED_IGNORE_CASTER_AURAS));
                target->InterruptNonMeleeSpells(false);
                break;
            }
            case AssistSpellKind::Dispel:
            {
                if (spellInfo)
                    me->CastSpell(target, def.spellId, CastSpellExtraArgs(TRIGGERED_IGNORE_POWER_COST | TRIGGERED_IGNORE_CASTER_AURAS));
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
                if (spellInfo)
                    me->CastSpell(target, def.spellId, CastSpellExtraArgs(TRIGGERED_IGNORE_POWER_COST | TRIGGERED_IGNORE_CASTER_AURAS));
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
                uint32 healAmount = EstimateHealAmount(def);
                if (squad)
                    squad->RegisterIncomingHeal(target->GetGUID(), me->GetGUID(), healAmount, cfg.gcdMs);
                if (spellInfo)
                    me->CastSpell(target, def.spellId, CastSpellExtraArgs(TRIGGERED_IGNORE_POWER_COST | TRIGGERED_IGNORE_CASTER_AURAS));
                HealInfo healInfo(me, target, healAmount, spellInfo, SPELL_SCHOOL_MASK_HOLY);
                me->HealBySpell(healInfo);
                break;
            }
            case AssistSpellKind::HealAoe:
            {
                uint32 healAmount = EstimateHealAmount(def);
                if (spellInfo)
                    me->CastSpell(target, def.spellId, CastSpellExtraArgs(TRIGGERED_IGNORE_POWER_COST | TRIGGERED_IGNORE_CASTER_AURAS));
                if (squad)
                {
                    if (Player* owner = ObjectAccessor::FindPlayer(_ownerGuid))
                    {
                        for (Unit* ally : squad->GetAllies(owner))
                        {
                            if (ally && ally->IsAlive() && target->IsWithinDistInMap(ally, 20.0f))
                            {
                                squad->RegisterIncomingHeal(ally->GetGUID(), me->GetGUID(), healAmount, cfg.gcdMs);
                                HealInfo healInfo(me, ally, healAmount, spellInfo, SPELL_SCHOOL_MASK_HOLY);
                                me->HealBySpell(healInfo);
                            }
                        }
                    }
                }
                break;
            }
            case AssistSpellKind::Defensive:
            case AssistSpellKind::Buff:
            {
                if (spellInfo)
                    me->CastSpell(target, def.spellId, CastSpellExtraArgs(TRIGGERED_IGNORE_POWER_COST | TRIGGERED_IGNORE_CASTER_AURAS));
                if (def.kind == AssistSpellKind::Defensive && target == me)
                {
                    uint32 selfHeal = static_cast<uint32>(me->GetMaxHealth() * 0.18f);
                    HealInfo healInfo(me, me, selfHeal, spellInfo, SPELL_SCHOOL_MASK_NORMAL);
                    me->HealBySpell(healInfo);
                }
                break;
            }
            case AssistSpellKind::DamageSingle:
            {
                uint32 dmg = EstimateDamageAmount(def);
                if (spellInfo)
                    me->CastSpell(target, def.spellId, CastSpellExtraArgs(TRIGGERED_IGNORE_POWER_COST | TRIGGERED_IGNORE_CASTER_AURAS));
                SpellSchoolMask school = spellInfo ? spellInfo->GetSchoolMask() : SPELL_SCHOOL_MASK_NORMAL;
                Unit::DealDamage(me, target, dmg, nullptr, SPELL_DIRECT_DAMAGE, school, spellInfo, false);
                break;
            }
            case AssistSpellKind::DamageAoe:
            {
                uint32 dmg = EstimateDamageAmount(def);
                if (spellInfo)
                    me->CastSpell(target, def.spellId, CastSpellExtraArgs(TRIGGERED_IGNORE_POWER_COST | TRIGGERED_IGNORE_CASTER_AURAS));
                SpellSchoolMask school = spellInfo ? spellInfo->GetSchoolMask() : SPELL_SCHOOL_MASK_NORMAL;
                if (squad)
                {
                    if (Player* owner = ObjectAccessor::FindPlayer(_ownerGuid))
                    {
                        for (Unit* enemy : squad->GetCombatEnemies(owner))
                        {
                            if (enemy && enemy->IsAlive() && target->IsWithinDistInMap(enemy, 10.0f))
                                Unit::DealDamage(me, enemy, dmg, nullptr, SPELL_DIRECT_DAMAGE, school, spellInfo, false);
                        }
                    }
                }
                break;
            }
        }

        if (def.cooldownMs > 0)
            _spellCooldowns[def.spellId] = def.cooldownMs;

        _gcdTimer = cfg.gcdMs;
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
        if (!squad)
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

        // 3. Out of combat: healers can res/buff, everyone else maintains formation
        if (enemies.empty())
        {
            if (me->IsInCombat())
                me->CombatStop(true);

            if (GetProfile().role == AssistRole::Healer && !IsOnGcd())
                Strategies::ExecuteHealerStrategy(*this, *squad, owner, allies, enemies);

            Tactics::UpdateFollowFormation(me, owner, _formationSlot, squad->IsStaying());
            return;
        }

        // 4. In combat: execute role-specific strategy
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

        // Melee auto-attacks are handled automatically by Unit::Update when me->Attack(target, true) is active.
    }
}
