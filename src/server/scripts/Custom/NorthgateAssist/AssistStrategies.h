/*
 * NorthgateAssist - Role-specific combat strategies (Tank, Healer, DPS)
 */

#ifndef NORTHGATE_ASSIST_STRATEGIES_H
#define NORTHGATE_ASSIST_STRATEGIES_H

#include <vector>

class Player;
class Unit;

namespace NorthgateAssist
{
    class AssistBotAI;
    class AssistSquad;

    namespace Strategies
    {
        // Tank: aggro monitoring, taunting loose mobs, active mitigation, defensive cooldowns, off-tank adds.
        Unit* SelectTankTarget(AssistBotAI const& bot, AssistSquad const& squad, Player* owner, std::vector<Unit*> const& enemies);
        void ExecuteTankStrategy(AssistBotAI& bot, AssistSquad& squad, Unit* target, std::vector<Unit*> const& enemies);

        // Healer: priority triage with IncomingHeal coordination, dispel, AoE heal, HoT, out-of-combat res, light DPS.
        void ExecuteHealerStrategy(AssistBotAI& bot, AssistSquad& squad, Player* owner, std::vector<Unit*> const& allies, std::vector<Unit*> const& enemies);

        // DPS: priority target focus, interrupts, AoE switch on 3+ targets, self-defensives.
        void ExecuteDpsStrategy(AssistBotAI& bot, AssistSquad& squad, Unit* target, std::vector<Unit*> const& enemies);
    }
}

#endif // NORTHGATE_ASSIST_STRATEGIES_H
