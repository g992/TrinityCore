/*
 * NorthgateAssist - Unified AI Companion Engine for TrinityCore (Midnight)
 */

#ifndef NORTHGATE_ASSIST_TYPES_H
#define NORTHGATE_ASSIST_TYPES_H

#include "Define.h"
#include "ObjectGuid.h"
#include <memory>
#include <optional>
#include <string_view>
#include <vector>

enum class ChrSpecialization : uint32;

namespace NorthgateAssist
{
    constexpr uint32 CREATURE_ENTRY_BASE = 950000;
    constexpr float AugmentationPersonalShare = 0.85f;
    constexpr uint32 AugmentationEbonMight = 395152;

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
        HunterBeastMastery = 4,
        PriestDiscipline   = 5, // Heals through damage (Atonement)
        RogueSubtlety      = 6, // Stealth companion
        DruidFeral         = 7, // Stealth companion (cat form)
        WarriorArms        = 8,
        PaladinHoly        = 9,
        PaladinProtection  = 10,
        PaladinRetribution = 11,
        MageArcane         = 12,
        MageFire           = 13,
        RogueAssassination = 14,
        RogueOutlaw        = 15,
        PriestShadow       = 16,
        HunterSurvival     = 17,
        HunterMarksmanship = 18,
        WarlockAffliction  = 19,
        WarlockDemonology  = 20,
        WarlockDestruction = 21,
        DeathKnightBlood   = 22,
        DeathKnightFrost   = 23,
        DeathKnightUnholy  = 24,
        ShamanElemental        = 25,
        ShamanEnhancement      = 26,
        ShamanRestoration      = 27,
        MonkBrewmaster         = 28,
        MonkMistweaver         = 29,
        MonkWindwalker         = 30,
        DemonHunterHavoc       = 31,
        DemonHunterVengeance   = 32,
        DemonHunterDevourer    = 33,
        DruidBalance           = 34,
        DruidGuardian          = 35,
        DruidRestoration       = 36,
        EvokerDevastation      = 37,
        EvokerPreservation     = 38,
        EvokerAugmentation     = 39,

        Count
    };

    constexpr bool UsesStageFourCombat(AssistSpec spec)
    {
        return spec == AssistSpec::DruidFeral || spec >= AssistSpec::ShamanElemental;
    }

    constexpr bool IsEvoker(AssistSpec spec)
    {
        return spec >= AssistSpec::EvokerDevastation && spec <= AssistSpec::EvokerAugmentation;
    }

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
        Buff,
        Cooldown,   // offensive self-buff used on cooldown in combat (Avatar, Icy Veins, ...)
        GapCloser   // closes distance to the target (Charge, Shadowstep, ...)
    };

    enum class AssistConditionKind : uint8
    {
        TargetHp,
        SelfHp,
        OwnerHp,
        Enemies,
        TargetMissingAura,
        SelfMissingAura,
        SelfHasAura,
        Stealthed,
        InMelee,
        Tanking,
        Rime,
        TargetAuraRefresh,
        SelfAuraStacksBelow
    };

    struct AssistCondition
    {
        AssistConditionKind kind;
        uint32 value = 0;
        bool inclusive = false; // For HP comparisons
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
        float powerMultiplier = 1.0f;   // Relative strength of the ability (1.0 = average GCD ability)
        bool opener           = false;  // Only usable while the bot is stealthed (Ambush, Ravage, ...)
        uint8 minLevel        = 1;
        std::vector<AssistCondition> conditions = {};
        uint8 learnLevel       = 1;
    };

    enum class AssistPetPolicy : uint8
    {
        None,
        ZoneBeast,
        Fixed
    };

    enum class AssistFormPolicy : uint8
    {
        None,
        Cat,
        Bear,
        Moonkin
    };

    struct AssistPassiveModifiers
    {
        float damageDone = 1.0f;
        float healingDone = 1.0f;
        float damageTaken = 1.0f;
        float actionSpeed = 1.0f;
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
        uint8 unitClass;            // Classes enum, shown in party frames
        uint32 stealthSpell;        // Own stealth aura (0 = use generic companion stealth)
        float atonementPct;         // Share of damage dealt that heals the most injured ally (Discipline)
        ChrSpecialization specialization;
        AssistPetPolicy petPolicy;
        AssistFormPolicy formPolicy;
        std::vector<AssistSpellDef> legacySpells; // Existing per-action tuning
        std::vector<AssistSpellDef> starterSpells;
        bool dataBacked = false; // Data-backed profiles use real casts and are advertised only with rotation data
        uint32 petEntry = 0;
        uint8 petLevel = 1;
        float summonDamageShare = 0.0f;
        uint8 secondarySummonLevel = 0;
        uint32 petSpell = 0;
    };

    struct AssistConfig
    {
        bool enabled             = true;
        float damageScale        = 0.85f;
        float healScale          = 0.95f;
        float healthScale        = 1.00f;
        uint32 maxWorldBots      = 1;
        bool autoWorldCompanion  = true;  // Give every player one role-matched companion in the open world
        bool virtualParty        = false; // Experimental native party frames for visible, living companions
        float soloKillSeconds    = 22.0f; // Time a single DPS bot needs to kill a normal mob of owner's level alone
        uint32 stateUpdateMs     = 1000;  // Addon state push interval
        uint32 respawnSeconds    = 90;    // A dead companion comes back to its owner after this delay
        uint32 maxDungeonBots    = 4;
        uint32 maxRaidBots       = 19;
        uint32 reactionMs        = 200;
        uint32 gcdMs             = 1500;
    };

    AssistSpecProfile const& GetSpecProfile(AssistSpec spec);
    std::vector<AssistSpecProfile> const& GetAllSpecProfiles();
    char const* GetSpecProfileIssue(AssistSpecProfile const& profile);
    char const* GetStageFourProfileIssue(AssistSpecProfile const& profile);
    void LoadAssistRotations();
    void LoadAssistPassives();
    void LogAssistCatalog(uint32 missingPairings);
    char const* GetEvokerProfileIssue(AssistSpecProfile const& profile);
    bool IsEvokerEmpowerAction(AssistSpec spec, uint32 spellId, AssistSpellKind kind);
    void RegisterEvokerSpells();
    AssistPassiveModifiers GetAssistPassives(AssistSpec spec, uint8 level);
    std::shared_ptr<std::vector<AssistSpellDef> const> GetAssistRotation(AssistSpec spec, uint8 level);
    std::optional<AssistSpec> ParseSpecOrRole(std::string_view token);
    char const* RoleToString(AssistRole role);
    char const* ModeToString(AssistMode mode);
    char const* SpecToString(AssistSpec spec);
}

#endif // NORTHGATE_ASSIST_TYPES_H
