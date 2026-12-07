/*
 * NorthgateAssist - Tactical awareness implementation
 */

#include "AssistTactics.h"
#include "AreaTrigger.h"
#include "CellImpl.h"
#include "ChaseMovementGenerator.h"
#include "Creature.h"
#include "GridNotifiersImpl.h"
#include "MotionMaster.h"
#include "PhasingHandler.h"
#include "Player.h"
#include "Spell.h"
#include "SpellAuras.h"
#include "SpellInfo.h"
#include <algorithm>
#include <cmath>

namespace NorthgateAssist::Tactics
{
    bool SamePhase(PhaseShift const& left, PhaseShift const& right)
    {
        auto samePhase = [](PhaseShift::PhaseRef const& lhs, PhaseShift::PhaseRef const& rhs)
        {
            return lhs.Id == rhs.Id && lhs.Flags == rhs.Flags;
        };
        auto mapId = [](auto const& map) { return map.first; };
        return left.GetFlags() == right.GetFlags() && left.GetPersonalGuid() == right.GetPersonalGuid() &&
            std::ranges::equal(left.GetPhases(), right.GetPhases(), samePhase) &&
            std::ranges::equal(left.GetVisibleMapIds(), right.GetVisibleMapIds(), {}, mapId, mapId) &&
            std::ranges::equal(left.GetUiMapPhaseIds(), right.GetUiMapPhaseIds(), {}, mapId, mapId);
    }

    bool SyncPhase(Creature& bot, Player const& owner)
    {
        if (SamePhase(bot.GetPhaseShift(), owner.GetPhaseShift()) &&
            SamePhase(bot.GetSuppressedPhaseShift(), owner.GetSuppressedPhaseShift()))
            return false;

        PhasingHandler::InheritPhaseShift(&bot, &owner);
        bot.OnPhaseChange();
        bot.GetCombatManager().RevalidateCombat();
        bot.RemoveNotOwnSingleTargetAuras(true);
        bot.UpdateObjectVisibility(true);
        return true;
    }

    bool TryAvoidHostileAreaTrigger(Creature* me, Player* owner)
    {
        if (!me || !owner || !me->IsAlive())
            return false;

        AreaTrigger* dangerAt = nullptr;
        auto check = [me, owner](AreaTrigger const* at) -> bool
        {
            if (!at || !at->IsInWorld())
                return false;
            Unit const* caster = at->GetCaster();
            if (!caster || !owner->IsHostileTo(caster))
                return false;

            float dangerRadius = std::clamp(at->GetMaxSearchRadius() + 1.5f, 3.0f, 10.0f);
            return me->GetDistance2d(at) <= dangerRadius;
        };

        Trinity::AreaTriggerSearcher<decltype(check)> searcher(me, dangerAt, check);
        Cell::VisitWorldObjects(me, searcher, 12.0f);

        if (!dangerAt)
            return false;

        float dangerRadius = std::clamp(dangerAt->GetMaxSearchRadius() + 2.5f, 4.5f, 12.0f);
        float angle = dangerAt->GetAbsoluteAngle(me);
        // Step radially away from the hostile AreaTrigger center
        Position safePos = dangerAt->GetNearPosition(dangerRadius + 2.0f, angle - dangerAt->GetOrientation());
        me->GetMotionMaster()->MovePoint(0, safePos);
        return true;
    }

    Unit* FindInterruptibleTarget(Creature const* me, std::vector<Unit*> const& enemies, float maxRange)
    {
        if (!me)
            return nullptr;

        for (Unit* enemy : enemies)
        {
            if (!enemy || !enemy->IsAlive() || !me->IsWithinDistInMap(enemy, maxRange))
                continue;

            Spell* spell = enemy->GetCurrentSpell(CURRENT_GENERIC_SPELL);
            if (!spell)
                spell = enemy->GetCurrentSpell(CURRENT_CHANNELED_SPELL);

            if (!spell || !spell->GetSpellInfo())
                continue;

            if (spell->GetSpellInfo()->CalcCastTime() > 0 || spell->GetSpellInfo()->IsChanneled())
                return enemy;
        }
        return nullptr;
    }

    uint32 CountEnemiesNear(Unit const* center, std::vector<Unit*> const& enemies, float radius)
    {
        if (!center)
            return 0;

        uint32 count = 0;
        for (Unit* enemy : enemies)
        {
            if (enemy && enemy->IsAlive() && center->IsWithinDistInMap(enemy, radius))
                ++count;
        }
        return count;
    }

    Unit* FindDispellableAlly(Creature const* me, std::vector<Unit*> const& allies, float maxRange)
    {
        if (!me)
            return nullptr;

        for (Unit* ally : allies)
        {
            if (!ally || !ally->IsAlive() || !me->IsWithinDistInMap(ally, maxRange))
                continue;

            for (auto const& [spellId, aurApp] : ally->GetAppliedAuras())
            {
                if (!aurApp || aurApp->IsPositive())
                    continue;

                Aura const* aura = aurApp->GetBase();
                if (!aura || !aura->GetSpellInfo())
                    continue;

                uint32 dispel = aura->GetSpellInfo()->Dispel;
                if (dispel == DISPEL_MAGIC || dispel == DISPEL_DISEASE || dispel == DISPEL_POISON || dispel == DISPEL_CURSE)
                    return ally;
            }
        }
        return nullptr;
    }

    void UpdateCombatPositioning(Creature* me, Unit* target, AssistSpecProfile const& profile)
    {
        if (!me || !target || !target->IsAlive())
            return;

        float dist = me->GetDistance(target);

        if (profile.role == AssistRole::Tank || profile.role == AssistRole::MeleeDps)
        {
            auto const* chase = dynamic_cast<ChaseMovementGenerator const*>(me->GetMotionMaster()->GetCurrentMovementGenerator());
            if (!chase || chase->GetTarget() != target)
                me->GetMotionMaster()->MoveChase(target);
            if (me->IsWithinMeleeRange(target) && !me->HasInArc(2.0f * float(M_PI) / 3.0f, target))
            {
                me->SetInFront(target);
                me->SetFacingToObject(target, false);
            }
            return;
        }

        // Ranged DPS & Healer: keep comfortable distance & LoS
        float idealDist = profile.preferredRange;
        if (dist > idealDist + 5.0f || !me->IsWithinLOSInMap(target))
        {
            me->GetMotionMaster()->MoveChase(target, idealDist * 0.85f);
        }
        else if (dist < 8.0f && target->GetVictim() != me)
        {
            float awayAngle = target->GetAbsoluteAngle(me) - target->GetOrientation();
            Position pos = target->GetNearPosition(idealDist * 0.75f, awayAngle);
            me->GetMotionMaster()->MovePoint(0, pos);
        }
        else
        {
            if (me->GetMotionMaster()->GetCurrentMovementGeneratorType() == CHASE_MOTION_TYPE)
                me->GetMotionMaster()->Clear();
            me->SetFacingToObject(target);
        }
    }

    void UpdateFollowFormation(Creature* me, Player* owner, uint8 formationSlot, bool stayInPlace)
    {
        if (!me || !owner)
            return;

        MotionMaster* motion = me->GetMotionMaster();
        bool following = motion->GetCurrentMovementGeneratorType() == FOLLOW_MOTION_TYPE;
        if (stayInPlace)
        {
            if (following)
                motion->Clear();
            return;
        }

        float rowDist = 2.8f + static_cast<float>(formationSlot / 5) * 2.2f;
        float arcAngle = static_cast<float>(M_PI) + (static_cast<float>(formationSlot % 5) - 2.0f) * 0.48f;

        if (!following && me->GetDistance(owner) > rowDist + 2.5f)
            motion->MoveFollow(owner, rowDist, arcAngle);
    }
}
