/*
 * NorthgateAssist - Shaman, Monk, Demon Hunter and Druid class mechanics
 */

#include "AssistBotAI.h"
#include "AssistManager.h"
#include "AssistSquad.h"
#include "Creature.h"
#include "DB2Stores.h"
#include "GameTime.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "Random.h"
#include "SpellAuras.h"
#include "SpellAuraEffects.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include <algorithm>
#include <numeric>

namespace NorthgateAssist
{
    namespace
    {
        constexpr uint32 StaggerDamage = 124255;
        constexpr uint32 HealingStream = 52042;
        constexpr uint32 HealingTide = 114942;
        constexpr uint32 YulonHeal = 343737; // Soothing Breath.
        constexpr uint32 CapacitorStun = 118905;
        constexpr uint32 SurgingPulse = 77478;
        constexpr uint32 HavocForm = 162264;
        constexpr uint32 VengeanceForm = 187827;
        constexpr uint32 DevourerForm = 1217607;
        constexpr uint8 MaxPackTargets = 5;

        struct TimedSummon
        {
            uint32 entry = 0;
            uint32 duration = 0;
            uint32 pulse = 0;
            uint32 firstPulse = 0;
            uint32 interval = 0;
        };

        TimedSummon GetTimedSummon(AssistSpec spec, uint32 spell)
        {
            switch (spec)
            {
                case AssistSpec::ShamanElemental:
                    if (spell == 192058) return { 61245, 3000, CapacitorStun, 2000, 0 };
                    break;
                case AssistSpec::ShamanEnhancement:
                    if (spell == 444995) return { 225409, 20000, SurgingPulse, 1500, 2000 };
                    if (spell == 51533) return { 29264, 15000 };
                    break;
                case AssistSpec::ShamanRestoration:
                    if (spell == 5394) return { 3527, 15000, HealingStream, 1500, 2000 };
                    if (spell == 108280) return { 59764, 10000, HealingTide, 1500, 2000 };
                    break;
                case AssistSpec::MonkBrewmaster:
                    if (spell == 132578) return { 73967, 20000 };
                    break;
                case AssistSpec::MonkMistweaver:
                    if (spell == 322118) return { 165374, 20000, YulonHeal, 1500, 2000 };
                    break;
                case AssistSpec::MonkWindwalker:
                    if (spell == 123904) return { 63508, 20000 };
                    break;
                default:
                    break;
            }
            return {};
        }

        uint32 FormAura(AssistSpec spec)
        {
            switch (spec)
            {
                case AssistSpec::DruidFeral: return 768;
                case AssistSpec::DruidGuardian: return 5487;
                case AssistSpec::DruidBalance: return 24858;
                case AssistSpec::DemonHunterHavoc: return HavocForm;
                case AssistSpec::DemonHunterVengeance: return VengeanceForm;
                case AssistSpec::DemonHunterDevourer: return DevourerForm;
                default: return 0;
            }
        }

        int32 EnergyCost(AssistSpec spec, uint32 spell)
        {
            if (spec == AssistSpec::DruidFeral)
                switch (spell)
                {
                    case 5221: return 40;
                    case 1822: case 22568: case 106785: return 35;
                    case 1079: return 20;
                    default: return 0;
                }
            if (spec == AssistSpec::MonkBrewmaster && spell == 121253)
                return 40;
            if ((spec == AssistSpec::MonkBrewmaster || spec == AssistSpec::MonkWindwalker) && spell == 100780)
                return spec == AssistSpec::MonkBrewmaster ? 25 : 50;
            return 0;
        }

        int32 ManaCost(uint32 spell)
        {
            switch (spell)
            {
                case 774: case 119611: case 77472: case 77130: case 115450: case 88423: case 5394: return 30;
                case 116670: case 61295: case 33763: return 40;
                case 18562: case 102342: return 50;
                case 8004: case 8936: case 124682: return 70;
                case 1064: case 48438: case 108280: case 322118: return 100;
                case 115310: return 120;
                default: return 0;
            }
        }

        uint8 ImpactCount(uint32 spell)
        {
            switch (spell)
            {
                case 162794: case 201427: case 17364: case 263642: return 2;
                case 188499: case 210152: case 113656: case 101546: return 4;
                case 61882: return 7;
                case 191034: return 8;
                case 198013: case 212084: return 10;
                case 473728: return 12;
                default: return 1;
            }
        }

        bool IsImpactOf(uint32 spell, uint32 hit)
        {
            switch (spell)
            {
                case 361469: return hit == 361500;
                case 357208: return hit == 357209;
                case 359073: return hit == 359077;
                case 396286: return hit == 396288;
                case 357211: return hit == 357212;
                case 51505: return hit == 285452;
                case 17364: return hit == 32175 || hit == 32176;
                case 61882: return hit == 77478;
                case 93402: return hit == 164815;
                case 8921: return hit == 8921 || hit == 164812;
                case 107428: return hit == 185099;
                case 101546: return hit == 107270;
                case 113656: return hit == 117418 || hit == 113656;
                case 185123: return hit == 337819;
                case 162794: return hit == 222031 || hit == 199547;
                case 201427: return hit == 227518 || hit == 201428;
                case 188499: return hit == 199552 || hit == 200685;
                case 210152: return hit == 210153 || hit == 210155;
                case 198013: return hit == 198030;
                case 212084: return hit == 212105;
                case 263642: return hit == 225919 || hit == 225921;
                case 228477: return hit == 228478;
                case 204596: return hit == 204598;
                case 189110: return hit == 189112;
                case 1226019: return hit == 1225823;
                case 1245453: return hit == 1245455;
                case 473728: return hit == 1213649;
                case 191034: return hit == 191037;
                default: return spell == hit;
            }
        }

        bool HasAreaDamage(uint32 spell)
        {
            switch (spell)
            {
                case 61882: case 187874: case 101546: case 113656: case 188499: case 210152:
                case 198013: case 212084: case 204596: case 228477: case 473728: case 1239127:
                case 1221162: case 191034: case 194153: case 93402: case 121253:
                case 115181: case 77758: case 204066: case 106785: return true;
                default: return false;
            }
        }

        bool HasOwnedHot(Unit const* target, ObjectGuid caster)
        {
            return target->HasAura(774, caster) || target->HasAura(8936, caster) || target->HasAura(33763, caster) ||
                target->HasAura(48438, caster);
        }

        void SendVisual(Unit* source, Unit* target, SpellInfo const* spell)
        {
            if (SpellXSpellVisualEntry const* visual = sSpellXSpellVisualStore.LookupEntry(spell->GetSpellXSpellVisualId(source)))
                source->SendPlaySpellVisual(target, visual->SpellVisualID, 0, 0, 0);
        }
    }

    char const* GetStageFourProfileIssue(AssistSpecProfile const& profile)
    {
        if (uint32 form = FormAura(profile.spec))
        {
            SpellInfo const* info = sSpellMgr->GetSpellInfo(form, DIFFICULTY_NONE);
            if (!info)
                return "missing class form";
            if (profile.formPolicy != AssistFormPolicy::None)
            {
                auto const& effects = info->GetEffects();
                auto shape = std::ranges::find_if(effects, [](SpellEffectInfo const& effect)
                {
                    return effect.IsAura(SPELL_AURA_MOD_SHAPESHIFT);
                });
                SpellShapeshiftFormEntry const* entry = shape != effects.end() ? sSpellShapeshiftFormStore.LookupEntry(shape->MiscValue) : nullptr;
                if (!entry || !sCreatureDisplayInfoStore.LookupEntry(entry->CreatureDisplayID))
                    return "missing shapeshift display";
            }
            else
            {
                SpellEffectInfo const& transform = info->GetEffect(profile.spec == AssistSpec::DemonHunterDevourer ? EFFECT_12 : EFFECT_0);
                if (!transform.IsAura(SPELL_AURA_TRANSFORM) || !IsAssistSummonSourceAvailable(transform.MiscValue))
                    return "missing Metamorphosis display";
            }
        }
        for (AssistSpellDef const& spell : profile.legacySpells)
        {
            TimedSummon summon = GetTimedSummon(profile.spec, spell.spellId);
            if (summon.entry && (!HasAssistSummonProxy() || !IsAssistSummonSourceAvailable(summon.entry) ||
                (summon.pulse && !sSpellMgr->GetSpellInfo(summon.pulse, DIFFICULTY_NONE))))
                return "missing class summon or pulse";
        }
        return nullptr;
    }

    void AssistBotAI::SetFormEquipment(bool hidden)
    {
        if (_formEquipmentHidden == hidden)
            return;
        _formEquipmentHidden = hidden;
        for (uint32 slot = 0; slot < _outfitItems.size(); ++slot)
            me->SetVirtualItem(slot, hidden ? 0 : _outfitItems[slot]);
    }

    void AssistBotAI::MaintainForm(bool inCombat, bool ownerHidden)
    {
        if (GetProfile().formPolicy == AssistFormPolicy::None)
        {
            if (_formSpell && (!me->HasAura(_formSpell) || !inCombat))
            {
                me->RemoveAurasDueToSpell(_formSpell);
                _formSpell = 0;
                me->RestoreDisplayId();
                _starSouls = 0;
            }
            return;
        }

        uint32 form = FormAura(_spec);
        uint8 unlock = _spec == AssistSpec::DruidFeral ? 5 : _spec == AssistSpec::DruidGuardian ? 8 : 15;
        bool shouldShift = me->GetLevel() >= unlock && (inCombat || (_spec == AssistSpec::DruidFeral && ownerHidden));
        if (shouldShift && !me->HasAura(form) && !me->GetTransformSpell() && !_classAuraTimer)
        {
            // Use the shapeshift effect. Creature health, threat and resources have companion tuning.
            if (SpellInfo const* info = sSpellMgr->GetSpellInfo(form, DIFFICULTY_NONE))
                for (SpellEffectInfo const& effect : info->GetEffects())
                    if (effect.IsAura(SPELL_AURA_MOD_SHAPESHIFT) && me->AddAura(info, 1u << effect.EffectIndex, me))
                    {
                        _formSpell = form;
                        SetFormEquipment(true);
                        break;
                    }
            _classAuraTimer = 1000;
        }
        else if (!shouldShift && _formSpell)
        {
            me->RemoveAurasDueToSpell(_formSpell);
            _formSpell = 0;
            me->RestoreDisplayId();
            SetFormEquipment(false);
        }
    }

    void AssistBotAI::ResetStageFour()
    {
        if (!UsesStageFourCombat(_spec))
            return;
        if (_formSpell)
            me->RemoveAurasDueToSpell(_formSpell);
        _formSpell = 0;
        SetFormEquipment(false);
        LeaveStealth();
        if (_spec == AssistSpec::DruidBalance)
        {
            me->RemoveAurasDueToSpell(48517);
            me->RemoveAurasDueToSpell(48518);
            me->RemoveAurasDueToSpell(194223);
        }
        if (!_lifebloomTarget.IsEmpty() && me->IsInWorld())
            if (Unit* ally = ObjectAccessor::GetUnit(*me, _lifebloomTarget))
                ally->RemoveAurasDueToSpell(33763, me->GetGUID(), 0, AURA_REMOVE_BY_DEATH);

        _lifebloomTarget.Clear();
        _stageFourImpacts.fill({});
        _stageFourAction = 0;
        _energy = 100;
        _mana = 1000;
        _souls = 0;
        _starSouls = 0;
        _eclipseCasts = 0;
        _lunarEclipseNext = true;
        _lavaSurge = false;
        _lastMonkAttack = 0;
        _stagger.fill(0);
        _staggerTimer = 0;
        _staggerSlot = 0;
        _staggerAttacker.Clear();
        _stageFourPowerTimer = 0;
        _periodicBudget = 0;
        _periodicBudgetStart = 0;
    }

    void AssistBotAI::DeferStagger(Unit const* attacker, uint32& damage, DamageEffectType type, SpellInfo const* spell)
    {
        if (!attacker || attacker == me || type == NODAMAGE || !damage || me->GetLevel() < 10)
            return;
        bool physical = !spell || (spell->GetSchoolMask() & SPELL_SCHOOL_MASK_NORMAL);
        uint64 cap = me->GetMaxHealth() / 2;
        uint64 current = std::accumulate(_stagger.begin(), _stagger.end(), uint64(0));
        uint32 deferred = static_cast<uint32>(std::min<uint64>(damage * (physical ? 30ull : 12ull) / 100u,
            cap - std::min(cap, current)));
        if (!deferred)
            return;
        damage -= deferred;
        _staggerAttacker = attacker->GetGUID();
        auto const installments = static_cast<uint32>(_stagger.size());
        for (uint32 i = 0; i < installments; ++i)
            _stagger[(_staggerSlot + i) % installments] += deferred / installments + (i < deferred % installments ? 1 : 0);
    }

    void AssistBotAI::TickStageFour(uint32 diff)
    {
        if (!me->IsAlive())
            return;

        if (_spec == AssistSpec::MonkBrewmaster)
        {
            uint64 staggerElapsed = uint64(_staggerTimer) + diff;
            uint32 ticks = static_cast<uint32>(std::min<uint64>(staggerElapsed / IN_MILLISECONDS, _stagger.size()));
            _staggerTimer = staggerElapsed % IN_MILLISECONDS;
            uint32 due = 0;
            for (uint32 i = 0; i < ticks; ++i)
            {
                due += std::exchange(_stagger[_staggerSlot], 0);
                _staggerSlot = (_staggerSlot + 1) % _stagger.size();
            }
            if (due)
            {
                SpellInfo const* info = sSpellMgr->GetSpellInfo(StaggerDamage, DIFFICULTY_NONE);
                Unit* attacker = ObjectAccessor::GetUnit(*me, _staggerAttacker);
                // The original hit already passed armor, absorbs and companion mitigation.
                if (info)
                {
                    SpellNonMeleeDamage log(attacker ? attacker : me, me, info, {}, SPELL_SCHOOL_MASK_NORMAL);
                    log.damage = due;
                    me->SendSpellNonMeleeDamageLog(&log);
                }
                Unit::DealDamage(attacker, me, due, nullptr, NODAMAGE, SPELL_SCHOOL_MASK_NORMAL, info, false);
                if (!me->IsAlive())
                    return;
            }
        }

        uint64 elapsed = uint64(_stageFourPowerTimer) + diff;
        if (elapsed < 200)
        {
            _stageFourPowerTimer = static_cast<uint32>(elapsed);
            return;
        }
        _stageFourPowerTimer = elapsed % 200;
        int32 intervals = static_cast<int32>(std::min<uint64>(elapsed / 200, 100));

        if (_spec == AssistSpec::DruidFeral || _spec == AssistSpec::MonkWindwalker || _spec == AssistSpec::MonkBrewmaster)
        {
            _energy = std::min(100, _energy + (me->HasAura(1249625) ? 4 : 2) * intervals);
            if (_spec != AssistSpec::DruidFeral)
                me->SetPowerType(POWER_ENERGY);
            if (me->GetPowerType() == POWER_ENERGY)
            {
                me->SetMaxPower(POWER_ENERGY, 100);
                me->SetPower(POWER_ENERGY, _energy);
            }
        }
        if (GetProfile().role == AssistRole::Healer)
        {
            _mana = std::min(1000, _mana + (me->IsInCombat() ? 5 : 30) * intervals);
            if (me->GetPowerType() == POWER_MANA && me->GetMaxPower(POWER_MANA) > 0)
                me->SetPower(POWER_MANA, me->CountPctFromMaxPower(POWER_MANA, _mana / 10));
        }

        Powers power = POWER_MANA;
        switch (_spec)
        {
            case AssistSpec::DruidGuardian:
                if (_formSpell && me->GetPowerType() == POWER_RAGE)
                {
                    me->SetMaxPower(POWER_RAGE, 1000);
                    me->SetPower(POWER_RAGE, 10 * _classResource);
                }
                if (!me->IsInCombat())
                    _classResource = 0;
                return;
            case AssistSpec::DruidBalance: power = POWER_LUNAR_POWER; break;
            case AssistSpec::ShamanElemental: power = POWER_MAELSTROM; break;
            case AssistSpec::DemonHunterDevourer:
                if (_formSpell && me->HasAura(_formSpell))
                {
                    _classResource = std::max(0, _classResource - 2 * intervals);
                    if (!_classResource)
                    {
                        me->RemoveAurasDueToSpell(_formSpell);
                        _formSpell = 0;
                        _starSouls = 0;
                    }
                }
                power = POWER_FURY;
                break;
            case AssistSpec::DemonHunterHavoc:
            case AssistSpec::DemonHunterVengeance: power = POWER_FURY; break;
            default: return;
        }
        // Some client powers are player-only. Combat uses local state in either case.
        me->SetPowerType(power);
        if (me->GetPowerType() == power)
        {
            me->SetMaxPower(power, 100);
            me->SetPower(power, _classResource);
        }
    }

    bool AssistBotAI::CanUseStageFourResource(uint32 spellId, Unit const* target)
    {
        if (IsEvoker(_spec))
            return CanUseEvokerResource(spellId);
        int32 energyCost = EnergyCost(_spec, spellId);
        if (_spec == AssistSpec::DruidFeral && me->HasAura(343223))
            energyCost = energyCost * 4 / 5;
        if (_energy < energyCost)
            return false;
        if (spellId == 11642 && me->GetLevel() >= 5)
            return false;
        if (GetProfile().role == AssistRole::Healer &&
            (_mana < ManaCost(spellId) || (spellId == 18562 && !HasOwnedHot(target, me->GetGUID()))))
            return false;

        switch (_spec)
        {
            case AssistSpec::DruidFeral:
                if (me->IsValidAttackTarget(target) && _comboTarget != target->GetGUID())
                {
                    _comboTarget = target->GetGUID();
                    _classResource = 0;
                }
                me->SetMaxPower(POWER_COMBO_POINTS, 5);
                me->SetPower(POWER_COMBO_POINTS, _classResource);
                return (spellId != 1079 && spellId != 22568) || _classResource >= 4;
            case AssistSpec::DruidGuardian:
                if (spellId == 5176) return _formSpell == 0;
                if (spellId == 22842) return _classResource >= 10;
                if (spellId == 192081 || spellId == 6807) return _classResource >= 40;
                break;
            case AssistSpec::DruidBalance:
                if (spellId == 191034 || spellId == 78674) return _classResource >= 40;
                if (spellId == 5176 && me->GetLevel() >= 10) return false;
                if (me->HasAura(194223)) return true;
                if (spellId == 190984 && me->HasAura(48518)) return false;
                if (spellId == 194153 && me->HasAura(48517)) return false;
                if (spellId == 194153 && !me->HasAura(48518) && _lunarEclipseNext)
                    return false;
                break;
            case AssistSpec::ShamanElemental:
                if (spellId == 61882 || spellId == 8042) return _classResource >= 60;
                break;
            case AssistSpec::ShamanEnhancement:
                if (spellId == 188196 || spellId == 188443) return _classResource >= 5;
                break;
            case AssistSpec::MonkBrewmaster:
                if (spellId == 119582)
                    return std::accumulate(_stagger.begin(), _stagger.end(), uint64(0)) >= me->GetMaxHealth() * 0.06f;
                break;
            case AssistSpec::MonkWindwalker:
                if (spellId == 113656) return _classResource >= 3;
                if (spellId == 107428 || spellId == 101546) return _classResource >= 2;
                if (spellId == 100784) return _classResource >= 1;
                break;
            case AssistSpec::DemonHunterHavoc:
                if (spellId == 162794 || spellId == 198013) return _classResource >= 40;
                if (spellId == 188499) return _classResource >= 35;
                break;
            case AssistSpec::DemonHunterVengeance:
                if (spellId == 228477) return _classResource >= 30 && _souls;
                if (spellId == 212084) return _classResource >= 50;
                break;
            case AssistSpec::DemonHunterDevourer:
                if (spellId == 1217605) return !me->HasAura(DevourerForm) && _classResource >= 100 && _souls >= 5;
                if (spellId == 1221162) return me->HasAura(DevourerForm) && _starSouls >= 8;
                if (spellId == 1226019 || spellId == 1239127) return _souls >= 2;
                if (spellId == 473728) return _classResource >= 30;
                break;
            default:
                break;
        }
        return true;
    }

    bool AssistBotAI::WantsCloseRange(uint32 enemyCount) const
    {
        return _spec == AssistSpec::DemonHunterDevourer && (me->GetLevel() < 10 ||
            (me->GetLevel() >= 35 && enemyCount >= 2 && _souls >= 2 && !_spellCooldowns.contains(1239127)));
    }

    void AssistBotAI::OnStageFourCast(uint32 spellId)
    {
        if (IsEvoker(_spec))
        {
            OnEvokerCast(spellId);
            return;
        }
        int32 energyCost = EnergyCost(_spec, spellId);
        if (_spec == AssistSpec::DruidFeral && me->HasAura(343223))
            energyCost = energyCost * 4 / 5;
        _energy = std::max(0, _energy - energyCost);
        if (GetProfile().role == AssistRole::Healer)
            _mana = std::max(0, _mana - ManaCost(spellId));
        int32 delta = 0;
        int32 cap = 100;
        switch (_spec)
        {
            case AssistSpec::DruidFeral:
                if (spellId == 1079 || spellId == 22568) _classResource = 0;
                if (spellId == 5217) _energy = std::min(100, _energy + 50);
                return;
            case AssistSpec::DruidGuardian:
                if (spellId == 33917) delta = 18;
                if (spellId == 77758) delta = 6;
                if (spellId == 192081 || spellId == 6807) delta = -40;
                if (spellId == 22842) delta = -10;
                break;
            case AssistSpec::DruidBalance:
                if (spellId == 78674 || spellId == 191034) delta = -40;
                if (spellId == 8921 || spellId == 93402) delta = 4;
                if (spellId == 190984 || spellId == 194153)
                {
                    delta = spellId == 194153 ? 12 : 8;
                    if (!me->HasAura(48517) && !me->HasAura(48518) && !me->HasAura(194223) && ++_eclipseCasts >= 2)
                    {
                        me->AddAura(_lunarEclipseNext ? 48518 : 48517, me);
                        _eclipseCasts = 0;
                        _lunarEclipseNext = !_lunarEclipseNext;
                    }
                }
                break;
            case AssistSpec::ShamanElemental:
                if (spellId == 1219480) _formSpell = spellId;
                if (spellId == 8042 || spellId == 61882) delta = -60;
                if (spellId == 188196) delta = 8;
                if (spellId == 188443) delta = 14;
                if (spellId == 51505)
                {
                    delta = 12;
                    _lavaSurge = false;
                }
                break;
            case AssistSpec::ShamanEnhancement:
                cap = 10;
                if (spellId == 17364) delta = 2;
                if (spellId == 60103 || spellId == 187874) delta = 1;
                if (spellId == 188196 || spellId == 188443) delta = -5;
                if (spellId == 51533) delta = 3;
                break;
            case AssistSpec::MonkWindwalker:
                cap = 6;
                if (spellId == 100780 || spellId == 1249625) delta = 2;
                if (spellId == 113656) delta = -3;
                if (spellId == 107428 || spellId == 101546) delta = -2;
                if (spellId == 100784) delta = -1;
                if (spellId == 100780 || delta < 0)
                    _lastMonkAttack = spellId;
                break;
            case AssistSpec::DemonHunterHavoc:
                if (spellId == 162243) delta = 26;
                if (spellId == 162794 || spellId == 198013) delta = -40;
                if (spellId == 188499) delta = -35;
                break;
            case AssistSpec::DemonHunterVengeance:
                if (spellId == 203782) delta = 12;
                if (spellId == 263642) delta = 25;
                if (spellId == 228477)
                {
                    delta = -30;
                    _souls -= std::min<uint8>(2, _souls);
                }
                if (spellId == 212084) delta = -50;
                break;
            case AssistSpec::DemonHunterDevourer:
                if (spellId == 473662) delta = me->HasAura(DevourerForm) ? 12 : 20;
                if (spellId == 473728) delta = -30;
                if (spellId == 1226019 || spellId == 1239127)
                {
                    uint8 spent = std::min<uint8>(_souls, spellId == 1226019 ? 4 : 2);
                    _souls -= spent;
                    delta = 6 * spent;
                    if (me->HasAura(DevourerForm))
                        _starSouls = std::min<uint8>(12, _starSouls + spent);
                }
                if (spellId == 1221162) _starSouls -= 8;
                break;
            default:
                break;
        }
        _classResource = std::clamp(_classResource + delta, 0, cap);
    }

    void AssistBotAI::OnStageFourHit(Unit const* target, uint32 spellId)
    {
        if (IsEvoker(_spec))
        {
            OnEvokerHit(spellId);
            return;
        }
        ObjectGuid guid = me->GetGUID();
        if (_spec == AssistSpec::DruidRestoration && spellId == 33763 && target->HasAura(33763, guid))
        {
            if (!_lifebloomTarget.IsEmpty() && _lifebloomTarget != target->GetGUID())
                if (Unit* old = ObjectAccessor::GetUnit(*me, _lifebloomTarget))
                    old->RemoveAurasDueToSpell(33763, guid);
            _lifebloomTarget = target->GetGUID();
        }
        if (!me->IsValidAttackTarget(target))
            return;
        if (_spec == AssistSpec::DruidFeral && _comboTarget == target->GetGUID() &&
            (spellId == 5221 || spellId == 1822 || spellId == 106785))
            _classResource = std::min(5, _classResource + 1);
        if (_spec == AssistSpec::ShamanElemental && target->HasAura(188389, guid) &&
            (spellId == 188196 || spellId == 188389) && me->GetLevel() >= 25 && roll_chance(25))
        {
            _lavaSurge = true;
            _spellCooldowns.erase(51505);
        }
        if (_spec == AssistSpec::DemonHunterVengeance && (spellId == 203782 || spellId == 225919 || spellId == 225921))
            _souls = std::min<uint8>(5, _souls + 1);
        if (_spec == AssistSpec::DemonHunterDevourer && (spellId == 473662 || spellId == 1217610))
            _souls = std::min<uint8>(12, _souls + 2);
    }

    uint32 AssistBotAI::StageFourVariant(uint32 spellId) const
    {
        if (_spec == AssistSpec::DemonHunterHavoc && me->HasAura(HavocForm))
        {
            if (spellId == 162794) return 201427;
            if (spellId == 188499) return 210152;
        }
        if (_spec == AssistSpec::DemonHunterDevourer && me->HasAura(DevourerForm))
        {
            if (spellId == 473662) return 1217610;
            if (spellId == 1226019) return 1245453;
        }
        return spellId;
    }

    float AssistBotAI::StageFourDamageFactor(uint32 spellId) const
    {
        float factor = 1.0f;
        if (_summons.HasGuardian())
            factor -= 0.16f;
        if (_summons.HasPulse(SurgingPulse))
            factor -= 0.12f;
        if (_spec == AssistSpec::MonkWindwalker && _lastMonkAttack && spellId != _lastMonkAttack)
            factor *= 1.10f;
        if (_spec == AssistSpec::DruidBalance &&
            ((spellId == 190984 && me->HasAura(48517)) || (spellId == 194153 && me->HasAura(48518))))
            factor *= 1.10f;
        if (_spec == AssistSpec::ShamanElemental && (spellId == 51505 || spellId == 188443) && me->HasAura(1219480))
            factor *= 1.13f;
        return factor;
    }

    void AssistBotAI::PrepareStageFourCast(AssistSpellDef const& def, SpellInfo const* spell, Unit* target,
        CastSpellExtraArgs& args, uint32 damage, uint32 heal, uint32 castTime)
    {
        _stageFourAction = def.spellId;
        if ((_spec == AssistSpec::ShamanEnhancement && (def.spellId == 188196 || def.spellId == 188443)) ||
            (_spec == AssistSpec::ShamanElemental && def.spellId == 51505 && _lavaSurge))
            args.TriggerFlags |= TRIGGERED_CAST_DIRECTLY;

        if (IsEvoker(_spec) && spell->Id == 356995)
        {
            args.AddSpellMod(SPELLVALUE_DURATION, 3000);
            args.AddSpellMod(SPELLVALUE_BASE_POINT0, std::max(1u, damage / 3));
            return;
        }

        if (damage)
        {
            bool aoe = def.kind == AssistSpellKind::DamageAoe;
            uint8 impacts = ImpactCount(spell->Id);
            uint8 targets = aoe ? MaxPackTargets : 1;
            if (spell->Id == 362969)
            {
                targets = 2;
                args.AddSpellMod(SPELLVALUE_BASE_POINT0, float(targets));
            }
            if (spell->Id == 357208 || spell->Id == 359073 || spell->Id == 396286)
                targets = aoe ? 3 : 1;
            _stageFourImpactSlot = _nextStageFourImpact;
            _nextStageFourImpact = (_nextStageFourImpact + 1) % _stageFourImpacts.size();
            uint32 duration = castTime + 2500;
            if (spell->Id == 61882 || spell->Id == 191034 || spell->Id == 204596)
                duration += 8500; // Area trigger pulses and delayed sigil activation.
            _stageFourImpacts[_stageFourImpactSlot] = { spell->Id, GameTime::GetGameTimeMS(), duration,
                std::max(1u, damage / impacts), impacts, targets,
                aoe ? ObjectGuid::Empty : target->GetGUID() };
            if (aoe || HasAreaDamage(spell->Id))
                args.AddSpellMod(SPELLVALUE_MAX_TARGETS, targets);
            for (SpellEffectInfo const& effect : spell->GetEffects())
                if (effect.Effect == SPELL_EFFECT_SCHOOL_DAMAGE)
                    args.AddSpellMod(SpellValueModFloat(SPELLVALUE_BASE_POINT0 + effect.EffectIndex), std::max(1u, damage / impacts));
        }

        if (_spec == AssistSpec::MonkBrewmaster && spell->Id == 322507)
            args.AddSpellMod(SPELLVALUE_BASE_POINT0, me->CountPctFromMaxHealth(12));
        if (_spec == AssistSpec::DemonHunterVengeance && spell->Id == 228477)
            args.AddSpellMod(SPELLVALUE_BASE_POINT3, me->CountPctFromMaxHealth(5));

        if (!heal)
            return;
        if (def.kind == AssistSpellKind::HealAoe)
            args.AddSpellMod(SPELLVALUE_MAX_TARGETS, 4);
        for (SpellEffectInfo const& effect : spell->GetEffects())
        {
            if (effect.Effect == SPELL_EFFECT_HEAL)
            {
                uint32 direct = def.kind == AssistSpellKind::HealHot ? heal / 3 : heal;
                args.AddSpellMod(SpellValueModFloat(SPELLVALUE_BASE_POINT0 + effect.EffectIndex), direct);
            }
            if (effect.IsAura(SPELL_AURA_PERIODIC_HEAL))
            {
                uint32 period = std::max(1u, effect.ApplyAuraPeriod);
                uint32 ticks = std::max(1u, static_cast<uint32>(std::max(0, spell->GetMaxDuration())) / period);
                uint32 total = def.kind == AssistSpellKind::HealHot || def.kind == AssistSpellKind::HealAoe ? heal : heal / 3;
                args.AddSpellMod(SpellValueModFloat(SPELLVALUE_BASE_POINT0 + effect.EffectIndex), std::max(1u, total / ticks));
            }
        }
    }

    void AssistBotAI::CancelStageFourCast(uint32 spell)
    {
        StageFourImpact& impact = _stageFourImpacts[_stageFourImpactSlot];
        if (impact.spell == spell)
            impact.targetLimit = 0;
        _stageFourAction = 0;
    }

    void AssistBotAI::ResolveStageFourDamage(Unit const* victim, uint32 spellId, int32& damage) const
    {
        damage = 0;
        if (!victim)
            return;
        uint32 now = GameTime::GetGameTimeMS();
        ObjectGuid guid = victim->GetGUID();
        for (uint8 i = 0; i < _stageFourImpacts.size(); ++i)
        {
            auto& cast = _stageFourImpacts[(_nextStageFourImpact + _stageFourImpacts.size() - 1 - i) % _stageFourImpacts.size()];
            if (!cast.targetLimit || now - cast.start > cast.duration || !IsImpactOf(cast.spell, spellId) ||
                (!cast.target.IsEmpty() && guid != cast.target))
                continue;
            for (uint8 index = 0; index < cast.targetLimit; ++index)
            {
                auto& [tracked, hits] = cast.victims[index];
                if (!tracked.IsEmpty() && tracked != guid)
                    continue;
                if (hits < cast.hitsPerTarget)
                {
                    tracked = guid;
                    ++hits;
                    damage = static_cast<int32>(cast.amount);
                }
                break;
            }
            return;
        }
    }

    std::optional<bool> AssistBotAI::TryStageFourSpecial(AssistSpellDef const& def, SpellInfo const* spell, Unit* target)
    {
        TimedSummon summon = GetTimedSummon(_spec, def.spellId);
        if (summon.entry)
        {
            Player* owner = ObjectAccessor::FindPlayer(_ownerGuid);
            if (!owner || (summon.pulse == HealingStream && (_summons.HasPulse(HealingTide) || _summons.HasPulse(HealingStream))))
                return false;
            bool placed = summon.pulse ? _summons.SummonStationary(*owner, *target, summon.entry, summon.duration,
                summon.pulse, summon.firstPulse, summon.interval) : _summons.SummonGuardian(*owner, summon.entry, summon.duration);
            if (!placed)
                return false;
            PlaySpellVisual(spell, target, false);
            OnStageFourCast(def.spellId);
            return true;
        }

        if (_spec == AssistSpec::MonkBrewmaster && def.spellId == 119582)
        {
            if (!TryRealCast(def, spell, me, 0, 0))
                return false;
            for (uint32& part : _stagger)
                part /= 2;
            return true;
        }

        bool havoc = _spec == AssistSpec::DemonHunterHavoc && def.spellId == 191427;
        bool vengeance = _spec == AssistSpec::DemonHunterVengeance && def.spellId == VengeanceForm;
        bool devourer = _spec == AssistSpec::DemonHunterDevourer && def.spellId == 1217605;
        if (!havoc && !vengeance && !devourer)
            return std::nullopt;
        uint32 form = FormAura(_spec);
        if (me->GetTransformSpell() || me->HasAura(form))
            return false;

        // The player cast bundles power and learned-spell changes. Use its transform
        // effect, with the creature variants and companion resources handled above.
        SpellInfo const* formInfo = sSpellMgr->GetSpellInfo(form, DIFFICULTY_NONE);
        if (!formInfo)
            return false;
        uint32 mask = devourer ? (1u << 12) : 1u;
        Aura* aura = me->AddAura(formInfo, mask, me);
        if (!aura)
            return false;
        int32 duration = devourer ? 18000 : vengeance ? 15000 : 20000;
        aura->SetMaxDuration(duration);
        aura->SetDuration(duration);
        _formSpell = form;
        PlaySpellVisual(spell, me, false);
        if (devourer)
        {
            _souls -= 5;
            _starSouls = 5;
        }
        return true;
    }

    void AssistBotAI::UpdateStageFourSummons(Player& owner, AssistSquad& squad, std::vector<Unit*> const& enemies)
    {
        _summons.ValidateTimed(owner);
        if (_summons.HasGuardian())
        {
            float swing = _abilityDamage * 0.16f * 2000.0f / AssistManager::Instance().GetConfig().gcdMs;
            _summons.SetDamage(0.0f, swing * GetPassiveModifiers().damageDone);
            _summons.Assist(enemies.empty() ? nullptr : squad.GetPriorityTarget(&owner, me, enemies));
        }

        std::optional<AssistSummonPulse> pulse = _summons.TakePulse();
        if (!pulse)
            return;

        Creature* source = pulse->source;
        SpellInfo const* spell = sSpellMgr->GetSpellInfo(pulse->spellId, DIFFICULTY_NONE);
        if (!spell)
            return;

        if (pulse->spellId == CapacitorStun || pulse->spellId == SurgingPulse)
        {
            bool stun = pulse->spellId == CapacitorStun;
            uint32 remaining = MaxPackTargets;
            uint32 share = std::max(1u, static_cast<uint32>(_abilityDamage * 0.16f / MaxPackTargets));
            if (!stun && !enemies.empty())
                if (SpellInfo const* visual = sSpellMgr->GetSpellInfo(61882, DIFFICULTY_NONE))
                    SendVisual(source, source, visual);
            for (Unit* enemy : enemies)
            {
                if (!enemy || !enemy->IsAlive() || enemy->GetCharmerOrOwnerPlayerOrPlayerItself() ||
                    !source->IsWithinDistInMap(enemy, 8.0f) || !source->IsWithinLOSInMap(enemy) ||
                    !me->IsValidAttackTarget(enemy, spell))
                    continue;
                if (stun)
                    source->AddAura(spell, 1u, enemy);
                else
                    DealScaledDamage(enemy, share, spell);
                if (!--remaining)
                    break;
            }
            return;
        }

        auto allies = squad.GetAllies(&owner);
        std::erase_if(allies, [&](Unit* ally)
        {
            return !ally || !ally->IsAlive() || ally->GetHealthPct() >= 95.0f ||
                !source->IsWithinDistInMap(ally, 25.0f) || !source->IsWithinLOSInMap(ally) || !me->IsValidAssistTarget(ally, spell);
        });
        std::ranges::sort(allies, {}, [](Unit const* ally) { return ally->GetHealthPct(); });
        size_t targets = std::min<size_t>(pulse->spellId == HealingTide ? 3 : 1, allies.size());
        for (size_t i = 0; i < targets; ++i)
        {
            Unit* ally = allies[i];
            SendVisual(source, ally, spell);
            float percent = pulse->spellId == HealingStream ? 0.04f : 0.035f;
            DealScaledHeal(ally, static_cast<uint32>(ally->GetMaxHealth() * percent), spell, &squad);
        }
    }
}
