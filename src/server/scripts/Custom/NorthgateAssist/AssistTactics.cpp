/*
 * NorthgateAssist - Tactical awareness implementation
 */

#include "AssistTactics.h"
#include "AreaTrigger.h"
#include "CellImpl.h"
#include "Creature.h"
#include "GridNotifiersImpl.h"
#include "MotionMaster.h"
#include "Player.h"
#include "Spell.h"
#include "SpellAuras.h"
#include "SpellInfo.h"
#include <algorithm>
#include <cmath>

namespace NorthgateAssist::Tactics
{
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

    void UpdateCombatPositioning(Creature* me, Unit* target, AssistSpecProfile const& profile, uint8 formationSlot)
    {
        if (!me || !target || !target->IsAlive())
            return;

        float dist = me->GetDistance(target);

        if (profile.role == AssistRole::Tank)
        {
            if (dist > 3.5f || !me->IsWithinLOSInMap(target))
                me->GetMotionMaster()->MoveChase(target, 2.5f);
            return;
        }

        if (profile.role == AssistRole::MeleeDps)
        {
            // Position slightly behind the target when someone else is tanking it
            if (target->GetVictim() && target->GetVictim() != me)
            {
                float backAngle = static_cast<float>(M_PI) + (static_cast<float>(formationSlot % 3) - 1.0f) * 0.45f;
                if (dist > 4.5f || target->HasInArc(static_cast<float>(M_PI) * 0.6f, me))
                {
                    Position pos = target->GetNearPosition(2.5f, backAngle);
                    me->GetMotionMaster()->MovePoint(0, pos);
                }
            }
            else if (dist > 3.5f)
            {
                me->GetMotionMaster()->MoveChase(target, 2.5f);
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
        if (!me || !owner || stayInPlace)
            return;

        float dist = me->GetDistance(owner);
        if (dist > 48.0f)
        {
            float angleOffset = static_cast<float>(M_PI) + (static_cast<float>(formationSlot % 6) - 2.5f) * 0.45f;
            Position pos = owner->GetNearPosition(3.5f, angleOffset);
            me->NearTeleportTo(pos.GetPositionX(), pos.GetPositionY(), pos.GetPositionZ(), owner->GetOrientation());
            return;
        }

        float rowDist = 2.8f + static_cast<float>(formationSlot / 5) * 2.2f;
        float arcAngle = static_cast<float>(M_PI) + (static_cast<float>(formationSlot % 5) - 2.0f) * 0.48f;

        if (dist > rowDist + 2.5f)
            me->GetMotionMaster()->MoveFollow(owner, rowDist, arcAngle);
    }
}
