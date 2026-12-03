/*
 * NorthgateAssist - Tactical awareness: void-zone avoidance, interrupts, dispels, positioning
 */

#ifndef NORTHGATE_ASSIST_TACTICS_H
#define NORTHGATE_ASSIST_TACTICS_H

#include "AssistTypes.h"
#include <vector>

class Creature;
class Player;
class Unit;

namespace NorthgateAssist
{
    namespace Tactics
    {
        // Scans for hostile AreaTriggers near the bot and steps out of danger if standing inside one.
        // Returns true if an avoidance move was initiated.
        bool TryAvoidHostileAreaTrigger(Creature* me, Player* owner);

        // Finds an enemy currently casting an interruptible spell within maxRange.
        Unit* FindInterruptibleTarget(Creature const* me, std::vector<Unit*> const& enemies, float maxRange);

        // Counts enemies within radius of center (for AoE vs single-target decisions).
        uint32 CountEnemiesNear(Unit const* center, std::vector<Unit*> const& enemies, float radius);

        // Finds an ally afflicted by a harmful Magic/Disease/Poison/Curse aura within maxRange.
        Unit* FindDispellableAlly(Creature const* me, std::vector<Unit*> const& allies, float maxRange);

        // Moves bot into role-appropriate combat position (tank front, melee behind, ranged/healer at range + LoS).
        void UpdateCombatPositioning(Creature* me, Unit* target, AssistSpecProfile const& profile, uint8 formationSlot);

        // Maintains a clean formation behind the owner out of combat (or teleports if too far).
        void UpdateFollowFormation(Creature* me, Player* owner, uint8 formationSlot, bool stayInPlace);
    }
}

#endif // NORTHGATE_ASSIST_TACTICS_H
