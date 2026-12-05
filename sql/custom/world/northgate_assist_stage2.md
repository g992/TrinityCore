# NorthgateAssist Stage 2

Apply the Stage 1 world SQL before `northgate_assist_stage2.sql`, then restart worldserver with the Stage 2 code so it loads the new creature templates. The Stage 1 addon reads the expanded catalog and groups it by class. Companion preferences use the existing character schema.

The local world DB had no templates, model/equipment/difficulty rows or spawns at entries 950008–950039. The appearance tiers use existing NPC displays and item appearances from 12.1.5.70961. The cap outfit also provides the template's default model and equipment.

| Entry | Token | Specialization ID | Rotation rows | Level 1–30 / 31–60 / 61+ |
| ---: | --- | ---: | ---: | --- |
| 950008 | arms | 71 | 10 | Mercenary / Expedition Warden / Argent Crusader, two-handed weapons |
| 950009 | pal_holy | 65 | 11 | Scarlet Protector / Scarlet Paladin / Argent Battle-Priest, mace and shield |
| 950010 | pal_prot | 66 | 11 | Argent Guard / Honor Hold Defender / Argent Crusader, one-hander and shield |
| 950011 | ret | 70 | 8 | Scarlet Champion / Argent Crusader / Argent Champion, two-handed weapons |
| 950012 | arcane | 62 | 10 | Dalaran Apprentice / Archmage Vargoth / Kirin Tor Battle-Mage, staves |
| 950013 | fire | 63 | 9 | Scarlet Wizard / Blood Elf Magister / Kirin Tor Battle-Mage, staves then dagger and focus |
| 950014 | assass | 259 | 10 | Ravenholdt Guard / Ravenholdt Assassin / SI:7 Agent, paired daggers |
| 950015 | outlaw | 260 | 11 | Bloodsail Raider / Fleet Master Firallon / Bloodsail Corsair, paired swords |
| 950016 | shadow | 258 | 10 | Dark Cleric Duesten / Auchenai Soulpriest / Cult Fanatic, mace then staves |

## Builds and priorities

SHA-256 prefixes identify the supplied local `simc/profiles/MID1_*.simc` files. The companion priorities use a subset of the chosen builds and the existing encounter strategy. Passive estimates ramp from level 10 to the configured cap and exclude gear, active buffs and modeled effects. The Holy Paladin profile is curated from client talent tree 790.

| Token | MID1 profile suffix and hash | Priority decisions | Coarse passive evidence |
| --- | --- | --- | --- |
| arms | Warrior_Arms `961b28d0bd1438a4` | Charge to begin, Battle Stance, Colossus Smash, Execute below 20%, Rend upkeep, Whirlwind at three enemies, Mortal Strike and Overpower | Two-Handed Weapon Specialization 382896, Tactician 184783, Reinforced Plates 382939 |
| pal_holy | Curated Holy 65 | Emergency Lay on Hands, Light of Dawn on groups, Holy Power into Word of Glory, Holy Shock and Holy Light triage, Beacon on a squad tank or owner, Judgment weave | Holy Shock and Holy Light throughput branches with a small durability allowance |
| pal_prot | Paladin_Protection `6eeeeb4ccffe6d16` | Hand of Reckoning on loose enemies, Shield of the Righteous, emergency Word of Glory, Avenger's Shield, Hammer of the Righteous and Consecration on packs | Sanctuary 379021, Ferren Marcus's Fervor 378762 and the selected passive class mitigation |
| ret | Paladin_Retribution `f524fea463902b9a` | Execution Sentence and Wake of Ashes, Divine Storm at three enemies, Templar's Verdict otherwise, Blade of Justice and Judgment to build | Improved Judgment 405461, Jurisdiction 402971, Highlord's Wrath 404512 |
| arcane | Mage_Arcane `d26a5909aee725a6` | Arcane Surge and Touch of the Magi, four charges for Barrage, Missiles on Clearcasting, Blast to build, Explosion only at close range on packs | Mana Adept 321526, Improved Clearcasting 321420 and the haste choice 382293 |
| fire | Mage_Fire `fccdc3b5f4dd4b77` | Combustion, instant Hot Streak Pyroblast or Flamestrike at three enemies, Fire Blast, execute-range Scorch and Fireball | Fire critical-strike passives and the haste choice 382293 |
| assass | Rogue_Assassination `d8c305476a963ae5` | Ambush with owner stealth, Deathmark, Garrote and Rupture upkeep, Envenom, Fan of Knives at three enemies, Mutilate | Improved Poisons 381624, Deadly Dose 381640 and selected Rogue durability |
| outlaw | Rogue_Outlaw `62173212c11c7173` | Ambush with owner stealth, Adrenaline Rush and Roll the Bones, Blade Flurry at two enemies, Between the Eyes before Dispatch, Pistol Shot and Sinister Strike | Combat Potency 61329, Improved Adrenaline Rush 395422 and selected Rogue durability |
| shadow | Priest_Shadow `1d2912ed0aae982d` | Shadowform, Power Infusion, DoT upkeep, Shadow Word: Madness at 50 Insanity, low-health Shadow Word: Death, Mind Blast and Mind Flay | Tormented Whispers 1250492, Shadow damage passives and selected Priest durability |

The local Paladin and Fire trait trees have some choice nodes that do not match MID1 serialization. The Paladin rotation selections use the visible local class/spec paths and the actions present in the profile APL. Full hero talent interactions and timing are outside the seeded priority lists.

## Level evidence

The SQL records the learn floor and assigned five-level milestone for each action. `SpecializationSpells`, `SkillLineAbility`, `SpellLevels` and the class/spec trait trees were checked against the local client extraction. The local hotfix spell levels have no matching overrides. Hotfix effects for Dispatch, Pyroblast, Arcane Blast, Between the Eyes and Shadow Word: Madness retain their audited hostile targets and damage/DoT effects.

| Token | Talent and grant evidence that affects scheduling |
| --- | --- |
| arms | Skill 840 supplies Slam, Charge, Pummel, Whirlwind and Execute. Mortal Strike 90270 is the spec root, Overpower 90271 follows it, and Colossus Smash 90290 is past the eight-point gate. Rend 109391 and Die by the Sword 90269 use curated early paths. |
| pal_holy | Skill 800 supplies Judgment, Flash of Light, Word of Glory and Redemption. Cleanse, Holy Light, Beacon and Divine Protection use spec grants. Holy Shock 81555 is the spec root and Light of Dawn 81565 also has a level-34 floor. Lay on Hands 81597 uses its level-14 class talent floor. |
| pal_prot | Skill 800 supplies Shield of the Righteous, Hand of Reckoning and Consecration. Avenger's Shield 81502 opens the spec tree and Hammer of the Righteous 81469 follows it. Avenging Wrath 81483 is past the eight-point gate. Guardian of Ancient Kings 81490 has a level-39 floor. Rebuke uses its level-27 class trait floor. |
| ret | Templar's Verdict uses the level-10 spec grant. Blade of Justice 81526 has a level-19 floor and unlocks before Divine Storm 81527. Wake of Ashes 81525 and Execution Sentence 109373 are past the 20-point gate, with a conservative extra prerequisite in the Execution Sentence path. |
| arcane | Arcane Blast and Barrage use spec grants. Arcane Missiles 102467 is the root with a level-13 floor. Its parent spell 5143 has a zero periodic trigger in the local data, so the rotation casts the native 1284547 variant with visual 511720 and five 1284548 bolts. Arcane Surge 102449 uses a curated path through 110850. Touch of the Magi 102468 is past the eight-point gate. |
| fire | Fireball replaces Frostbolt at spec selection, and the Hot Streak enabling spell 44448 has a level-14 spec grant. Pyroblast 100998 opens the spec tree and Flamestrike 109409 follows it. Fire Blast 100989 and Combustion 100995 retain level-32 and level-29 floors. Scorch 110322 is past the eight-point gate. |
| assass | Skill 921 grants Kick, Ambush and Crimson Vial. Garrote, Mutilate, Rupture, Fan of Knives and Envenom use spec grants. Deadly Poison 90783 retains its level-13 floor. Deathmark 90769 is past the eight-point gate. |
| outlaw | Skill 921 grants Kick, Ambush, Crimson Vial and Instant Poison. Sinister Strike, Pistol Shot, Blade Flurry, Between the Eyes and Dispatch use spec grants. Adrenaline Rush 90659 follows 90683. Roll the Bones learns as 1214909 at level 19. The companion casts 315508, the variant bound to the existing native Roll the Bones script. |
| shadow | Shadowform, Mind Flay, Vampiric Touch and Silence use spec grants. Shadow Word: Madness 82665 opens the spec tree. Mind Blast 82713 is its Shadow-visible class grant. Shadow Word: Death 82712 and Desperate Prayer 109012 are past the class eight-point gate. Power Infusion retains its level-58 floor. |

Level-one starters continue in the priority lists at level 5. Initial builder/spender combinations, spec replacements, essential utility and Rogue openers account for shared milestones. Arcane Barrage's single-target and pack rows share one unlock. Battle Stance and Devotion Aura are maintained class auras enabled at 10. Auras of the Resolute 385633 at node 81600 teaches Devotion Aura through `SpellLearnSpell`. Shadowform uses the level-10 spec grant. Instant Poison enables at 10 and Deadly Poison at 15. Poison target procs and Devotion Aura propagation follow native spell rules.

## Deployment review

- The only Stage 2 pairing changes are the two exact Rogue defaults, which move from Subtlety to Assassination and Outlaw. Subtlety remains the unspecialized Rogue default. A customized matching row is preserved.
- Local MySQL checks covered seeding and repeat application with temporary tables, including customized pairing, appearance, rotation and passive values. Visual rendering, native Beacon transfers, Light of Dawn recipients, shield armor, poison procs, Roll the Bones buffs, Clearcasting/Missiles and Hot Streak need checks in combat. Shadow's MID1 Voidform and Tentacle Slam actions are deferred because their local parent spell records have dummy effects and the creature damage/transform path was unverified.
- Before rolling back to a Stage 1 binary, restore the two seeded pairings to `rogue` and remove or archive the nine tokens' Stage 2 appearance, passive and rotation rows from the active world tables. The Stage 1 loaders expect known tokens. Keep saved character choices so the tokens can be resolved again when Stage 2 is reinstalled.
