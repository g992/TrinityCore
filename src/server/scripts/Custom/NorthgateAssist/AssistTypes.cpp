/*
 * NorthgateAssist - Spec profiles & string helpers
 */

#include "AssistTypes.h"
#include <algorithm>
#include <cctype>
#include <string>

namespace NorthgateAssist
{
    namespace
    {
        std::vector<AssistSpecProfile> const& GetAllProfiles()
        {
            static std::vector<AssistSpecProfile> const profiles =
            {
                // 0: Protection Warrior (Tank)
                {
                    AssistSpec::WarriorProtection,
                    AssistRole::Tank,
                    CREATURE_ENTRY_BASE + 0,
                    "prot",
                    "Воин Защита (Танк)",
                    3.0f,
                    1.65f,
                    {
                        { 355,    AssistSpellKind::Taunt,        8000,  0.0f, 30.0f, 100.0f, 1, 1.0f }, // Taunt
                        { 6552,   AssistSpellKind::Interrupt,   15000,  0.0f,  5.0f, 100.0f, 1, 1.0f }, // Pummel
                        { 871,    AssistSpellKind::Defensive,   60000,  0.0f,  0.0f,  35.0f, 1, 1.0f }, // Shield Wall
                        { 2565,   AssistSpellKind::Defensive,   12000,  0.0f,  0.0f,  75.0f, 1, 1.0f }, // Shield Block
                        { 6343,   AssistSpellKind::DamageAoe,    6000,  0.0f,  8.0f, 100.0f, 2, 0.85f }, // Thunder Clap
                        { 23922,  AssistSpellKind::DamageSingle, 4500,  0.0f,  5.0f, 100.0f, 1, 1.15f }, // Shield Slam
                        { 6572,   AssistSpellKind::DamageAoe,    3000,  0.0f,  5.0f, 100.0f, 2, 0.90f }, // Revenge
                        { 20243,  AssistSpellKind::DamageSingle, 1500,  0.0f,  5.0f, 100.0f, 1, 0.75f }, // Devastate
                    }
                },
                // 1: Holy Priest (Healer)
                {
                    AssistSpec::PriestHoly,
                    AssistRole::Healer,
                    CREATURE_ENTRY_BASE + 1,
                    "holy",
                    "Жрец Свет (Хил)",
                    25.0f,
                    0.95f,
                    {
                        { 2050,   AssistSpellKind::HealEmergency, 15000, 0.0f, 40.0f, 40.0f, 1, 2.20f }, // Holy Word: Serenity
                        { 527,    AssistSpellKind::Dispel,         8000, 0.0f, 40.0f, 100.0f, 1, 1.0f }, // Purify
                        { 34861,  AssistSpellKind::HealAoe,       18000, 0.0f, 40.0f, 75.0f, 3, 1.35f }, // Holy Word: Sanctify
                        { 596,    AssistSpellKind::HealAoe,        6000, 0.0f, 40.0f, 80.0f, 3, 1.05f }, // Prayer of Healing
                        { 139,    AssistSpellKind::HealHot,        6000, 0.0f, 40.0f, 95.0f, 1, 0.70f }, // Renew
                        { 2061,   AssistSpellKind::HealDirect,     1500, 0.0f, 40.0f, 70.0f, 1, 1.25f }, // Flash Heal
                        { 2060,   AssistSpellKind::HealDirect,     2000, 0.0f, 40.0f, 88.0f, 1, 1.15f }, // Heal
                        { 2006,   AssistSpellKind::Resurrect,     10000, 0.0f, 40.0f,  0.0f, 1, 1.0f }, // Resurrection
                        { 21562,  AssistSpellKind::Buff,          60000, 0.0f, 40.0f, 100.0f, 1, 1.0f }, // Power Word: Fortitude
                        { 585,    AssistSpellKind::DamageSingle,   2000, 0.0f, 30.0f, 100.0f, 1, 0.55f }, // Smite
                    }
                },
                // 2: Fury Warrior (Melee DPS)
                {
                    AssistSpec::WarriorFury,
                    AssistRole::MeleeDps,
                    CREATURE_ENTRY_BASE + 2,
                    "fury",
                    "Воин Неистовство (Мили-ДД)",
                    3.5f,
                    1.10f,
                    {
                        { 6552,   AssistSpellKind::Interrupt,    15000, 0.0f,  5.0f, 100.0f, 1, 1.0f }, // Pummel
                        { 184364, AssistSpellKind::Defensive,    60000, 0.0f,  0.0f,  40.0f, 1, 1.0f }, // Enraged Regeneration
                        { 190411, AssistSpellKind::DamageAoe,     4500, 0.0f,  8.0f, 100.0f, 3, 1.10f }, // Whirlwind
                        { 184367, AssistSpellKind::DamageSingle,  6000, 0.0f,  5.0f, 100.0f, 1, 1.50f }, // Rampage
                        { 23881,  AssistSpellKind::DamageSingle,  4500, 0.0f,  5.0f, 100.0f, 1, 1.15f }, // Bloodthirst
                        { 85288,  AssistSpellKind::DamageSingle,  3000, 0.0f,  5.0f, 100.0f, 1, 1.10f }, // Raging Blow
                        { 5308,   AssistSpellKind::DamageSingle,  4500, 0.0f,  5.0f,  20.0f, 1, 1.65f }, // Execute
                    }
                },
                // 3: Frost Mage (Ranged DPS)
                {
                    AssistSpec::MageFrost,
                    AssistRole::RangedDps,
                    CREATURE_ENTRY_BASE + 3,
                    "frost",
                    "Маг Лёд (РДД)",
                    26.0f,
                    0.90f,
                    {
                        { 2139,   AssistSpellKind::Interrupt,    24000, 0.0f, 40.0f, 100.0f, 1, 1.0f }, // Counterspell
                        { 11426,  AssistSpellKind::Defensive,    25000, 0.0f,  0.0f,  60.0f, 1, 1.0f }, // Ice Barrier
                        { 190356, AssistSpellKind::DamageAoe,     8000, 0.0f, 35.0f, 100.0f, 3, 1.15f }, // Blizzard
                        { 84714,  AssistSpellKind::DamageAoe,    20000, 0.0f, 35.0f, 100.0f, 2, 1.35f }, // Frozen Orb
                        { 44614,  AssistSpellKind::DamageSingle,  6000, 0.0f, 40.0f, 100.0f, 1, 1.45f }, // Flurry
                        { 30455,  AssistSpellKind::DamageSingle,  3000, 0.0f, 40.0f, 100.0f, 1, 1.15f }, // Ice Lance
                        { 116,    AssistSpellKind::DamageSingle,  2000, 0.0f, 40.0f, 100.0f, 1, 1.05f }, // Frostbolt
                        { 1459,   AssistSpellKind::Buff,         60000, 0.0f, 40.0f, 100.0f, 1, 1.0f }, // Arcane Intellect
                    }
                },
                // 4: Beast Mastery Hunter (Ranged DPS)
                {
                    AssistSpec::HunterBeastMastery,
                    AssistRole::RangedDps,
                    CREATURE_ENTRY_BASE + 4,
                    "bm",
                    "Охотник БМ (РДД)",
                    28.0f,
                    1.00f,
                    {
                        { 147362, AssistSpellKind::Interrupt,    24000, 0.0f, 40.0f, 100.0f, 1, 1.0f }, // Counter Shot
                        { 109304, AssistSpellKind::Defensive,    45000, 0.0f,  0.0f,  45.0f, 1, 1.0f }, // Exhilaration
                        { 2643,   AssistSpellKind::DamageAoe,     4500, 0.0f, 40.0f, 100.0f, 3, 1.10f }, // Multi-Shot
                        { 34026,  AssistSpellKind::DamageSingle,  6000, 0.0f, 40.0f, 100.0f, 1, 1.40f }, // Kill Command
                        { 217200, AssistSpellKind::DamageSingle,  8000, 0.0f, 40.0f, 100.0f, 1, 1.25f }, // Barbed Shot
                        { 193455, AssistSpellKind::DamageSingle,  1800, 0.0f, 40.0f, 100.0f, 1, 1.05f }, // Cobra Shot
                    }
                }
            };
            return profiles;
        }
    }

    AssistSpecProfile const& GetSpecProfile(AssistSpec spec)
    {
        auto const& profiles = GetAllProfiles();
        size_t idx = static_cast<size_t>(spec);
        if (idx < profiles.size())
            return profiles[idx];
        return profiles[0];
    }

    std::optional<AssistSpec> ParseSpecOrRole(std::string_view token)
    {
        std::string lower(token);
        std::transform(lower.begin(), lower.end(), lower.begin(),
            [](unsigned char c) { return static_cast<char>(std::tolower(c)); });

        if (lower == "tank" || lower == "prot" || lower == "warrior_prot" || lower == "t")
            return AssistSpec::WarriorProtection;
        if (lower == "heal" || lower == "healer" || lower == "holy" || lower == "priest" || lower == "h")
            return AssistSpec::PriestHoly;
        if (lower == "melee" || lower == "fury" || lower == "mdps" || lower == "war")
            return AssistSpec::WarriorFury;
        if (lower == "ranged" || lower == "rdps" || lower == "mage" || lower == "frost" || lower == "dps")
            return AssistSpec::MageFrost;
        if (lower == "hunter" || lower == "bm")
            return AssistSpec::HunterBeastMastery;

        return std::nullopt;
    }

    char const* RoleToString(AssistRole role)
    {
        switch (role)
        {
            case AssistRole::Tank:      return "Tank";
            case AssistRole::Healer:    return "Healer";
            case AssistRole::MeleeDps:  return "MeleeDPS";
            case AssistRole::RangedDps: return "RangedDPS";
            default:                    return "Unknown";
        }
    }

    char const* ModeToString(AssistMode mode)
    {
        switch (mode)
        {
            case AssistMode::Slave:   return "Slave (Квесты/Мир)";
            case AssistMode::Dungeon: return "Dungeon (Подземелье)";
            case AssistMode::Raid:    return "Raid (Рейд)";
            case AssistMode::Passive: return "Passive (Пассив)";
            default:                  return "Unknown";
        }
    }

    char const* SpecToString(AssistSpec spec)
    {
        return GetSpecProfile(spec).displayName;
    }
}
