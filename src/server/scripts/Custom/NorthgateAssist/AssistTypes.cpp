/*
 * NorthgateAssist - Spec profiles & string helpers
 */

#include "AssistTypes.h"
#include "AssistSummons.h"
#include "DatabaseEnv.h"
#include "CreatureData.h"
#include "DB2Stores.h"
#include "ObjectMgr.h"
#include "World.h"
#include "Log.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include <algorithm>
#include <array>
#include <atomic>
#include <cctype>
#include <charconv>
#include <cmath>
#include <string>

namespace NorthgateAssist
{
    namespace
    {
        using RotationLists = std::array<std::vector<AssistSpellDef>, static_cast<size_t>(AssistSpec::Count)>;
        // Map updates can keep using a snapshot while a reload replaces the active rows.
        std::atomic<std::shared_ptr<RotationLists const>> Rotations;

        struct PassiveProfile
        {
            AssistPassiveModifiers modifiers;
            uint8 rampStart = 0;
            uint8 rampEnd = 0;
        };

        using PassiveProfiles = std::array<PassiveProfile, static_cast<size_t>(AssistSpec::Count)>;
        std::atomic<std::shared_ptr<PassiveProfiles const>> Passives;

        std::optional<AssistSpellKind> ParseSpellKind(std::string_view token)
        {
            using K = AssistSpellKind;
            constexpr std::pair<std::string_view, K> kinds[] =
            {
                { "DamageSingle", K::DamageSingle }, { "DamageAoe", K::DamageAoe },
                { "Taunt", K::Taunt }, { "Interrupt", K::Interrupt }, { "Defensive", K::Defensive },
                { "HealDirect", K::HealDirect }, { "HealEmergency", K::HealEmergency },
                { "HealHot", K::HealHot }, { "HealAoe", K::HealAoe }, { "Dispel", K::Dispel },
                { "Resurrect", K::Resurrect }, { "Buff", K::Buff },
                { "Cooldown", K::Cooldown }, { "GapCloser", K::GapCloser }
            };
            for (auto const& [name, kind] : kinds)
                if (token == name)
                    return kind;
            return std::nullopt;
        }

        std::string_view Trim(std::string_view value)
        {
            size_t start = value.find_first_not_of(" \t\r\n");
            if (start == std::string_view::npos)
                return {};
            return value.substr(start, value.find_last_not_of(" \t\r\n") - start + 1);
        }

        std::optional<AssistCondition> ParseCondition(std::string_view token)
        {
            using C = AssistConditionKind;
            if (token == "stealthed")
                return AssistCondition{ C::Stealthed };
            if (token == "in_melee")
                return AssistCondition{ C::InMelee };
            if (token == "rime")
                return AssistCondition{ C::Rime };
            if (token == "tanking")
                return AssistCondition{ C::Tanking };

            constexpr std::pair<std::string_view, C> prefixes[] =
            {
                { "target_hp<", C::TargetHp }, { "self_hp<", C::SelfHp }, { "owner_hp<", C::OwnerHp },
                { "enemies>=", C::Enemies }, { "target_missing_aura=", C::TargetMissingAura },
                { "self_missing_aura=", C::SelfMissingAura }, { "self_has_aura=", C::SelfHasAura }, { "target_refresh_aura=", C::TargetAuraRefresh },
                { "self_aura_under_three=", C::SelfAuraStacksBelow }
            };
            for (auto const& [prefix, kind] : prefixes)
            {
                if (!token.starts_with(prefix))
                    continue;

                std::string_view number = token.substr(prefix.size());
                bool hp = kind == C::TargetHp || kind == C::SelfHp || kind == C::OwnerHp;
                bool inclusive = hp && number.starts_with('=');
                if (inclusive)
                    number.remove_prefix(1);
                number = Trim(number);
                if (number.empty())
                    return std::nullopt;

                uint32 value = 0;
                auto [end, error] = std::from_chars(number.data(), number.data() + number.size(), value);
                if (error != std::errc{} || end != number.data() + number.size())
                    return std::nullopt;
                if ((hp && value > 100) || ((kind == C::TargetMissingAura || kind == C::SelfMissingAura || kind == C::SelfHasAura || kind == C::TargetAuraRefresh || kind == C::SelfAuraStacksBelow) && !value))
                    return std::nullopt;
                return AssistCondition{ kind, value, inclusive };
            }
            return std::nullopt;
        }

        bool ParseConditions(std::string_view value, AssistSpellDef& def, std::string_view& invalidToken)
        {
            value = Trim(value);
            if (value.empty())
                return true;

            while (true)
            {
                size_t separator = value.find('&');
                std::string_view token = Trim(value.substr(0, separator));
                std::optional<AssistCondition> condition = ParseCondition(token);
                if (!condition)
                {
                    invalidToken = token;
                    return false;
                }
                def.conditions.push_back(*condition);
                if (separator == std::string_view::npos)
                    return true;
                value.remove_prefix(separator + 1);
            }
        }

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
                    ChrSpecialization::WarriorProtection, AssistPetPolicy::None, AssistFormPolicy::None,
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
                    },
                    {
                        { 1464, K::DamageSingle }
                    }
                },
                // 1: Holy Priest (Healer)
                {
                    AssistSpec::PriestHoly, AssistRole::Healer, CREATURE_ENTRY_BASE + 1,
                    "holy", "Жрец Свет (Хил)",
                    25.0f, 0.85f, 5 /*CLASS_PRIEST*/, 0, 0.0f,
                    ChrSpecialization::PriestHoly, AssistPetPolicy::None, AssistFormPolicy::None,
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
                    },
                    {
                        { 585, K::DamageSingle, 0, 0.0f, 30.0f },
                        { 2061, K::HealDirect, 1500, 0.0f, 40.0f, 85.0f, 1, 1.2f, false, 5, {}, 3 }
                    }
                },
                // 2: Fury Warrior (Melee DPS)
                {
                    AssistSpec::WarriorFury, AssistRole::MeleeDps, CREATURE_ENTRY_BASE + 2,
                    "fury", "Воин Неистовство (Мили-ДД)",
                    3.5f, 0.95f, 1 /*CLASS_WARRIOR*/, 0, 0.0f,
                    ChrSpecialization::WarriorFury, AssistPetPolicy::None, AssistFormPolicy::None,
                    {
                        { 100,    K::GapCloser,     20000, 8.0f, 25.0f, 100.0f, 1, 1.0f }, // Charge
                        { 6552,   K::Interrupt,     15000, 0.0f,  5.0f, 100.0f, 1, 1.0f }, // Pummel
                        { 184364, K::Defensive,    120000, 0.0f,  0.0f,  40.0f, 1, 1.0f }, // Enraged Regeneration
                        { 1719,   K::Cooldown,      90000, 0.0f,  5.0f, 100.0f, 1, 1.0f }, // Recklessness
                        { 190411, K::DamageAoe,      4500, 0.0f,  8.0f, 100.0f, 3, 0.90f }, // Whirlwind
                        { 184367, K::DamageSingle,   9000, 0.0f,  5.0f, 100.0f, 1, 1.40f }, // Rampage
                        { 5308,   K::DamageSingle,   6000, 0.0f,  5.0f,  20.0f, 1, 1.50f }, // Execute
                        { 23881,  K::DamageSingle,   4500, 0.0f,  5.0f, 100.0f, 1, 1.10f }, // Bloodthirst
                        { 85288,  K::DamageSingle,      0, 0.0f,  5.0f, 100.0f, 1, 0.90f }, // Raging Blow
                    },
                    {
                        { 1464, K::DamageSingle }
                    }
                },
                // 3: Frost Mage (Ranged DPS)
                {
                    AssistSpec::MageFrost, AssistRole::RangedDps, CREATURE_ENTRY_BASE + 3,
                    "frost", "Маг Лёд (РДД)",
                    26.0f, 0.80f, 8 /*CLASS_MAGE*/, 0, 0.0f,
                    ChrSpecialization::MageFrost, AssistPetPolicy::Fixed, AssistFormPolicy::None,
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
                    },
                    {
                        { 116, K::DamageSingle, 0, 0.0f, 40.0f }
                    },
                    false, 78116, 55, 0.13f, 0, 31687
                },
                // 4: Beast Mastery Hunter (Ranged DPS)
                {
                    AssistSpec::HunterBeastMastery, AssistRole::RangedDps, CREATURE_ENTRY_BASE + 4,
                    "bm", "Охотник Повелитель зверей (РДД)",
                    28.0f, 0.85f, 3 /*CLASS_HUNTER*/, 0, 0.0f,
                    ChrSpecialization::HunterBeastMastery, AssistPetPolicy::ZoneBeast, AssistFormPolicy::None,
                    {
                        { 147362, K::Interrupt,     24000, 0.0f, 40.0f, 100.0f, 1, 1.0f }, // Counter Shot
                        { 109304, K::Defensive,    120000, 0.0f,  0.0f,  45.0f, 1, 1.0f }, // Exhilaration
                        { 19574,  K::Cooldown,      90000, 0.0f, 40.0f, 100.0f, 1, 1.0f }, // Bestial Wrath
                        { 2643,   K::DamageAoe,      4500, 0.0f, 40.0f, 100.0f, 3, 0.90f }, // Multi-Shot
                        { 53351,  K::DamageSingle,  10000, 0.0f, 40.0f,  20.0f, 1, 1.50f }, // Kill Shot
                        { 217200, K::DamageSingle,  12000, 0.0f, 40.0f, 100.0f, 1, 1.15f }, // Barbed Shot
                        { 34026,  K::DamageSingle,   6000, 0.0f, 35.0f }, // Kill Command
                        { 193455, K::DamageSingle,      0, 0.0f, 40.0f, 100.0f, 1, 1.00f }, // Cobra Shot
                    },
                    {
                        { 56641, K::DamageSingle, 0, 0.0f, 40.0f }
                    },
                    false, 0, 1, 0.27f, 55
                },
                // 5: Discipline Priest (Healer that heals by dealing damage - Atonement)
                {
                    AssistSpec::PriestDiscipline, AssistRole::Healer, CREATURE_ENTRY_BASE + 5,
                    "disc", "Жрец Послушание (Хил-ДД)",
                    25.0f, 0.85f, 5 /*CLASS_PRIEST*/, 0, 0.45f,
                    ChrSpecialization::PriestDiscipline, AssistPetPolicy::None, AssistFormPolicy::None,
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
                    },
                    {
                        { 585, K::DamageSingle, 0, 0.0f, 30.0f },
                        { 2061, K::HealDirect, 1500, 0.0f, 40.0f, 60.0f, 1, 1.1f, false, 5, {}, 3 }
                    }
                },
                // 6: Subtlety Rogue (Melee DPS, stealth companion)
                {
                    AssistSpec::RogueSubtlety, AssistRole::MeleeDps, CREATURE_ENTRY_BASE + 6,
                    "rogue", "Разбойник Скрытность (Мили-ДД)",
                    3.0f, 0.90f, 4 /*CLASS_ROGUE*/, 1784 /*Stealth*/, 0.0f,
                    ChrSpecialization::RogueSubtely, AssistPetPolicy::None, AssistFormPolicy::None,
                    {
                        { 36554,  K::GapCloser,     30000, 8.0f, 25.0f, 100.0f, 1, 1.0f }, // Shadowstep
                        { 1766,   K::Interrupt,     15000, 0.0f,  5.0f, 100.0f, 1, 1.0f }, // Kick
                        { 185311, K::Defensive,     30000, 0.0f,  0.0f,  50.0f, 1, 1.0f }, // Crimson Vial
                        { 121471, K::Cooldown,      90000, 0.0f,  5.0f, 100.0f, 1, 1.0f }, // Shadow Blades
                        { 185438, K::DamageSingle,      0, 0.0f,  5.0f, 100.0f, 1, 2.20f, true }, // Shadowstrike (opener)
                        { 197835, K::DamageAoe,      3000, 0.0f,  8.0f, 100.0f, 3, 0.85f }, // Shuriken Storm
                        { 196819, K::DamageSingle,   7500, 0.0f,  5.0f, 100.0f, 1, 1.50f }, // Eviscerate
                        { 53,     K::DamageSingle,      0, 0.0f,  5.0f, 100.0f, 1, 0.90f }, // Backstab
                    },
                    {
                        { 1752, K::DamageSingle }
                    }
                },
                // 7: Feral Druid (Melee DPS, stealth companion in cat form)
                {
                    AssistSpec::DruidFeral, AssistRole::MeleeDps, CREATURE_ENTRY_BASE + 7,
                    "feral", "Друид Сила зверя (Мили-ДД)",
                    3.0f, 0.90f, 11 /*CLASS_DRUID*/, 5215 /*Prowl*/, 0.0f,
                    ChrSpecialization::DruidFeral, AssistPetPolicy::None, AssistFormPolicy::Cat,
                    {
                        { 106839, K::Interrupt,     15000, 0.0f,  5.0f, 100.0f, 1, 1.0f }, // Skull Bash
                        { 61336,  K::Defensive,    120000, 0.0f,  0.0f,  40.0f, 1, 1.0f }, // Survival Instincts
                        { 5217,   K::Cooldown,      30000, 0.0f,  5.0f, 100.0f, 1, 1.0f }, // Tiger's Fury
                        { 1822,   K::DamageSingle,      0, 0.0f,  5.0f, 100.0f, 1, 2.00f, true }, // Rake (from Prowl)
                        { 106830, K::DamageAoe,      6000, 0.0f,  8.0f, 100.0f, 3, 0.85f }, // Thrash
                        { 106785, K::DamageAoe,      3000, 0.0f,  8.0f, 100.0f, 3, 0.80f }, // Swipe
                        { 1822,   K::DamageSingle,  12000, 0.0f,  5.0f, 100.0f, 1, 0.80f }, // Rake (bleed upkeep)
                        { 22568,  K::DamageSingle,   7500, 0.0f,  5.0f, 100.0f, 1, 1.50f }, // Ferocious Bite
                        { 5221,   K::DamageSingle,      0, 0.0f,  5.0f, 100.0f, 1, 0.90f }, // Shred
                    },
                    {
                        { 5221, K::DamageSingle, 0, 0.0f, 5.0f, 100.0f, 1, 0.9f, false, 5, {}, 5 }
                    },
                    true
                },
                {
                    AssistSpec::WarriorArms, AssistRole::MeleeDps, CREATURE_ENTRY_BASE + 8,
                    "arms", "Воин Оружие (Мили-ДД)",
                    3.5f, 0.95f, 1, 0, 0.0f,
                    ChrSpecialization::WarriorArms, AssistPetPolicy::None, AssistFormPolicy::None,
                    {
                        { 100, K::GapCloser, 20000, 8.0f, 25.0f, 100.0f, 1, 0.75f }, // Charge
                        { 6552, K::Interrupt, 15000, 0.0f, 5.0f, 100.0f, 1, 1.00f }, // Pummel
                        { 118038, K::Defensive, 120000, 0.0f, 0.0f, 100.0f, 1, 1.00f }, // Die by the Sword
                        { 167105, K::DamageSingle, 45000, 0.0f, 5.0f, 100.0f, 1, 1.20f }, // Colossus Smash
                        { 163201, K::DamageSingle, 0, 0.0f, 5.0f, 100.0f, 1, 1.50f }, // Execute
                        { 772, K::DamageSingle, 4000, 0.0f, 5.0f, 100.0f, 1, 0.65f }, // Rend
                        { 1680, K::DamageAoe, 5000, 0.0f, 8.0f, 100.0f, 1, 0.75f }, // Whirlwind
                        { 12294, K::DamageSingle, 6000, 0.0f, 5.0f, 100.0f, 1, 1.30f }, // Mortal Strike
                        { 7384, K::DamageSingle, 6000, 0.0f, 5.0f, 100.0f, 1, 1.10f }, // Overpower
                        { 1464, K::DamageSingle, 0, 0.0f, 5.0f, 100.0f, 1, 0.85f }, // Slam
                    },
                    { { 1464, K::DamageSingle, 0, 0.0f, 5.0f } },
                    true
                },
                {
                    AssistSpec::PaladinHoly, AssistRole::Healer, CREATURE_ENTRY_BASE + 9,
                    "pal_holy", "Паладин Свет (Хил)",
                    24.0f, 0.92f, 2, 0, 0.0f,
                    ChrSpecialization::PaladinHoly, AssistPetPolicy::None, AssistFormPolicy::None,
                    {
                        { 633, K::HealEmergency, 420000, 0.0f, 40.0f, 100.0f, 1, 2.40f }, // Lay on Hands
                        { 498, K::Defensive, 60000, 0.0f, 0.0f, 100.0f, 1, 1.00f }, // Divine Protection
                        { 4987, K::Dispel, 8000, 0.0f, 40.0f, 100.0f, 1, 1.00f }, // Cleanse
                        { 85222, K::HealAoe, 0, 0.0f, 15.0f, 100.0f, 1, 1.10f }, // Light of Dawn
                        { 85673, K::HealDirect, 0, 0.0f, 40.0f, 100.0f, 1, 1.55f }, // Word of Glory
                        { 20473, K::HealDirect, 7000, 0.0f, 40.0f, 100.0f, 1, 1.15f }, // Holy Shock
                        { 82326, K::HealDirect, 0, 0.0f, 40.0f, 100.0f, 1, 1.20f }, // Holy Light
                        { 19750, K::HealDirect, 0, 0.0f, 40.0f, 100.0f, 1, 0.90f }, // Flash of Light
                        { 7328, K::Resurrect, 10000, 0.0f, 40.0f, 100.0f, 1, 1.00f }, // Redemption
                        { 53563, K::Buff, 3000, 0.0f, 40.0f, 100.0f, 1, 1.00f }, // Beacon of Light
                        { 20271, K::DamageSingle, 9000, 0.0f, 30.0f, 100.0f, 1, 0.85f }, // Judgment
                    },
                    { { 35395, K::DamageSingle, 0, 0.0f, 5.0f } },
                    true
                },
                {
                    AssistSpec::PaladinProtection, AssistRole::Tank, CREATURE_ENTRY_BASE + 10,
                    "pal_prot", "Паладин Защита (Танк)",
                    3.0f, 1.35f, 2, 0, 0.0f,
                    ChrSpecialization::PaladinProtection, AssistPetPolicy::None, AssistFormPolicy::None,
                    {
                        { 62124, K::Taunt, 8000, 0.0f, 30.0f, 100.0f, 1, 1.00f }, // Hand of Reckoning
                        { 96231, K::Interrupt, 15000, 0.0f, 5.0f, 100.0f, 1, 1.00f }, // Rebuke
                        { 86659, K::Defensive, 180000, 0.0f, 0.0f, 100.0f, 1, 1.00f }, // Guardian of Ancient Kings
                        { 85673, K::HealEmergency, 0, 0.0f, 0.0f, 100.0f, 1, 1.30f }, // Word of Glory on self
                        { 31884, K::Cooldown, 120000, 0.0f, 30.0f, 100.0f, 1, 1.00f }, // Avenging Wrath
                        { 53600, K::DamageAoe, 4500, 0.0f, 5.0f, 100.0f, 1, 1.20f }, // Shield of the Righteous
                        { 31935, K::DamageSingle, 15000, 0.0f, 30.0f, 100.0f, 1, 1.10f }, // Avenger’s Shield
                        { 26573, K::DamageAoe, 12000, 0.0f, 8.0f, 100.0f, 1, 0.65f }, // Consecration
                        { 20271, K::DamageSingle, 9000, 0.0f, 30.0f, 100.0f, 1, 1.05f }, // Judgment
                        { 53595, K::DamageSingle, 5000, 0.0f, 5.0f, 100.0f, 1, 0.95f }, // Hammer of the Righteous
                        { 35395, K::DamageSingle, 4500, 0.0f, 5.0f, 100.0f, 1, 0.80f }, // Crusader Strike
                    },
                    { { 35395, K::DamageSingle, 0, 0.0f, 5.0f } },
                    true
                },
                {
                    AssistSpec::PaladinRetribution, AssistRole::MeleeDps, CREATURE_ENTRY_BASE + 11,
                    "ret", "Паладин Воздаяние (Мили-ДД)",
                    3.5f, 1.00f, 2, 0, 0.0f,
                    ChrSpecialization::PaladinRetribution, AssistPetPolicy::None, AssistFormPolicy::None,
                    {
                        { 96231, K::Interrupt, 15000, 0.0f, 5.0f, 100.0f, 1, 1.00f }, // Rebuke
                        { 343527, K::DamageSingle, 60000, 0.0f, 30.0f, 100.0f, 1, 0.65f }, // Execution Sentence
                        { 255937, K::DamageAoe, 30000, 0.0f, 10.0f, 100.0f, 1, 1.30f }, // Wake of Ashes
                        { 53385, K::DamageAoe, 0, 0.0f, 8.0f, 100.0f, 1, 1.10f }, // Divine Storm
                        { 85256, K::DamageSingle, 0, 0.0f, 5.0f, 100.0f, 1, 1.40f }, // Templar’s Verdict
                        { 184575, K::DamageSingle, 10000, 0.0f, 20.0f, 100.0f, 1, 1.10f }, // Blade of Justice
                        { 20271, K::DamageSingle, 10000, 0.0f, 30.0f, 100.0f, 1, 1.05f }, // Judgment
                        { 35395, K::DamageSingle, 4500, 0.0f, 5.0f, 100.0f, 1, 0.90f }, // Crusader Strike
                    },
                    { { 35395, K::DamageSingle, 0, 0.0f, 5.0f } },
                    true
                },
                {
                    AssistSpec::MageArcane, AssistRole::RangedDps, CREATURE_ENTRY_BASE + 12,
                    "arcane", "Маг Тайная магия (РДД)",
                    26.0f, 0.80f, 8, 0, 0.0f,
                    ChrSpecialization::MageArcane, AssistPetPolicy::None, AssistFormPolicy::None,
                    {
                        { 2139, K::Interrupt, 24000, 0.0f, 40.0f, 100.0f, 1, 1.00f }, // Counterspell
                        { 235450, K::Defensive, 25000, 0.0f, 0.0f, 100.0f, 1, 1.00f }, // Prismatic Barrier
                        { 365350, K::DamageSingle, 90000, 0.0f, 40.0f, 100.0f, 1, 1.65f }, // Arcane Surge
                        { 321507, K::DamageSingle, 45000, 0.0f, 40.0f, 100.0f, 1, 0.75f }, // Touch of the Magi
                        { 1449, K::DamageAoe, 2500, 0.0f, 10.0f, 100.0f, 1, 0.75f }, // Arcane Explosion
                        { 44425, K::DamageAoe, 0, 0.0f, 40.0f, 100.0f, 1, 1.20f }, // Arcane Barrage on packs
                        { 44425, K::DamageSingle, 0, 0.0f, 40.0f, 100.0f, 1, 1.45f }, // Arcane Barrage
                        { 1284547, K::DamageSingle, 8000, 0.0f, 40.0f, 100.0f, 1, 1.20f }, // Arcane Missiles (native cast variant of 5143)
                        { 30451, K::DamageSingle, 0, 0.0f, 40.0f, 100.0f, 1, 1.10f }, // Arcane Blast
                        { 116, K::DamageSingle, 0, 0.0f, 40.0f, 100.0f, 1, 0.90f }, // Frostbolt before Arcane Blast
                    },
                    { { 116, K::DamageSingle, 0, 0.0f, 40.0f } },
                    true
                },
                {
                    AssistSpec::MageFire, AssistRole::RangedDps, CREATURE_ENTRY_BASE + 13,
                    "fire", "Маг Огонь (РДД)",
                    26.0f, 0.80f, 8, 0, 0.0f,
                    ChrSpecialization::MageFire, AssistPetPolicy::None, AssistFormPolicy::None,
                    {
                        { 2139, K::Interrupt, 24000, 0.0f, 40.0f, 100.0f, 1, 1.00f }, // Counterspell
                        { 235313, K::Defensive, 25000, 0.0f, 0.0f, 100.0f, 1, 1.00f }, // Blazing Barrier
                        { 190319, K::Cooldown, 90000, 0.0f, 40.0f, 100.0f, 1, 1.00f }, // Combustion
                        { 2120, K::DamageAoe, 0, 0.0f, 40.0f, 100.0f, 1, 0.90f }, // Flamestrike
                        { 11366, K::DamageSingle, 0, 0.0f, 40.0f, 100.0f, 1, 1.50f }, // Pyroblast
                        { 108853, K::DamageSingle, 9000, 0.0f, 40.0f, 100.0f, 1, 1.05f }, // Fire Blast
                        { 2948, K::DamageSingle, 0, 0.0f, 40.0f, 100.0f, 1, 1.15f }, // Scorch
                        { 133, K::DamageSingle, 0, 0.0f, 40.0f, 100.0f, 1, 1.10f }, // Fireball
                        { 116, K::DamageSingle, 0, 0.0f, 40.0f, 100.0f, 1, 0.90f }, // Frostbolt before Fireball
                    },
                    { { 116, K::DamageSingle, 0, 0.0f, 40.0f } },
                    true
                },
                {
                    AssistSpec::RogueAssassination, AssistRole::MeleeDps, CREATURE_ENTRY_BASE + 14,
                    "assass", "Разбойник Ликвидация (Мили-ДД)",
                    3.0f, 0.90f, 4, 1784, 0.0f,
                    ChrSpecialization::RogueAssassination, AssistPetPolicy::None, AssistFormPolicy::None,
                    {
                        { 1766, K::Interrupt, 15000, 0.0f, 5.0f, 100.0f, 1, 1.00f }, // Kick
                        { 185311, K::Defensive, 30000, 0.0f, 0.0f, 100.0f, 1, 1.00f }, // Crimson Vial
                        { 8676, K::DamageSingle, 0, 0.0f, 5.0f, 100.0f, 1, 1.25f, true }, // Ambush
                        { 360194, K::DamageSingle, 120000, 0.0f, 5.0f, 100.0f, 1, 0.75f }, // Deathmark
                        { 703, K::DamageSingle, 5000, 0.0f, 5.0f, 100.0f, 1, 0.60f }, // Garrote
                        { 1943, K::DamageSingle, 3000, 0.0f, 5.0f, 100.0f, 1, 0.70f }, // Rupture
                        { 32645, K::DamageSingle, 0, 0.0f, 5.0f, 100.0f, 1, 1.50f }, // Envenom
                        { 51723, K::DamageAoe, 0, 0.0f, 8.0f, 100.0f, 1, 0.75f }, // Fan of Knives
                        { 1329, K::DamageSingle, 0, 0.0f, 5.0f, 100.0f, 1, 1.05f }, // Mutilate
                        { 1752, K::DamageSingle, 0, 0.0f, 5.0f, 100.0f, 1, 0.90f }, // Sinister Strike before Mutilate
                    },
                    { { 1752, K::DamageSingle, 0, 0.0f, 5.0f } },
                    true
                },
                {
                    AssistSpec::RogueOutlaw, AssistRole::MeleeDps, CREATURE_ENTRY_BASE + 15,
                    "outlaw", "Разбойник Головорез (Мили-ДД)",
                    3.0f, 0.93f, 4, 1784, 0.0f,
                    ChrSpecialization::RogueOutlaw, AssistPetPolicy::None, AssistFormPolicy::None,
                    {
                        { 1766, K::Interrupt, 15000, 0.0f, 5.0f, 100.0f, 1, 1.00f }, // Kick
                        { 185311, K::Defensive, 30000, 0.0f, 0.0f, 100.0f, 1, 1.00f }, // Crimson Vial
                        { 8676, K::DamageSingle, 0, 0.0f, 5.0f, 100.0f, 1, 1.25f, true }, // Ambush
                        { 13750, K::Cooldown, 180000, 0.0f, 20.0f, 100.0f, 1, 1.00f }, // Adrenaline Rush
                        { 315508, K::Cooldown, 45000, 0.0f, 20.0f, 100.0f, 1, 1.00f }, // Roll the Bones (native cast variant of 1214909)
                        { 13877, K::DamageAoe, 12000, 0.0f, 8.0f, 100.0f, 1, 0.85f }, // Blade Flurry
                        { 315341, K::DamageSingle, 45000, 0.0f, 20.0f, 100.0f, 1, 1.40f }, // Between the Eyes
                        { 2098, K::DamageSingle, 0, 0.0f, 5.0f, 100.0f, 1, 1.40f }, // Dispatch
                        { 185763, K::DamageSingle, 6500, 0.0f, 20.0f, 100.0f, 1, 1.00f }, // Pistol Shot
                        { 193315, K::DamageSingle, 0, 0.0f, 5.0f, 100.0f, 1, 1.00f }, // Sinister Strike
                        { 1752, K::DamageSingle, 0, 0.0f, 5.0f, 100.0f, 1, 0.85f }, // Sinister Strike before Outlaw override
                    },
                    { { 1752, K::DamageSingle, 0, 0.0f, 5.0f } },
                    true
                },
                {
                    AssistSpec::PriestShadow, AssistRole::RangedDps, CREATURE_ENTRY_BASE + 16,
                    "shadow", "Жрец Тьма (РДД)",
                    26.0f, 0.83f, 5, 0, 0.0f,
                    ChrSpecialization::PriestShadow, AssistPetPolicy::None, AssistFormPolicy::None,
                    {
                        { 15487, K::Interrupt, 45000, 0.0f, 30.0f, 100.0f, 1, 1.00f }, // Silence
                        { 19236, K::Defensive, 90000, 0.0f, 0.0f, 100.0f, 1, 1.00f }, // Desperate Prayer
                        { 10060, K::Cooldown, 120000, 0.0f, 40.0f, 100.0f, 1, 1.00f }, // Power Infusion
                        { 32379, K::DamageSingle, 15000, 0.0f, 40.0f, 100.0f, 1, 1.50f }, // Shadow Word: Death
                        { 34914, K::DamageSingle, 3000, 0.0f, 40.0f, 100.0f, 1, 0.65f }, // Vampiric Touch
                        { 589, K::DamageSingle, 3000, 0.0f, 40.0f, 100.0f, 1, 0.65f }, // Shadow Word: Pain
                        { 335467, K::DamageSingle, 0, 0.0f, 40.0f, 100.0f, 1, 1.25f }, // Shadow Word: Madness
                        { 8092, K::DamageSingle, 7500, 0.0f, 40.0f, 100.0f, 1, 1.10f }, // Mind Blast
                        { 15407, K::DamageSingle, 0, 0.0f, 40.0f, 100.0f, 1, 1.10f }, // Mind Flay
                        { 585, K::DamageSingle, 0, 0.0f, 30.0f, 100.0f, 1, 0.90f }, // Smite before Shadowform
                    },
                    { { 585, K::DamageSingle, 0, 0.0f, 30.0f } },
                    true
                },
                {
                    AssistSpec::HunterSurvival, AssistRole::MeleeDps, CREATURE_ENTRY_BASE + 17,
                    "surv", "Охотник Выживание (Мили-ДД)",
                    3.5f, 0.95f, 3, 0, 0.0f,
                    ChrSpecialization::HunterSurvival, AssistPetPolicy::ZoneBeast, AssistFormPolicy::None,
                    {
                        { 186265, K::Defensive, 180000, 0.0f, 0.0f, 100.0f, 1, 1.00f }, // Aspect of the Turtle
                        { 109304, K::Defensive, 120000, 0.0f, 0.0f, 100.0f, 1, 1.00f }, // Exhilaration
                        { 187707, K::Interrupt, 15000, 0.0f, 5.0f, 100.0f, 1, 1.00f }, // Muzzle
                        { 190925, K::GapCloser, 20000, 8.0f, 30.0f, 100.0f, 1, 0.00f }, // Harpoon
                        { 1250646, K::Cooldown, 60000, 0.0f, 8.0f, 100.0f, 1, 1.00f }, // Takedown
                        { 259587, K::DamageAoe, 12000, 0.0f, 30.0f, 100.0f, 1, 1.00f }, // Wildfire Bomb on packs
                        { 259489, K::DamageSingle, 6000, 0.0f, 30.0f, 100.0f, 1, 1.00f }, // Kill Command
                        { 186270, K::DamageSingle, 0, 0.0f, 5.0f, 100.0f, 1, 1.20f }, // Raptor Strike
                        { 259587, K::DamageSingle, 12000, 0.0f, 30.0f, 100.0f, 1, 0.95f }, // Wildfire Bomb on one target
                        { 56641, K::DamageSingle, 0, 0.0f, 40.0f, 100.0f, 1, 0.90f }, // Steady Shot
                    },
                    { { 56641, K::DamageSingle, 0, 0.0f, 40.0f } },
                    true, 0, 1, 0.22f, 0, 0
                },
                {
                    AssistSpec::HunterMarksmanship, AssistRole::RangedDps, CREATURE_ENTRY_BASE + 18,
                    "mm", "Охотник Стрельба (РДД)",
                    28.0f, 0.85f, 3, 0, 0.0f,
                    ChrSpecialization::HunterMarksmanship, AssistPetPolicy::None, AssistFormPolicy::None,
                    {
                        { 186265, K::Defensive, 180000, 0.0f, 0.0f, 100.0f, 1, 1.00f }, // Aspect of the Turtle
                        { 109304, K::Defensive, 120000, 0.0f, 0.0f, 100.0f, 1, 1.00f }, // Exhilaration
                        { 147362, K::Interrupt, 24000, 0.0f, 40.0f, 100.0f, 1, 1.00f }, // Counter Shot
                        { 288613, K::Cooldown, 120000, 0.0f, 40.0f, 100.0f, 1, 1.00f }, // Trueshot
                        { 53351, K::DamageSingle, 10000, 0.0f, 40.0f, 100.0f, 1, 1.40f }, // Kill Shot
                        { 257620, K::DamageAoe, 0, 0.0f, 40.0f, 100.0f, 1, 0.75f }, // Multi-Shot on packs
                        { 19434, K::DamageSingle, 9000, 0.0f, 40.0f, 100.0f, 1, 1.65f }, // Aimed Shot
                        { 257044, K::DamageSingle, 18000, 0.0f, 40.0f, 100.0f, 1, 1.35f }, // Rapid Fire
                        { 185358, K::DamageSingle, 0, 0.0f, 40.0f, 100.0f, 1, 1.00f }, // Arcane Shot
                        { 56641, K::DamageSingle, 0, 0.0f, 40.0f, 100.0f, 1, 0.90f }, // Steady Shot
                    },
                    { { 56641, K::DamageSingle, 0, 0.0f, 40.0f } },
                    true, 0, 1, 0.00f, 0, 0
                },
                {
                    AssistSpec::WarlockAffliction, AssistRole::RangedDps, CREATURE_ENTRY_BASE + 19,
                    "aff", "Чернокнижник Колдовство (РДД)",
                    25.0f, 0.88f, 9, 0, 0.0f,
                    ChrSpecialization::WarlockAffliction, AssistPetPolicy::Fixed, AssistFormPolicy::None,
                    {
                        { 104773, K::Defensive, 120000, 0.0f, 0.0f, 100.0f, 1, 1.00f }, // Unending Resolve
                        { 108416, K::Defensive, 60000, 0.0f, 0.0f, 100.0f, 1, 1.00f }, // Dark Pact
                        { 48181, K::DamageSingle, 15000, 0.0f, 40.0f, 100.0f, 1, 1.16f }, // Haunt
                        { 980, K::DamageSingle, 5000, 0.0f, 40.0f, 100.0f, 1, 1.00f }, // Agony
                        { 172, K::DamageSingle, 5000, 0.0f, 40.0f, 100.0f, 1, 0.65f }, // Corruption
                        { 27243, K::DamageAoe, 8000, 0.0f, 40.0f, 100.0f, 1, 0.95f }, // Seed of Corruption on packs
                        { 1259790, K::DamageSingle, 4000, 0.0f, 40.0f, 100.0f, 1, 1.00f }, // Unstable Affliction
                        { 205180, K::Cooldown, 120000, 0.0f, 40.0f, 100.0f, 1, 1.00f }, // Summon Darkglare
                        { 198590, K::DamageSingle, 5000, 0.0f, 40.0f, 100.0f, 1, 0.90f }, // Drain Soul on low-health targets
                        { 686, K::DamageSingle, 0, 0.0f, 40.0f, 100.0f, 1, 0.95f }, // Shadow Bolt
                    },
                    { { 686, K::DamageSingle, 0, 0.0f, 40.0f } },
                    true, 417, 25, 0.17f, 35, 691
                },
                {
                    AssistSpec::WarlockDemonology, AssistRole::RangedDps, CREATURE_ENTRY_BASE + 20,
                    "demo", "Чернокнижник Демонология (РДД)",
                    25.0f, 0.92f, 9, 0, 0.0f,
                    ChrSpecialization::WarlockDemonology, AssistPetPolicy::Fixed, AssistFormPolicy::None,
                    {
                        { 104773, K::Defensive, 120000, 0.0f, 0.0f, 100.0f, 1, 1.00f }, // Unending Resolve
                        { 108416, K::Defensive, 60000, 0.0f, 0.0f, 100.0f, 1, 1.00f }, // Dark Pact
                        { 265187, K::Cooldown, 90000, 0.0f, 40.0f, 100.0f, 1, 1.00f }, // Summon Demonic Tyrant
                        { 86040, K::DamageAoe, 0, 0.0f, 40.0f, 100.0f, 1, 0.90f }, // Hand of Guldan impact on packs
                        { 86040, K::DamageSingle, 0, 0.0f, 40.0f, 100.0f, 1, 1.35f }, // Hand of Guldan impact
                        { 264178, K::DamageSingle, 12000, 0.0f, 40.0f, 100.0f, 1, 1.05f }, // Demonbolt
                        { 30283, K::DamageAoe, 60000, 0.0f, 30.0f, 100.0f, 1, 0.00f }, // Shadowfury on packs
                        { 686, K::DamageSingle, 0, 0.0f, 40.0f, 100.0f, 1, 0.95f }, // Shadow Bolt
                    },
                    { { 686, K::DamageSingle, 0, 0.0f, 40.0f } },
                    true, 17252, 10, 0.26f, 35, 30146
                },
                {
                    AssistSpec::WarlockDestruction, AssistRole::RangedDps, CREATURE_ENTRY_BASE + 21,
                    "destro", "Чернокнижник Разрушение (РДД)",
                    25.0f, 0.85f, 9, 0, 0.0f,
                    ChrSpecialization::WarlockDestruction, AssistPetPolicy::Fixed, AssistFormPolicy::None,
                    {
                        { 104773, K::Defensive, 120000, 0.0f, 0.0f, 100.0f, 1, 1.00f }, // Unending Resolve
                        { 108416, K::Defensive, 60000, 0.0f, 0.0f, 100.0f, 1, 1.00f }, // Dark Pact
                        { 1122, K::Cooldown, 120000, 0.0f, 40.0f, 100.0f, 1, 1.00f }, // Summon Infernal
                        { 348, K::DamageSingle, 4500, 0.0f, 40.0f, 100.0f, 1, 0.72f }, // Immolate
                        { 17877, K::DamageSingle, 12000, 0.0f, 40.0f, 100.0f, 1, 1.30f }, // Shadowburn
                        { 5740, K::DamageAoe, 8500, 0.0f, 40.0f, 100.0f, 1, 0.90f }, // Rain of Fire on packs
                        { 116858, K::DamageSingle, 0, 0.0f, 40.0f, 100.0f, 1, 1.65f }, // Chaos Bolt
                        { 17962, K::DamageSingle, 9000, 0.0f, 40.0f, 100.0f, 1, 1.12f }, // Conflagrate
                        { 6353, K::DamageSingle, 45000, 0.0f, 40.0f, 100.0f, 1, 1.40f }, // Soul Fire
                        { 29722, K::DamageSingle, 0, 0.0f, 40.0f, 100.0f, 1, 0.98f }, // Incinerate
                        { 686, K::DamageSingle, 0, 0.0f, 40.0f, 100.0f, 1, 0.95f }, // Shadow Bolt
                    },
                    { { 686, K::DamageSingle, 0, 0.0f, 40.0f } },
                    true, 416, 5, 0.16f, 40, 688
                },
                {
                    AssistSpec::DeathKnightBlood, AssistRole::Tank, CREATURE_ENTRY_BASE + 22,
                    "blood", "Рыцарь смерти Кровь (Танк)",
                    3.0f, 1.40f, 6, 0, 0.0f,
                    ChrSpecialization::DeathKnightBlood, AssistPetPolicy::None, AssistFormPolicy::None,
                    {
                        { 55233, K::Defensive, 90000, 0.0f, 0.0f, 100.0f, 1, 1.00f }, // Vampiric Blood
                        { 48792, K::Defensive, 120000, 0.0f, 0.0f, 100.0f, 1, 1.00f }, // Icebound Fortitude
                        { 48707, K::Defensive, 60000, 0.0f, 0.0f, 100.0f, 1, 1.00f }, // Anti-Magic Shell
                        { 47528, K::Interrupt, 15000, 0.0f, 15.0f, 100.0f, 1, 1.00f }, // Mind Freeze
                        { 56222, K::Taunt, 8000, 0.0f, 30.0f, 100.0f, 1, 1.00f }, // Dark Command
                        { 49998, K::DamageSingle, 6000, 0.0f, 5.0f, 100.0f, 1, 1.15f }, // Reactive Death Strike
                        { 195182, K::DamageSingle, 5000, 0.0f, 5.0f, 100.0f, 1, 1.02f }, // Marrowrend for Bone Shield
                        { 43265, K::DamageAoe, 30000, 0.0f, 8.0f, 100.0f, 1, 0.78f }, // Death and Decay on packs
                        { 50842, K::DamageAoe, 7500, 0.0f, 8.0f, 100.0f, 1, 0.82f }, // Blood Boil on packs
                        { 206930, K::DamageSingle, 0, 0.0f, 5.0f, 100.0f, 1, 1.12f }, // Heart Strike
                        { 50842, K::DamageSingle, 7500, 0.0f, 8.0f, 100.0f, 1, 0.80f }, // Blood Boil while runes recharge
                        { 316239, K::DamageSingle, 0, 0.0f, 5.0f, 100.0f, 1, 0.95f }, // Rune Strike
                    },
                    { { 316239, K::DamageSingle, 0, 0.0f, 5.0f } },
                    true, 0, 1, 0.00f, 0, 0
                },
                {
                    AssistSpec::DeathKnightFrost, AssistRole::MeleeDps, CREATURE_ENTRY_BASE + 23,
                    "dk_frost", "Рыцарь смерти Лёд (Мили-ДД)",
                    3.5f, 1.00f, 6, 0, 0.0f,
                    ChrSpecialization::DeathKnightFrost, AssistPetPolicy::None, AssistFormPolicy::None,
                    {
                        { 48792, K::Defensive, 120000, 0.0f, 0.0f, 100.0f, 1, 1.00f }, // Icebound Fortitude
                        { 48707, K::Defensive, 60000, 0.0f, 0.0f, 100.0f, 1, 1.00f }, // Anti-Magic Shell
                        { 47528, K::Interrupt, 15000, 0.0f, 15.0f, 100.0f, 1, 1.00f }, // Mind Freeze
                        { 51271, K::Cooldown, 45000, 0.0f, 8.0f, 100.0f, 1, 1.00f }, // Pillar of Frost
                        { 196770, K::DamageAoe, 20000, 0.0f, 8.0f, 100.0f, 1, 0.90f }, // Remorseless Winter on packs
                        { 49184, K::DamageSingle, 0, 0.0f, 25.0f, 100.0f, 1, 0.88f }, // Howling Blast with Rime
                        { 49184, K::DamageAoe, 3000, 0.0f, 25.0f, 100.0f, 1, 0.76f }, // Howling Blast on packs
                        { 222026, K::DamageSingle, 0, 0.0f, 5.0f, 100.0f, 1, 1.24f }, // Frost Strike main-hand hit
                        { 222024, K::DamageSingle, 0, 0.0f, 5.0f, 100.0f, 1, 1.48f }, // Obliterate main-hand hit
                        { 316239, K::DamageSingle, 0, 0.0f, 5.0f, 100.0f, 1, 0.95f }, // Rune Strike
                    },
                    { { 316239, K::DamageSingle, 0, 0.0f, 5.0f } },
                    true, 0, 1, 0.00f, 0, 0
                },
                {
                    AssistSpec::DeathKnightUnholy, AssistRole::MeleeDps, CREATURE_ENTRY_BASE + 24,
                    "unholy", "Рыцарь смерти Нечестивость (Мили-ДД)",
                    3.5f, 1.00f, 6, 0, 0.0f,
                    ChrSpecialization::DeathKnightUnholy, AssistPetPolicy::Fixed, AssistFormPolicy::None,
                    {
                        { 48792, K::Defensive, 120000, 0.0f, 0.0f, 100.0f, 1, 1.00f }, // Icebound Fortitude
                        { 48707, K::Defensive, 60000, 0.0f, 0.0f, 100.0f, 1, 1.00f }, // Anti-Magic Shell
                        { 47528, K::Interrupt, 15000, 0.0f, 15.0f, 100.0f, 1, 1.00f }, // Mind Freeze
                        { 42650, K::Cooldown, 180000, 0.0f, 25.0f, 100.0f, 1, 1.00f }, // Army of the Dead
                        { 77575, K::DamageSingle, 6000, 0.0f, 25.0f, 100.0f, 1, 1.00f }, // Outbreak
                        { 43265, K::DamageAoe, 30000, 0.0f, 8.0f, 100.0f, 1, 0.80f }, // Death and Decay on packs
                        { 207317, K::DamageAoe, 2000, 0.0f, 12.0f, 100.0f, 1, 0.80f }, // Epidemic on diseased packs
                        { 47632, K::DamageSingle, 0, 0.0f, 25.0f, 100.0f, 1, 1.30f }, // Death Coil damage variant
                        { 85948, K::DamageSingle, 6000, 0.0f, 5.0f, 100.0f, 1, 1.24f }, // Festering Strike
                        { 55090, K::DamageSingle, 0, 0.0f, 5.0f, 100.0f, 1, 1.12f }, // Scourge Strike
                        { 316239, K::DamageSingle, 0, 0.0f, 5.0f, 100.0f, 1, 0.95f }, // Rune Strike
                    },
                    { { 316239, K::DamageSingle, 0, 0.0f, 5.0f } },
                    true, 26125, 15, 0.20f, 35, 46584
                },
                {
                    AssistSpec::ShamanElemental, AssistRole::RangedDps, CREATURE_ENTRY_BASE + 26,
                    "ele", "Шаман Стихии (РДД)",
                    25.0f, 0.92f, 7, 0, 0.0f,
                    ChrSpecialization::ShamanElemental, AssistPetPolicy::None, AssistFormPolicy::None,
                    {
                        { 108271, K::Defensive, 90000, 0.0f, 0.0f, 100.0f, 1, 1.0f }, // Astral Shift
                        { 57994, K::Interrupt, 12000, 0.0f, 30.0f, 100.0f, 1, 1.0f }, // Wind Shear
                        { 1219480, K::Cooldown, 180000, 0.0f, 40.0f, 100.0f, 1, 1.0f }, // Ascendance
                        { 192058, K::Cooldown, 60000, 0.0f, 30.0f, 100.0f, 1, 1.0f }, // Capacitor Totem
                        { 188389, K::DamageSingle, 6000, 0.0f, 40.0f, 100.0f, 1, 0.75f }, // Flame Shock
                        { 61882, K::DamageAoe, 11000, 0.0f, 35.0f, 100.0f, 1, 1.0f }, // Earthquake
                        { 8042, K::DamageSingle, 0, 0.0f, 40.0f, 100.0f, 1, 1.4f }, // Earth Shock
                        { 51505, K::DamageSingle, 8000, 0.0f, 40.0f, 100.0f, 1, 1.2f }, // Lava Burst
                        { 188443, K::DamageAoe, 0, 0.0f, 40.0f, 100.0f, 1, 0.78f }, // Chain Lightning
                        { 188196, K::DamageSingle, 0, 0.0f, 40.0f, 100.0f, 1, 1.0f }, // Lightning Bolt
                    },
                    { { 188196, K::DamageSingle, 0, 0.0f, 40.0f, 100.0f, 1, 1.0f, false, 1, {}, 1 } },
                    true
                },
                {
                    AssistSpec::ShamanEnhancement, AssistRole::MeleeDps, CREATURE_ENTRY_BASE + 27,
                    "enh", "Шаман Совершенствование (Мили-ДД)",
                    3.5f, 0.99f, 7, 0, 0.0f,
                    ChrSpecialization::ShamanEnhancement, AssistPetPolicy::None, AssistFormPolicy::None,
                    {
                        { 73899, K::DamageSingle, 0, 0.0f, 5.0f, 100.0f, 1, 0.85f }, // Primal Strike
                        { 108271, K::Defensive, 90000, 0.0f, 0.0f, 100.0f, 1, 1.0f }, // Astral Shift
                        { 57994, K::Interrupt, 12000, 0.0f, 30.0f, 100.0f, 1, 1.0f }, // Wind Shear
                        { 444995, K::Cooldown, 60000, 0.0f, 12.0f, 100.0f, 1, 1.0f }, // Surging Totem
                        { 51533, K::Cooldown, 90000, 0.0f, 15.0f, 100.0f, 1, 1.0f }, // Feral Spirit
                        { 188443, K::DamageAoe, 0, 0.0f, 25.0f, 100.0f, 1, 0.8f }, // Maelstrom Chain Lightning
                        { 188196, K::DamageSingle, 0, 0.0f, 25.0f, 100.0f, 1, 1.3f }, // Maelstrom Lightning Bolt
                        { 187874, K::DamageAoe, 6000, 0.0f, 8.0f, 100.0f, 1, 0.95f }, // Crash Lightning
                        { 60103, K::DamageSingle, 8000, 0.0f, 5.0f, 100.0f, 1, 1.2f }, // Lava Lash
                        { 17364, K::DamageSingle, 7000, 0.0f, 5.0f, 100.0f, 1, 1.2f }, // Stormstrike
                        { 188389, K::DamageSingle, 6000, 0.0f, 25.0f, 100.0f, 1, 0.7f }, // Flame Shock
                    },
                    { { 188389, K::DamageSingle, 6000, 0.0f, 25.0f, 100.0f, 1, 0.7f, false, 5, {}, 3 } },
                    true
                },
                {
                    AssistSpec::ShamanRestoration, AssistRole::Healer, CREATURE_ENTRY_BASE + 28,
                    "sha_resto", "Шаман Исцеление (Хил)",
                    23.0f, 0.9f, 7, 0, 0.0f,
                    ChrSpecialization::ShamanRestoration, AssistPetPolicy::None, AssistFormPolicy::None,
                    {
                        { 11642, K::HealDirect, 0, 0.0f, 35.0f, 85.0f, 1, 0.70f }, // Starter NPC heal
                        { 108271, K::Defensive, 90000, 0.0f, 0.0f, 100.0f, 1, 1.0f }, // Astral Shift
                        { 8004, K::HealEmergency, 3000, 0.0f, 40.0f, 100.0f, 1, 1.35f }, // Healing Surge emergency
                        { 77130, K::Dispel, 8000, 0.0f, 40.0f, 100.0f, 1, 1.0f }, // Purify Spirit
                        { 108280, K::HealAoe, 180000, 0.0f, 35.0f, 100.0f, 1, 1.0f }, // Healing Tide Totem
                        { 1064, K::HealAoe, 5000, 0.0f, 35.0f, 100.0f, 1, 0.57f }, // Chain Heal
                        { 5394, K::HealHot, 30000, 0.0f, 30.0f, 100.0f, 1, 0.6f }, // Healing Stream Totem
                        { 61295, K::HealHot, 6000, 0.0f, 40.0f, 100.0f, 1, 0.67f }, // Riptide
                        { 77472, K::HealDirect, 0, 0.0f, 40.0f, 100.0f, 1, 1.0f }, // Healing Wave
                        { 8004, K::HealDirect, 0, 0.0f, 40.0f, 100.0f, 1, 0.91f }, // Healing Surge
                        { 2008, K::Resurrect, 10000, 0.0f, 40.0f, 100.0f, 1, 1.0f }, // Ancestral Spirit
                        { 188389, K::DamageSingle, 6000, 0.0f, 40.0f, 100.0f, 1, 0.65f }, // Flame Shock
                        { 188196, K::DamageSingle, 0, 0.0f, 40.0f, 100.0f, 1, 1.0f }, // Lightning Bolt
                    },
                    { { 8004, K::HealDirect, 0, 0.0f, 40.0f, 100.0f, 1, 0.91f, false, 5, {}, 4 }, { 188196, K::DamageSingle, 0, 0.0f, 40.0f, 100.0f, 1, 1.0f, false, 1, {}, 1 } },
                    true
                },
                {
                    AssistSpec::MonkBrewmaster, AssistRole::Tank, CREATURE_ENTRY_BASE + 29,
                    "brew", "Монах Хмелевар (Танк)",
                    3.5f, 1.37f, 10, 0, 0.0f,
                    ChrSpecialization::MonkBrewmaster, AssistPetPolicy::None, AssistFormPolicy::None,
                    {
                        { 243435, K::Defensive, 180000, 0.0f, 0.0f, 100.0f, 1, 1.0f }, // Fortifying Brew
                        { 119582, K::Defensive, 15000, 0.0f, 0.0f, 100.0f, 1, 1.0f }, // Purifying Brew
                        { 322507, K::Defensive, 45000, 0.0f, 0.0f, 100.0f, 1, 1.0f }, // Celestial Brew
                        { 116189, K::Taunt, 8000, 0.0f, 30.0f, 100.0f, 1, 1.0f }, // Provoke
                        { 116705, K::Interrupt, 15000, 0.0f, 5.0f, 100.0f, 1, 1.0f }, // Spear Hand Strike
                        { 132578, K::Cooldown, 180000, 0.0f, 12.0f, 100.0f, 1, 1.0f }, // Invoke Niuzao
                        { 121253, K::DamageAoe, 8000, 0.0f, 8.0f, 100.0f, 1, 1.15f }, // Keg Smash on packs
                        { 121253, K::DamageSingle, 8000, 0.0f, 8.0f, 100.0f, 1, 1.15f }, // Keg Smash
                        { 115181, K::DamageAoe, 15000, 0.0f, 9.0f, 100.0f, 1, 0.85f }, // Breath of Fire
                        { 205523, K::DamageSingle, 4000, 0.0f, 5.0f, 100.0f, 1, 1.1f }, // Blackout Kick
                        { 100780, K::DamageSingle, 0, 0.0f, 5.0f, 100.0f, 1, 0.9f }, // Tiger Palm
                    },
                    { { 100780, K::DamageSingle, 0, 0.0f, 5.0f, 100.0f, 1, 0.9f, false, 1, {}, 1 } },
                    true
                },
                {
                    AssistSpec::MonkMistweaver, AssistRole::Healer, CREATURE_ENTRY_BASE + 30,
                    "mist", "Монах Ткач туманов (Хил)",
                    4.0f, 0.93f, 10, 0, 0.0f,
                    ChrSpecialization::MonkMistweaver, AssistPetPolicy::None, AssistFormPolicy::None,
                    {
                        { 11642, K::HealDirect, 0, 0.0f, 35.0f, 85.0f, 1, 0.70f }, // Starter NPC heal
                        { 243435, K::Defensive, 180000, 0.0f, 0.0f, 100.0f, 1, 1.0f }, // Fortifying Brew
                        { 116670, K::HealEmergency, 3000, 0.0f, 40.0f, 100.0f, 1, 1.32f }, // Vivify emergency
                        { 115450, K::Dispel, 8000, 0.0f, 40.0f, 100.0f, 1, 1.0f }, // Detox
                        { 115310, K::HealAoe, 180000, 0.0f, 40.0f, 100.0f, 1, 0.9f }, // Revival
                        { 322118, K::HealAoe, 120000, 0.0f, 35.0f, 100.0f, 1, 1.0f }, // Invoke Yulon
                        { 124682, K::HealHot, 5000, 0.0f, 40.0f, 100.0f, 1, 0.98f }, // Enveloping Mist
                        { 119611, K::HealHot, 8000, 0.0f, 40.0f, 100.0f, 1, 0.75f }, // Renewing Mist aura
                        { 116670, K::HealDirect, 0, 0.0f, 40.0f, 100.0f, 1, 1.0f }, // Vivify
                        { 115178, K::Resurrect, 10000, 0.0f, 40.0f, 100.0f, 1, 1.0f }, // Resuscitate
                        { 107428, K::DamageSingle, 10000, 0.0f, 5.0f, 100.0f, 1, 1.2f }, // Rising Sun Kick
                        { 100780, K::DamageSingle, 0, 0.0f, 5.0f, 100.0f, 1, 0.95f }, // Tiger Palm
                    },
                    { { 116670, K::HealDirect, 0, 0.0f, 40.0f, 100.0f, 1, 1.0f, false, 5, {}, 4 }, { 100780, K::DamageSingle, 0, 0.0f, 5.0f, 100.0f, 1, 0.95f, false, 1, {}, 1 } },
                    true
                },
                {
                    AssistSpec::MonkWindwalker, AssistRole::MeleeDps, CREATURE_ENTRY_BASE + 31,
                    "ww", "Монах Танцующий с ветром (Мили-ДД)",
                    3.5f, 0.96f, 10, 0, 0.0f,
                    ChrSpecialization::MonkWindwalker, AssistPetPolicy::None, AssistFormPolicy::None,
                    {
                        { 243435, K::Defensive, 180000, 0.0f, 0.0f, 100.0f, 1, 1.0f }, // Fortifying Brew
                        { 116705, K::Interrupt, 15000, 0.0f, 5.0f, 100.0f, 1, 1.0f }, // Spear Hand Strike
                        { 123904, K::Cooldown, 120000, 0.0f, 15.0f, 100.0f, 1, 1.0f }, // Invoke Xuen
                        { 1249625, K::Cooldown, 90000, 0.0f, 10.0f, 100.0f, 1, 1.0f }, // Zenith
                        { 113656, K::DamageAoe, 24000, 0.0f, 8.0f, 100.0f, 1, 1.3f }, // Fists of Fury on packs
                        { 113656, K::DamageSingle, 24000, 0.0f, 8.0f, 100.0f, 1, 1.3f }, // Fists of Fury
                        { 101546, K::DamageAoe, 0, 0.0f, 8.0f, 100.0f, 1, 0.85f }, // Spinning Crane Kick
                        { 107428, K::DamageSingle, 10000, 0.0f, 5.0f, 100.0f, 1, 1.32f }, // Rising Sun Kick
                        { 100784, K::DamageSingle, 3000, 0.0f, 5.0f, 100.0f, 1, 1.05f }, // Blackout Kick
                        { 100780, K::DamageSingle, 0, 0.0f, 5.0f, 100.0f, 1, 0.92f }, // Tiger Palm
                    },
                    { { 100784, K::DamageSingle, 3000, 0.0f, 5.0f, 100.0f, 1, 1.05f, false, 5, {}, 3 }, { 100780, K::DamageSingle, 0, 0.0f, 5.0f, 100.0f, 1, 0.92f, false, 1, {}, 1 } },
                    true
                },
                {
                    AssistSpec::DemonHunterHavoc, AssistRole::MeleeDps, CREATURE_ENTRY_BASE + 32,
                    "havoc", "Охотник на демонов Истребление (Мили-ДД)",
                    3.5f, 0.97f, 12, 0, 0.0f,
                    ChrSpecialization::DemonHunterHavoc, AssistPetPolicy::None, AssistFormPolicy::None,
                    {
                        { 198589, K::Defensive, 60000, 0.0f, 0.0f, 100.0f, 1, 1.0f }, // Blur
                        { 183752, K::Interrupt, 15000, 0.0f, 10.0f, 100.0f, 1, 1.0f }, // Disrupt
                        { 191427, K::Cooldown, 180000, 0.0f, 20.0f, 100.0f, 1, 1.0f }, // Metamorphosis
                        { 198013, K::DamageAoe, 30000, 0.0f, 14.0f, 100.0f, 1, 1.45f }, // Eye Beam on packs
                        { 198013, K::DamageSingle, 30000, 0.0f, 14.0f, 100.0f, 1, 1.45f }, // Eye Beam
                        { 188499, K::DamageAoe, 9000, 0.0f, 8.0f, 100.0f, 1, 1.15f }, // Blade Dance
                        { 188499, K::DamageSingle, 9000, 0.0f, 8.0f, 100.0f, 1, 1.15f }, // Blade Dance
                        { 162794, K::DamageSingle, 0, 0.0f, 5.0f, 100.0f, 1, 1.45f }, // Chaos Strike
                        { 162243, K::DamageSingle, 0, 0.0f, 5.0f, 100.0f, 1, 1.0f }, // Demons Bite
                        { 185123, K::DamageSingle, 9000, 0.0f, 30.0f, 100.0f, 1, 0.65f }, // Throw Glaive
                    },
                    { { 185123, K::DamageSingle, 9000, 0.0f, 30.0f, 100.0f, 1, 0.65f, false, 35, {}, 12 } },
                    true
                },
                {
                    AssistSpec::DemonHunterVengeance, AssistRole::Tank, CREATURE_ENTRY_BASE + 33,
                    "venge", "Охотник на демонов Месть (Танк)",
                    3.5f, 1.35f, 12, 0, 0.0f,
                    ChrSpecialization::DemonHunterVengeance, AssistPetPolicy::None, AssistFormPolicy::None,
                    {
                        { 189110, K::GapCloser, 20000, 8.0f, 25.0f, 100.0f, 1, 0.70f }, // Infernal Strike
                        { 187827, K::Defensive, 180000, 0.0f, 0.0f, 100.0f, 1, 1.0f }, // Metamorphosis
                        { 203720, K::Defensive, 12000, 0.0f, 0.0f, 100.0f, 1, 1.0f }, // Demon Spikes
                        { 185245, K::Taunt, 8000, 0.0f, 30.0f, 100.0f, 1, 1.0f }, // Torment
                        { 183752, K::Interrupt, 15000, 0.0f, 10.0f, 100.0f, 1, 1.0f }, // Disrupt
                        { 204021, K::DamageSingle, 60000, 0.0f, 20.0f, 100.0f, 1, 0.8f }, // Fiery Brand
                        { 212084, K::DamageAoe, 45000, 0.0f, 14.0f, 100.0f, 1, 1.4f }, // Fel Devastation on packs
                        { 212084, K::DamageSingle, 45000, 0.0f, 14.0f, 100.0f, 1, 1.4f }, // Fel Devastation
                        { 204596, K::DamageAoe, 22000, 0.0f, 25.0f, 100.0f, 1, 0.86f }, // Sigil of Flame
                        { 228477, K::DamageSingle, 0, 0.0f, 5.0f, 100.0f, 1, 1.35f }, // Soul Cleave
                        { 263642, K::DamageSingle, 4000, 0.0f, 5.0f, 100.0f, 1, 1.23f }, // Fracture
                        { 203782, K::DamageSingle, 0, 0.0f, 5.0f, 100.0f, 1, 0.93f }, // Shear
                    },
                    { { 203782, K::DamageSingle, 0, 0.0f, 5.0f, 100.0f, 1, 0.93f, false, 10, {}, 10 } },
                    true
                },
                {
                    AssistSpec::DemonHunterDevourer, AssistRole::RangedDps, CREATURE_ENTRY_BASE + 34,
                    "devourer", "Охотник на демонов Пожиратель (РДД)",
                    22.0f, 0.95f, 12, 0, 0.0f,
                    ChrSpecialization::DemonHunterDevourer, AssistPetPolicy::None, AssistFormPolicy::None,
                    {
                        { 198589, K::Defensive, 60000, 0.0f, 0.0f, 100.0f, 1, 1.0f }, // Blur
                        { 183752, K::Interrupt, 15000, 0.0f, 10.0f, 100.0f, 1, 1.0f }, // Disrupt
                        { 1217605, K::Cooldown, 0, 0.0f, 32.0f, 100.0f, 1, 1.0f }, // Void Metamorphosis
                        { 1221162, K::DamageAoe, 0, 0.0f, 30.0f, 100.0f, 1, 1.45f }, // Collapsing Star impact
                        { 1221162, K::DamageSingle, 0, 0.0f, 30.0f, 100.0f, 1, 1.45f }, // Collapsing Star impact
                        { 473728, K::DamageAoe, 16000, 0.0f, 24.0f, 100.0f, 1, 1.26f }, // Void Ray on packs
                        { 473728, K::DamageSingle, 16000, 0.0f, 24.0f, 100.0f, 1, 1.26f }, // Void Ray
                        { 1239127, K::DamageAoe, 12000, 0.0f, 8.0f, 100.0f, 1, 1.25f }, // Hungering Slash impact
                        { 1226019, K::DamageSingle, 6000, 0.0f, 30.0f, 100.0f, 1, 1.28f }, // Reap
                        { 473662, K::DamageSingle, 0, 0.0f, 32.0f, 100.0f, 1, 0.98f }, // Consume
                    },
                    { { 473662, K::DamageSingle, 0, 0.0f, 32.0f, 100.0f, 1, 0.98f, false, 10, {}, 10 } },
                    true
                },
                {
                    AssistSpec::DruidBalance, AssistRole::RangedDps, CREATURE_ENTRY_BASE + 35,
                    "balance", "Друид Баланс (РДД)",
                    26.0f, 0.92f, 11, 0, 0.0f,
                    ChrSpecialization::DruidBalance, AssistPetPolicy::None, AssistFormPolicy::Moonkin,
                    {
                        { 22812, K::Defensive, 60000, 0.0f, 0.0f, 100.0f, 1, 1.0f }, // Barkskin
                        { 194223, K::Cooldown, 120000, 0.0f, 35.0f, 100.0f, 1, 1.0f }, // Celestial Alignment
                        { 8921, K::DamageSingle, 0, 0.0f, 40.0f, 100.0f, 1, 0.67f }, // Moonfire
                        { 93402, K::DamageSingle, 0, 0.0f, 40.0f, 100.0f, 1, 0.66f }, // Sunfire
                        { 191034, K::DamageAoe, 11000, 0.0f, 35.0f, 100.0f, 1, 1.05f }, // Starfall
                        { 78674, K::DamageSingle, 0, 0.0f, 40.0f, 100.0f, 1, 1.46f }, // Starsurge
                        { 194153, K::DamageAoe, 0, 0.0f, 40.0f, 100.0f, 1, 0.84f }, // Starfire cleave
                        { 194153, K::DamageSingle, 0, 0.0f, 40.0f, 100.0f, 1, 0.96f }, // Starfire
                        { 190984, K::DamageSingle, 0, 0.0f, 40.0f, 100.0f, 1, 1.0f }, // Wrath Balance
                        { 5176, K::DamageSingle, 0, 0.0f, 40.0f, 100.0f, 1, 1.0f }, // Wrath
                    },
                    { { 5176, K::DamageSingle, 0, 0.0f, 40.0f, 100.0f, 1, 1.0f, false, 1, {}, 1 } },
                    true
                },
                {
                    AssistSpec::DruidGuardian, AssistRole::Tank, CREATURE_ENTRY_BASE + 36,
                    "guardian", "Друид Страж (Танк)",
                    3.5f, 1.38f, 11, 0, 0.0f,
                    ChrSpecialization::DruidGuardian, AssistPetPolicy::None, AssistFormPolicy::Bear,
                    {
                        { 22812, K::Defensive, 60000, 0.0f, 0.0f, 100.0f, 1, 1.0f }, // Barkskin
                        { 22842, K::Defensive, 30000, 0.0f, 0.0f, 100.0f, 1, 1.0f }, // Frenzied Regeneration
                        { 192081, K::Defensive, 4000, 0.0f, 0.0f, 100.0f, 1, 1.0f }, // Ironfur
                        { 6795, K::Taunt, 8000, 0.0f, 30.0f, 100.0f, 1, 1.0f }, // Growl
                        { 106839, K::Interrupt, 15000, 0.0f, 13.0f, 100.0f, 1, 1.0f }, // Skull Bash
                        { 204066, K::DamageAoe, 60000, 0.0f, 12.0f, 100.0f, 1, 1.0f }, // Lunar Beam
                        { 77758, K::DamageAoe, 6000, 0.0f, 8.0f, 100.0f, 1, 0.93f }, // Thrash on packs
                        { 33917, K::DamageSingle, 5000, 0.0f, 5.0f, 100.0f, 1, 1.25f }, // Mangle
                        { 6807, K::DamageSingle, 0, 0.0f, 5.0f, 100.0f, 1, 1.2f }, // Maul
                        { 77758, K::DamageSingle, 6000, 0.0f, 8.0f, 100.0f, 1, 0.88f }, // Thrash
                        { 8921, K::DamageSingle, 0, 0.0f, 30.0f, 100.0f, 1, 0.61f }, // Moonfire
                    },
                    { { 8921, K::DamageSingle, 0, 0.0f, 30.0f, 100.0f, 1, 0.61f, false, 5, {}, 2 } },
                    true
                },
                {
                    AssistSpec::DruidRestoration, AssistRole::Healer, CREATURE_ENTRY_BASE + 37,
                    "dru_resto", "Друид Исцеление (Хил)",
                    25.0f, 0.93f, 11, 0, 0.0f,
                    ChrSpecialization::DruidRestoration, AssistPetPolicy::None, AssistFormPolicy::None,
                    {
                        { 11642, K::HealDirect, 0, 0.0f, 35.0f, 85.0f, 1, 0.70f }, // Starter NPC heal
                        { 22812, K::Defensive, 60000, 0.0f, 0.0f, 100.0f, 1, 1.0f }, // Barkskin
                        { 102342, K::Buff, 90000, 0.0f, 40.0f, 100.0f, 1, 1.0f }, // Ironbark
                        { 18562, K::HealEmergency, 15000, 0.0f, 40.0f, 100.0f, 1, 1.5f }, // Swiftmend
                        { 8936, K::HealEmergency, 2000, 0.0f, 40.0f, 100.0f, 1, 1.2f }, // Regrowth emergency
                        { 88423, K::Dispel, 8000, 0.0f, 40.0f, 100.0f, 1, 1.0f }, // Natures Cure
                        { 48438, K::HealAoe, 10000, 0.0f, 35.0f, 100.0f, 1, 0.85f }, // Wild Growth
                        { 33763, K::HealHot, 0, 0.0f, 40.0f, 100.0f, 1, 0.72f }, // Lifebloom
                        { 774, K::HealHot, 0, 0.0f, 40.0f, 100.0f, 1, 0.78f }, // Rejuvenation
                        { 8936, K::HealDirect, 0, 0.0f, 40.0f, 100.0f, 1, 1.0f }, // Regrowth
                        { 50769, K::Resurrect, 10000, 0.0f, 40.0f, 100.0f, 1, 1.0f }, // Revive
                        { 8921, K::DamageSingle, 0, 0.0f, 40.0f, 100.0f, 1, 0.7f }, // Moonfire
                        { 5176, K::DamageSingle, 0, 0.0f, 40.0f, 100.0f, 1, 1.0f }, // Wrath
                    },
                    { { 8936, K::HealDirect, 0, 0.0f, 40.0f, 100.0f, 1, 1.0f, false, 5, {}, 3 }, { 5176, K::DamageSingle, 0, 0.0f, 40.0f, 100.0f, 1, 1.0f, false, 1, {}, 1 } },
                    true
                },
                {
                    AssistSpec::EvokerDevastation, AssistRole::RangedDps, CREATURE_ENTRY_BASE + 38,
                    "deva", "Пробудитель Опустошение (РДД)",
                    18.0f, 0.87f, 13, 0, 0.0f,
                    ChrSpecialization::EvokerDevastation, AssistPetPolicy::None, AssistFormPolicy::None,
                    {
                        { 363916, K::Defensive, 90000, 0.0f, 0.0f, 45.0f },
                        { 351338, K::Interrupt, 40000, 0.0f, 25.0f },
                        { 375087, K::Cooldown, 120000, 0.0f, 25.0f },
                        { 357208, K::DamageAoe, 30000, 0.0f, 25.0f, 100.0f, 2, 1.10f },
                        { 359073, K::DamageAoe, 30000, 0.0f, 25.0f, 100.0f, 2, 1.18f },
                        { 357211, K::DamageAoe, 0, 0.0f, 25.0f, 100.0f, 3, 0.94f },
                        { 362969, K::DamageAoe, 0, 0.0f, 25.0f, 100.0f, 2, 0.68f },
                        { 357208, K::DamageSingle, 30000, 0.0f, 25.0f, 100.0f, 1, 1.15f },
                        { 359073, K::DamageSingle, 30000, 0.0f, 25.0f, 100.0f, 1, 1.26f },
                        { 356995, K::DamageSingle, 0, 0.0f, 25.0f, 100.0f, 1, 1.65f },
                        { 361469, K::DamageSingle, 0, 0.0f, 25.0f },
                    },
                    { { 361469, K::DamageSingle, 0, 0.0f, 25.0f } },
                    true
                },
                {
                    AssistSpec::EvokerPreservation, AssistRole::Healer, CREATURE_ENTRY_BASE + 39,
                    "pres", "Пробудитель Хранение (Хил)",
                    18.0f, 0.94f, 13, 0, 0.0f,
                    ChrSpecialization::EvokerPreservation, AssistPetPolicy::None, AssistFormPolicy::None,
                    {
                        { 363916, K::Defensive, 90000, 0.0f, 0.0f, 45.0f },
                        { 361195, K::HealEmergency, 24000, 0.0f, 25.0f, 40.0f, 1, 1.48f },
                        { 355936, K::HealAoe, 30000, 0.0f, 25.0f, 80.0f, 3, 1.20f },
                        { 366155, K::HealHot, 1500, 0.0f, 25.0f, 94.0f, 1, 0.95f },
                        { 364343, K::HealDirect, 6000, 0.0f, 25.0f, 80.0f, 1, 0.72f },
                        { 361509, K::HealDirect, 2200, 0.0f, 25.0f, 85.0f, 1, 1.0f },
                        { 11642, K::HealDirect, 0, 0.0f, 25.0f, 85.0f, 1, 0.72f },
                        { 360823, K::Dispel, 8000, 0.0f, 25.0f },
                        { 374251, K::Dispel, 60000, 0.0f, 25.0f },
                        { 361227, K::Resurrect, 10000, 0.0f, 25.0f, 0.0f },
                        { 357208, K::DamageAoe, 30000, 0.0f, 25.0f, 100.0f, 2, 1.0f },
                        { 362969, K::DamageAoe, 0, 0.0f, 25.0f, 100.0f, 2, 0.65f },
                        { 361469, K::DamageSingle, 0, 0.0f, 25.0f },
                    },
                    {
                        { 11642, K::HealDirect, 0, 0.0f, 25.0f, 85.0f, 1, 0.72f },
                        { 361469, K::DamageSingle, 0, 0.0f, 25.0f }
                    },
                    true
                },
                {
                    AssistSpec::EvokerAugmentation, AssistRole::RangedDps, CREATURE_ENTRY_BASE + 40,
                    "aug", "Пробудитель Насыщение (Поддержка)",
                    18.0f, 0.90f, 13, 0, 0.0f,
                    ChrSpecialization::EvokerAugmentation, AssistPetPolicy::None, AssistFormPolicy::None,
                    {
                        { 363916, K::Defensive, 90000, 0.0f, 0.0f, 45.0f },
                        { 351338, K::Interrupt, 40000, 0.0f, 25.0f },
                        { 395152, K::Cooldown, 30000, 0.0f, 25.0f },
                        { 360827, K::Cooldown, 30000, 0.0f, 25.0f },
                        { 396286, K::DamageAoe, 40000, 0.0f, 25.0f, 100.0f, 2, 1.21f },
                        { 357208, K::DamageAoe, 30000, 0.0f, 25.0f, 100.0f, 2, 1.07f },
                        { 395160, K::DamageAoe, 0, 0.0f, 25.0f, 100.0f, 3, 1.09f },
                        { 362969, K::DamageAoe, 0, 0.0f, 25.0f, 100.0f, 2, 0.65f },
                        { 396286, K::DamageSingle, 40000, 0.0f, 25.0f, 100.0f, 1, 1.25f },
                        { 357208, K::DamageSingle, 30000, 0.0f, 25.0f, 100.0f, 1, 1.10f },
                        { 395160, K::DamageSingle, 0, 0.0f, 25.0f, 100.0f, 1, 1.16f },
                        { 361469, K::DamageSingle, 0, 0.0f, 25.0f },
                    },
                    { { 361469, K::DamageSingle, 0, 0.0f, 25.0f } },
                    true
                }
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

    char const* GetSpecProfileIssue(AssistSpecProfile const& profile)
    {
        auto const& profiles = GetAllSpecProfiles();
        size_t index = static_cast<size_t>(profile.spec);
        std::string_view token = profile.shortName;
        if (index >= profiles.size() || &profiles[index] != &profile || profile.starterSpells.empty() ||
            token.empty() || token.size() > 16 || token == "auto" || token == "default" || token.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789_") != std::string_view::npos)
            return "invalid registry entry";

        for (AssistSpecProfile const& other : profiles)
            if (&other != &profile && (other.spec == profile.spec || other.specialization == profile.specialization ||
                other.creatureEntry == profile.creatureEntry || std::string_view(other.shortName) == profile.shortName))
                return "duplicate registry entry";

        ChrSpecializationEntry const* specialization = sChrSpecializationStore.LookupEntry(static_cast<uint32>(profile.specialization));
        if (!specialization || specialization->ClassID != profile.unitClass)
            return "ChrSpecialization class mismatch";

        ChrSpecializationRole role = ChrSpecializationRole::Dps;
        if (profile.role == AssistRole::Tank)
            role = ChrSpecializationRole::Tank;
        else if (profile.role == AssistRole::Healer)
            role = ChrSpecializationRole::Healer;

        if (specialization->GetRole() != role)
            return "ChrSpecialization role mismatch";

        CreatureTemplate const* creature = sObjectMgr->GetCreatureTemplate(profile.creatureEntry);
        if (!creature || creature->Models.empty() || sObjectMgr->GetScriptName(creature->ScriptID) != "npc_northgate_assist")
            return "missing or invalid creature template";

        if (profile.dataBacked && profile.petPolicy != AssistPetPolicy::None)
        {
            CreatureTemplate const* proxy = sObjectMgr->GetCreatureTemplate(ASSIST_SUMMON_ENTRY);
            if (!proxy || sObjectMgr->GetScriptName(proxy->ScriptID) != "npc_northgate_assist_summon" ||
                !IsAssistSummonSourceAvailable(ASSIST_SUMMON_ENTRY))
                return "missing companion summon proxy";
            if (profile.petPolicy == AssistPetPolicy::Fixed && !IsAssistSummonSourceAvailable(profile.petEntry))
                return "missing or invalid fixed summon";
        }

        for (AssistSpellDef const& spell : profile.starterSpells)
            if (!sSpellMgr->GetSpellInfo(spell.spellId, DIFFICULTY_NONE))
                return "missing starter spell";

        if (UsesStageFourCombat(profile.spec))
            if (char const* issue = GetStageFourProfileIssue(profile))
                return issue;

        if (IsEvoker(profile.spec))
            if (char const* issue = GetEvokerProfileIssue(profile))
                return issue;

        if (profile.dataBacked)
        {
            auto rotations = Rotations.load();
            if (!rotations || (*rotations)[index].empty())
                return "missing rotation data";
        }

        return nullptr;
    }

    void LogAssistCatalog(uint32 missingPairings)
    {
        auto rotations = Rotations.load();
        auto passives = Passives.load();
        uint32 specs = 0, rotationSpecs = 0, rotationRows = 0, passiveSpecs = 0, templates = 0;
        uint32 missing = missingPairings;
        for (AssistSpecProfile const& profile : GetAllSpecProfiles())
        {
            size_t index = static_cast<size_t>(profile.spec);
            bool hasRotation = rotations && !(*rotations)[index].empty();
            bool hasPassive = passives && (*passives)[index].rampStart;
            CreatureTemplate const* creature = sObjectMgr->GetCreatureTemplate(profile.creatureEntry);
            bool hasTemplate = creature && !creature->Models.empty() &&
                sObjectMgr->GetScriptName(creature->ScriptID) == "npc_northgate_assist";
            if (char const* issue = GetSpecProfileIssue(profile))
            {
                TC_LOG_ERROR("server.loading", "NorthgateAssist: {} (creature_template {}): {}", profile.shortName, profile.creatureEntry, issue);
                if (hasRotation && hasTemplate)
                    ++missing;
            }
            else
                ++specs;
            if (hasRotation)
            {
                ++rotationSpecs;
                rotationRows += uint32((*rotations)[index].size());
            }
            if (hasPassive)
                ++passiveSpecs;
            if (hasTemplate)
                ++templates;
            missing += !hasRotation + !hasPassive + !hasTemplate;
        }

        uint32 expected = uint32(AssistSpec::Count);
        uint32 registered = uint32(GetAllSpecProfiles().size());
        missing += registered > expected ? registered - expected : expected - registered;
        TC_LOG_INFO("server.loading", ">> NorthgateAssist catalog: specs {}/{}, rotations {}/{} ({} rows), passives {}/{}, templates {}/{}, missing items {} (pairings {})",
            specs, expected, rotationSpecs, expected, rotationRows, passiveSpecs, expected, templates, expected, missing, missingPairings);
    }

    void LoadAssistPassives()
    {
        auto passives = std::make_shared<PassiveProfiles>();
        QueryResult result = WorldDatabase.Query(
            "SELECT `Spec`, `DamageDone`, `HealingDone`, `DamageTaken`, `ActionSpeed`, `RampStart`, `RampEnd`, `BuildSource` "
            "FROM (SELECT 1) AS seed LEFT JOIN `northgate_assist_passive` ON TRUE");
        if (!result)
        {
            TC_LOG_INFO("server.loading", "NorthgateAssist: no passive rows read; keeping current passives");
            return;
        }

        auto const& profiles = GetAllSpecProfiles();
        uint32 count = 0;
        do
        {
            Field* fields = result->Fetch();
            if (fields[0].IsNull())
                break; // An existing but empty table clears the active passive modifiers.

            std::string token = fields[0].GetString();
            auto profile = std::ranges::find_if(profiles, [&](AssistSpecProfile const& p) { return token == p.shortName; });
            PassiveProfile row
            {
                { fields[1].GetFloat(), fields[2].GetFloat(), fields[3].GetFloat(), fields[4].GetFloat() },
                fields[5].GetUInt8(), fields[6].GetUInt8()
            };
            auto isBounded = [](float multiplier, float lower)
            {
                return multiplier >= lower && multiplier <= 1.15f;
            };
            if (profile == profiles.end() || !row.rampStart || (row.rampEnd && row.rampEnd <= row.rampStart) ||
                fields[7].GetString().empty() || !isBounded(row.modifiers.damageDone, 0.85f) ||
                !isBounded(row.modifiers.healingDone, 0.85f) || !isBounded(row.modifiers.damageTaken, 0.85f) ||
                !isBounded(row.modifiers.actionSpeed, 1.0f))
            {
                TC_LOG_ERROR("sql.sql", "northgate_assist_passive: invalid row for '{}'; keeping current passives", token);
                return;
            }

            (*passives)[static_cast<size_t>(profile->spec)] = row;
            ++count;
        } while (result->NextRow());

        Passives.store(passives);
        TC_LOG_INFO("server.loading", ">> NorthgateAssist: loaded {} passive profiles", count);
    }

    AssistPassiveModifiers GetAssistPassives(AssistSpec spec, uint8 level)
    {
        auto passives = Passives.load();
        if (!passives)
            return {};

        PassiveProfile const& row = (*passives)[static_cast<size_t>(spec)];
        if (level <= row.rampStart || !row.rampStart)
            return {};

        uint32 end = row.rampEnd ? row.rampEnd : sWorld->getIntConfig(CONFIG_MAX_PLAYER_LEVEL);
        if (end <= row.rampStart)
            return {};

        float progress = static_cast<float>(std::min<uint32>(level, end) - row.rampStart) / (end - row.rampStart);
        return
        {
            std::lerp(1.0f, row.modifiers.damageDone, progress),
            std::lerp(1.0f, row.modifiers.healingDone, progress),
            std::lerp(1.0f, row.modifiers.damageTaken, progress),
            std::lerp(1.0f, row.modifiers.actionSpeed, progress)
        };
    }

    std::shared_ptr<std::vector<AssistSpellDef> const> GetAssistRotation(AssistSpec spec, uint8 level)
    {
        AssistSpecProfile const& profile = GetSpecProfile(spec);
        auto rotations = Rotations.load();
        if (rotations)
        {
            auto const& rows = (*rotations)[static_cast<size_t>(profile.spec)];
            if (level >= 5 || std::ranges::any_of(rows, [level](AssistSpellDef const& spell) { return spell.minLevel <= level; }))
                return { rotations, &rows };
        }
        return { std::shared_ptr<RotationLists const>{}, &profile.starterSpells };
    }

    void LoadAssistRotations()
    {
        auto rotations = std::make_shared<RotationLists>();
        QueryResult result = WorldDatabase.Query(
            "SELECT `Spec`, `Priority`, `SpellID`, `Kind`, `MinLevel`, `Conditions`, `LearnLevel` "
            "FROM `northgate_assist_rotation` ORDER BY `Spec`, `Priority`");
        if (!result)
        {
            TC_LOG_INFO("server.loading", "NorthgateAssist: no rotation rows read; keeping current rotations");
            return;
        }

        uint32 count = 0;
        uint32 levelCap = sWorld->getIntConfig(CONFIG_MAX_PLAYER_LEVEL);
        do
        {
            Field* fields = result->Fetch();
            std::string specName = fields[0].GetString();
            uint16 priority = fields[1].GetUInt16();
            uint32 spellId = fields[2].GetUInt32();
            std::string kindName = fields[3].GetString();
            uint8 minLevel = fields[4].GetUInt8();
            std::string conditions = fields[5].GetString();
            uint8 learnLevel = fields[6].GetUInt8();
            // An unannotated custom row retains its existing unlock level.
            if (!learnLevel)
                learnLevel = minLevel;
            auto const& profiles = GetAllSpecProfiles();
            auto profile = std::ranges::find_if(profiles, [&](AssistSpecProfile const& p) { return specName == p.shortName; });
            std::optional<AssistSpellKind> kind = ParseSpellKind(kindName);
            if (profile == profiles.end() || !kind || !minLevel || learnLevel > minLevel)
            {
                TC_LOG_WARN("sql.sql", "northgate_assist_rotation: invalid row ({}, priority {}, kind '{}', learns {}, unlocks {}); keeping current rotations",
                    specName, priority, kindName, learnLevel, minLevel);
                return;
            }

            SpellInfo const* info = sSpellMgr->GetSpellInfo(spellId, DIFFICULTY_NONE);
            if (!info)
            {
                TC_LOG_WARN("sql.sql", "northgate_assist_rotation: missing spell {} ({}, priority {}); keeping current rotations", spellId, specName, priority);
                return;
            }
            if (IsEvoker(profile->spec) && info->IsEmpowerSpell() && !IsEvokerEmpowerAction(profile->spec, spellId, *kind))
            {
                TC_LOG_WARN("sql.sql", "northgate_assist_rotation: unsupported empower action {} ({}, priority {}); keeping current rotations", spellId, specName, priority);
                return;
            }

            AssistSpellDef def;
            def.spellId = spellId;
            def.kind = *kind;
            def.minLevel = minLevel;
            def.learnLevel = learnLevel;
            if (minLevel > levelCap)
                TC_LOG_WARN("sql.sql", "northgate_assist_rotation: {} spell {} (priority {}) unlocks above the configured cap {}", specName, spellId, priority, levelCap);
            std::string_view invalidToken;
            if (!ParseConditions(conditions, def, invalidToken))
            {
                TC_LOG_WARN("sql.sql", "northgate_assist_rotation: invalid condition '{}' ({}, priority {}, spell {}); keeping current rotations",
                    invalidToken, specName, priority, spellId);
                return;
            }

            for (AssistCondition const& condition : def.conditions)
                if ((condition.kind == AssistConditionKind::TargetMissingAura || condition.kind == AssistConditionKind::SelfMissingAura ||
                    condition.kind == AssistConditionKind::SelfHasAura || condition.kind == AssistConditionKind::TargetAuraRefresh ||
                    condition.kind == AssistConditionKind::SelfAuraStacksBelow) &&
                    !sSpellMgr->GetSpellInfo(condition.value, DIFFICULTY_NONE))
                {
                    TC_LOG_ERROR("sql.sql", "northgate_assist_rotation: unknown aura {} ({}, priority {}, spell {}); keeping current rotations",
                        condition.value, specName, priority, spellId);
                    return;
                }

            def.opener = std::ranges::any_of(def.conditions, [](AssistCondition const& condition)
            {
                return condition.kind == AssistConditionKind::Stealthed;
            });

            // Profile tuning sets range and budget. DB rows supply priority, eligibility and unlock rules.
            auto legacy = std::ranges::find_if(profile->legacySpells, [&](AssistSpellDef const& old)
            {
                return old.spellId == spellId && old.kind == *kind && old.opener == def.opener;
            });
            if (legacy != profile->legacySpells.end())
            {
                def.cooldownMs = legacy->cooldownMs;
                def.minRange = legacy->minRange;
                def.maxRange = legacy->maxRange;
                def.powerMultiplier = legacy->powerMultiplier;
                if (std::ranges::none_of(def.conditions, [](AssistCondition const& condition)
                    { return condition.kind == AssistConditionKind::TargetHp || condition.kind == AssistConditionKind::SelfHp; }))
                    def.hpThresholdPct = legacy->hpThresholdPct;
                if (std::ranges::none_of(def.conditions, [](AssistCondition const& condition) { return condition.kind == AssistConditionKind::Enemies; }))
                    def.minTargets = legacy->minTargets;
            }
            else
            {
                def.cooldownMs = info->GetRecoveryTime();
                // Retry cooldown-free DoTs at their normal refresh interval if the aura fails to apply.
                if (!def.cooldownMs && std::ranges::any_of(def.conditions, [](AssistCondition const& condition)
                    { return condition.kind == AssistConditionKind::TargetMissingAura; }))
                    def.cooldownMs = static_cast<uint32>(std::max(0, info->GetMaxDuration()));
                def.minRange = info->GetMinRange(info->IsPositive());
                def.maxRange = info->GetMaxRange(info->IsPositive());
                if (def.maxRange <= 0.0f)
                    def.maxRange = *kind == AssistSpellKind::DamageAoe ? 8.0f : std::max(5.0f, profile->preferredRange);
            }
            (*rotations)[static_cast<size_t>(profile->spec)].push_back(std::move(def));
            ++count;
        } while (result->NextRow());

        auto previous = Rotations.load();
        for (AssistSpecProfile const& profile : GetAllSpecProfiles())
        {
            size_t index = static_cast<size_t>(profile.spec);
            if ((*rotations)[index].empty() && (!profile.dataBacked || (previous && !(*previous)[index].empty())))
            {
                TC_LOG_WARN("server.loading", "NorthgateAssist: missing rotation for {}; keeping current rotations", profile.shortName);
                return;
            }
        }

        Rotations.store(rotations);
        TC_LOG_INFO("server.loading", ">> NorthgateAssist: loaded {} rotation rows", count);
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
