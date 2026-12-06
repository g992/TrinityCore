# NorthgateAssist Stage 4

Apply `northgate_assist_stage4.sql` to the world schema after Stage 3, then start worldserver with the Stage 4 code. Refresh the CMake configuration to discover `AssistStageFour.cpp` if reusing the existing build directory. Stage 4 uses the Stage 3 summon proxy at entry 950025. The existing addon catalog messages, class grouping, character preference schema and owner pairings cover this release.

| Entry | Token | Specialization | DB2 ID | Build reference |
| ---: | --- | --- | ---: | --- |
| 950026 | `ele` | Elemental Shaman | 262 | MID1 Shaman Elemental, `9deb02c1a7b6eb33` |
| 950027 | `enh` | Enhancement Shaman | 263 | MID1 Shaman Enhancement, `40f9d92b062c3536` |
| 950028 | `sha_resto` | Restoration Shaman | 264 | Curated Restoration, 12.1.5 |
| 950029 | `brew` | Brewmaster Monk | 268 | MID1 Monk Brewmaster, `d594c27a27d5acb8` |
| 950030 | `mist` | Mistweaver Monk | 270 | Curated Mistweaver, 12.1.5 |
| 950031 | `ww` | Windwalker Monk | 269 | MID1 Monk Windwalker, `edadc23fb9501f89` |
| 950032 | `havoc` | Havoc Demon Hunter | 577 | MID1 Demon Hunter Havoc, `145fec839c7f486d` |
| 950033 | `venge` | Vengeance Demon Hunter | 581 | MID1 Demon Hunter Vengeance, `ea260ab109dc529a` |
| 950034 | `devourer` | Devourer Demon Hunter | 1480 | MID1 Demon Hunter Devourer, `03a549d47456e3db` |
| 950035 | `balance` | Balance Druid | 102 | MID1 Druid Balance, `e0307bedaf8ea2a9` |
| 950036 | `guardian` | Guardian Druid | 104 | MID1 Druid Guardian, `808f54a866dcac51` |
| 950037 | `dru_resto` | Restoration Druid | 105 | Curated Restoration, 12.1.5 |

Hashes are SHA-256 prefixes of the supplied `simc/profiles/MID1_*.simc` files. Priority evidence also comes from the matching local default APLs and `apl_shaman.cpp`, `apl_monk.cpp` and `apl_demon_hunter.cpp`. The stage uses the existing DPS and healer throughput model. Passive values are coarse class and build estimates with a linear ramp from level 10 to the configured cap of 90. The estimates use the selected throughput and defensive paths, including Elemental overload and lightning, Enhancement Maelstrom Weapon, Monk combo and defenses, Demon Hunter talent throughput and mitigation, and Druid Eclipse, Rage and HoT support. Gear, consumables, implemented actives and proxy output are excluded from these estimates.

## Shaman

- **Elemental** maintains Flame Shock and builds Maelstrom with Lightning Bolt, Lava Burst and Chain Lightning. An owned Flame Shock enables a limited Lava Surge proc from confirmed spell hits. The rotation spends on Earth Shock or Earthquake for packs and uses the actual Elemental Ascendance aura 1219480. Capacitor Totem arms for two seconds and applies 118905 to up to five engaged PvE targets in reach. The selected Stormbringer references did not establish a Fire or Storm Elemental active for this kit.
- **Enhancement** builds Maelstrom Weapon with the Stormstrike hit pair, Lava Lash, Crash Lightning and an occasional melee proc. Five stacks enable an instant Lightning Bolt or Chain Lightning. The Totemic profile informs the Surging Totem window and its stationary capped pulse. The companion also uses one timed Spirit Wolf from the Feral Spirit branch represented in the local APL. Its swing allowance comes from the companion ability budget.
- **Restoration** uses Healing Surge for emergencies, Healing Wave for triage and Riptide for maintenance. Chain Heal and Healing Tide serve injured clusters. Healing Stream occupies the same stationary slot as Healing Tide. Purify Spirit follows its loaded magic and curse dispel masks. Ancestral Spirit and a light Flame Shock and Lightning Bolt weave round out the kit.

## Monk

- **Brewmaster** uses Energy for Keg Smash and Tiger Palm, then uses Blackout Kick and Breath of Fire on packs. Its ten-installment Stagger pool defers 30% of physical and 12% of magic damage after incoming mitigation, with a cap at half maximum health. Purifying Brew clears half the installments when the outstanding pool reaches 6% maximum health. The pool preserves deferred damage through combat exit. It clears with AI reset, death or despawn. The native Stagger formula reads player primary stats, which the creature path does not provide. Fortifying and Celestial Brew provide defensive recovery, and a timed Niuzao proxy assists on the companion's damage allocation.
- **Mistweaver** prioritizes emergency Vivify, maintains Enveloping and Renewing Mist, and uses Revival for a clustered emergency. Yu'lon pulses Soothing Breath to an injured eligible ally. Detox uses its actual dispel masks and Resuscitate handles out-of-combat deaths. Tiger Palm and Rising Sun Kick are the damage weave.
- **Windwalker** builds Chi with Tiger Palm and spends on Rising Sun Kick, Fists of Fury, Spinning Crane Kick and Blackout Kick. Alternating attacks earns the bounded Combo Strikes bonus. Zenith supplies a Chi and Energy window. Xuen is a timed guardian with a share of the companion's ability allocation.

## Demon Hunter

- **Havoc** builds Fury with Demon's Bite and spends on Chaos Strike, Blade Dance and Eye Beam. The native Metamorphosis transform aura enables Annihilation and Death Sweep variants. The controller applies only the transform effect of the player spell and keeps the local duration and resource accounting.
- **Vengeance** uses Shear and Fracture to generate Fury and souls. Soul Cleave spends both, with a bounded self-heal. Fel Devastation has a channel allocation. Fiery Brand, Demon Spikes and the Vengeance transform supply mitigation. Infernal Strike is a gap closer and Sigil of Flame covers packs.
- **Devourer** uses Consume and Reap to build Fury and route souls into Void Metamorphosis. The form drains Fury and has an 18-second ceiling. It uses Devour and Cull replacements, then spends its bounded soul pool on Collapsing Star. Void Ray and the close-range Hungering Slash impact cover packs. The ranged strategy closes for Slash when the pack, soul and recovery checks allow it.

## Druid

- **Balance** keeps its own Moonfire and Sunfire, tracks Solar and Lunar Eclipse and builds Astral Power through Wrath or Starfire. Starsurge spends on a primary target and Starfall spends into packs. Celestial Alignment opens a burst window. Moonkin form uses the native shapeshift effect and returns to the outfit after combat.
- **Guardian** uses the Bear form, Rage from attacks, Mangle and Thrash, and spends on Ironfur, Maul or reactive Frenzied Regeneration. Barkskin supplies emergency mitigation. Ironfur's player-stat armor effect has a companion-only physical reduction. Lunar Beam and Thrash cover clustered enemies.
- **Restoration** keeps one Lifebloom recipient and refreshes Rejuvenation by owned aura duration. Swiftmend requires one of the companion's HoTs. Regrowth handles triage and Wild Growth handles clusters. Ironbark protects an injured ally. Nature's Cure, Revive, Moonfire and Wrath round out the kit.
- **Feral** keeps its original entry, token and passive row. Cat Form starts at level 5. Prowl follows an idle hidden owner from level 15, with the original companion stealth fallback earlier. Confirmed Rake, Shred and Swipe hits build points on the current target. Rip and Ferocious Bite require four points and consume them. The kit tracks Energy, Tiger's Fury and the Berserk window. The migration replaces the exact all-level cat-display seed with three humanoid outfits and moves only the stock stealth Rake to the Prowl milestone. Administrator appearances and rotation edits are retained.

## Shared systems

The three new tanks use the existing tank threat helper. Provoke uses its single-target effect 116189 so the helper sees the taunt aura and can check immunity. Torment uses 185245 and Growl uses 6795. The existing lowest-relative-threat selection and owner or healer rescue rule handle additional attackers.

Timed summons use an owned stationary slot plus the existing guardian slot. Placement checks map, phase, line of sight and leash. Pulses check life, range, line of sight, hostility or friendly eligibility, and squad membership. A timer delivers at most one pulse per AI update. Healing Stream and Yu'lon each affect one recipient per pulse, and Healing Tide affects at most three. Companion death, despawn, owner transfer, passive mode, stealth and phase or leash invalidation clear the applicable proxies. The class additions do no terrain or VMAP probes and add no world-thread spawn-index work.

Healers use their own mana pools, effective health including incoming heals, owner and tank priority, compatible dispels, and maintenance across injured allies. Friendly group casts keep native targeting. The three healer kits use creature heal 11642 until their first class heal unlocks at level 5. Melee roles have ordinary swings before their class action grants. The companion override scopes observed direct and child impacts, separates delayed and channeled actions, bounds hits per victim and admits at most five victims per AoE action. Periodic damage has a separate per-second ceiling. Heals set effect base points and use the pre-application AI cap. Pet and summon damage debits the actor's current ability allocation.

## Unlock evidence and deployment checks

Use the local 12.1.5.70961 extraction and effective hotfix rows as the spell and level reference. The migration records the effective or conservatively curated learn floor and the scheduled unlock separately. The early class starters are Lightning Bolt 188196, Primal Strike 73899, Tiger Palm 100780 and Wrath 5176. The DH starters and replacements use `SpecializationSpells` grants at or after specialization access. Linked actions use the grant for the player-visible parent, including Provoke 115546 and variant 116189, Fortifying Brew 115203 and 243435, and Devourer's transformed Consume and Reap. The closure levels for ambiguous and selected talent branches are curated. Shared milestones pair baseline role actions, linked replacements, and single-target and pack rows of the same action.

The Shaman trees are 786 and the newer 1033/1034 layouts. Monk uses 781 and 1000, Druid 793, and Demon Hunter 854. Examples of audited nodes are Elemental Earth Shock and Earthquake 80984/80985, Surging Totem 94877 with the level-71 hero gate, Keg Smash and Purifying Brew 101088/101064, Zenith 101053, Xuen 101243, Devourer Void Ray and Collapsing Star 107336/107339, Balance Starfire and Starsurge 82201/82202, and Guardian Ironfur 82227. Native Feral, Guardian and Balance forms use displays 115603, 115602 and 115607. DH transform source entries 104711, 104712 and 246595 resolve to displays 68670, 68671 and 130069. The client outfits and item appearances use the three existing level brackets.

All ten NorthgateAssist translation units passed MSVC syntax checking. The exact migration ran twice in a disposable MySQL 8.4 schema with stable counts and preserved test overrides for pairing, rotation, appearance, passives and equipment. Verification covered 134 new rotation rows, 162 spell IDs, 20 effective hotfix effect records, 39 appearance rows and all 13 Stage 4 and Feral specialization mappings. No template, model, difficulty, equipment or spawn rows occupied entries 950026–950037 in the local world DB.

Live client verification remains for shapeshift and party-frame rendering, actual spellbook unlocks where the floor is curated, interrupt and channel outcomes, and low/mid/cap encounter throughput. Claude runs the full build and applies the migration to the deployment schemas.

For rollback, archive the 12 new tokens' active rotation, appearance and passive rows before running the Stage 3 binary. Retain character preferences and the entries for reactivation. For Feral, remove only the three shipped Stage 4 outfit rows if they still match the seed, then restore the original Cat Form appearance and the stock priority-60 Rake levels if those rows were never customized.
