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
        std::vector<AssistSpecProfile> const& BuildProfiles()
        {
            // Spell row: spellId, kind, cooldownMs, minRange, maxRange, hpThresholdPct, minTargets, powerMultiplier[, opener]
            // Rows of the same kind are tried top to bottom = rotation priority.
            // powerMultiplier is relative to an "average GCD ability" (1.0); real amounts come from AssistBotAI scaling.
            using K = AssistSpellKind;
            static std::vector<AssistSpecProfile> const profiles =
            {
                // 0: Protection Warrior (Tank)
                {
                    AssistSpec::WarriorProtection, AssistRole::Tank, CREATURE_ENTRY_BASE + 0,
                    "prot", "Воин Защита (Танк)",
                    3.0f, 1.35f, 1 /*CLASS_WARRIOR*/, 0, 0.0f,
                    {
                        { 100,    K::GapCloser,     20000, 8.0f, 25.0f, 100.0f, 1, 1.0f }, // Charge
                        { 57755,  K::GapCloser,      6000, 8.0f, 30.0f, 100.0f, 1, 0.6f }, // Heroic Throw
                        { 355,    K::Taunt,          8000, 0.0f, 30.0f, 100.0f, 1, 1.0f }, // Taunt
                        { 6552,   K::Interrupt,     15000, 0.0f,  5.0f, 100.0f, 1, 1.0f }, // Pummel
                        { 12975,  K::Defensive,    180000, 0.0f,  0.0f,  30.0f, 1, 1.0f }, // Last Stand
                        { 871,    K::Defensive,    180000, 0.0f,  0.0f,  40.0f, 1, 1.0f }, // Shield Wall
                        { 190456, K::Defensive,     12000, 0.0f,  0.0f,  80.0f, 1, 1.0f }, // Ignore Pain
                        { 2565,   K::Defensive,     16000, 0.0f,  0.0f,  95.0f, 1, 1.0f }, // Shield Block
                        { 107574, K::Cooldown,      90000, 0.0f,  5.0f, 100.0f, 1, 1.0f }, // Avatar
                        { 1160,   K::Cooldown,      45000, 0.0f,  8.0f, 100.0f, 2, 1.0f }, // Demoralizing Shout (2+ enemies)
                        { 6343,   K::DamageAoe,      6000, 0.0f,  8.0f, 100.0f, 2, 0.85f }, // Thunder Clap
                        { 6572,   K::DamageAoe,      3000, 0.0f,  5.0f, 100.0f, 2, 0.90f }, // Revenge
                        { 23922,  K::DamageSingle,   9000, 0.0f,  5.0f, 100.0f, 1, 1.30f }, // Shield Slam
                        { 163201, K::DamageSingle,   6000, 0.0f,  5.0f,  20.0f, 1, 1.40f }, // Execute
                        { 6343,   K::DamageSingle,   6000, 0.0f,  8.0f, 100.0f, 1, 0.85f }, // Thunder Clap (single target too)
                        { 6572,   K::DamageSingle,   3000, 0.0f,  5.0f, 100.0f, 1, 0.90f }, // Revenge
                        { 20243,  K::DamageSingle,      0, 0.0f,  5.0f, 100.0f, 1, 0.75f }, // Devastate (filler)
                    }
                },
                // 1: Holy Priest (Healer)
                {
                    AssistSpec::PriestHoly, AssistRole::Healer, CREATURE_ENTRY_BASE + 1,
                    "holy", "Жрец Свет (Хил)",
                    25.0f, 0.85f, 5 /*CLASS_PRIEST*/, 0, 0.0f,
                    {
                        { 2050,   K::HealEmergency, 60000, 0.0f, 40.0f, 40.0f, 1, 2.20f }, // Holy Word: Serenity
                        { 19236,  K::Defensive,     90000, 0.0f,  0.0f, 35.0f, 1, 1.0f }, // Desperate Prayer
                        { 527,    K::Dispel,         8000, 0.0f, 40.0f, 100.0f, 1, 1.0f }, // Purify
                        { 34861,  K::HealAoe,       60000, 0.0f, 40.0f, 75.0f, 3, 1.35f }, // Holy Word: Sanctify
                        { 596,    K::HealAoe,        6000, 0.0f, 40.0f, 80.0f, 3, 0.90f }, // Prayer of Healing
                        { 139,    K::HealHot,        6000, 0.0f, 40.0f, 95.0f, 1, 0.60f }, // Renew
                        { 2061,   K::HealDirect,     1500, 0.0f, 40.0f, 70.0f, 1, 1.20f }, // Flash Heal
                        { 2060,   K::HealDirect,     2500, 0.0f, 40.0f, 88.0f, 1, 1.00f }, // Heal
                        { 2006,   K::Resurrect,     10000, 0.0f, 40.0f,  0.0f, 1, 1.0f }, // Resurrection
                        { 21562,  K::Buff,          60000, 0.0f, 40.0f, 100.0f, 1, 1.0f }, // Power Word: Fortitude
                        { 14914,  K::DamageSingle,  10000, 0.0f, 40.0f, 100.0f, 1, 1.10f }, // Holy Fire
                        { 585,    K::DamageSingle,      0, 0.0f, 30.0f, 100.0f, 1, 0.80f }, // Smite
                    }
                },
                // 2: Fury Warrior (Melee DPS)
                {
                    AssistSpec::WarriorFury, AssistRole::MeleeDps, CREATURE_ENTRY_BASE + 2,
                    "fury", "Воин Неистовство (Мили-ДД)",
                    3.5f, 0.95f, 1 /*CLASS_WARRIOR*/, 0, 0.0f,
                    {
                        { 100,    K::GapCloser,     20000, 8.0f, 25.0f, 100.0f, 1, 1.0f }, // Charge
                        { 6552,   K::Interrupt,     15000, 0.0f,  5.0f, 100.0f, 1, 1.0f }, // Pummel
                        { 184364, K::Defensive,    120000, 0.0f,  0.0f,  40.0f, 1, 1.0f }, // Enraged Regeneration
                        { 1719,   K::Cooldown,      90000, 0.0f,  5.0f, 100.0f, 1, 1.0f }, // Recklessness
                        { 190411, K::DamageAoe,      4500, 0.0f,  8.0f, 100.0f, 2, 0.90f }, // Whirlwind
                        { 184367, K::DamageSingle,   9000, 0.0f,  5.0f, 100.0f, 1, 1.40f }, // Rampage
                        { 5308,   K::DamageSingle,   6000, 0.0f,  5.0f,  20.0f, 1, 1.50f }, // Execute
                        { 23881,  K::DamageSingle,   4500, 0.0f,  5.0f, 100.0f, 1, 1.10f }, // Bloodthirst
                        { 85288,  K::DamageSingle,      0, 0.0f,  5.0f, 100.0f, 1, 0.90f }, // Raging Blow
                    }
                },
                // 3: Frost Mage (Ranged DPS)
                {
                    AssistSpec::MageFrost, AssistRole::RangedDps, CREATURE_ENTRY_BASE + 3,
                    "frost", "Маг Лёд (РДД)",
                    26.0f, 0.80f, 8 /*CLASS_MAGE*/, 0, 0.0f,
                    {
                        { 2139,   K::Interrupt,     24000, 0.0f, 40.0f, 100.0f, 1, 1.0f }, // Counterspell
                        { 45438,  K::Defensive,    240000, 0.0f,  0.0f,  20.0f, 1, 1.0f }, // Ice Block
                        { 11426,  K::Defensive,     25000, 0.0f,  0.0f,  70.0f, 1, 1.0f }, // Ice Barrier
                        { 12472,  K::Cooldown,     120000, 0.0f, 40.0f, 100.0f, 1, 1.0f }, // Icy Veins
                        { 190356, K::DamageAoe,      8000, 0.0f, 35.0f, 100.0f, 3, 1.00f }, // Blizzard
                        { 120,    K::DamageAoe,     12000, 0.0f, 12.0f, 100.0f, 3, 0.90f }, // Cone of Cold
                        { 44614,  K::DamageSingle,  20000, 0.0f, 40.0f, 100.0f, 1, 1.35f }, // Flurry
                        { 30455,  K::DamageSingle,   6000, 0.0f, 40.0f, 100.0f, 1, 1.05f }, // Ice Lance
                        { 116,    K::DamageSingle,      0, 0.0f, 40.0f, 100.0f, 1, 1.10f }, // Frostbolt (cast)
                        { 1459,   K::Buff,          60000, 0.0f, 40.0f, 100.0f, 1, 1.0f }, // Arcane Intellect
                    }
                },
                // 4: Beast Mastery Hunter (Ranged DPS)
                {
                    AssistSpec::HunterBeastMastery, AssistRole::RangedDps, CREATURE_ENTRY_BASE + 4,
                    "bm", "Охотник Повелитель зверей (РДД)",
                    28.0f, 0.85f, 3 /*CLASS_HUNTER*/, 0, 0.0f,
                    {
                        { 147362, K::Interrupt,     24000, 0.0f, 40.0f, 100.0f, 1, 1.0f }, // Counter Shot
                        { 109304, K::Defensive,    120000, 0.0f,  0.0f,  45.0f, 1, 1.0f }, // Exhilaration
                        { 19574,  K::Cooldown,      90000, 0.0f, 40.0f, 100.0f, 1, 1.0f }, // Bestial Wrath
                        { 2643,   K::DamageAoe,      4500, 0.0f, 40.0f, 100.0f, 3, 0.90f }, // Multi-Shot
                        { 53351,  K::DamageSingle,  10000, 0.0f, 40.0f,  20.0f, 1, 1.50f }, // Kill Shot
                        { 217200, K::DamageSingle,  12000, 0.0f, 40.0f, 100.0f, 1, 1.15f }, // Barbed Shot
                        { 193455, K::DamageSingle,      0, 0.0f, 40.0f, 100.0f, 1, 1.00f }, // Cobra Shot
                    }
                },
                // 5: Discipline Priest (Healer that heals by dealing damage - Atonement)
                {
                    AssistSpec::PriestDiscipline, AssistRole::Healer, CREATURE_ENTRY_BASE + 5,
                    "disc", "Жрец Послушание (Хил-ДД)",
                    25.0f, 0.85f, 5 /*CLASS_PRIEST*/, 0, 0.45f,
                    {
                        { 17,     K::HealEmergency,  7500, 0.0f, 40.0f, 50.0f, 1, 1.60f }, // Power Word: Shield
                        { 19236,  K::Defensive,     90000, 0.0f,  0.0f, 35.0f, 1, 1.0f }, // Desperate Prayer
                        { 527,    K::Dispel,         8000, 0.0f, 40.0f, 100.0f, 1, 1.0f }, // Purify
                        { 194509, K::HealAoe,       20000, 0.0f, 40.0f, 75.0f, 3, 0.90f }, // Power Word: Radiance
                        { 2061,   K::HealDirect,     1500, 0.0f, 40.0f, 60.0f, 1, 1.10f }, // Flash Heal
                        { 2006,   K::Resurrect,     10000, 0.0f, 40.0f,  0.0f, 1, 1.0f }, // Resurrection
                        { 21562,  K::Buff,          60000, 0.0f, 40.0f, 100.0f, 1, 1.0f }, // Power Word: Fortitude
                        { 589,    K::DamageSingle,  14000, 0.0f, 40.0f, 100.0f, 1, 0.70f }, // Shadow Word: Pain
                        { 47540,  K::DamageSingle,   9000, 0.0f, 40.0f, 100.0f, 1, 1.40f }, // Penance (channel)
                        { 8092,   K::DamageSingle,   9000, 0.0f, 40.0f, 100.0f, 1, 1.20f }, // Mind Blast
                        { 585,    K::DamageSingle,      0, 0.0f, 30.0f, 100.0f, 1, 0.90f }, // Smite
                    }
                },
                // 6: Subtlety Rogue (Melee DPS, stealth companion)
                {
                    AssistSpec::RogueSubtlety, AssistRole::MeleeDps, CREATURE_ENTRY_BASE + 6,
                    "rogue", "Разбойник Скрытность (Мили-ДД)",
                    3.0f, 0.90f, 4 /*CLASS_ROGUE*/, 1784 /*Stealth*/, 0.0f,
                    {
                        { 36554,  K::GapCloser,     30000, 8.0f, 25.0f, 100.0f, 1, 1.0f }, // Shadowstep
                        { 1766,   K::Interrupt,     15000, 0.0f,  5.0f, 100.0f, 1, 1.0f }, // Kick
                        { 185311, K::Defensive,     30000, 0.0f,  0.0f,  50.0f, 1, 1.0f }, // Crimson Vial
                        { 121471, K::Cooldown,      90000, 0.0f,  5.0f, 100.0f, 1, 1.0f }, // Shadow Blades
                        { 185438, K::DamageSingle,      0, 0.0f,  5.0f, 100.0f, 1, 2.20f, true }, // Shadowstrike (opener)
                        { 197835, K::DamageAoe,      3000, 0.0f,  8.0f, 100.0f, 3, 0.85f }, // Shuriken Storm
                        { 196819, K::DamageSingle,   7500, 0.0f,  5.0f, 100.0f, 1, 1.50f }, // Eviscerate
                        { 53,     K::DamageSingle,      0, 0.0f,  5.0f, 100.0f, 1, 0.90f }, // Backstab
                    }
                },
                // 7: Feral Druid (Melee DPS, stealth companion in cat form)
                {
                    AssistSpec::DruidFeral, AssistRole::MeleeDps, CREATURE_ENTRY_BASE + 7,
                    "feral", "Друид Сила зверя (Мили-ДД)",
                    3.0f, 0.90f, 11 /*CLASS_DRUID*/, 5215 /*Prowl*/, 0.0f,
                    {
                        { 106839, K::Interrupt,     15000, 0.0f,  5.0f, 100.0f, 1, 1.0f }, // Skull Bash
                        { 61336,  K::Defensive,    120000, 0.0f,  0.0f,  40.0f, 1, 1.0f }, // Survival Instincts
                        { 5217,   K::Cooldown,      30000, 0.0f,  5.0f, 100.0f, 1, 1.0f }, // Tiger's Fury
                        { 1822,   K::DamageSingle,      0, 0.0f,  5.0f, 100.0f, 1, 2.00f, true }, // Rake (from Prowl)
                        { 106830, K::DamageAoe,      6000, 0.0f,  8.0f, 100.0f, 2, 0.85f }, // Thrash
                        { 106785, K::DamageAoe,      3000, 0.0f,  8.0f, 100.0f, 3, 0.80f }, // Swipe
                        { 1822,   K::DamageSingle,  12000, 0.0f,  5.0f, 100.0f, 1, 0.80f }, // Rake (bleed upkeep)
                        { 22568,  K::DamageSingle,   7500, 0.0f,  5.0f, 100.0f, 1, 1.50f }, // Ferocious Bite
                        { 5221,   K::DamageSingle,      0, 0.0f,  5.0f, 100.0f, 1, 0.90f }, // Shred
                    }
                },
            };
            return profiles;
        }
    }

    std::vector<AssistSpecProfile> const& GetAllSpecProfiles()
    {
        return BuildProfiles();
    }

    AssistSpecProfile const& GetSpecProfile(AssistSpec spec)
    {
        auto const& profiles = BuildProfiles();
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

        // Exact short names first (prot, holy, fury, frost, bm, disc, rogue, feral)
        for (AssistSpecProfile const& profile : BuildProfiles())
            if (lower == profile.shortName)
                return profile.spec;

        if (lower == "tank" || lower == "warrior_prot" || lower == "t")
            return AssistSpec::WarriorProtection;
        if (lower == "heal" || lower == "healer" || lower == "h")
            return AssistSpec::PriestHoly;
        if (lower == "discipline" || lower == "atonement" || lower == "priest")
            return AssistSpec::PriestDiscipline;
        if (lower == "melee" || lower == "mdps" || lower == "war" || lower == "warrior")
            return AssistSpec::WarriorFury;
        if (lower == "ranged" || lower == "rdps" || lower == "mage" || lower == "dps")
            return AssistSpec::MageFrost;
        if (lower == "hunter")
            return AssistSpec::HunterBeastMastery;
        if (lower == "sub" || lower == "subtlety" || lower == "stealth")
            return AssistSpec::RogueSubtlety;
        if (lower == "druid" || lower == "cat")
            return AssistSpec::DruidFeral;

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
