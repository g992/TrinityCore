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
#include "AssistPairing.h"
#include "GameTime.h"
#include "AssistSquad.h"
#include "AssistStrategies.h"
#include "AssistTactics.h"
#include "Creature.h"
#include "DB2Stores.h"
#include "ItemTemplate.h"
#include "Map.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "Random.h"
#include "SpellAuras.h"
#include "SpellHistory.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "TemporarySummon.h"
#include "ThreatManager.h"
#include "World.h"
#include <algorithm>
#include <limits>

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

        // Real casts keep their cast time / channel and animations, but ignore player-only requirements
        constexpr TriggerCastFlags REAL_CAST_FLAGS = TriggerCastFlags(
            TRIGGERED_IGNORE_GCD | TRIGGERED_IGNORE_SPELL_AND_CATEGORY_CD | TRIGGERED_IGNORE_POWER_COST |
            TRIGGERED_IGNORE_REAGENT_COST | TRIGGERED_IGNORE_SHAPESHIFT | TRIGGERED_IGNORE_CASTER_AURAS |
            TRIGGERED_DONT_REPORT_CAST_ERROR | TRIGGERED_IGNORE_EQUIPPED_ITEM_REQUIREMENT | TRIGGERED_IGNORE_CASTER_AURASTATE |
            TRIGGERED_IGNORE_CAST_ITEM);

        bool HasDirectDamageEffect(SpellInfo const* spellInfo)
        {
            for (SpellEffectInfo const& effect : spellInfo->GetEffects())
            {
                switch (effect.Effect)
                {
                    case SPELL_EFFECT_SCHOOL_DAMAGE:
                    case SPELL_EFFECT_WEAPON_DAMAGE:
                    case SPELL_EFFECT_WEAPON_DAMAGE_NOSCHOOL:
                    case SPELL_EFFECT_NORMALIZED_WEAPON_DMG:
                    case SPELL_EFFECT_WEAPON_PERCENT_DAMAGE:
                    case SPELL_EFFECT_TRIGGER_SPELL:
                    case SPELL_EFFECT_TRIGGER_MISSILE:
                        return true;
                    default:
                        break;
                }
                if (effect.IsAura(SPELL_AURA_PERIODIC_TRIGGER_SPELL) && spellInfo->IsChanneled())
                    return true;
            }
            return false;
        }

        bool HasDirectHealEffect(SpellInfo const* spellInfo)
        {
            for (SpellEffectInfo const& effect : spellInfo->GetEffects())
            {
                if (effect.Effect == SPELL_EFFECT_HEAL || effect.Effect == SPELL_EFFECT_TRIGGER_SPELL || effect.Effect == SPELL_EFFECT_TRIGGER_MISSILE)
                    return true;
                if (effect.IsAura(SPELL_AURA_PERIODIC_HEAL))
                    return true;
            }
            return false;
        }

        bool NeedsDestination(SpellInfo const* spellInfo)
        {
            return (spellInfo->GetExplicitTargetMask() & TARGET_FLAG_DEST_LOCATION) != 0;
        }

        bool UsesTargetComboPoints(AssistSpec spec)
        {
            return spec == AssistSpec::RogueAssassination || spec == AssistSpec::RogueOutlaw;
        }

        uint8 RuneCost(uint32 spellId)
        {
            switch (spellId)
            {
                case 316239: case 206930: case 49184: case 55090:
                case 77575: case 43265: return 1;
                case 195182: case 222024: case 85948: return 2;
                default: return 0;
            }
        }

        bool UsesFocus(AssistSpec spec)
        {
            return spec == AssistSpec::HunterBeastMastery || spec == AssistSpec::HunterMarksmanship || spec == AssistSpec::HunterSurvival;
        }

        struct GuardianAction
        {
            uint32 entry = 0;
            uint32 durationMs = 0;
        };

        GuardianAction GetGuardianAction(AssistSpec spec, uint32 spell)
        {
            if (spec == AssistSpec::WarlockAffliction && spell == 205180)
                return { 103673, 20000 }; // Darkglare
            if (spec == AssistSpec::WarlockDemonology && spell == 265187)
                return { 135002, 15000 }; // Demonic Tyrant
            if (spec == AssistSpec::WarlockDestruction && spell == 1122)
                return { 89, 20000 }; // Infernal
            if (spec == AssistSpec::DeathKnightUnholy && spell == 42650)
                return { 26125, 30000 }; // One Army ghoul
            return {};
        }

        int32 ResourceChange(uint32 spellId)
        {
            switch (spellId)
            {
                case 100: return 20; // Charge
                case 7384: return 10; // Overpower
                case 1464: case 1680: case 772: case 163201: return -20; // Arms spenders
                case 12294: return -30; // Mortal Strike
                case 20271: case 20473: case 35395: case 53595: return 1; // Paladin builders
                case 184575: return 2; // Blade of Justice
                case 255937: return 3; // Wake of Ashes
                case 53600: case 53385: case 85256: case 85673: case 85222: return -3; // Holy Power
                case 30451: case 1449: return 1; // Arcane Blast and Explosion
                case 44425: return -4; // Arcane Barrage
                case 1752: case 193315: case 185763: case 51723: case 703: return 1; // Rogue builders
                case 8676: case 1329: return 2; // Ambush and Mutilate
                case 1943: return -3; // Early bleed at three points
                case 32645: case 2098: case 315341: return -4; // Rogue finishers
                case 15407: case 34914: case 589: return 8; // Shadow builders
                case 8092: return 12; // Mind Blast
                case 335467: return -50; // Shadow Word: Madness
                case 56641: return 10; // Steady Shot
                case 34026: case 193455: case 2643: case 53351: return -20;
                case 259489: return 15; // Survival Kill Command
                case 186270: return -25;
                case 19434: return -35;
                case 185358: case 257620: return -20;
                case 257044: return 15;
                case 686: case 198590: return 5; // Half a shard from Shadow Bolt
                case 264178: return 20;
                case 29722: return 4;
                case 17962: return 5;
                case 6353: return 10;
                case 1259790: case 17877: case 27243: return -10;
                case 116858: return -20;
                case 86040: case 5740: return -30;
                case 206930: return 15; // Heart Strike
                case 85948: return 20;
                case 49998: case 222026: case 47632: case 207317: return -35;
                default: return 10 * RuneCost(spellId);
            }
        }

        int32 ResourceCap(AssistSpec spec)
        {
            switch (spec)
            {
                case AssistSpec::WarriorArms:
                case AssistSpec::PriestShadow:
                case AssistSpec::HunterBeastMastery:
                case AssistSpec::HunterSurvival:
                case AssistSpec::HunterMarksmanship:
                case AssistSpec::DeathKnightFrost:
                case AssistSpec::DeathKnightBlood:
                case AssistSpec::DeathKnightUnholy: return 100;
                case AssistSpec::WarlockAffliction:
                case AssistSpec::WarlockDemonology:
                case AssistSpec::WarlockDestruction: return 50;
                case AssistSpec::MageArcane: return 4;
                default: return 5;
            }
        }
    }

    AssistBotAI::AssistBotAI(Creature* creature)
        : ScriptedAI(creature), _summons(creature)
    {
    }

    void AssistBotAI::InitializeAI()
    {
        TempSummon* summon = me->ToTempSummon();
        Player* owner = summon ? Object::ToPlayer(summon->GetSummonerUnit()) : nullptr;
        auto const& profiles = GetAllSpecProfiles();
        auto profile = std::ranges::find(profiles, me->GetEntry(), &AssistSpecProfile::creatureEntry);
        if (owner && profile != profiles.end())
        {
            _ownerGuid = owner->GetGUID();
            _spec = profile->spec;
            me->SetFaction(owner->GetFaction());
            me->SetOwnerGUID(_ownerGuid);
            me->SetCreatorGUID(_ownerGuid);
            me->SetReactState(REACT_PASSIVE);
            me->SetNoCallAssistance(true);
            me->SetTreatAsRaidUnit(true);
            me->SetImmuneToAll(false);
            me->SetRegenerateHealth(false);
            me->GetThreatManager().SetGeneratedThreatMultiplier(IsTank() ? 10.0f : 1.0f);
            for (uint32 slot = 0; slot < _outfitItems.size(); ++slot)
                _templateItems[slot] = me->GetVirtualItemId(slot);
        }

        ScriptedAI::InitializeAI();
        if (!_ownerGuid.IsEmpty())
            SyncWithOwner(owner);
    }

    void AssistBotAI::BindToSquad(uint8 formationSlot, uint32 previousBeast)
    {
        _formationSlot = formationSlot;
        _summons.PreferDifferentBeast(previousBeast);
        if (UsesFocus(_spec))
            _classResource = ResourceCap(_spec);
        else if (GetProfile().unitClass == CLASS_WARLOCK)
            _classResource = 30;
        if (UsesTargetComboPoints(_spec))
            me->SetMaxPower(POWER_COMBO_POINTS, ResourceCap(_spec));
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
        float summonShare = level >= profile.petLevel ? profile.summonDamageShare : 0.0f;
        float summonSwing = botDps * summonShare * 2.0f * GetPassiveModifiers().damageDone;
        float guardianShare = profile.secondarySummonLevel && level >= profile.secondarySummonLevel ? 0.25f : 0.0f;
        _summons.SetDamage(summonSwing * (1.0f - guardianShare), summonSwing * guardianShare);
        botDps *= 1.0f - summonShare;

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

        ApplyLevelAppearance(level);
    }

    void AssistBotAI::OnOwnerZoneChanged(Player const& owner, uint32 zone)
    {
        if (GetProfile().petPolicy != AssistPetPolicy::ZoneBeast)
            return;
        _summons.Refresh(owner, GetProfile(), zone);
        if (AssistSquad* squad = AssistManager::Instance().GetSquad(_ownerGuid))
            if (AssistMember* member = squad->FindMember(me->GetGUID()))
                member->hunterPetEntry = _summons.GetPetEntry();
    }

    bool AssistBotAI::Revive()
    {
        if (me->getDeathState() != CORPSE || !me->IsInWorld() || me->IsDestroyedObject())
            return false;

        // TempSummons have no DB spawn to respawn through Creature::Respawn.
        me->setDeathState(JUST_RESPAWNED);
        me->SetImmuneToAll(false);
        Reset();
        _appearanceLevel = 0;
        ApplyLevelAppearance(me->GetLevel());
        me->SetFullHealth();
        return true;
    }

    void AssistBotAI::ApplyLevelAppearance(uint8 level)
    {
        if (_appearanceLevel == level)
            return;
        _appearanceLevel = level;

        std::optional<AssistAppearance> look = AssistPairing::Instance().PickAppearance(_spec, level, me->GetGUID().GetCounter());
        if (look && look->displayId && me->GetNativeDisplayId() != look->displayId)
        {
            me->SetDisplayId(look->displayId, true);
            me->RestoreDisplayId();
        }

        _outfitItems = _templateItems;
        if (look)
            std::ranges::copy(look->items, _outfitItems.begin());
        if (!_outfitItems[0] && !_outfitItems[1] && !_outfitItems[2] && _spec != AssistSpec::DruidFeral)
            _outfitItems = _templateItems;

        bool rangedHunter = _spec == AssistSpec::HunterBeastMastery || _spec == AssistSpec::HunterMarksmanship;
        if (rangedHunter)
        {
            auto isRangedWeapon = [](uint32 id)
            {
                ItemEntry const* item = sItemStore.LookupEntry(id);
                return item && item->ClassID == ITEM_CLASS_WEAPON &&
                    (item->SubclassID == ITEM_SUBCLASS_WEAPON_BOW || item->SubclassID == ITEM_SUBCLASS_WEAPON_GUN ||
                     item->SubclassID == ITEM_SUBCLASS_WEAPON_CROSSBOW);
            };
            uint32 ranged = _outfitItems[2];
            if (!isRangedWeapon(ranged))
                ranged = isRangedWeapon(_outfitItems[0]) ? _outfitItems[0] : 34281;
            _outfitItems = { 0, 0, ranged };
        }
        else if (_spec == AssistSpec::HunterSurvival)
            _outfitItems[2] = 0;
        else if (_spec == AssistSpec::WarriorProtection || _spec == AssistSpec::PaladinProtection)
        {
            ItemEntry const* mainHand = sItemStore.LookupEntry(_outfitItems[0]);
            if (!mainHand || mainHand->ClassID != ITEM_CLASS_WEAPON ||
                (mainHand->InventoryType != INVTYPE_WEAPON && mainHand->InventoryType != INVTYPE_WEAPONMAINHAND))
                _outfitItems[0] = 12944;
            ItemEntry const* offHand = sItemStore.LookupEntry(_outfitItems[1]);
            if (!offHand || offHand->InventoryType != INVTYPE_SHIELD)
                _outfitItems[1] = 143;
        }

        me->SetSheath(rangedHunter ? SHEATH_STATE_RANGED : SHEATH_STATE_MELEE);
        for (uint32 slot = 0; slot < _outfitItems.size(); ++slot)
            me->SetVirtualItem(slot, _formEquipmentHidden ? 0 : _outfitItems[slot]);
    }

    void AssistBotAI::Reset()
    {
        _summons.Clear();
        ResetStageFour();
        ResetEvoker();
        _runes.fill(0);
        _runeLanes.fill(0);
        _focusTimer = 0;
        _recentDamage.fill({});
        _rime = false;
        _demonicCore = false;
        _tipOfTheSpear = 0;
        _rainUntil = 0;
        _suddenDoom = false;
        _deathStrikeHitPending = false;
        _rapidFireHits = 0;
        _spellCooldowns.clear();
        _gcdTimer = 0;
        _tankTauntTimer = 0;
        _healthRegenTimer = 0;
        _reactionTimer = 200;
        _classResource = UsesFocus(_spec) ? ResourceCap(_spec) : GetProfile().unitClass == CLASS_WARLOCK ? 30 : 0;
        _comboTarget.Clear();
        _classAction = 0;
        _classAuraTimer = 0;
        _pendingUntil = 0;
        ClearBeacon();
    }

    void AssistBotAI::TickCooldowns(uint32 diff)
    {
        auto tick = [diff](uint32& timer) { timer = timer > diff ? timer - diff : 0; };
        tick(_gcdTimer);
        tick(_avoidTimer);
        tick(_tankTauntTimer);
        tick(_moveTimer);
        tick(_classAuraTimer);
        _summons.Tick(diff);
        if (UsesStageFourCombat(_spec))
            TickStageFour(diff);
        if (GetProfile().unitClass == CLASS_DEATH_KNIGHT)
        {
            for (uint32& rune : _runes)
                tick(rune);
            for (uint32& lane : _runeLanes)
                tick(lane);
        }

        if (UsesFocus(_spec))
        {
            uint64 elapsed = uint64(_focusTimer) + diff;
            _classResource = std::min(ResourceCap(_spec), _classResource + static_cast<int32>(elapsed / 200));
            _focusTimer = elapsed % 200;
        }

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

    void AssistBotAI::CheckTankAggro(AssistSquad const& squad, Unit* preferred, std::vector<Unit*> const& enemies)
    {
        if (_tankTauntTimer || enemies.empty())
            return;

        auto rotation = GetAssistRotation(_spec, me->GetLevel());
        auto learned = std::ranges::find_if(*rotation, [&](AssistSpellDef const& def)
        {
            return def.kind == AssistSpellKind::Taunt && def.minLevel <= me->GetLevel();
        });
        // The companion tank role needs a pull even before the player's taunt unlock level.
        auto const& kit = GetProfile().legacySpells;
        auto fallback = std::ranges::find(kit, AssistSpellKind::Taunt, &AssistSpellDef::kind);
        AssistSpellDef const* taunt = learned != rotation->end() ? &*learned : fallback != kit.end() ? &*fallback : nullptr;
        if (!taunt)
            return;

        SpellInfo const* info = sSpellMgr->GetSpellInfo(taunt->spellId, me->GetMap()->GetDifficultyID());
        if (!info)
            info = sSpellMgr->GetSpellInfo(taunt->spellId, DIFFICULTY_NONE);
        if (!info)
            return;

        uint32 auraMask = 0;
        uint32 attackMeMask = 0;
        uint32 effectMask = 0;
        for (SpellEffectInfo const& effect : info->GetEffects())
        {
            if (effect.IsEffect())
                effectMask |= 1u << effect.EffectIndex;
            if (effect.IsAura(SPELL_AURA_MOD_TAUNT))
                auraMask |= 1u << effect.EffectIndex;
            if (effect.IsEffect(SPELL_EFFECT_ATTACK_ME))
                attackMeMask |= 1u << effect.EffectIndex;
        }
        uint32 immunityMask = auraMask ? auraMask : attackMeMask ? attackMeMask : effectMask;

        Unit* firstPulled = nullptr;
        for (Unit* enemy : enemies)
        {
            if (!enemy->CanHaveThreatList())
                continue;

            ThreatManager& threat = enemy->GetThreatManager();
            Unit const* victim = threat.GetLastVictim();
            AssistMember const* victimMember = victim ? squad.FindMember(victim->GetGUID()) : nullptr;
            if (victim == me || (victimMember && victimMember->role == AssistRole::Tank) ||
                threat.GetFixateTarget() || !me->IsWithinDistInMap(enemy, taunt->maxRange) ||
                !me->IsWithinLOSInMap(enemy) ||
                !std::ranges::all_of(taunt->conditions, [&](AssistCondition const& condition)
                    { return MeetsCondition(condition, enemy, uint32(enemies.size())); }) ||
                enemy->IsImmunedToSpell(info, immunityMask, me))
                continue;

            float highest = 0.0f;
            for (ThreatReference const* ref : threat.GetUnsortedThreatList())
                if (ref->IsAvailable() && ref->GetVictim() != me)
                    highest = std::max(highest, ref->GetThreat());

            // Pull the engaged pack using the class taunt aura and leave enough threat
            // to hold it after the aura expires, even if the player spell cannot be cast.
            float needed = highest * 1.31f + _abilityDamage * 10.0f - threat.GetThreat(me);
            threat.AddThreat(me, std::max(0.0f, needed), nullptr, true, true);
            if (!threat.IsThreatenedBy(me))
                continue;
            if (auraMask)
                me->AddAura(info, auraMask, enemy);
            threat.UpdateVictim();
            if (threat.GetLastVictim() == me && (!firstPulled || enemy == preferred))
                firstPulled = enemy;
        }

        if (!firstPulled)
            return;

        PlaySpellVisual(info, firstPulled, false);
        _tankTauntTimer = std::max({ 1000u, taunt->cooldownMs, info->GetRecoveryTime() });
    }

    void AssistBotAI::UpdateHealthRegen(uint32 diff)
    {
        if (me->IsInCombat() || me->GetHealth() == me->GetMaxHealth())
        {
            _healthRegenTimer = 0;
            return;
        }

        _healthRegenTimer += diff;
        if (_healthRegenTimer < 2 * IN_MILLISECONDS)
            return;

        float fraction = me->GetLevel() < 15 ? 0.20f / me->GetLevel() : 0.015f;
        float rate = sWorld->getRate(RATE_HEALTH);
        if (rate > 0.0f)
        {
            double amount = me->GetMaxHealth() * double(fraction * rate) * (_healthRegenTimer / (2 * IN_MILLISECONDS));
            me->ModifyHealth(std::max<int64>(1, static_cast<int64>(amount)));
        }
        _healthRegenTimer %= 2 * IN_MILLISECONDS;
    }

    bool AssistBotAI::MeetsCondition(AssistCondition const& condition, Unit const* target, uint32 enemyCount) const
    {
        auto belowThreshold = [&](Unit const* unit)
        {
            float threshold = static_cast<float>(condition.value);
            return unit && (condition.inclusive ? unit->GetHealthPct() <= threshold : unit->GetHealthPct() < threshold);
        };
        switch (condition.kind)
        {
            case AssistConditionKind::TargetHp:          return belowThreshold(target);
            case AssistConditionKind::SelfHp:            return belowThreshold(me);
            case AssistConditionKind::OwnerHp:           return belowThreshold(ObjectAccessor::FindPlayer(_ownerGuid));
            case AssistConditionKind::Enemies:           return enemyCount >= condition.value;
            case AssistConditionKind::TargetMissingAura: return !target->HasAura(condition.value, me->GetGUID());
            case AssistConditionKind::SelfMissingAura:   return !me->HasAura(condition.value);
            case AssistConditionKind::SelfHasAura:       return me->HasAura(condition.value);
            case AssistConditionKind::Stealthed:         return _stealthed;
            case AssistConditionKind::InMelee:           return target != me && me->IsWithinMeleeRange(target);
            case AssistConditionKind::Tanking:           return !me->getAttackers().empty();
            case AssistConditionKind::Rime:              return _rime;
            case AssistConditionKind::TargetAuraRefresh:
                if (Aura const* aura = target->GetAura(condition.value, me->GetGUID()))
                    return aura->GetDuration() >= 0 && aura->GetDuration() <= 3000;
                return true;
            case AssistConditionKind::SelfAuraStacksBelow:
                if (Aura const* aura = me->GetAura(condition.value, me->GetGUID()))
                    return aura->GetStackAmount() < 3;
                return true;
        }
        return false;
    }

    AssistPassiveModifiers AssistBotAI::GetPassiveModifiers() const
    {
        return _ownerGuid.IsEmpty() ? AssistPassiveModifiers{} : GetAssistPassives(_spec, me->GetLevel());
    }

    void AssistBotAI::DamageTaken(Unit* attacker, uint32& damage, DamageEffectType type, SpellInfo const* spellInfo)
    {
        if (_spec == AssistSpec::MonkBrewmaster && spellInfo && spellInfo->Id == 124255)
            return; // Stagger damage has already been mitigated.

        float modifier = GetPassiveModifiers().damageTaken;
        bool physical = !spellInfo || (spellInfo->GetSchoolMask() & SPELL_SCHOOL_MASK_NORMAL);
        if (_spec == AssistSpec::DruidGuardian && _formSpell == 5487 && me->GetShapeshiftForm() == FORM_BEAR_FORM && physical)
            modifier *= me->HasAura(192081) ? 0.75f : 0.90f; // The armor-from-stat effect is player-only.
        if (_spec == AssistSpec::DemonHunterVengeance)
        {
            if (me->HasAura(187827))
                modifier *= 0.82f;
            if (physical && me->HasAura(203819))
                modifier *= 0.85f;
        }
        if (damage && modifier != 1.0f)
            damage = static_cast<uint32>(std::clamp<double>(damage * static_cast<double>(modifier), 1.0, std::numeric_limits<uint32>::max()));

        if (_spec == AssistSpec::DeathKnightBlood && damage)
        {
            uint32 second = GameTime::GetGameTimeMS() / IN_MILLISECONDS;
            auto& [stamp, total] = _recentDamage[second % _recentDamage.size()];
            if (stamp != second)
            {
                stamp = second;
                total = 0;
            }
            total += damage;
        }
        else if (_spec == AssistSpec::MonkBrewmaster)
            DeferStagger(attacker, damage, type, spellInfo);
    }

    uint32 AssistBotAI::EstimateHealAmount(AssistSpellDef const& def, Unit const* target, float actionBudget) const
    {
        AssistConfig const& cfg = AssistManager::Instance().GetConfig();
        // An average heal restores ~13% of the target's health (like a mid-geared player's Flash Heal)
        uint64 maxHp = target ? target->GetMaxHealth() : me->GetMaxHealth();
        if (_spec == AssistSpec::EvokerPreservation && target && (def.spellId == 361195 || def.spellId == 361509) &&
            target->HasAura(364343, me->GetGUID()))
            actionBudget *= 1.20f;
        return std::max<uint32>(1, static_cast<uint32>(static_cast<double>(maxHp) * 0.13 * def.powerMultiplier * cfg.healScale * actionBudget));
    }

    uint32 AssistBotAI::EstimateDamageAmount(AssistSpellDef const& def, float actionBudget) const
    {
        if (_spec == AssistSpec::EvokerAugmentation && std::ranges::any_of(_ebonMightTargets,
            [](ObjectGuid guid) { return !guid.IsEmpty(); }))
            actionBudget *= AugmentationPersonalShare;
        return std::max<uint32>(1, static_cast<uint32>(_abilityDamage * def.powerMultiplier * actionBudget * frand(0.9f, 1.1f)));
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
            _scripted = true;
            Unit::DealDamage(me, target, amount, nullptr, SPELL_DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
            _scripted = false;
            return amount;
        }

        _scripted = true;
        SpellNonMeleeDamage damageInfo(me, target, spellInfo, { spellInfo->GetSpellXSpellVisualId(me), 0 }, spellInfo->GetSchoolMask());
        me->CalculateSpellDamageTaken(&damageInfo, static_cast<int32>(amount), spellInfo);
        Unit::DealDamageMods(damageInfo.attacker, damageInfo.target, damageInfo.damage, &damageInfo.absorb);
        uint32 dealt = damageInfo.damage;
        me->SendSpellNonMeleeDamageLog(&damageInfo);
        me->DealSpellDamage(&damageInfo, true);
        _scripted = false;
        return dealt;
    }

    void AssistBotAI::DealScaledHeal(Unit* target, uint32 amount, SpellInfo const* spellInfo, AssistSquad* squad)
    {
        if (!target || !target->IsAlive())
            return;

        AssistConfig const& cfg = AssistManager::Instance().GetConfig();
        if (squad)
            squad->RegisterIncomingHeal(target->GetGUID(), me->GetGUID(), amount, cfg.gcdMs);

        _scripted = true;
        HealInfo healInfo(me, target, amount, spellInfo, spellInfo ? spellInfo->GetSchoolMask() : SPELL_SCHOOL_MASK_HOLY);
        me->HealBySpell(healInfo);
        _scripted = false;
    }

    bool AssistBotAI::TryRealCast(AssistSpellDef const& def, SpellInfo const* spellInfo, Unit* target, uint32 pendingDamage, uint32 pendingHeal, uint32 enemyCount)
    {
        if (!spellInfo || !target)
            return false;

        bool stageFour = UsesStageFourCombat(_spec);
        if (stageFour)
        {
            spellInfo = sSpellMgr->GetSpellInfo(StageFourVariant(def.spellId), DIFFICULTY_NONE);
            if (!spellInfo)
                return false;
        }

        uint32 castTime = spellInfo->CalcCastTime();
        if (spellInfo->IsChanneled())
            castTime = std::max<uint32>(castTime, static_cast<uint32>(std::max(0, spellInfo->GetMaxDuration())));

        if (IsEvoker(_spec) && spellInfo->IsEmpowerSpell())
            StartEmpower(def, *target, pendingDamage, pendingHeal, enemyCount);
        if (IsEvoker(_spec) && spellInfo->Id == 356995)
            castTime = 3000;

        _rapidFireHits = def.spellId == 257044 ? 6 : 0;
        _deathStrikeHitPending = def.spellId == 49998;
        _pendingSpellId = def.spellId;
        _pendingDamage = pendingDamage;
        _pendingHeal = pendingHeal;
        _pendingUntil = GameTime::GetGameTimeMS() + castTime + 2500; // cast + projectile travel
        _pendingHealTarget = def.kind != AssistSpellKind::HealAoe ? target->GetGUID() : ObjectGuid::Empty;
        if (def.spellId == 49998 && _spec == AssistSpec::DeathKnightBlood)
        {
            _pendingHeal = static_cast<uint32>(me->GetMaxHealth() * 0.12f);
            _pendingHealTarget = me->GetGUID();
        }

        CastSpellExtraArgs args(REAL_CAST_FLAGS);
        if (_spec >= AssistSpec::HunterSurvival && def.kind == AssistSpellKind::DamageAoe)
            args.AddSpellMod(SPELLVALUE_MAX_TARGETS, 5);
        // Hand of Gul'dan's damage effect is a separate spell with no base damage.
        if (def.spellId == 86040)
            args.AddSpellMod(SPELLVALUE_BASE_POINT0, pendingDamage);
        if (_spec == AssistSpec::WarlockDemonology && def.spellId == 264178 && _demonicCore)
            args.TriggerFlags |= TRIGGERED_CAST_DIRECTLY;
        if (_spec == AssistSpec::WarlockDestruction && def.spellId == 5740)
        {
            _rainUntil = GameTime::GetGameTimeMS() + castTime + std::max(0, spellInfo->GetMaxDuration()) + 500;
            _rainHits = 40; // Eight pulses across a five-target allocation.
            _rainHitDamage = std::max<uint32>(1, pendingDamage / 8);
        }
        if (GetProfile().dataBacked || UsesFocus(_spec))
        {
            _classAction = spellInfo->Id;
            if (UsesNativeRage() || (UsesTargetComboPoints(_spec) && me->GetMaxPower(POWER_ENERGY) > 0) ||
                (_spec == AssistSpec::PaladinHoly && ResourceChange(def.spellId) >= 0 && me->GetMaxPower(POWER_MANA) > 0))
                args.TriggerFlags &= ~TRIGGERED_IGNORE_POWER_COST;
            // Hot Streak's player spell modifier cannot shorten a creature's cast time.
            if (_spec == AssistSpec::MageFire && (def.spellId == 11366 || def.spellId == 2120) && me->HasAura(48108))
                args.TriggerFlags |= TRIGGERED_CAST_DIRECTLY;
        }
        if (stageFour)
            PrepareStageFourCast(def, spellInfo, target, args, pendingDamage, pendingHeal, castTime);

        CastSpellTargetArg castTarget(target);
        if (NeedsDestination(spellInfo))
        {
            if (!GetProfile().dataBacked || !(spellInfo->GetExplicitTargetMask() & TARGET_FLAG_UNIT_MASK))
                castTarget = CastSpellTargetArg(target->GetPosition());
            else
                castTarget.Targets->SetDst(target->GetPosition());
        }
        SpellCastResult result = me->CastSpell(castTarget, spellInfo->Id, args);

        if (result != SPELL_CAST_OK)
        {
            _pendingUntil = 0;
            _deathStrikeHitPending = false;
            if (def.spellId == 5740)
                _rainUntil = 0;
            if (stageFour)
                CancelStageFourCast(spellInfo->Id);
            _classAction = 0;
            if (_empower.spell == spellInfo->Id)
                _empower = {};
            return false;
        }
        return true;
    }

    void AssistBotAI::ResolveSpellDamage(Unit const* victim, SpellInfo const* spellInfo, int32& damage) const
    {
        if (_scripted || damage <= 0)
            return;

        if (UsesStageFourCombat(_spec) && spellInfo)
        {
            ResolveStageFourDamage(victim, spellInfo->Id, damage);
            return;
        }

        if (spellInfo && spellInfo->Id == 257045 && _spec == AssistSpec::HunterMarksmanship)
        {
            damage = 0;
            if (_pendingSpellId == 257044 && _rapidFireHits && _pendingUntil && GameTime::GetGameTimeMS() <= _pendingUntil)
            {
                --_rapidFireHits;
                damage = static_cast<int32>(std::max<uint32>(1, _pendingDamage / 6));
            }
            return;
        }

        if (spellInfo && spellInfo->Id == 42223 && _spec == AssistSpec::WarlockDestruction)
        {
            damage = 0;
            if (_rainUntil && _rainHits && GameTime::GetGameTimeMS() <= _rainUntil)
            {
                --_rainHits;
                damage = static_cast<int32>(_rainHitDamage);
            }
            return;
        }

        if (_pendingUntil && GameTime::GetGameTimeMS() <= _pendingUntil && _pendingDamage)
        {
            bool mainHit = spellInfo && spellInfo->Id == _pendingSpellId;
            if (mainHit || !GetProfile().dataBacked)
            {
                damage = static_cast<int32>(mainHit ? _pendingDamage : std::max<uint32>(1, _pendingDamage / 2));
                return;
            }

            // These native child hits split the parent's per-target amount.
            if (spellInfo && _pendingSpellId == 1329 && (spellInfo->Id == 5374 || spellInfo->Id == 27576))
            {
                damage = static_cast<int32>(std::max<uint32>(1, _pendingDamage / 2));
                return;
            }
            if (spellInfo && _pendingSpellId == 1680 &&
                (spellInfo->Id == 199658 || spellInfo->Id == 199850 || spellInfo->Id == 411547))
            {
                damage = static_cast<int32>(std::max<uint32>(1, _pendingDamage / 3));
                return;
            }
            if (spellInfo && _pendingSpellId == 1284547 && spellInfo->Id == 1284548)
            {
                damage = static_cast<int32>(std::max<uint32>(1, _pendingDamage / 5));
                return;
            }
        }

        // Untracked damage (procs, leftovers) is clamped so it can never dominate
        damage = std::min<int32>(damage, static_cast<int32>(_abilityDamage * 0.35f) + 1);
    }

    void AssistBotAI::ResolvePeriodicDamage(uint32& damage) const
    {
        if (_scripted)
            return;
        // Evoker spenders carry their channel budget in periodic base points.
        float tickCap = IsEvoker(_spec) ? 0.65f : 0.25f;
        damage = std::min<uint32>(damage, static_cast<uint32>(_abilityDamage * tickCap) + 1);
        if (UsesStageFourCombat(_spec))
        {
            uint32 now = GameTime::GetGameTimeMS();
            if (now - _periodicBudgetStart >= IN_MILLISECONDS)
            {
                _periodicBudgetStart = now;
                _periodicBudget = static_cast<uint32>(_abilityDamage * (IsEvoker(_spec) ? 0.82f : 0.55f)) + 1;
            }
            damage = std::min(damage, _periodicBudget);
            _periodicBudget -= damage;
        }
    }

    void AssistBotAI::ModifyHealDone(Unit const* receiver, uint32& amount, SpellInfo const* spell)
    {
        ResolveHeal(receiver, amount, spell);
        if (UsesStageFourCombat(_spec) && receiver && !_scripted)
        {
            // This hook runs before health changes. UnitScript::OnHeal observes effective healing afterward.
            float cap = GetProfile().role == AssistRole::Healer ? 0.20f : 0.06f;
            amount = std::min(amount, static_cast<uint32>(receiver->GetMaxHealth() * cap));
        }
        float modifier = GetPassiveModifiers().healingDone;
        if (amount && modifier != 1.0f)
            amount = static_cast<uint32>(std::clamp<double>(amount * static_cast<double>(modifier), 1.0, std::numeric_limits<int32>::max()));
    }

    void AssistBotAI::ResolveHeal(Unit const* receiver, uint32& gain, SpellInfo const* spell) const
    {
        if (_scripted || gain == 0 || UsesStageFourCombat(_spec))
            return;

        bool deathStrikeHeal = _pendingSpellId == 49998 && spell && spell->Id == 45470;
        if (spell && (spell->Id == _pendingSpellId || deathStrikeHeal) &&
            _pendingUntil && GameTime::GetGameTimeMS() <= _pendingUntil && _pendingHeal &&
            (!_pendingHealTarget || (receiver && receiver->GetGUID() == _pendingHealTarget)))
        {
            gain = deathStrikeHeal ? std::min(gain, _pendingHeal) : _pendingHeal;
            return;
        }

        // HoT ticks / incidental self-heals of damage spells (Bloodthirst...)
        uint32 cap = receiver ? static_cast<uint32>(receiver->GetMaxHealth() * 0.04f) : gain;
        gain = std::min(gain, std::max<uint32>(1, cap));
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
        if (UsesTargetComboPoints(_spec) && me->GetLevel() < 3)
            spellId = SPELL_GENERIC_COMPANION_STEALTH;
        if (_spec == AssistSpec::DruidFeral && (me->GetLevel() < 15 || me->GetShapeshiftForm() != FORM_CAT_FORM))
            spellId = SPELL_GENERIC_COMPANION_STEALTH;
        Aura* stealth = me->AddAura(spellId, me);
        if (!stealth && spellId != SPELL_GENERIC_COMPANION_STEALTH)
            stealth = me->AddAura(SPELL_GENERIC_COMPANION_STEALTH, me);

        _stealthed = stealth != nullptr;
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
        if (GetProfile().dataBacked && _stealthed && !me->HasStealthAura())
            _stealthed = false;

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
        bool hasOwnStealth = GetProfile().stealthSpell != 0 &&
            (_spec != AssistSpec::DruidFeral || (me->GetLevel() >= 15 && me->GetShapeshiftForm() == FORM_CAT_FORM));
        if (ownerEngaged && hasOwnStealth)
            return false;

        LeaveStealth();
        return false;
    }

    bool AssistBotAI::CanUseResource(uint32 spellId, Unit const* target)
    {
        if (UsesStageFourCombat(_spec))
            return CanUseStageFourResource(spellId, target);

        if (UsesNativeRage())
            return true;

        if (UsesTargetComboPoints(_spec))
        {
            if (me->IsValidAttackTarget(target) && _comboTarget != target->GetGUID())
            {
                _comboTarget = target->GetGUID();
                _classResource = 0;
            }
            // Creature spells can read native combo points for finisher durations.
            me->SetPower(POWER_COMBO_POINTS, _classResource);
        }
        uint8 cost = GetRuneCost(spellId);
        if (_spec == AssistSpec::WarlockDemonology && spellId == 264178 && !_demonicCore)
            return false;
        return (!cost || std::ranges::count(_runes, 0u) >= cost) &&
            (_classResource + ResourceChange(spellId) >= 0 || (spellId == 47632 && _suddenDoom));
    }

    bool AssistBotAI::UsesNativeRage() const
    {
        return _spec == AssistSpec::WarriorArms && me->GetMaxPower(POWER_RAGE) > 0;
    }

    uint8 AssistBotAI::GetRuneCost(uint32 spellId) const
    {
        if (GetProfile().unitClass != CLASS_DEATH_KNIGHT || (spellId == 49184 && _rime))
            return 0;
        return RuneCost(spellId);
    }

    void AssistBotAI::SpendClassResource(uint32 spellId)
    {
        uint8 runeCost = GetRuneCost(spellId);
        for (uint8 cost = runeCost; cost; --cost)
        {
            auto rune = std::ranges::find(_runes, 0u);
            if (rune == _runes.end())
                break;
            auto lane = std::ranges::min_element(_runeLanes);
            *lane += 10000;
            *rune = *lane;
        }

        int32 change = ResourceChange(spellId);
        if (spellId == 49184 && _rime)
        {
            _rime = false;
            change = 0;
        }
        if (spellId == 47632 && _suddenDoom)
        {
            _suddenDoom = false;
            change = 0;
        }

        if (!UsesNativeRage())
        {
            if (change < 0 && UsesTargetComboPoints(_spec))
                _classResource = 0;
            else
                _classResource = std::clamp(_classResource + change, 0, ResourceCap(_spec));
        }
    }

    void AssistBotAI::OnSpellCast(SpellInfo const* spell)
    {
        if (_classAction != spell->Id)
            return;

        _classAction = 0;
        if (UsesStageFourCombat(_spec))
        {
            OnStageFourCast(_stageFourAction);
            return;
        }
        SpendClassResource(spell->Id);
        if (_spec == AssistSpec::WarlockDemonology)
        {
            if (spell->Id == 86040)
                _demonicCore = true;
            else if (spell->Id == 264178)
                _demonicCore = false;
        }
        if (_spec == AssistSpec::HunterSurvival && spell->Id == 186270 && _tipOfTheSpear)
            --_tipOfTheSpear;
        if (_spec == AssistSpec::MageFire && (spell->Id == 11366 || spell->Id == 2120))
            me->RemoveAurasDueToSpell(48108);
        if (_spec == AssistSpec::MageArcane && spell->Id == 1284547)
            me->RemoveAuraFromStack(263725, me->GetGUID());
    }

    void AssistBotAI::SpellHitTarget(WorldObject* target, SpellInfo const* spell)
    {
        Unit const* unit = target->ToUnit();
        if (!unit)
            return;

        if (UsesStageFourCombat(_spec))
        {
            OnStageFourHit(unit, spell->Id);
            return;
        }

        if (_spec == AssistSpec::DeathKnightFrost && spell->Id == 222024 && me->GetLevel() >= 25)
            _rime = _rime || roll_chance(45);

        if (_spec != AssistSpec::DeathKnightBlood || spell->Id != 49998 || !_deathStrikeHitPending)
            return;
        _deathStrikeHitPending = false;
        // The extracted build lacks the native recent-damage enabler (89832).
        // If a server supplies it, let the native Death Strike script heal exactly once.
        if (me->HasAura(89832))
            return;

        uint64 recent = 0;
        uint32 now = GameTime::GetGameTimeMS() / IN_MILLISECONDS;
        for (auto const& [stamp, damage] : _recentDamage)
            if (now - stamp < _recentDamage.size())
                recent += damage;

        uint64 maxHealth = me->GetMaxHealth();
        uint64 heal = std::clamp<uint64>(recent / 4, maxHealth * 7 / 100, maxHealth * 12 / 100);
        me->CastSpell(me, 45470, CastSpellExtraArgs(TRIGGERED_FULL_MASK).AddSpellMod(SPELLVALUE_BASE_POINT0, static_cast<int32>(heal)));
    }

    void AssistBotAI::OnSpellFailed(SpellInfo const* spell)
    {
        if (_classAction != spell->Id)
            return;
        if (UsesStageFourCombat(_spec))
            CancelStageFourCast(spell->Id);
        _classAction = 0;
        _pendingUntil = 0;
        _deathStrikeHitPending = false;
        if (spell->Id == 5740)
            _rainUntil = 0;
        _spellCooldowns[spell->Id] = 1000;
    }

    void AssistBotAI::DamageDealt(Unit* /*victim*/, uint32& damage, DamageEffectType type)
    {
        if (type != DIRECT_DAMAGE || !damage)
            return;
        if (_spec == AssistSpec::WarriorArms && !UsesNativeRage())
            _classResource = std::min(ResourceCap(_spec), _classResource + 8);
        if (_spec == AssistSpec::DeathKnightUnholy && me->GetLevel() >= 25 && !_suddenDoom)
            _suddenDoom = roll_chance(20);
        if (_spec == AssistSpec::DruidGuardian && _formSpell == 5487)
            _classResource = std::min(100, _classResource + 4);
        if (_spec == AssistSpec::ShamanEnhancement && me->GetLevel() >= 10 && roll_chance(30))
            _classResource = std::min(10, _classResource + 1);
    }

    void AssistBotAI::ClearBeacon()
    {
        if (!_beaconTarget.IsEmpty() && me->FindMap())
            if (Unit* beacon = ObjectAccessor::GetUnit(*me, _beaconTarget))
                beacon->RemoveAurasDueToSpell(53563, me->GetGUID());
        _beaconTarget.Clear();
    }

    void AssistBotAI::MaintainClassAuras()
    {
        if (_classAuraTimer || _stealthed)
            return;
        _classAuraTimer = 3000;

        uint8 level = me->GetLevel();
        auto ensure = [&](uint32 spellId, uint8 unlock)
        {
            if (level >= unlock && !me->HasAura(spellId, me->GetGUID()))
                me->CastSpell(me, spellId, CastSpellExtraArgs(TRIGGERED_FULL_MASK));
        };
        switch (_spec)
        {
            case AssistSpec::WarriorArms: ensure(386164, 10); break; // Battle Stance
            case AssistSpec::PaladinHoly:
                if (!_beaconTarget.IsEmpty())
                {
                    Unit* beacon = ObjectAccessor::GetUnit(*me, _beaconTarget);
                    if (!beacon || !beacon->IsAlive() || !me->IsWithinDistInMap(beacon, 40.0f))
                        ClearBeacon();
                }
                [[fallthrough]];
            case AssistSpec::PaladinProtection:
            case AssistSpec::PaladinRetribution: ensure(465, 10); break; // Devotion Aura
            case AssistSpec::MageArcane: ensure(79684, 10); break; // Clearcasting passive
            case AssistSpec::MageFire: ensure(44448, 15); break; // Heating Up / Hot Streak passive
            case AssistSpec::RogueAssassination: ensure(2823, 15); break; // Deadly Poison
            case AssistSpec::RogueOutlaw: ensure(315584, 10); break; // Instant Poison
            case AssistSpec::PriestShadow: ensure(232698, 10); break;
            default: break;
        }
    }

    bool AssistBotAI::CastAssistSpell(AssistSpellDef const& def, Unit* target, AssistSquad* squad, uint32 enemyCount)
    {
        if (!target || _empower.spell || IsOnGcd() || me->GetLevel() < def.minLevel || _spellCooldowns.contains(def.spellId))
            return false;

        if ((def.opener && !_stealthed) || target->GetHealthPct() > def.hpThresholdPct ||
            (def.kind != AssistSpellKind::HealAoe && def.minTargets > 1 && enemyCount < def.minTargets))
            return false;

        if (target != me && ((def.maxRange > 0.0f && !me->IsWithinDistInMap(target, def.maxRange)) ||
            (def.kind == AssistSpellKind::GapCloser && me->GetDistance(target) < def.minRange) || !me->IsWithinLOSInMap(target)))
            return false;

        if (!std::ranges::all_of(def.conditions, [&](AssistCondition const& condition)
            { return MeetsCondition(condition, target, enemyCount); }))
            return false;

        SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(def.spellId, DIFFICULTY_NONE);
        bool dataBacked = GetProfile().dataBacked;
        if ((dataBacked || UsesFocus(_spec)) && (!spellInfo || !CanUseResource(def.spellId, target)))
            return false;
        if (IsEvoker(_spec) && me->GetSpellHistory()->IsSchoolLocked(spellInfo->GetSchoolMask()))
            return false;

        AssistConfig const& cfg = AssistManager::Instance().GetConfig();
        CastSpellExtraArgs utilityArgs(TRIGGERED_FULL_MASK);
        bool melee = def.maxRange <= 8.0f;

        if (target != me && !me->HasInArc(2.0f * float(M_PI) / 3.0f, target))
        {
            me->SetInFront(target);
            me->SetFacingToObject(target, false);
        }

        // Shorten the companion GCD only. Keep the same throughput budget over
        // the faster cycle, and account for a cast, channel, or cooldown floor.
        uint32 baseGcd = cfg.gcdMs + urand(0, 250);
        uint32 actionGcd = static_cast<uint32>(baseGcd / GetPassiveModifiers().actionSpeed);
        uint32 actionFloor = def.cooldownMs;
        if (spellInfo)
        {
            actionFloor = std::max<uint32>(actionFloor, spellInfo->CalcCastTime());
            if (spellInfo->IsChanneled())
                actionFloor = std::max<uint32>(actionFloor, std::max(0, spellInfo->GetMaxDuration()));
        }
        float actionBudget = actionGcd == baseGcd ? 1.0f :
            static_cast<float>(std::max(actionFloor, actionGcd)) / std::max(actionFloor, baseGcd);

        auto cast = [&](Unit* recipient, uint32 damage = 0, uint32 heal = 0)
        {
            if (TryRealCast(def, spellInfo, recipient, damage, heal, enemyCount))
                return true;
            _spellCooldowns[def.spellId] = 1000;
            return false;
        };

        if (_spec == AssistSpec::EvokerAugmentation && def.kind == AssistSpellKind::Cooldown &&
            (def.spellId == AugmentationEbonMight || def.spellId == 360827))
        {
            bool applied = TryAugmentationBuff(def.spellId, squad);
            _spellCooldowns[def.spellId] = applied ? def.cooldownMs : 1000;
            if (applied)
                _gcdTimer = actionGcd;
            return applied;
        }

        bool stageFour = UsesStageFourCombat(_spec);
        if (stageFour)
        {
            if (std::optional<bool> result = TryStageFourSpecial(def, spellInfo, target))
            {
                _spellCooldowns[def.spellId] = *result ? def.cooldownMs : 1000;
                if (*result)
                    _gcdTimer = actionGcd;
                return *result;
            }
        }

        // These spells require a player pet slot or create native guardians with their own AI.
        // Consume the same swing allocation as the persistent pet or the timed proxy.
        GuardianAction guardian = GetGuardianAction(_spec, def.spellId);
        bool petCommand = (GetProfile().petPolicy == AssistPetPolicy::ZoneBeast && (def.spellId == 34026 || def.spellId == 259489));
        if (petCommand || guardian.entry)
        {
            Player* owner = ObjectAccessor::FindPlayer(_ownerGuid);
            bool performed = petCommand ? _summons.CommandAttack(target) :
                owner && _summons.SummonGuardian(*owner, guardian.entry, guardian.durationMs);
            if (!performed)
            {
                _spellCooldowns[def.spellId] = petCommand ? 500 : 3000;
                return false;
            }
            PlaySpellVisual(spellInfo, target, false);
            SpendClassResource(def.spellId);
            if (def.spellId == 259489 && me->GetLevel() >= 20)
                _tipOfTheSpear = std::min<uint8>(2, _tipOfTheSpear + 1);
            _spellCooldowns[def.spellId] = def.cooldownMs;
            _gcdTimer = actionGcd;
            return true;
        }

        switch (def.kind)
        {
            case AssistSpellKind::Taunt:
                return false; // Tank taunts have their own cooldown and target selection.
            case AssistSpellKind::Interrupt:
            {
                if (dataBacked)
                {
                    if (!cast(target))
                        return false;
                    break;
                }
                if (spellInfo)
                    me->CastSpell(target, def.spellId, utilityArgs);
                target->InterruptNonMeleeSpells(false);
                break;
            }
            case AssistSpellKind::Dispel:
            {
                if (dataBacked)
                {
                    if (!cast(target))
                        return false;
                    break;
                }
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
                if (target->IsPlayer())
                {
                    if (!cast(target))
                        return false;
                    break;
                }
                Creature* deadBot = target->ToCreature();
                auto* ai = deadBot ? dynamic_cast<AssistBotAI*>(deadBot->AI()) : nullptr;
                if (!ai || !ai->Revive())
                    return false;
                PlaySpellVisual(spellInfo, target, false);
                break;
            }
            case AssistSpellKind::HealDirect:
            case AssistSpellKind::HealEmergency:
            case AssistSpellKind::HealHot:
            {
                uint32 amount = EstimateHealAmount(def, target, actionBudget);
                if (dataBacked && !cast(target, 0, amount))
                    return false;

                if (squad)
                    squad->RegisterIncomingHeal(target->GetGUID(), me->GetGUID(), amount, actionGcd + (spellInfo ? spellInfo->CalcCastTime() : 0));

                if (dataBacked)
                    break;

                bool realHeal = spellInfo && HasDirectHealEffect(spellInfo);
                bool cast = TryRealCast(def, spellInfo, target, 0, realHeal ? amount : 0);
                if (!cast || !realHeal)
                {
                    // Shields / failed casts: visual + scripted heal of the same size
                    if (!cast)
                        PlaySpellVisual(spellInfo, target, false);
                    DealScaledHeal(target, amount, spellInfo, nullptr);
                }
                break;
            }
            case AssistSpellKind::HealAoe:
            {
                if (dataBacked)
                {
                    if (!cast(target, 0, EstimateHealAmount(def, target, actionBudget)))
                        return false;
                    break;
                }
                // Animation from the real cast (its own heals are clamped as untracked), amounts from the loop below
                if (!TryRealCast(def, spellInfo, target, 0, 0))
                    PlaySpellVisual(spellInfo, target, false);
                if (squad)
                {
                    if (Player* owner = ObjectAccessor::FindPlayer(_ownerGuid))
                    {
                        for (Unit* ally : squad->GetAllies(owner))
                            if (ally && ally->IsAlive() && target->IsWithinDistInMap(ally, 20.0f))
                                DealScaledHeal(ally, EstimateHealAmount(def, ally, actionBudget), spellInfo, squad);
                    }
                }
                break;
            }
            case AssistSpellKind::Defensive:
            {
                if (dataBacked)
                {
                    if (!cast(me))
                        return false;
                    break;
                }
                if (spellInfo)
                    me->CastSpell(me, def.spellId, utilityArgs);
                // Scripted part of the defensive: a modest self-heal so it matters at any gear level
                _scripted = true;
                HealInfo healInfo(me, me, static_cast<uint32>(me->GetMaxHealth() * 0.15f * actionBudget), spellInfo, SPELL_SCHOOL_MASK_NORMAL);
                me->HealBySpell(healInfo);
                _scripted = false;
                break;
            }
            case AssistSpellKind::Buff:
            case AssistSpellKind::Cooldown:
            {
                if (dataBacked)
                {
                    if (!cast(def.kind == AssistSpellKind::Cooldown ? me : target))
                        return false;
                    if (def.spellId == 53563 && _beaconTarget != target->GetGUID())
                    {
                        ClearBeacon();
                        _beaconTarget = target->GetGUID();
                    }
                    break;
                }
                if (spellInfo)
                    me->CastSpell(def.kind == AssistSpellKind::Cooldown ? static_cast<Unit*>(me) : target, def.spellId, utilityArgs);
                break;
            }
            case AssistSpellKind::GapCloser:
            {
                uint32 amount = EstimateDamageAmount(def, actionBudget);
                if (!(dataBacked ? cast(target, amount) : TryRealCast(def, spellInfo, target, amount, 0)))
                    return false;
                break;
            }
            case AssistSpellKind::DamageSingle:
            {
                float tipBonus = _spec == AssistSpec::HunterSurvival && def.spellId == 186270 && _tipOfTheSpear ? 1.15f : 1.0f;
                uint32 amount = EstimateDamageAmount(def, actionBudget * tipBonus * (stageFour ? StageFourDamageFactor(def.spellId) : 1.0f));
                if (dataBacked)
                {
                    if (!cast(target, (stageFour || HasDirectDamageEffect(spellInfo) || def.spellId == 257044) ? amount : 0))
                        return false;
                    break;
                }
                if (spellInfo && HasDirectDamageEffect(spellInfo) && TryRealCast(def, spellInfo, target, amount, 0))
                    ApplyAtonement(amount, squad);
                else
                {
                    // Spells without a direct damage effect (or failed casts): animation + scripted damage
                    if (!spellInfo || !TryRealCast(def, spellInfo, target, 0, 0))
                        PlaySpellVisual(spellInfo, target, melee);
                    ApplyAtonement(DealScaledDamage(target, amount, spellInfo), squad);
                }
                break;
            }
            case AssistSpellKind::DamageAoe:
            {
                uint32 amount = EstimateDamageAmount(def, actionBudget * (stageFour ? StageFourDamageFactor(def.spellId) : 1.0f));
                if (dataBacked)
                {
                    if (!cast(target, (stageFour || HasDirectDamageEffect(spellInfo) || def.spellId == 5740) ? amount : 0))
                        return false;
                    break;
                }
                if (spellInfo && HasDirectDamageEffect(spellInfo) && TryRealCast(def, spellInfo, target, amount, 0))
                {
                    ApplyAtonement(amount, squad);
                    break;
                }
                PlaySpellVisual(spellInfo, target, melee);
                uint32 perTarget = EstimateDamageAmount(def, actionBudget);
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

        _gcdTimer = actionGcd;
        return true;
    }

    void AssistBotAI::RemoveFromOwnerVirtualParty()
    {
        Player* owner = ObjectAccessor::FindPlayer(_ownerGuid);
        if (owner && owner->IsAlive() && !owner->IsBeingTeleported() && me->IsInMap(owner))
            if (AssistSquad* squad = AssistManager::Instance().GetSquad(_ownerGuid))
                squad->RemoveVirtualPartyMember(owner, me->GetGUID());
    }

    void AssistBotAI::JustDied(Unit* /*killer*/)
    {
        if (AssistSquad* squad = AssistManager::Instance().GetSquad(_ownerGuid))
            squad->OnMemberDied(*me);
        _summons.Clear();
        ResetStageFour();
        ResetEvoker();
        ClearBeacon();
        RemoveFromOwnerVirtualParty();
    }

    void AssistBotAI::OnDespawn()
    {
        _summons.Clear();
        ResetStageFour();
        ResetEvoker();
        ClearBeacon();
        RemoveFromOwnerVirtualParty();
    }

    void AssistBotAI::UpdateAI(uint32 diff)
    {
        TickCooldowns(diff);
        if (IsEvoker(_spec))
            TickEvoker(diff);

        if (!me->IsAlive())
            return;

        UpdateHealthRegen(diff);
        if (_reactionTimer > diff)
        {
            _reactionTimer -= diff;
            return;
        }

        AssistConfig const& cfg = AssistManager::Instance().GetConfig();
        _reactionTimer = std::max<uint32>(100, cfg.reactionMs);

        Player* owner = ObjectAccessor::FindPlayer(_ownerGuid);
        if (!owner || !me->IsInMap(owner) || owner->IsBeingTeleported())
            return;

        AssistSquad* squad = AssistManager::Instance().GetSquad(_ownerGuid);
        AssistMember* member = squad ? squad->FindMember(me->GetGUID()) : nullptr;
        if (!member)
        {
            _summons.Clear();
            me->DespawnOrUnsummon();
            return;
        }

        if (!owner->IsAlive())
        {
            bool wasFighting = me->IsInCombat() || me->GetVictim();
            if (wasFighting || owner->getDeathState() != CORPSE)
                me->CombatStop(true);
            _summons.Clear();
            if (GetProfile().role == AssistRole::Healer && squad->GetMode() != AssistMode::Passive &&
                owner->getDeathState() == CORPSE && !wasFighting && !me->HasUnitState(UNIT_STATE_CASTING) &&
                !IsOnGcd() && me->InSamePhase(owner))
            {
                auto rotation = GetAssistRotation(_spec, me->GetLevel());
                for (AssistSpellDef const& def : *rotation)
                    if (def.kind == AssistSpellKind::Resurrect && CastAssistSpell(def, owner, squad, 0))
                        break;
            }
            return;
        }

        Tactics::SyncPhase(*me, *owner);

        bool hasSummonPolicy = GetProfile().petPolicy != AssistPetPolicy::None;
        bool stageFour = UsesStageFourCombat(_spec);
        if (hasSummonPolicy)
        {
            _summons.Refresh(*owner, GetProfile(), owner->GetZoneId());
            if (GetProfile().petPolicy == AssistPetPolicy::ZoneBeast && _summons.GetPetEntry())
                member->hunterPetEntry = _summons.GetPetEntry();
        }

        bool casting = me->HasUnitState(UNIT_STATE_CASTING);
        if (casting && !hasSummonPolicy && !IsTank() && !stageFour)
            return;

        // 1. Tactical survival: step out of hostile AreaTriggers (void zones)
        if (!casting && _avoidTimer == 0 && Tactics::TryAvoidHostileAreaTrigger(me, owner))
        {
            _avoidTimer = 1200;
            return;
        }

        // 2. Passive mode: cease combat and follow owner
        if (squad->GetMode() == AssistMode::Passive)
        {
            if (IsEvoker(_spec))
            {
                ClearAugmentation();
                MaintainEvokerDisplay(false);
            }
            if (stageFour)
            {
                _summons.ClearTimed();
                MaintainForm(false, false);
            }
            _summons.Assist(nullptr);
            if (me->IsInCombat())
            {
                me->CombatStop(true);
                me->GetThreatManager().ClearAllThreat();
            }
            Tactics::UpdateFollowFormation(me, owner, _formationSlot, squad->IsStaying());
            return;
        }

        std::vector<Unit*> enemies = squad->GetCombatEnemies(owner);
        std::erase_if(enemies, [&](Unit const* enemy)
        {
            return !me->IsInMap(enemy) || !me->InSamePhase(enemy) || !me->IsValidAttackTarget(enemy) ||
                (enemy->IsCreature() && enemy->ToCreature()->IsInEvadeMode());
        });
        if (IsEvoker(_spec))
        {
            MaintainEvokerDisplay(!enemies.empty() || casting);
            if (_spec == AssistSpec::EvokerAugmentation)
                UpdateAugmentation();
        }
        if (stageFour && !casting)
            MaintainForm(!enemies.empty(), owner->HasStealthAura() || owner->HasInvisibilityAura());

        // 3. Stealth sync: never reveal a stealthed / invisible owner
        if (UpdateStealth(owner, !enemies.empty() || owner->IsInCombat()))
        {
            if (stageFour)
                _summons.ClearTimed();
            _summons.Assist(nullptr);
            Tactics::UpdateFollowFormation(me, owner, _formationSlot, squad->IsStaying());
            return;
        }

        Unit* target = IsTank() ? Strategies::SelectTankTarget(*this, *squad, owner, enemies) :
            squad->GetPriorityTarget(owner, me, enemies);
        Unit* summonTarget = hasSummonPolicy && !_stealthed ? target : nullptr;
        if (stageFour)
            UpdateStageFourSummons(*owner, *squad, enemies);

        // Movement and swings run on the reaction timer, independently of the spell rotation.
        if (!casting && target && UsesMeleeAutoAttack(GetProfile()))
        {
            me->Attack(target, !_stealthed);
            if (!_avoidTimer)
                Tactics::UpdateCombatPositioning(me, target, GetProfile());
        }

        if (IsTank())
            CheckTankAggro(*squad, target, enemies);

        if (casting)
        {
            _summons.Assist(summonTarget);
            return;
        }

        std::vector<Unit*> allies = squad->GetAllies(owner);
        if (GetProfile().dataBacked)
            MaintainClassAuras();

        // 4. Out of combat: healers can res/buff, everyone else maintains formation
        if (enemies.empty())
        {
            _summons.Assist(nullptr);
            if ((UsesTargetComboPoints(_spec) || _spec == AssistSpec::DruidFeral) && !_comboTarget.IsEmpty())
            {
                _comboTarget.Clear();
                _classResource = 0;
                me->SetPower(POWER_COMBO_POINTS, 0);
            }
            if (me->IsInCombat() || me->GetVictim())
                me->CombatStop(true);
            if (me->GetMotionMaster()->GetCurrentMovementGeneratorType() == CHASE_MOTION_TYPE)
                me->GetMotionMaster()->Clear();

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
                    Strategies::ExecuteTankStrategy(*this, *squad, target, enemies);
                    break;
                case AssistRole::Healer:
                    Strategies::ExecuteHealerStrategy(*this, *squad, owner, allies, enemies);
                    break;
                case AssistRole::MeleeDps:
                case AssistRole::RangedDps:
                    Strategies::ExecuteDpsStrategy(*this, *squad, target, enemies);
                    break;
            }
        }

        if (_stealthed && target && UsesMeleeAutoAttack(GetProfile()) && !IsOnGcd() && me->IsWithinMeleeRange(target))
        {
            LeaveStealth();
            me->Attack(target, true);
        }

        _summons.Assist(summonTarget);
    }
}
