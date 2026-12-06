# NorthgateAssist Stage 3

Apply `northgate_assist_stage3.sql` to the world schema after Stage 2, then restart worldserver with the Stage 3 code. The normal CMake configure step discovers `AssistSummons.cpp`. Use a fresh configure if building from an existing generated project. The existing addon catalog and character preference schema support the eight additions. Owner pairing rows already cover these specs and keep their Stage 1 defaults.

| Entry | Token | Specialization ID | Rows | Permanent summon |
| ---: | --- | ---: | ---: | --- |
| 950017 | `surv` | 255 | 10 | Zone beast from level 1 |
| 950018 | `mm` | 254 | 10 | Petless Marksmanship loadout |
| 950019 | `aff` | 265 | 10 | Felhunter 417 at level 25 |
| 950020 | `demo` | 266 | 8 | Felguard 17252 at level 10 |
| 950021 | `destro` | 267 | 11 | Imp 416 at level 5 |
| 950022 | `blood` | 250 | 12 | |
| 950023 | `dk_frost` | 251 | 10 | |
| 950024 | `unholy` | 252 | 11 | Risen Ghoul 26125 at level 15 |

Entry 950025 is the combat proxy for companion summons. The world DB showed no template, difficulty, model, equipment or spawn collision at 950017–950025. The eight companion templates use existing NPC displays and weapon items at levels 1–30, 31–60 and 61+. SQL keeps custom rotation priorities, passive values, overlapping appearance ranges, pet defaults and pairings. Beast Mastery uses the existing 950004 profile and gains Kill Command in slot 55 and a second zone beast at level 55 from Beastly Companion. Frost Mage uses the existing 950003 profile and gains a persistent Water Elemental at level 55.

## Hunter beast selection and lifecycle

At world startup the controller reads spawn zone and area IDs asynchronously from the world DB, then indexes the loaded `CreatureData` in 1 ms slices on the world thread. It checks stored IDs against AreaTable and groups spawns without a usable zone by their map grid. Hunters use their player's cached zone and try the current grid when the zone has no eligible beasts. The index keeps one provenance GUID per species and phase in each bucket and logs the candidate count, bucket count and elapsed time when it is ready. Hunters use default pets during warmup.

Candidates use the source template and spawn difficulty, an actual visible client display, and `CreatureTemplate::IsTameable`. The index excludes vehicle and boss templates, event and pooled spawns, conditional spawn groups and personal phases. It uses the owner's current difficulty, non-personal phase visibility and terrain layer. Beast Mastery can select exotics at level 10, the level of its Exotic Beasts specialization grant 53270. Survival uses non-exotic beasts. A stable owner/map/zone seed picks among eligible species. A hunter keeps a still-eligible pet in the same zone and prefers a different species on a zone or map transition when alternatives exist. An eligible singleton can be summoned again using its new zone provenance.

Empty buckets use `northgate_assist_default_pet`. The 17 seeds include faction defaults and race-specific picks. Alliance uses Young Wolf 299 in Northshire, Horde uses Mottled Boar 3098 in Durotar, and neutral Pandaren use Pei-Wu Tiger 55946. Race rows cover Human, Dwarf, Night Elf, Gnome, Draenei, Worgen, both faction-aligned Pandaren, Orc, Undead, Tauren, Troll, Goblin and Blood Elf. The picks include Small Crag Boar, Nightsaber, Vale Moth, Wary Mastiff, Decrepit Darkhound, Prairie Wolf, Jungle Cat and Springpaw Cub. The faction row covers owners without a race-specific seed.

The controller has two summon slots. Beast Mastery uses its second slot for Beastly Companion. The Warlocks and Unholy use it for timed summons. A proxy uses the source appearance with the controller's AI, companion faction, owner phase, half the companion's maximum health, and a 35-yard leash. It follows and assists the squad's combat target in PvE. Persistent summons return after an eight-second retry interval following pet death or a failed spawn. The owner's zone hook changes the hunter's pet before issuing further orders. The companion update checks phase, leash, owner liveness and map ownership. Companion reset, death, dismiss, swap and logout clear the summon slots. Map transfer removes old companions and their summons on the previous map and carries the old beast entry into selection on the new map. A respawn creates a fresh controller. Proxies stay outside both the virtual party and player pet slots.

Pet and guardian output is allocated before the companion's melee and ability split. The reserved shares are 27% for BM, 22% for Survival, 17% for Affliction, 26% for Demonology, 16% for Destruction, 20% for Unholy and 13% for Frost Mage. Once the secondary summon unlocks, its attacks use one quarter of that spec's reserved share. Each slot has a two-second attack allocation. Kill Command can deliver the pet's next swing early and debits the same timer. Damage from the proxy is capped at the allocated attack amount. Water Elemental, Imp, Darkglare and Tyrant use their bounded ranged bolt casts.

## Rotations and level evidence

MID1 is the chosen build reference. Hashes are SHA-256 prefixes of the supplied profile files. Damage, mitigation and action-speed passives are coarse estimates from the listed build effects and ramp from level 10 to the configured cap. The SQL stores audited or conservatively curated learn floors and five-level milestones. Starters use Steady Shot 56641, Shadow Bolt 686 or Rune Strike 316239 from the class grants. Core early utility, linked builders and spenders, and single-target and pack rows for the same action can share a milestone.

| Token | MID1 profile suffix and hash | Priority and passive evidence |
| --- | --- | --- |
| `surv` | Hunter_Survival `f9a58fbeb8827096` | Harpoon, Muzzle, Wildfire Bomb, Kill Command and Raptor Strike with Tip of the Spear, then Takedown. Passive estimates use Spearhead-side physical bonuses, Guerrilla Tactics 264332 and Quilted Armor 459450. |
| `mm` | Hunter_Marksmanship `110cd5afe5c45b40` | Trueshot, Kill Shot execute, Multi-Shot on packs, Aimed Shot, Rapid Fire and Arcane Shot. Precision and haste estimates use Precise Shots 260240, Elastic String 471366 and the class durability path. |
| `aff` | Warlock_Affliction `95d772f6e064293b` | Haunt and Agony, Corruption and Unstable Affliction refresh, Seed on packs, Darkglare and low-health Drain Soul. Contagion 453096 and Demonic Fortitude 386617 inform the passives. |
| `demo` | Warlock_Demonology `4fb452047ed982ec` | Shadow Bolt builds shards, Hand of Gul'dan spends them, its cast enables one instant Demonbolt, and the Tyrant uses the timed slot. Fixed demon uptime, Demonic Fortitude and the selected minion passives inform the estimates. |
| `destro` | Warlock_Destruction `fb2234fb4904e0e8` | Immolate upkeep, Conflagrate and Incinerate for shards, Chaos Bolt or Rain of Fire, Shadowburn execute, Soul Fire and Infernal. Selected spell throughput and class durability inform the passives. |
| `blood` | Death_Knight_Blood `4d76f73ca91896a3` | Dark Command, reactive Death Strike, Bone Shield upkeep, Heart Strike and pack Blood Boil or Death and Decay. Veteran of the Third War 48263 and Will of the Necropolis 206967 inform mitigation. |
| `dk_frost` | Death_Knight_Frost `783c3e2037e28062` | Two-handed Obliterate and Frost Strike, Rime on successful Obliterate hits, Howling Blast, Pillar of Frost and Remorseless Winter. Icy Talons 194878 and two-handed Frost bonuses inform the estimates. |
| `unholy` | Death_Knight_Unholy `a8d524275f2effaa` | Outbreak, Festering Strike and Scourge Strike, Death Coil and Sudden Doom, Epidemic on diseased packs, and Army's timed ghoul. Selected disease and minion throughput and class durability inform the passives. |

Hunter uses local Focus, Warlock uses tenths of a Soul Shard up to five, and DK uses six runes on three ten-second recharge lanes plus up to 100 Runic Power. Resources change on successful casts or accepted controller actions. Blood's Death Strike follows the native reactive formula and caps the heal at 12% of maximum health. The local extraction lacks recent-damage enabler 89832, so the companion records recent damage and uses heal effect 45470 on a confirmed hit. Marrowrend uses the loaded Bone Shield script. Frost uses native main-hand hit variants 222024 and 222026 so the two-handed setup fires one impact per action.

Hunter tree 774 provides Survival Kill Command 102255, Raptor Strike 102262, Wildfire Bomb 102264, Aimed Shot 103982 and Rapid Fire 103961. Harpoon and Marksmanship Multi-Shot are spec grants. Takedown and Trueshot use conservative post-gate milestones. Rapid Fire's 257045 hits share the channel's damage allocation. Wildfire Bomb uses its direct area damage variant 259587. The level-one Survival kit retains a ranged weapon for Steady Shot. BM's Kill Command 34026 is the level-10 root. Beastly Companion 386870 at node 102350 sits behind a 20-point gate, with a conservative level-55 companion unlock.

Warlock tree 720 and class skill 849 establish the core selection. Affliction uses the current Unstable Affliction 1259790 at node 109862. Demonology uses the Hand of Gul'dan impact 86040 and a bounded Demonic Core proc. The Rain of Fire script's 42223 hits share an eight-pulse, five-target cast allocation. Affliction Darkglare 103673 lasts 20 seconds, Demonology Tyrant 135002 lasts 15, and Destruction Infernal 89 uses a curated 20-second window. They take the companion proxy path in place of native guardian creation. Demonology and Destruction have legacy and current tree records locally, so the selections use the current nodes and the corresponding MID1 action priorities where serialization differs.

DK tree 750 and class skill 796 establish Rune Strike, Death and Decay, defensive grants and the early spec branches. Blood uses Heart Strike 76169, Marrowrend 76168, Blood Boil 76170 and Vampiric Blood 76173. Frost uses Frost Strike 76115, Obliterate 76116 and Howling Blast 76114. Rime's spec grant has a level-21 floor. Unholy uses Outbreak 76189, Scourge Strike 76190, Festering Strike and Epidemic spec grants, and Army node 76196 after the eight-point gate. Raise Dead uses the Unholy override 46584 and its ghoul template. Army uses one 30-second ghoul in the timed slot.

Frost Mage MID1 `f1c00c8311ce3ca7` selects node 108850 in tree 658 and calls Summon Water Elemental precombat. Spell 31687 has the level-12 spell floor, summon-pet effect for 78116 and duration entry 21 with unlimited duration. The trait also requires the 20-point gate and an upstream choice, so the companion activates the elemental at the conservative level-55 milestone. Waterbolt 31707 has a hostile damage effect. The player owner pairing continues to use known spell 31687 as its persistent pet build signal.

## Verification and rollback

Local verification uses MSVC syntax-only compilation of the module, local 12.1.5.70961 DB2 plus effective hotfix rows, and world DB template/equipment checks. MySQL 8.4 exercised the migration twice against temporary Stage 1/2 tables with representative custom rows. The rerun retained counts and the custom pairing, appearance, rotation, passive and default pet values. No matching hotfix level overrides were present for the selected actions.

Gameplay verification remains for zone and phase transitions, live map transfer, dispel/interrupt and proc timing, footwear and weapon rendering, aggregate damage, low-level unlock pacing, and the actual startup index count. The class rotation windows deliberately use bounded proxies and priorities. Spellbook-only hero interactions, multiple simultaneous Army ghouls and additional imp swarms are outside the released summon allocation. Native character and pet frame presentation should be checked in the client.

For rollback to Stage 2, archive the eight new tokens' rotation, appearance and passive rows from their active tables, and remove only the Stage 3 seed for BM Kill Command at priority 55 if it still matches that seed. Keep saved companion choices and the default pet table for reactivation. Existing pairing rows already work with the earlier catalog.
