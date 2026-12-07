/*
 * NorthgateAssist - Core CreatureAI driving every assistant bot
 */

#ifndef NORTHGATE_ASSIST_BOT_AI_H
#define NORTHGATE_ASSIST_BOT_AI_H

#include "AssistOutfit.h"
#include "AssistSummons.h"
#include "AssistTypes.h"
#include "CreatureComponentedAppearance.h"
#include "ObjectGuid.h"
#include "ScriptedCreature.h"
#include <array>
#include <list>
#include <unordered_map>
#include <utility>

class Player;
class Spell;
class SpellInfo;
class Unit;
struct CastSpellExtraArgs;

namespace NorthgateAssist
{
    class AssistSquad;

    class AssistBotAI : public ScriptedAI, public CreatureComponentedAppearance
    {
    public:
        explicit AssistBotAI(Creature* creature);

        void BindToSquad(uint8 formationSlot, uint32 previousBeast);
        void SyncWithOwner(Player* owner);
        void OnOwnerZoneChanged(Player const& owner, uint32 zone);
        bool Revive();
        void ClearSummons() { _summons.Clear(); }

        Creature* GetBot() const { return me; }
        AssistSpec GetSpec() const { return _spec; }
        AssistSpecProfile const& GetProfile() const { return GetSpecProfile(_spec); }
        void SetFormationSlot(uint8 slot) { _formationSlot = slot; }
        ObjectGuid GetOwnerGuid() const { return _ownerGuid; }

        bool IsOnGcd() const { return _gcdTimer > 0; }
        bool IsStealthed() const { return _stealthed; }
        bool WantsCloseRange(uint32 enemyCount) const;

        bool CastAssistSpell(AssistSpellDef const& def, Unit* target, AssistSquad* squad, uint32 enemyCount);

        // Damage/heal override hooks (called from the module's UnitScript)
        void ResolveSpellDamage(Unit const* victim, SpellInfo const* spellInfo, int32& damage) const;
        void ResolvePeriodicDamage(uint32& damage) const;
        AssistPassiveModifiers GetPassiveModifiers() const;
        bool IsTank() const { return GetProfile().role == AssistRole::Tank; }

        // ScriptedAI overrides
        void InitializeAI() override;
        bool BuildComponentedAppearance(WorldPackets::Spells::MirrorImageComponentedData& data) const override;
        void Reset() override;
        void UpdateAI(uint32 diff) override;
        void OnSpellCast(SpellInfo const* spell) override;
        void OnSpellFailed(SpellInfo const* spell) override;
        void OnChannelFinished(SpellInfo const* spell) override;
        void AdvanceEmpower(Spell& spell, int32 rank);
        void ReleaseEmpower(Spell& spell, int32 rank);
        void PrepareFireBreathImpact(Spell& spell);
        void FilterEvokerImpact(std::list<WorldObject*>& targets, uint32 spellId) const;
        void RecordEbonMightDamage(Unit const& attacker, Unit const& victim, uint32 damage);
        void SpellHitTarget(WorldObject* target, SpellInfo const* spell) override;
        void DamageDealt(Unit* victim, uint32& damage, DamageEffectType type) override;
        void DamageTaken(Unit* attacker, uint32& damage, DamageEffectType type, SpellInfo const* spellInfo) override;
        void ModifyHealDone(Unit const* receiver, uint32& amount, SpellInfo const* spell) override;
        void JustDied(Unit* killer) override;
        void OnDespawn() override;
        void MoveInLineOfSight(Unit* /*who*/) override { } // Never auto-aggro passively

    private:
        void RemoveFromOwnerVirtualParty();
        void TickCooldowns(uint32 diff);
        void CheckTankAggro(AssistSquad const& squad, Unit* preferred, std::vector<Unit*> const& enemies);
        void UpdateHealthRegen(uint32 diff);
        void ResolveHeal(Unit const* receiver, uint32& gain, SpellInfo const* spell) const;
        bool UpdateStealth(Player* owner, bool ownerEngaged);
        void EnterStealth();
        void LeaveStealth();
        bool MeetsCondition(AssistCondition const& condition, Unit const* target, uint32 enemyCount) const;
        bool CanUseResource(uint32 spellId, Unit const* target);
        bool UsesNativeRage() const;
        void MaintainClassAuras();
        void ClearBeacon();
        void SpendClassResource(uint32 spellId);
        uint8 GetRuneCost(uint32 spellId) const;

        void ResetStageFour();
        void TickStageFour(uint32 diff);
        void MaintainForm(bool inCombat, bool ownerHidden);
        bool CanUseStageFourResource(uint32 spellId, Unit const* target);
        void OnStageFourCast(uint32 spellId);
        void OnStageFourHit(Unit const* target, uint32 spellId);
        uint32 StageFourVariant(uint32 spellId) const;
        void PrepareStageFourCast(AssistSpellDef const& def, SpellInfo const* spell, Unit* target,
            CastSpellExtraArgs& args, uint32 damage, uint32 heal, uint32 castTime);
        void CancelStageFourCast(uint32 spellId);
        void ResolveStageFourDamage(Unit const* victim, uint32 spellId, int32& damage) const;
        std::optional<bool> TryStageFourSpecial(AssistSpellDef const& def, SpellInfo const* spell, Unit* target);
        void UpdateStageFourSummons(Player& owner, AssistSquad& squad, std::vector<Unit*> const& enemies);
        void DeferStagger(Unit const* attacker, uint32& damage, DamageEffectType type, SpellInfo const* spell);
        float StageFourDamageFactor(uint32 spellId) const;

        void ResetEvoker();
        void TickEvoker(uint32 diff);
        void MaintainEvokerDisplay(bool inCombat);
        bool CanUseEvokerResource(uint32 spellId) const;
        void OnEvokerCast(uint32 spellId);
        void OnEvokerHit(uint32 spellId);
        void StartEmpower(AssistSpellDef const& def, Unit& target, uint32 damage, uint32 heal, uint32 enemies);
        void CancelEmpower();
        Unit* GetEmpowerTarget() const;
        bool TryAugmentationBuff(uint32 spellId, AssistSquad* squad);
        void UpdateAugmentation();
        void ClearAugmentation();

        void PlaySpellVisual(SpellInfo const* spellInfo, Unit* target, bool melee);
        bool TryRealCast(AssistSpellDef const& def, SpellInfo const* spellInfo, Unit* target, uint32 pendingDamage, uint32 pendingHeal, uint32 enemyCount = 0);
        void ApplyLevelAppearance(uint8 level);
        void RefreshOutfitVisuals(bool outfitChanged = false);
        uint32 DealScaledDamage(Unit* target, uint32 amount, SpellInfo const* spellInfo);
        void DealScaledHeal(Unit* target, uint32 amount, SpellInfo const* spellInfo, AssistSquad* squad);
        void ApplyAtonement(uint32 damageDone, AssistSquad* squad);

        uint32 EstimateHealAmount(AssistSpellDef const& def, Unit const* target, float actionBudget) const;
        uint32 EstimateDamageAmount(AssistSpellDef const& def, float actionBudget) const;

        ObjectGuid _ownerGuid;
        AssistSpec _spec = AssistSpec::WarriorFury;
        uint8 _formationSlot = 0;

        uint32 _reactionTimer = 0;
        uint32 _healthRegenTimer = 0;
        uint32 _gcdTimer = 0;
        uint32 _moveTimer = 0;
        uint32 _avoidTimer = 0;
        uint32 _tankTauntTimer = 0;

        float _abilityDamage = 10.0f;   // damage of a powerMultiplier=1.0 ability
        bool _stealthed = false;
        bool _scripted = false;         // true while the module itself deals damage/heal (skip overrides)
        uint8 _appearanceLevel = 0;
        bool _formEquipmentHidden = false;
        uint32 _formSpell = 0;
        uint32 _templateDisplayId = 0;
        uint32 _outfitBodyDisplayId = 0;
        uint32 _componentedDisplayId = 0;
        std::array<AssistWeaponAppearance, 3> _outfitItems{};
        std::array<AssistWeaponAppearance, 3> _templateItems{};
        AssistOutfit _outfit;

        // Pending real cast: its hits are replaced by these balanced amounts
        uint32 _pendingSpellId = 0;
        uint32 _pendingDamage = 0;
        uint32 _pendingHeal = 0;
        uint32 _pendingUntil = 0;
        ObjectGuid _pendingHealTarget;

        // Focus and runic power are whole points. Warlock shards use tenths.
        AssistSummons _summons;
        uint32 _focusTimer = 0;
        std::array<uint32, 6> _runes{};
        std::array<uint32, 3> _runeLanes{};
        std::array<std::pair<uint32, uint64>, 5> _recentDamage{};
        bool _rime = false;
        bool _demonicCore = false;
        uint8 _tipOfTheSpear = 0;
        bool _suddenDoom = false;
        bool _deathStrikeHitPending = false;
        mutable uint8 _rapidFireHits = 0;
        uint32 _rainUntil = 0;
        uint32 _rainHitDamage = 0;
        mutable uint8 _rainHits = 0;
        // Rogue points belong to _comboTarget.
        int32 _classResource = 0;
        ObjectGuid _comboTarget;
        uint32 _classAction = 0;
        uint32 _classAuraTimer = 0;
        ObjectGuid _beaconTarget;

        struct StageFourImpact
        {
            uint32 spell = 0;
            uint32 start = 0;
            uint32 duration = 0;
            uint32 amount = 0;
            uint8 hitsPerTarget = 0;
            uint8 targetLimit = 0;
            ObjectGuid target; // Empty for an area action.
            std::array<std::pair<ObjectGuid, uint8>, 5> victims{};
        };
        mutable std::array<StageFourImpact, 8> _stageFourImpacts{};
        uint32 _stageFourAction = 0;
        uint8 _stageFourImpactSlot = 0;
        uint8 _nextStageFourImpact = 0;
        uint32 _stageFourPowerTimer = 0;
        int32 _energy = 100;
        int32 _mana = 1000; // Tenths of a percent of the healer's pool.
        uint8 _souls = 0;
        uint8 _starSouls = 0;
        uint8 _eclipseCasts = 0;
        bool _lunarEclipseNext = true;
        bool _lavaSurge = false;
        uint32 _lastMonkAttack = 0;
        uint32 _staggerTimer = 0;
        ObjectGuid _staggerAttacker;
        std::array<uint32, 10> _stagger{};
        uint8 _staggerSlot = 0;
        ObjectGuid _lifebloomTarget;
        mutable uint32 _periodicBudgetStart = 0;
        mutable uint32 _periodicBudget = 0;

        struct EmpowerHold
        {
            uint32 spell = 0;
            ObjectGuid target;
            Position origin;
            float range = 0.0f;
            uint32 damage = 0;
            uint32 heal = 0;
            uint8 rank = 0;
            bool area = false;
        };
        EmpowerHold _empower;
        uint32 _essenceTimer = 0;
        uint32 _essenceBurstTimer = 0;
        uint32 _lastEvokerBuilder = 0;
        uint8 _essence = 5;
        uint8 _essenceBuilders = 0;
        bool _inVisage = false;

        std::array<ObjectGuid, 2> _ebonMightTargets{};
        ObjectGuid _scalesTarget;
        ObjectGuid _supportVictim;
        uint32 _supportCredit = 0;
        uint32 _supportBudgetStart = 0;
        uint32 _supportBudgetUsed = 0;

        std::unordered_map<uint32, uint32> _spellCooldowns;
    };
}

#endif // NORTHGATE_ASSIST_BOT_AI_H
