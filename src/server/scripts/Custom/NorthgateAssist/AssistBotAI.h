/*
 * NorthgateAssist - Core CreatureAI driving every assistant bot
 */

#ifndef NORTHGATE_ASSIST_BOT_AI_H
#define NORTHGATE_ASSIST_BOT_AI_H

#include "AssistSummons.h"
#include "AssistTypes.h"
#include "ObjectGuid.h"
#include "ScriptedCreature.h"
#include <array>
#include <unordered_map>
#include <utility>

class Player;
class SpellInfo;
class Unit;

namespace NorthgateAssist
{
    class AssistSquad;

    class AssistBotAI : public ScriptedAI
    {
    public:
        explicit AssistBotAI(Creature* creature);

        void BindToSquad(ObjectGuid ownerGuid, AssistSpec spec, uint8 formationSlot, uint32 previousBeast = 0);
        void SyncWithOwner(Player* owner);
        void OnOwnerZoneChanged(Player const& owner, uint32 zone);
        void ClearSummons() { _summons.Clear(); }

        Creature* GetBot() const { return me; }
        AssistSpec GetSpec() const { return _spec; }
        AssistSpecProfile const& GetProfile() const { return GetSpecProfile(_spec); }
        uint8 GetFormationSlot() const { return _formationSlot; }
        void SetFormationSlot(uint8 slot) { _formationSlot = slot; }
        ObjectGuid GetOwnerGuid() const { return _ownerGuid; }

        bool IsOnGcd() const { return _gcdTimer > 0; }
        bool IsStealthed() const { return _stealthed; }

        bool CastAssistSpell(AssistSpellDef const& def, Unit* target, AssistSquad* squad, uint32 enemyCount);

        // Threat helper for tanks: roughly what one GCD of damage is worth
        uint32 ComputeBasePower() const { return static_cast<uint32>(_abilityDamage); }

        // Damage/heal override hooks (called from the module's UnitScript)
        void ResolveSpellDamage(SpellInfo const* spellInfo, int32& damage) const;
        void ResolvePeriodicDamage(uint32& damage) const;
        void ResolveHeal(Unit const* receiver, uint32& gain) const;
        AssistPassiveModifiers GetPassiveModifiers() const;
        bool IsTank() const { return GetProfile().role == AssistRole::Tank; }

        // ScriptedAI overrides
        void Reset() override;
        void UpdateAI(uint32 diff) override;
        void OnSpellCast(SpellInfo const* spell) override;
        void OnSpellFailed(SpellInfo const* spell) override;
        void SpellHitTarget(WorldObject* target, SpellInfo const* spell) override;
        void DamageDealt(Unit* victim, uint32& damage, DamageEffectType type) override;
        void DamageTaken(Unit* attacker, uint32& damage, DamageEffectType type, SpellInfo const* spellInfo) override;
        void ModifyHealDone(Unit const* receiver, uint32& amount) override;
        void JustDied(Unit* killer) override;
        void OnDespawn() override;
        void MoveInLineOfSight(Unit* /*who*/) override { } // Never auto-aggro passively

    private:
        void RemoveFromOwnerVirtualParty();
        void TickCooldowns(uint32 diff);
        void CheckTankAggro(AssistSquad const& squad, Player const* owner, std::vector<Unit*> const& enemies);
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

        void PlaySpellVisual(SpellInfo const* spellInfo, Unit* target, bool melee);
        bool TryRealCast(AssistSpellDef const& def, SpellInfo const* spellInfo, Unit* target, uint32 pendingDamage, uint32 pendingHeal);
        void ApplyLevelAppearance(uint8 level);
        uint32 DealScaledDamage(Unit* target, uint32 amount, SpellInfo const* spellInfo);
        void DealScaledHeal(Unit* target, uint32 amount, SpellInfo const* spellInfo, AssistSquad* squad);
        void ApplyAtonement(uint32 damageDone, AssistSquad* squad);

        uint32 EstimateHealAmount(AssistSpellDef const& def, Unit const* target, float actionBudget) const;
        uint32 EstimateDamageAmount(AssistSpellDef const& def, float actionBudget) const;

        ObjectGuid _ownerGuid;
        AssistSpec _spec = AssistSpec::WarriorFury;
        uint8 _formationSlot = 0;

        uint32 _reactionTimer = 0;
        uint32 _gcdTimer = 0;
        uint32 _moveTimer = 0;
        uint32 _avoidTimer = 0;
        uint32 _tankTauntTimer = 0;

        float _abilityDamage = 10.0f;   // damage of a powerMultiplier=1.0 ability
        bool _stealthed = false;
        bool _scripted = false;         // true while the module itself deals damage/heal (skip overrides)
        uint8 _appearanceLevel = 0;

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

        std::unordered_map<uint32, uint32> _spellCooldowns;
    };
}

#endif // NORTHGATE_ASSIST_BOT_AI_H
