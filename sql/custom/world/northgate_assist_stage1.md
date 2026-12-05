# NorthgateAssist Stage 1 data audit

Source client is 12.1.5.70961. Spell IDs and owner spec IDs were checked against the local ruRU DB2 extraction. Companion templates 950000–950007 are present in the local world database with the companion script. The examined local hotfix spell levels and grants have no overrides for these rows.

`SpecializationSpells` grants use effective `SpellLevel` and spec selection at level 10. Automatic class skill grants use the greater of `BaseLevel` and `SpellLevel`. Talent eligibility uses the linked class tree, spec visibility, prerequisite path and talent currency. Early class points arrive at 10, 12, 14 and onward. Early spec points arrive at 11, 13, 15 and onward. A tier requiring 8 or 20 spent points starts at class level 26 or 50, or spec level 27 or 51, respectively. Talent paths and form variants are curated where leveling spellbook behavior needs a client check.

Every seeded rotation unlock is the first multiple of five at or above the learn level. Below the first milestone, legal level-one starter spells come from the registry. Feral uses melee swings until Shred and Cat Form become eligible at level 5. Duplicate priority rows for the same action share the unlock. Holy Flash Heal covers the prior Heal triage threshold.

Rows marked retired are removed only if they match the original default exactly. Archived cast records alone do not establish player eligibility. Replaced spell IDs keep their original priorities and target conditions.

| Spec | Original ID | Stage 1 ID | Ability | Learn | Unlock | Evidence |
| --- | ---: | ---: | --- | ---: | ---: | --- |
| prot | 12975 | retired | Last Stand | — | — | Legacy talent absent from the Warrior class tree 850 |
| prot | 871 | 871 | Shield Wall | 27 | 30 | Trait node 90302, 8 prior spec points, linked through Strategist |
| prot | 190456 | 190456 | Ignore Pain | 11 | 15 | Trait node 90295, Protection root |
| prot | 2565 | 2565 | Shield Block | 6 | 10 | Warrior skill 840, automatic, SpellLevels 6/6 |
| prot | 355 | 355 | Taunt | 8 | 10 | Warrior skill 840, automatic, SpellLevels 0/8 |
| prot | 6552 | 6552 | Pummel | 7 | 10 | Warrior skill 840, automatic, SpellLevels 7/7 |
| prot | 100 | 100 | Charge | 2 | 5 | Warrior skill 840, automatic, SpellLevels 2/2 |
| prot | 57755 | 57755 | Heroic Throw | 10 | 10 | Warrior skill 840, automatic, SpellLevels 10/10 |
| prot | 107574 | 107574 | Avatar | 51 | 55 | Trait node 90433, 20 prior spec points |
| prot | 1160 | 1160 | Demoralizing Shout | 13 | 15 | Trait node 90305, Ignore Pain prerequisite |
| prot | 6343 | 6343 | Thunder Clap on packs | 10 | 10 | Trait node 90343, links to granted class root |
| prot | 6572 | 6572 | Revenge on packs | 13 | 15 | Trait node 90298, Ignore Pain prerequisite |
| prot | 23922 | 23922 | Shield Slam | 3 | 5 | Warrior skill 840, automatic, SpellLevels 3/3 |
| prot | 6343 | 6343 | Thunder Clap on one target | 10 | 10 | Trait node 90343, links to granted class root |
| prot | 163201 | 163201 | Execute | 10 | 10 | Warrior skill 840, conditional automatic, SpellLevels 10/10 |
| prot | 1464 | 1464 | Slam | 1 | 5 | Warrior skill 840, automatic, SpellLevels 1/1 |
| holy | 19236 | 19236 | Desperate Prayer | 26 | 30 | Trait node 109012, 8 prior class points |
| holy | 2050 | 2050 | Holy Word: Serenity | 11 | 15 | Trait node 82638, Holy root |
| holy | 527 | 527 | Purify | 10 | 10 | SpecializationSpells for Holy, overrides 440006 |
| holy | 34861 | 34861 | Holy Word: Sanctify | 13 | 15 | Trait node 82631, Serenity prerequisite |
| holy | 596 | 596 | Prayer of Healing | 15 | 15 | Trait node 82632, Serenity then Sanctify |
| holy | 2061 | 2061 | Flash Heal | 3 | 5 | Priest skill 804, automatic, SpellLevels 3/3 |
| holy | 2060 | retired | Heal | — | — | Legacy Heal has no current spec, class-skill or talent grant |
| holy | 139 | retired | Renew | — | — | No active player trait node or class-skill grant for Renew |
| holy | 2006 | 2006 | Resurrection | 10 | 10 | Priest skill 804, conditional automatic, SpellLevels 0/10 |
| holy | 21562 | 21562 | Power Word: Fortitude | 6 | 10 | Priest skill 804, automatic, SpellLevels 6/6 |
| holy | 14914 | 14914 | Holy Fire | 10 | 10 | Class trait node 108730, Holy-only root, replaces Shadow Word: Pain |
| holy | 589 | 589 | Shadow Word: Pain | 2 | 5 | Priest skill 804, automatic, SpellLevels 2/2 |
| holy | 88625 | 88625 | Holy Word: Chastise | 13 | 15 | Trait node 82639, Serenity prerequisite |
| holy | 32379 | 32379 | Shadow Word: Death | 26 | 30 | Trait node 82712, 8 prior class points |
| holy | 585 | 585 | Smite | 1 | 5 | Priest skill 804, automatic, SpellLevels 1/1 |
| fury | 184364 | 184364 | Enraged Regeneration | 17 | 20 | Trait node 90395, Bloodthirst, Raging Blow, and predecessor |
| fury | 6552 | 6552 | Pummel | 7 | 10 | Warrior skill 840, automatic, SpellLevels 7/7 |
| fury | 100 | 100 | Charge | 2 | 5 | Warrior skill 840, automatic, SpellLevels 2/2 |
| fury | 1719 | 1719 | Recklessness | 31 | 35 | Trait node 90412, Rampage and an additional prerequisite past the 8-point gate |
| fury | 107574 | 107574 | Avatar | 53 | 55 | Trait node 90415 choice with Bladestorm, Avatar requires a predecessor past the 20-point gate |
| fury | 184367 | 184367 | Rampage | 27 | 30 | Trait node 90408, 8 prior spec points |
| fury | 385059 | 385059 | Odyn's Fury | 51 | 55 | Trait node 110203, 20 prior spec points |
| fury | 190411 | 190411 | Whirlwind | 10 | 10 | SpecializationSpells for Fury, overrides Whirlwind 1680 |
| fury | 280735 | 5308 | Execute (Fury) | 10 | 10 | Use learned Fury Execute 5308 from SpecializationSpells in place of its legacy cast ID |
| fury | 23881 | 23881 | Bloodthirst | 11 | 15 | Trait node 90392, Fury root |
| fury | 85288 | 85288 | Raging Blow | 13 | 15 | Trait node 90396, Bloodthirst prerequisite |
| fury | 1464 | 1464 | Slam while Bloodthirst is on cooldown | 1 | 5 | Warrior skill 840, automatic, SpellLevels 1/1 |
| frost | 45438 | 45438 | Ice Block | 11 | 15 | Class trait node 62122 via Frost’s granted barrier node, inherits the conservative barrier floor |
| frost | 11426 | 11426 | Ice Barrier | 11 | 15 | Granted Frost trait node 62117, preserve SpellLevel 11 eligibility |
| frost | 2139 | 2139 | Counterspell | 7 | 10 | Mage skill 904, automatic, SpellLevels 7/7 |
| frost | 153595 | retired | Comet Storm | — | — | Legacy Comet Storm ID has no player unlock, current talent 1247777 was outside the decoded MID1 picks |
| frost | 44614 | 44614 | Flurry | 19 | 20 | Trait node 62178 via Ice Lance, Blizzard and Permafrost, SpellLevel 19 |
| frost | 205021 | 205021 | Ray of Frost | 27 | 30 | Trait node 62153, 8 prior spec points |
| frost | 84714 | 84714 | Frozen Orb | 17 | 20 | Trait node 62177 via Ice Lance, Fingers of Frost and node 109915 |
| frost | 190356 | 190356 | Blizzard | 13 | 15 | Trait node 108864, Ice Lance prerequisite |
| frost | 120 | 120 | Cone of Cold | 18 | 20 | Mage skill 904, automatic, SpellLevels 18/18 |
| frost | 30455 | 30455 | Ice Lance | 11 | 15 | Trait node 62176, Frost root and SpellLevel 10 |
| frost | 116 | 116 | Frostbolt | 1 | 5 | Mage skill 904, automatic, SpellLevels 1/1 |
| bm | 186265 | 186265 | Aspect of the Turtle | 8 | 10 | Hunter skill 795, automatic, SpellLevels 8/8 |
| bm | 109304 | 109304 | Exhilaration | 9 | 10 | Hunter skill 795, automatic, SpellLevels 9/9 |
| bm | 147362 | 147362 | Counter Shot | 18 | 20 | Class trait node 102292, SpellLevel 18 covers predecessor chain |
| bm | 19574 | 19574 | Bestial Wrath | 20 | 20 | Trait node 102340, Kill Command, Barbed Shot, Stomp path and SpellLevel 20 |
| bm | 217200 | 217200 | Barbed Shot | 13 | 15 | Trait node 102377, Kill Command prerequisite and SpellLevel 12 |
| bm | 2643 | retired | Multi-Shot | — | — | Legacy Multi-Shot has no live BM talent or class-skill grant, pet cleave belongs to Stage 3 |
| bm | 53351 | retired | Kill Shot | — | — | Kill Shot is scoped to the Marksmanship spec set on current trait node 109490 |
| bm | 193455 | 193455 | Cobra Shot | 17 | 20 | Trait node 102354, Kill Command, Barbed Shot and Stomp or War Orders |
| bm | 56641 | 56641 | Steady Shot | 1 | 5 | Hunter skill 795, automatic, SpellLevels 1/1 |
| disc | 19236 | 19236 | Desperate Prayer | 26 | 30 | Trait node 109012, 8 prior class points |
| disc | 17 | 17 | Power Word: Shield | 4 | 5 | Priest skill 804, automatic, SpellLevels 4/4 |
| disc | 527 | 527 | Purify | 10 | 10 | SpecializationSpells for Discipline, overrides 440006 |
| disc | 194509 | 194509 | Power Word: Radiance | 13 | 15 | Trait node 82593, Atonement node 82594 prerequisite |
| disc | 2061 | 2061 | Flash Heal | 3 | 5 | Priest skill 804, automatic, SpellLevels 3/3 |
| disc | 2006 | 2006 | Resurrection | 10 | 10 | Priest skill 804, conditional automatic, SpellLevels 0/10 |
| disc | 21562 | 21562 | Power Word: Fortitude | 6 | 10 | Priest skill 804, automatic, SpellLevels 6/6 |
| disc | 589 | 589 | Shadow Word: Pain | 2 | 5 | Priest skill 804, automatic, SpellLevels 2/2 |
| disc | 8092 | 8092 | Mind Blast | 10 | 10 | Class trait node 82713, Discipline-visible root |
| disc | 47540 | 47540 | Penance | 11 | 15 | SpecializationSpells for Discipline, SpellLevel 11 |
| disc | 32379 | 32379 | Shadow Word: Death | 26 | 30 | Trait node 82712, 8 prior class points |
| disc | 585 | 585 | Smite | 1 | 5 | Priest skill 804, automatic, SpellLevels 1/1 |
| rogue | 185311 | 185311 | Crimson Vial | 8 | 10 | Rogue skill 921, automatic, SpellLevels 8/8 |
| rogue | 1766 | 1766 | Kick | 6 | 10 | Rogue skill 921, automatic, SpellLevels 6/6 |
| rogue | 36554 | retired | Shadowstep | — | — | Legacy Shadowstep and archived visible aliases have no live Subtlety node or automatic class-skill grant |
| rogue | 121471 | 121471 | Shadow Blades | 42 | 45 | Trait node 90726 via Find Weakness, SpellLevel 42 |
| rogue | 185438 | 185438 | Shadowstrike opener | 10 | 10 | SpecializationSpells for Subtlety, overrides 8676 |
| rogue | 280719 | 280719 | Secret Technique | 25 | 25 | SpecializationSpells for Subtlety, SpellLevel 25 |
| rogue | 197835 | 197835 | Shuriken Storm | 11 | 15 | SpecializationSpells for Subtlety, SpellLevel 11 |
| rogue | 196819 | 196819 | Eviscerate | 2 | 5 | Rogue skill 921, automatic, SpellLevels 2/2 |
| rogue | 53 | 53 | Backstab | 12 | 15 | SpecializationSpells for Subtlety, overrides Sinister Strike 1752 |
| rogue | 1752 | 1752 | Sinister Strike | 1 | 5 | Rogue skill 921, automatic, SpellLevels 1/1 |
| feral | 61336 | 61336 | Survival Instincts | 32 | 35 | Trait node 82116, 8 prior spec points and SpellLevel 32 |
| feral | 106839 | 106839 | Skull Bash | 26 | 30 | Class trait node 82242, 8 prior class points and SpellLevel 26 |
| feral | 49376 | 49376 | Wild Charge (Cat Form) | 26 | 30 | Cat cast variant of the Wild Charge talent at class node 82198, 8 prior class points |
| feral | 106951 | 343223 | Berserk | 33 | 35 | Use trait spell 343223 from node 82101, gated by Survival Instincts and 8 prior spec points |
| feral | 5217 | 5217 | Tiger's Fury | 11 | 15 | Trait node 82124, Feral root |
| feral | 1822 | 1822 | Rake from Prowl | 10 | 10 | Trait node 82199 is granted to Feral, SpellLevel 10 |
| feral | 1822 | 1822 | Rake bleed upkeep | 10 | 10 | Trait node 82199 is granted to Feral, SpellLevel 10 |
| feral | 1079 | 1079 | Rip bleed upkeep | 21 | 25 | Granted trait node 82222, Rake prerequisite and SpellLevel 21 |
| feral | 22568 | 22568 | Ferocious Bite | 7 | 10 | Druid skill 798, automatic, SpellLevels 7/7 |
| feral | 106785 | 106785 | Swipe | 10 | 10 | Cat Swipe variant of 213764, Feral class-tree node 82223 after granted Rake |
| feral | 5221 | 5221 | Shred | 5 | 5 | Druid skill 798, automatic, requires Cat Form 768, also learned at 5 |


## Profile provenance and passive estimates

MID1 is the chosen starting build for the six available profiles. The hashes identify the supplied local profile files. The talent strings were cross-checked against the class trees for the listed passive effects. The Hunter and Mage exports have some choice nodes that differ from the extracted client tree. Holy and Discipline use curated 257 and 256 roles from the local Priest tree. The factors are coarse estimates, with active effects, gear, and pet damage excluded.

| Spec | Damage done | Healing done | Damage taken | Action speed | Build evidence |
| --- | ---: | ---: | ---: | ---: | --- |
| prot | 1.04 | 1.00 | 0.94 | 1.02 | MID1_Warrior_Protection.simc (`a37b91ff4ecfb1b3`). One-Handed Weapon Specialization 382895, Reinforced Plates 382939 and Endurance Training 384063. |
| holy | 1.00 | 1.07 | 0.98 | 1.00 | Curated Holy 257 / 12.1.5.70961 (`DB2 tree 795`). Holy Word and Flash Heal tree. Estimate passive throughput around Improved Flash Heal 393870 and a small shared Priest durability allowance. |
| fury | 1.06 | 1.00 | 0.98 | 1.03 | MID1_Warrior_Fury.simc (`f87c68d1e7152d68`). Dual Wield Specialization 382900, Reinforced Plates 382939 and the selected passive attack cadence effects. |
| frost | 1.06 | 1.00 | 0.98 | 1.02 | MID1_Mage_Frost.simc (`f1c00c8311ce3ca7`). Selected Freezing/Shatter talents and Haste enchantment trait 382293. Excludes Water Elemental output and active barriers. |
| bm | 1.06 | 1.00 | 0.98 | 1.03 | MID1_Hunter_Beast_Mastery.simc (`c1e2c2eaa96b1008`). Unnatural Causes 459527, Rapid Recharge 1272136 and Padded Armor 459450. Estimate the companion contribution with the pet budget excluded. |
| disc | 1.03 | 1.06 | 0.98 | 1.00 | Curated Discipline 256 / 12.1.5.70961 (`DB2 tree 795`). Penance and Radiance tree with Improved Flash Heal 393870. Atonement baseline is already modeled, so the estimate excludes its transfer coefficient. |
| rogue | 1.06 | 1.00 | 0.97 | 1.03 | MID1_Rogue_Subtlety.simc (`c4174928d8618d78`). Lethality 382238, Alacrity 193539 and Cheat Death 31230. Model the last as a small average durability benefit. |
| feral | 1.06 | 1.00 | 0.98 | 1.02 | MID1_Druid_Feral.simc (`46e173dcea0fa238`). Soul of the Forest 158476, Omen of Clarity 16864 and Thick Hide 16931. Excludes Tiger’s Fury and Berserk actives. |


All four factors ramp from neutral at level 10 to the configured player cap. Action speed shortens only the companion GCD, with the per-action damage and healing budget adjusted for the reduced interval. Spell casts, channels and individual cooldowns keep their existing timing. The healing factor applies before absorptions and health application. Creature cast results, the talent-path estimates, and low/mid/cap combat tuning are for the in-game review.

The two build-dependent owner matchups use Hunter Unbreakable Bond (1223323, Marksmanship talent at node 104127) and Frost Summon Water Elemental (31687, node 108850, summon-pet effect with unlimited duration). Both use the owner spellbook and disregard active pet state.
