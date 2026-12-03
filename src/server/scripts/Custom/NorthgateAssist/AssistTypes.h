/*
 * NorthgateAssist - Unified AI Companion Engine for TrinityCore (Midnight)
 */

#ifndef NORTHGATE_ASSIST_TYPES_H
#define NORTHGATE_ASSIST_TYPES_H

#include "Define.h"
#include "ObjectGuid.h"
#include <array>
#include <optional>
#include <string_view>
#include <vector>

namespace NorthgateAssist
{
    constexpr uint32 CREATURE_ENTRY_BASE = 950000;

    enum class AssistRole : uint8
    {
        Tank      = 0,
        Healer    = 1,
        MeleeDps  = 2,
        RangedDps = 3
    };

    enum class AssistMode : uint8
    {
        Slave   = 0, // Open world / questing: never pull first, assist only when owner engages
        Dungeon = 1, // 5-man tactical play: strict tank aggro, interrupts, dispel, avoidance
        Raid    = 2, // 10/20-man tactical play: tank swap / off-tank adds, coordinated healing
        Passive = 3  // Stop attacking and follow owner
    };

    enum class AssistSpec : uint8
    {
        WarriorProtection  = 0,
        PriestHoly         = 1,
        WarriorFury        = 2,
        MageFrost          = 3,
        HunterBeastMastery = 4
    };

    enum class AssistSpellKind : uint8
    {
        DamageSingle,
        DamageAoe,
        Taunt,
        Interrupt,
        Defensive,
        HealDirect,
        HealEmergency,
        HealHot,
        HealAoe,
        Dispel,
        Resurrect,
        Buff
    };

    struct AssistSpellDef
    {
        uint32 spellId        = 0;
        AssistSpellKind kind  = AssistSpellKind::DamageSingle;
        uint32 cooldownMs     = 0;
        float minRange        = 0.0f;
        float maxRange        = 5.0f;
        float hpThresholdPct  = 100.0f; // Used for heals / defensives
        uint8 minTargets      = 1;      // Used for AoE
        float powerMultiplier = 1.0f;   // Fallback scaling multiplier if direct spell effect is low
    };

    struct AssistSpecProfile
    {
        AssistSpec spec;
        AssistRole role;
        uint32 creatureEntry;
        char const* shortName;
        char const* displayName;
        float preferredRange;
        float healthMultiplier;
        std::vector<AssistSpellDef> spells;
    };

    struct AssistConfig
    {
        bool enabled             = true;
        float damageScale        = 0.85f;
        float healScale          = 0.95f;
        float healthScale        = 1.00f;
        uint32 maxWorldBots      = 4;
        uint32 maxDungeonBots    = 4;
        uint32 maxRaidBots       = 19;
        uint32 reactionMs        = 200;
        uint32 gcdMs             = 1500;
    };

    AssistSpecProfile const& GetSpecProfile(AssistSpec spec);
    std::optional<AssistSpec> ParseSpecOrRole(std::string_view token);
    char const* RoleToString(AssistRole role);
    char const* ModeToString(AssistMode mode);
    char const* SpecToString(AssistSpec spec);
}

#endif // NORTHGATE_ASSIST_TYPES_H
