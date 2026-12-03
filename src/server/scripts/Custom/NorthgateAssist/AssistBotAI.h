/*
 * NorthgateAssist - Core CreatureAI driving every assistant bot
 */

#ifndef NORTHGATE_ASSIST_BOT_AI_H
#define NORTHGATE_ASSIST_BOT_AI_H

#include "AssistTypes.h"
#include "ObjectGuid.h"
#include "ScriptedCreature.h"
#include <unordered_map>

class Player;
class Unit;

namespace NorthgateAssist
{
    class AssistSquad;

    class AssistBotAI : public ScriptedAI
    {
    public:
        explicit AssistBotAI(Creature* creature);

        void BindToSquad(ObjectGuid ownerGuid, AssistSpec spec, uint8 formationSlot);
        void SyncWithOwner(Player* owner);

        Creature* GetBot() const { return me; }
        AssistSpec GetSpec() const { return _spec; }
        AssistSpecProfile const& GetProfile() const { return GetSpecProfile(_spec); }
        uint8 GetFormationSlot() const { return _formationSlot; }
        ObjectGuid GetOwnerGuid() const { return _ownerGuid; }

        bool IsOnGcd() const { return _gcdTimer > 0; }
        bool IsSpellReady(uint32 spellId) const;
        AssistSpellDef const* FindReadySpell(AssistSpellKind kind, float targetHpPct = 100.0f, uint32 enemyCount = 1) const;

        bool CastAssistSpell(AssistSpellDef const& def, Unit* target, AssistSquad* squad = nullptr);
        uint32 ComputeBasePower() const { return _basePower; }

        // ScriptedAI overrides
        void Reset() override;
        void UpdateAI(uint32 diff) override;
        void MoveInLineOfSight(Unit* /*who*/) override { } // Never auto-aggro passively

    private:
        void TickCooldowns(uint32 diff);
        uint32 EstimateHealAmount(AssistSpellDef const& def) const;
        uint32 EstimateDamageAmount(AssistSpellDef const& def) const;

        ObjectGuid _ownerGuid;
        AssistSpec _spec = AssistSpec::WarriorFury;
        uint8 _formationSlot = 0;

        uint32 _reactionTimer = 0;
        uint32 _gcdTimer = 0;
        uint32 _moveTimer = 0;
        uint32 _avoidTimer = 0;
        uint32 _basePower = 100;

        std::unordered_map<uint32, uint32> _spellCooldowns;
    };
}

#endif // NORTHGATE_ASSIST_BOT_AI_H
