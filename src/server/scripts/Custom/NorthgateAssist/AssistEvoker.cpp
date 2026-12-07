#include "AssistBotAI.h"
#include "AssistManager.h"
#include "AssistSquad.h"
#include "DB2Stores.h"
#include "GameTime.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "ScriptMgr.h"
#include "Spell.h"
#include "SpellAuras.h"
#include "SpellAuraEffects.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "SpellScript.h"
#include <algorithm>

namespace NorthgateAssist
{
    namespace
    {
        constexpr uint32 FireBreath = 357208;
        constexpr uint32 FireBreathImpact = 357209;
        constexpr uint32 EternitySurge = 359073;
        constexpr uint32 EternitySurgeImpact = 359077;
        constexpr uint32 DreamBreath = 355936;
        constexpr uint32 DreamBreathHeal = 376788;
        constexpr uint32 Upheaval = 396286;
        constexpr uint32 UpheavalImpact = 396288;
        constexpr uint32 BlisteringScales = 360827;
        constexpr uint32 Dragonrage = 375087;
        constexpr uint32 Echo = 364343;
        constexpr float EvokerRange = 25.0f;
        constexpr uint8 MaxEssence = 5;

        constexpr char EmpowerScript[] = "spell_northgate_assist_evoker_empower";
        constexpr char ImpactScript[] = "spell_northgate_assist_evoker_impact";

        uint32 VisageDisplay(AssistSpec spec)
        {
            switch (spec)
            {
                case AssistSpec::EvokerDevastation: return 107101;
                case AssistSpec::EvokerPreservation: return 107028;
                case AssistSpec::EvokerAugmentation: return 107028;
                default: return 0;
            }
        }

        uint8 EssenceCost(uint32 spellId)
        {
            switch (spellId)
            {
                case 356995: case 357211: case 395160: return 3;
                case Echo: return 2;
                default: return 0;
            }
        }

        uint32 ManaCost(uint32 spellId)
        {
            switch (spellId)
            {
                case 366155: case 360823: case 374251: return 35;
                case 361509: return 55;
                case 361195: return 65;
                case DreamBreath: return 100;
                default: return 0;
            }
        }

        bool IsEnabledBinding(uint32 spellId, std::string_view name)
        {
            auto [begin, end] = sObjectMgr->GetSpellScriptsBounds(spellId);
            return std::any_of(begin, end, [name](auto const& binding)
            {
                return binding.second.second && sObjectMgr->GetScriptName(binding.second.first) == name;
            });
        }

        bool IsNearby(WorldObject const* caster, Unit const* target, float range)
        {
            return target && target->IsInWorld() && target->IsAlive() && caster->IsInMap(target) &&
                caster->InSamePhase(target) && caster->IsWithinDistInMap(target, range) && caster->IsWithinLOSInMap(target);
        }

        AssistBotAI* FindEvokerAI(Unit* caster)
        {
            Creature* creature = caster ? caster->ToCreature() : nullptr;
            AssistBotAI* ai = creature ? dynamic_cast<AssistBotAI*>(creature->AI()) : nullptr;
            return ai && IsEvoker(ai->GetSpec()) && !ai->GetOwnerGuid().IsEmpty() ? ai : nullptr;
        }

        class spell_northgate_assist_evoker_empower : public SpellScript
        {
            bool Load() override
            {
                return FindEvokerAI(GetCaster()) != nullptr;
            }

            void StageCompleted(int32 rank)
            {
                if (AssistBotAI* ai = FindEvokerAI(GetCaster()))
                    ai->AdvanceEmpower(*GetSpell(), rank);
            }

            void Released(int32 rank)
            {
                if (AssistBotAI* ai = FindEvokerAI(GetCaster()))
                    ai->ReleaseEmpower(*GetSpell(), rank);
            }

            void Register() override
            {
                OnEmpowerStageCompleted += SpellOnEmpowerStageCompletedFn(spell_northgate_assist_evoker_empower::StageCompleted);
                OnEmpowerCompleted += SpellOnEmpowerCompletedFn(spell_northgate_assist_evoker_empower::Released);
            }
        };

        class spell_northgate_assist_evoker_impact : public SpellScript
        {
            bool Load() override
            {
                return FindEvokerAI(GetCaster()) != nullptr;
            }

            void PrepareFireBreath()
            {
                if (AssistBotAI* ai = FindEvokerAI(GetCaster()))
                    ai->PrepareFireBreathImpact(*GetSpell());
            }

            void FilterTargets(std::list<WorldObject*>& targets)
            {
                if (AssistBotAI* ai = FindEvokerAI(GetCaster()))
                    ai->FilterEvokerImpact(targets, GetSpellInfo()->Id);
            }

            void Register() override
            {
                if (m_scriptSpellId == FireBreathImpact)
                {
                    BeforeCast += SpellCastFn(spell_northgate_assist_evoker_impact::PrepareFireBreath);
                    OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_northgate_assist_evoker_impact::FilterTargets,
                        EFFECT_ALL, TARGET_UNIT_CONE_CASTER_TO_DEST_ENEMY);
                }
                else
                    OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_northgate_assist_evoker_impact::FilterTargets,
                        EFFECT_ALL, TARGET_UNIT_DEST_AREA_ENEMY);
            }
        };
    }

    bool IsEvokerEmpowerAction(AssistSpec spec, uint32 spellId, AssistSpellKind kind)
    {
        bool damage = kind == AssistSpellKind::DamageSingle || kind == AssistSpellKind::DamageAoe;
        switch (spellId)
        {
            case FireBreath: return damage;
            case EternitySurge: return spec == AssistSpec::EvokerDevastation && damage;
            case Upheaval: return spec == AssistSpec::EvokerAugmentation && damage;
            case DreamBreath: return spec == AssistSpec::EvokerPreservation && kind == AssistSpellKind::HealAoe;
            default: return false;
        }
    }

    char const* GetEvokerProfileIssue(AssistSpecProfile const& profile)
    {
        auto hasSpell = [](uint32 id) { return sSpellMgr->GetSpellInfo(id, DIFFICULTY_NONE) != nullptr; };
        auto hasEmpower = [&](uint32 id)
        {
            SpellInfo const* info = sSpellMgr->GetSpellInfo(id, DIFFICULTY_NONE);
            return info && info->IsEmpowerSpell() && info->IsChanneled() && info->EmpowerStageThresholds.size() >= 3 &&
                IsEnabledBinding(id, EmpowerScript);
        };

        if (!sCreatureDisplayInfoStore.LookupEntry(VisageDisplay(profile.spec)))
            return "missing Evoker visage display";
        if (!hasEmpower(FireBreath) || !hasSpell(FireBreathImpact) || !IsEnabledBinding(FireBreathImpact, ImpactScript) ||
            !IsEnabledBinding(FireBreath, "spell_evo_fire_breath"))
            return "missing Fire Breath empower or impact binding";
        if (!hasSpell(361500) || !IsEnabledBinding(361469, "spell_evo_living_flame") || !IsEnabledBinding(362969, ImpactScript))
            return "missing Living Flame impact";
        if (profile.spec == AssistSpec::EvokerDevastation &&
            (!hasEmpower(EternitySurge) || !hasSpell(EternitySurgeImpact) || !hasSpell(357212) ||
                !IsEnabledBinding(393568, "spell_evo_pyre") || !IsEnabledBinding(357212, ImpactScript)))
            return "missing Eternity Surge or Pyre impact";
        if (profile.spec == AssistSpec::EvokerPreservation && (!hasEmpower(DreamBreath) || !hasSpell(DreamBreathHeal)))
            return "missing Dream Breath empower or heal";
        if (profile.spec == AssistSpec::EvokerAugmentation &&
            (!hasEmpower(Upheaval) || !hasSpell(UpheavalImpact) || !IsEnabledBinding(UpheavalImpact, ImpactScript) ||
                !IsEnabledBinding(395160, ImpactScript) || !hasSpell(AugmentationEbonMight) || !hasSpell(BlisteringScales)))
            return "missing Augmentation empower or support action";
        return nullptr;
    }

    void AssistBotAI::ResetEvoker()
    {
        if (!IsEvoker(_spec))
            return;

        CancelEmpower();
        ClearAugmentation();
        _essence = MaxEssence;
        _essenceTimer = 0;
        _essenceBurstTimer = 0;
        _essenceBuilders = 0;
        _lastEvokerBuilder = 0;
        if (_inVisage)
            me->RestoreDisplayId();
        _inVisage = false;
        RefreshOutfitVisuals();
    }

    void AssistBotAI::MaintainEvokerDisplay(bool inCombat)
    {
        if (inCombat)
        {
            if (_inVisage && me->GetDisplayId() == VisageDisplay(_spec))
                me->RestoreDisplayId();
            _inVisage = false;
        }
        else if (me->GetDisplayId() == me->GetNativeDisplayId())
        {
            me->SetDisplayId(VisageDisplay(_spec));
            _inVisage = true;
        }
        RefreshOutfitVisuals();
    }

    void AssistBotAI::TickEvoker(uint32 diff)
    {
        if (!me->IsAlive())
            return;

        uint64 elapsed = uint64(_essenceTimer) + diff;
        _essence = uint8(std::min<uint64>(MaxEssence, _essence + elapsed / 5000));
        _essenceTimer = elapsed % 5000;
        _essenceBurstTimer -= std::min(_essenceBurstTimer, diff);

        if (_empower.spell)
        {
            Spell* channel = me->GetCurrentSpell(CURRENT_CHANNELED_SPELL);
            Spell* preparing = me->GetCurrentSpell(CURRENT_GENERIC_SPELL);
            if (!GetEmpowerTarget() || ((!channel || channel->GetSpellInfo()->Id != _empower.spell) &&
                (!preparing || preparing->GetSpellInfo()->Id != _empower.spell)))
                CancelEmpower();
        }
    }

    bool AssistBotAI::CanUseEvokerResource(uint32 spellId) const
    {
        return (spellId != 11642 || me->GetLevel() < 5) && _mana >= int32(ManaCost(spellId)) &&
            (_essenceBurstTimer || _essence >= EssenceCost(spellId));
    }

    void AssistBotAI::OnEvokerCast(uint32 spellId)
    {
        if (spellId == _empower.spell)
            return; // Mana is charged when the empowered spell actually releases.

        _mana = std::max(0, _mana - int32(ManaCost(spellId)));
        if (_spec == AssistSpec::EvokerPreservation && (spellId == 361195 || spellId == 361509) && !_pendingHealTarget.IsEmpty())
            if (Unit* target = ObjectAccessor::GetUnit(*me, _pendingHealTarget))
                target->RemoveAura(Echo, me->GetGUID());
        if (uint8 cost = EssenceCost(spellId))
        {
            if (_essenceBurstTimer)
                _essenceBurstTimer = 0;
            else
                _essence = _essence > cost ? _essence - cost : 0;
        }
    }

    void AssistBotAI::OnEvokerHit(uint32 spellId)
    {
        if (me->GetLevel() < 15 || (spellId != 361500 && spellId != 362969 && spellId != 361509))
            return;

        uint32 now = GameTime::GetGameTimeMS();
        if (_lastEvokerBuilder && now - _lastEvokerBuilder < 750)
            return; // A cleave or multiple effects still count as one builder.
        _lastEvokerBuilder = now;
        if (me->HasAura(Dragonrage) || ++_essenceBuilders == 4)
        {
            _essenceBuilders = 0;
            _essenceBurstTimer = 15000;
        }
    }

    void AssistBotAI::StartEmpower(AssistSpellDef const& def, Unit& target, uint32 damage, uint32 heal, uint32 enemies)
    {
        me->GetMotionMaster()->MoveIdle();
        me->StopMoving();
        me->SetFacingToObject(&target);

        bool area = def.kind == AssistSpellKind::DamageAoe || def.kind == AssistSpellKind::HealAoe;
        uint8 rank = area ? uint8(std::clamp(enemies, 2u, 3u)) : 1;
        if (def.spellId == DreamBreath)
            rank = target.GetHealthPct() < 50.0f ? 3 : 1;
        _empower = { def.spellId, target.GetGUID(), me->GetPosition(), def.maxRange, damage, heal, rank, area };
    }

    Unit* AssistBotAI::GetEmpowerTarget() const
    {
        if (!_empower.spell || !me->IsAlive() || me->isMoving() || me->GetExactDistSq(_empower.origin) > 0.25f ||
            me->HasUnitState(UNIT_STATE_STUNNED | UNIT_STATE_CONFUSED | UNIT_STATE_FLEEING) || me->HasAuraType(SPELL_AURA_MOD_SILENCE))
            return nullptr;

        Player* owner = ObjectAccessor::FindPlayer(_ownerGuid);
        AssistSquad* squad = AssistManager::Instance().GetSquad(_ownerGuid);
        if (!owner || !me->IsInMap(owner) || !me->InSamePhase(owner) || owner->IsBeingTeleported() ||
            owner->HasStealthAura() || owner->HasInvisibilityAura() || !squad || squad->GetMode() == AssistMode::Passive ||
            !squad->FindMember(me->GetGUID()))
            return nullptr;

        Unit* target = ObjectAccessor::GetUnit(*me, _empower.target);
        if (!IsNearby(me, target, _empower.range))
            return nullptr;

        bool allowed = _empower.heal ? me->IsValidAssistTarget(target) && squad->IsAlly(target->GetGUID(), owner)
            : me->IsValidAttackTarget(target) &&
                (owner->IsInCombatWith(target) || me->IsInCombatWith(target) || squad->GetForcedTarget() == target->GetGUID() ||
                    (squad->GetMode() != AssistMode::Slave && std::ranges::any_of(squad->GetMembers(), [&](AssistMember const& member)
                    {
                        return target->IsInCombatWith(ObjectAccessor::GetUnit(*me, member.guid));
                    })));
        return allowed ? target : nullptr;
    }

    void AssistBotAI::CancelEmpower()
    {
        if (!_empower.spell)
            return;

        uint32 id = _empower.spell;
        _empower = {};
        CancelStageFourCast(id);
        _spellCooldowns[id] = 1000;
        for (CurrentSpellTypes slot : { CURRENT_GENERIC_SPELL, CURRENT_CHANNELED_SPELL })
            if (Spell* spell = me->GetCurrentSpell(slot); spell && spell->GetSpellInfo()->Id == id)
                me->InterruptSpell(slot);
    }

    void AssistBotAI::OnChannelFinished(SpellInfo const* spell)
    {
        if (_empower.spell == spell->Id)
            _empower = {};
    }

    void AssistBotAI::AdvanceEmpower(Spell& spell, int32 rank)
    {
        if (_empower.spell == spell.GetSpellInfo()->Id && rank >= _empower.rank && GetEmpowerTarget())
            spell.SetEmpowerReleasedByClient(true); // The same server release flag that player input sets.
    }

    void AssistBotAI::ReleaseEmpower(Spell& spell, int32 rank)
    {
        if (_empower.spell != spell.GetSpellInfo()->Id || rank < _empower.rank)
            return;
        Unit* target = GetEmpowerTarget();
        if (!target)
            return;

        uint32 id = _empower.spell;
        _mana = std::max(0, _mana - int32(ManaCost(id)));
        StageFourImpact& impact = _stageFourImpacts[_stageFourImpactSlot];
        if (impact.spell == id)
        {
            impact.start = GameTime::GetGameTimeMS();
            impact.targetLimit = _empower.area ? _empower.rank : 1;
        }

        // The native Fire Breath completion hook owns its fire cone and DoT.
        if (id == FireBreath)
            return;

        CastSpellExtraArgs args(TRIGGERED_FULL_MASK);
        args.SetTriggeringSpell(&spell);
        if (id == DreamBreath)
        {
            Player* owner = ObjectAccessor::FindPlayer(_ownerGuid);
            AssistSquad const* squad = AssistManager::Instance().GetSquad(_ownerGuid);
            std::vector<Unit*> allies = squad->GetAllies(owner);
            std::erase_if(allies, [&](Unit const* ally)
            {
                return !IsNearby(me, ally, EvokerRange) || !me->IsValidAssistTarget(ally) ||
                    !target->IsWithinDistInMap(ally, 15.0f) || ally->GetHealthPct() >= 95.0f;
            });
            std::ranges::sort(allies, {}, &Unit::GetHealthPct);
            uint32 ticks = _empower.rank == 3 ? 1 : 3;
            uint32 directPct = _empower.rank == 3 ? 75 : 30;
            for (Unit* ally : std::span(allies).first(std::min<size_t>(allies.size(), 3)))
            {
                uint32 heal = uint32(double(_empower.heal) * ally->GetMaxHealth() / std::max<uint64>(1, target->GetMaxHealth()));
                CastSpellExtraArgs healArgs = args;
                healArgs.AddSpellMod(SPELLVALUE_BASE_POINT2, std::max(1u, heal * directPct / 100));
                healArgs.AddSpellMod(SPELLVALUE_BASE_POINT0, std::max(1u, heal * (100 - directPct) / (100 * ticks)));
                healArgs.AddSpellMod(SPELLVALUE_DURATION, 2000 * ticks);
                me->CastSpell(ally, DreamBreathHeal, healArgs);
            }
            return;
        }

        if (id == Upheaval)
        {
            args.AddSpellMod(SPELLVALUE_BASE_POINT1, _empower.damage);
            args.AddSpellMod(SPELLVALUE_MAX_TARGETS, impact.targetLimit);
            CastSpellTargetArg castTarget(target);
            castTarget.Targets->SetDst(target->GetPosition());
            me->CastSpell(castTarget, UpheavalImpact, args);
            return;
        }

        if (id == EternitySurge)
        {
            args.AddSpellMod(SPELLVALUE_BASE_POINT1, _empower.damage);
            me->CastSpell(target, EternitySurgeImpact, args);
            if (impact.targetLimit > 1)
            {
                Player* owner = ObjectAccessor::FindPlayer(_ownerGuid);
                AssistSquad const* squad = AssistManager::Instance().GetSquad(_ownerGuid);
                uint8 remaining = impact.targetLimit - 1;
                for (Unit* enemy : squad->GetCombatEnemies(owner))
                    if (enemy != target && target->IsWithinDistInMap(enemy, 10.0f) &&
                        IsNearby(me, enemy, EvokerRange) && me->IsValidAttackTarget(enemy))
                    {
                        me->CastSpell(enemy, EternitySurgeImpact, args);
                        if (!--remaining)
                            break;
                    }
            }
        }
    }

    void AssistBotAI::PrepareFireBreathImpact(Spell& spell)
    {
        if (_empower.spell != FireBreath || !GetEmpowerTarget())
            return;

        uint32 rank = _empower.rank;
        uint32 direct = std::max(1u, _empower.damage * (15 + 20 * rank) / 100);
        uint32 ticks = 10 - (rank - 1) * 3;
        StageFourImpact& impact = _stageFourImpacts[_stageFourImpactSlot];
        if (impact.spell == FireBreath)
            impact.amount = direct;
        spell.SetSpellValue({ SPELLVALUE_BASE_POINT0, float(direct) });
        spell.SetSpellValue({ SPELLVALUE_BASE_POINT1, float(std::max(1u, (_empower.damage - direct) / ticks)) });
        spell.SetSpellValue({ SPELLVALUE_DURATION, int32(2000 * ticks) });
    }

    void AssistBotAI::FilterEvokerImpact(std::list<WorldObject*>& targets, uint32 spellId) const
    {
        Player* owner = ObjectAccessor::FindPlayer(_ownerGuid);
        AssistSquad const* squad = AssistManager::Instance().GetSquad(_ownerGuid);
        if (!owner || !squad || !me->IsInMap(owner) || squad->GetMode() == AssistMode::Passive)
        {
            targets.clear();
            return;
        }

        bool empowered = spellId == FireBreathImpact || spellId == UpheavalImpact;
        Unit* primary = empowered ? GetEmpowerTarget() : nullptr;
        if (empowered && !primary)
        {
            targets.clear();
            return;
        }

        std::vector<Unit*> enemies = squad->GetCombatEnemies(owner);
        targets.remove_if([&](WorldObject const* object)
        {
            Unit const* target = object ? object->ToUnit() : nullptr;
            return !IsNearby(me, target, EvokerRange) || !me->IsValidAttackTarget(target) ||
                (primary && !_empower.area && target != primary) ||
                std::ranges::find(enemies, target) == enemies.end();
        });
        if (primary)
            targets.sort([primary](WorldObject const* a, WorldObject const* b)
            {
                return primary->GetExactDistSq(a) < primary->GetExactDistSq(b);
            });
        size_t cap = spellId == 362969 ? 2 : 5;
        if (empowered)
            cap = _empower.area ? _empower.rank : 1;
        if (spellId == 395160)
        {
            StageFourImpact const& impact = _stageFourImpacts[_stageFourImpactSlot];
            if (impact.spell == spellId && !impact.target.IsEmpty())
                targets.remove_if([&](WorldObject const* target) { return target->GetGUID() != impact.target; });
        }
        if (targets.size() > cap)
            targets.resize(cap);
    }

    bool AssistBotAI::TryAugmentationBuff(uint32 spellId, AssistSquad* squad)
    {
        Player* owner = ObjectAccessor::FindPlayer(_ownerGuid);
        SpellInfo const* spell = sSpellMgr->GetSpellInfo(spellId, DIFFICULTY_NONE);
        if (!owner || !squad || !spell || !squad->IsOwnerOrSquadInCombat(owner))
            return false;

        auto eligible = [&](Unit const* ally)
        {
            return IsNearby(me, ally, EvokerRange) && me->IsValidAssistTarget(ally) && !ally->HasAura(spellId);
        };
        auto apply = [&](Unit* ally, uint32 mask, int32 duration)
        {
            Aura* aura = me->AddAura(spell, mask, ally);
            if (aura)
            {
                aura->SetMaxDuration(duration);
                aura->SetDuration(duration);
                PlaySpellVisual(spell, ally, false);
            }
            return aura;
        };

        if (spellId == AugmentationEbonMight)
        {
            uint8 count = 0;
            auto tryBuff = [&](Unit* ally)
            {
                // Effect 1 is the support marker. Output comes from the companion's capped credit.
                if (eligible(ally) && apply(ally, 1u << EFFECT_1, 12000))
                    _ebonMightTargets[count++] = ally->GetGUID();
            };
            tryBuff(owner);
            for (AssistMember const& member : squad->GetMembers())
            {
                if (count == _ebonMightTargets.size())
                    break;
                if (member.spec != AssistSpec::EvokerAugmentation &&
                    (member.role == AssistRole::MeleeDps || member.role == AssistRole::RangedDps))
                    tryBuff(ObjectAccessor::GetUnit(*me, member.guid));
            }
            return count != 0;
        }

        Unit* recipient = eligible(owner) && owner->GetHealthPct() < 75.0f ? owner : nullptr;
        for (AssistMember const& member : squad->GetMembers())
            if (member.role == AssistRole::Tank)
                if (Unit* tank = ObjectAccessor::GetUnit(*me, member.guid); eligible(tank) &&
                    tank->IsInCombat() && (!recipient || tank->GetHealthPct() < recipient->GetHealthPct()))
                    recipient = tank;
        if (!recipient)
            return false;
        uint32 bonusArmor = recipient->GetArmor() / 10;
        if (bonusArmor)
            if (Aura* aura = apply(recipient, 1u << EFFECT_0, 10000))
            {
                if (AuraEffect* armor = aura->GetEffect(EFFECT_0))
                {
                    armor->ChangeAmount(float(bonusArmor));
                    armor->SetCanBeRecalculated(false);
                }
                _scalesTarget = recipient->GetGUID();
                return true;
            }
        return false;
    }

    void AssistBotAI::RecordEbonMightDamage(Unit const& attacker, Unit const& victim, uint32 damage)
    {
        if (_spec != AssistSpec::EvokerAugmentation || _scripted || !IsNearby(me, &attacker, EvokerRange) ||
            !IsNearby(me, &victim, EvokerRange) || !me->IsValidAttackTarget(&victim) || !attacker.IsInCombatWith(&victim) ||
            std::ranges::find(_ebonMightTargets, attacker.GetGUID()) == _ebonMightTargets.end() ||
            (!_supportVictim.IsEmpty() && _supportVictim != victim.GetGUID()))
            return;

        Player* owner = ObjectAccessor::FindPlayer(_ownerGuid);
        AssistSquad const* squad = AssistManager::Instance().GetSquad(_ownerGuid);
        if (!owner || !me->IsInMap(owner) || !me->InSamePhase(owner) || owner->IsBeingTeleported() ||
            owner->HasStealthAura() || owner->HasInvisibilityAura() || !squad || squad->GetMode() == AssistMode::Passive ||
            !squad->FindMember(me->GetGUID()) || (attacker.GetGUID() != _ownerGuid && !squad->FindMember(attacker.GetGUID())))
            return;

        uint32 now = GameTime::GetGameTimeMS();
        uint32 period = std::max(500u, AssistManager::Instance().GetConfig().gcdMs);
        if (now - _supportBudgetStart >= period)
        {
            _supportBudgetStart = now;
            _supportBudgetUsed = 0;
        }
        uint32 budget = uint32(_abilityDamage * (1.0f - AugmentationPersonalShare));
        uint32 credit = std::min(damage / 20, budget - std::min(budget, _supportBudgetUsed));
        if (credit)
        {
            _supportBudgetUsed += credit;
            _supportCredit += credit;
            _supportVictim = victim.GetGUID();
        }
    }

    void AssistBotAI::UpdateAugmentation()
    {
        Player* owner = ObjectAccessor::FindPlayer(_ownerGuid);
        if (!owner || !me->IsInMap(owner) || !me->InSamePhase(owner) || owner->IsBeingTeleported() ||
            owner->HasStealthAura() || owner->HasInvisibilityAura())
        {
            ClearAugmentation();
            return;
        }

        auto validateRecipient = [&](ObjectGuid& guid, uint32 spellId)
        {
            if (guid.IsEmpty())
                return;
            Unit* ally = ObjectAccessor::GetUnit(*me, guid);
            if (!IsNearby(me, ally, EvokerRange) || !me->IsValidAssistTarget(ally))
            {
                if (ally)
                    ally->RemoveAura(spellId, me->GetGUID());
                guid.Clear();
            }
            else if (!ally->HasAura(spellId, me->GetGUID()))
                guid.Clear();
        };
        for (ObjectGuid& guid : _ebonMightTargets)
            validateRecipient(guid, AugmentationEbonMight);
        validateRecipient(_scalesTarget, BlisteringScales);

        uint32 credit = std::exchange(_supportCredit, 0);
        ObjectGuid victim = std::exchange(_supportVictim, ObjectGuid::Empty);
        if (!credit)
            return;

        Unit* target = ObjectAccessor::GetUnit(*me, victim);
        if (IsNearby(me, target, EvokerRange) && me->IsValidAttackTarget(target) && target->IsInCombat())
            if (SpellInfo const* spell = sSpellMgr->GetSpellInfo(AugmentationEbonMight, DIFFICULTY_NONE))
                DealScaledDamage(target, credit, spell);
    }

    void AssistBotAI::ClearAugmentation()
    {
        for (ObjectGuid& guid : _ebonMightTargets)
        {
            if (!guid.IsEmpty())
                if (Unit* ally = ObjectAccessor::GetUnit(*me, guid))
                    ally->RemoveAura(AugmentationEbonMight, me->GetGUID());
            guid.Clear();
        }
        if (!_scalesTarget.IsEmpty())
            if (Unit* ally = ObjectAccessor::GetUnit(*me, _scalesTarget))
                ally->RemoveAura(BlisteringScales, me->GetGUID());
        _scalesTarget.Clear();
        _supportVictim.Clear();
        _supportCredit = 0;
        _supportBudgetUsed = 0;
        _supportBudgetStart = 0;
    }

    void RegisterEvokerSpells()
    {
        RegisterSpellScript(spell_northgate_assist_evoker_empower);
        RegisterSpellScript(spell_northgate_assist_evoker_impact);
    }
}
