# Northgate Exile’s Reach playtest

Client 12.1.5 build 70077. Reconfigure the build so it picks up the new script files. For a fresh world database, apply [northgate_exiles_reach.sql](northgate_exiles_reach.sql) after `northgate_quests_start.sql`. If you already applied the original route, apply [northgate_exiles_reach_fix1.sql](northgate_exiles_reach_fix1.sql) instead. Start a worldserver containing the updated Exile’s Reach scripts. Run [northgate_exiles_reach_verify.sql](northgate_exiles_reach_verify.sql) against the same world database. The first five result sets report missing data. The remaining result sets show the configured actors, objectives, dungeon, scene and GM destinations.

Use a fresh Alliance recruit and a fresh Horde recruit who chose Exile’s Reach. Stay out of GM mode while exercising gameplay. A second player of the same faction is useful for testing personal credit, rescue retries and multiplayer dungeon completion. Run the class table on fresh characters of the corresponding class.

## Main path

| Step | Alliance quests | Horde quests | Expected actions and results |
| --- | --- | --- | --- |
| 1. Ship | 56775 → 58209 → 58208 | 59926 → 59927 → 59928 | Destroy a practice dummy, spar until your opponent surrenders and follow the crew below deck. Finish the crash scene on one character and skip it on the other. Both should wake up at the wreck. |
| 2. Wreck beach | 55122 → 54951 → 54952 | 59929 → 59930 → 59931 | Collect six first-aid kits and heal all three faction survivors. An unrelated NPC should reject the kit. Follow the leader to the abandoned camp. |
| 3. Camp and Briarpatch | 55174 → 59254 or 59339 → 55173. Hunters do 59342. Then 55186 and 55184. | 59932 → 59933 or 59934 → 59935. Hunters do 59937. Then 59938 and 59939. | Gather five pieces of meat and cook them. Complete the appropriate combat lesson or Hunter taming branch. Defeat Grek’og and the quilboar. Follow Lindie or Cork to the plains. |
| 4. Darkmaul Plains | 55193 → 56034 → 55879 → 55194 | 59940 → 59941 → 59942 → 59950 | Board the scout, fly its course and return. Use the Re-Sizer on three different boars. On the faction vehicle, earn skeleton credit, defeat Torgok and reach the Ogre Ruins. Buy and sell an item at the faction vendor. |
| 5. Harpy Roost | 55196 → 55763, 55764, 55881 → 55882 | 59943 → 59944, 59945, 59946 → 59947 | Accept all three roost quests. Talk to the bound mage and survive four waves. Wait for the mage and helpers to run back, then turn in at the roost. Burn five distinct totems and earn ten qualifying kills. Try turning in the three quests in reverse order on the second character. Message to Base should open only after all three rewards. Return to the Ogre Ruins and turn in. |
| 6. Hrun’s Barrow | 55965 → 55639 → 85678 | 59948 → 59949 → 85679 | Follow Bjorn or Lana to the rim. Open five distinct cocoons before killing Hrun. Speak to Ralia or Crenna and play or skip the escape. Check escape credit, the surface landing and the camp reward. Repair damaged gear at the faction vendor. |
| 7. Bridge | 56344 → 55981 | 59975 → 59978 | The leader offers the march after both the roost report and the pit reward. Follow the party to Darkmaul Bridge. Ask Meredy or Herbert for an ogre disguise. Cross the courtyard approach, enter the kitchen and target Gor’groth with `/wave`. Reach the higher terrace without using `/point` or `/dance`. Check that the disguise ends and the next three quests open. |
| 8. Citadel terrace | 55990, 55989, 55988 | 59981, 59980, 59979 | Defeat Jugnug, Wug and Grunk for their stones. Click each of the three runes and turn in to the freed commander. Sabotage four different catapults and kill eight qualifying ogres. Reward all three quests before looking for the dungeon offer. |
| 9. Darkmaul Citadel | 55992 | 59984 | Queue for Darkmaul Citadel, or talk to Kelra or Mulgrin for the solo entrance on a test realm without a queue. Check entry objective credit. Clear the approach and defeat Tunk. Fight Gor’groth until he sacrifices himself at 40%. Survive Kalecgos and break the ritual. Verify encounter and exit-talk credit, then turn in to Jaina or Thrall outside. |
| 10. Departure | 55991 → 87547 → 87555 → 87562 | 59985 → 90840 → 90842 → 90843 | Accept the departure quest, confirm Kalecgos’s gossip and play or skip the recap. Arrive with Kalecgos at the faction’s Wild Coast camp and turn in. Activate a specialization, turn in to receive Apprentice Riding and the faction mount, learn it, ride it, and bind at Happy Hal or Sil’nori Crestshade. Turn in the campaign handoff to Toddy Whiskers or Naleidea Rivergleam. Test the Rugged Dragonscale to Stormwind Harbor or the Defiant Dragonscale to Durotar. After the hearth lesson, Kalecgos also offers direct travel to the faction capital. |

Optional quests on both factions include **Freeing the Light** (54933), which starts at the Lightspawn and uses four separate energy objects, and **Killclaw the Terrible** (56839), which starts at the Danger Sign and ends at the Hidden Treasure Chest. Check the captured treasure placements near the Briarpatch, Harpy Roost and coastal path.

## Class lessons

| Class | Alliance | Horde | Interaction to test |
| --- | --- | --- | --- |
| Druid | 59350 | 59951 | Speak to the rescued druid at camp, commune with the Druid Stone and turn in by the stone. |
| Hunter | 59355 → 59356 → 60168 | 59952 → 59953 → 60162 | Collect the mage’s ice mote, silk and spring. Set Freezing Trap in the ruins and watch the personal prowler reach it. Dismiss the current pet, call and tame the training animal and ask the trainer about stables. |
| Mage | 59352 → 59354 | 59954 → 59955 | Retrieve the spellbook from the lake. Ask the mage to start the exercise and cast Polymorph on the private sparring target. |
| Monk | 59347 → 59349 | 59956 → 59957 | Meditate with Kee-La or Bo, then start the private spar and finish with Touch of Death. Report the spar to Jaina or Thrall. |
| Paladin | 58923 → 58946 | 59958 → 60174 | Speak to Yorah or Daelya. Cast Divine Shield, destroy the altar while protected and use the ghost’s cooldown-reset option. |
| Priest | 58953 → 58960 | 59961 → 59965 | Speak to the ghost, then cast Resurrection on three distinct recruits. |
| Rogue | 58917 → 58933 | 59967 → 59968 | Investigate the rogue, gather poison reagents, apply Instant Poison and defeat Gutgruk. |
| Shaman | 59002 | 59002 | Gather four Veil Blossoms, use the ritual campfire and free three distinct wolves. |
| Warlock | 58962 | 59970 | Investigate the fallen warlock, collect and use the grimoire, then speak to the summoned Voidwalker. |
| Warrior | 58914 → 58915 | 59971 → 59972 | Speak to Hjalmar, start the private duel and finish with Execute during its health window. |

Check that class lessons open alongside the roost and pit routes after Stocking Up on Supplies. Check the mage lesson after Message to Base and the druid lesson after the pit rescue. Each offer should match the character’s class and faction. Abandon and reacquire one of the per-spawn quests. In a party, check that one player's cocoon, totem, catapult, rune, Resurrection or wolf interaction leaves the other player's copy available. Check that unsuccessful duels and an interrupted harpy rescue can be retried.

## GM shortcuts

The codes in the route tables are quest IDs. Add and reward missing prerequisites in table order when jumping ahead. A forced completion exercises the later handoff and skips the objective being forced.

```text
.quest add 55196
.quest complete 55196
.quest reward 55196
.tele NorthgateExilesHarpy
```

For Horde, use `59943` in those commands. Leave the rescue, totem and culling quests active for actual encounter testing. For the pit, use `.tele NorthgateExilesPit`, then start `55639` or `59949` after rewarding `55965` or `59948`. Use `.tele NorthgateExilesHrun` only after the cocoons have been tested.

To skip to the disguise, use `.tele NorthgateExilesBridge` after rewarding the march (`56344` or `59975`), then `.quest add 55981` or `.quest add 59978`. To test the terrace directly, force-complete and reward the disguise, then `.tele NorthgateExilesTerrace`. Use `.tele NorthgateExilesTunk` and `.tele NorthgateExilesRitual` within an existing dungeon instance for troubleshooting. Teleporting directly to the boss room leaves Tunk’s prerequisite in place.

Use `.tele NorthgateExilesCamp` to return to the Ogre Ruins. For the Wild Coast, use `.tele NorthgateExilesWildCoastA` or `.tele NorthgateExilesWildCoastH` after completing `55991` or `59985`. To test the departure gossip and cinematic, leave that quest in progress and start at the terrace.

## Implementation notes

- Harpy Roost uses the captured Alliance and Horde events from TrinityCore #32194. The port runs the player’s own totem objective credit without adding a shared core hook. Alliance retains the captured camp-return splines. Horde uses the staged return party and the existing Thrall reward.
- Hrun’s escape plays the archived client scene (package 2775) and uses the existing 312548 credit and landing spell after completion, skip or timeout. It uses the scene ride for both factions.
- For the disguise, the server credits the retail quest objectives at the corresponding locations because the legacy trigger records are absent from the supplied 70077 AreaTrigger extract. The server also checks the correct emote target and the player’s disguise.
- The finale retains TrinityCore’s Tunk encounter and implements the two-stage Gor’groth and Kalecgos fight. Solo entry is available from the freed commander. GM testing should include a wipe during each phase and a second player entering after the ritual is marked done.
- Wild Coast is the 12.1.5 route. The Wild Coast boat and zeppelin use their native Stormwind Harbor and Durotar routes. The optional Kalecgos gossip also transfers the player directly to the capital. The historical capital tours and their retired riding quests are outside the current departure chain. Training Rock (66349) has no confirmed questgiver or standalone offer in the supplied data.
- The original retail class scenes, trainers’ dialogue and individual prop captures are incomplete. The class scripts use the existing quest and objective IDs, personal traps and duels, and standard spell and interface actions. Hunters use their ship pet when the template supports taming. The island’s native Plains Doe covers unsupported pet templates. The lake spellbook uses a waterlogged scroll case.

Sources for the imported data and scripts are [Harpy Roost #32194](https://github.com/TrinityCore/TrinityCore/pull/32194), [scouting rides #32200](https://github.com/TrinityCore/TrinityCore/pull/32200), [quest item targeting #32215](https://github.com/TrinityCore/TrinityCore/pull/32215), [repair #32192](https://github.com/TrinityCore/TrinityCore/pull/32192), [Lindie’s departure #32221](https://github.com/TrinityCore/TrinityCore/pull/32221), [hunter ice mote #32199](https://github.com/TrinityCore/TrinityCore/pull/32199), [hunter stalker #32219](https://github.com/TrinityCore/TrinityCore/pull/32219) and [hunter taming #32220](https://github.com/TrinityCore/TrinityCore/pull/32220). The dungeon and departure sequence follows the current [Darkmaul Citadel](https://warcraft.wiki.gg/wiki/Dungeon:_Darkmaul_Citadel_(Alliance)) and [An End to Beginnings](https://warcraft.wiki.gg/wiki/An_End_to_Beginnings) quest records.

## Verification performed

- MSVC syntax-only checks passed for the three updated Exile’s Reach translation units.
- On isolated MySQL fixtures built from the world dump and the starter patch, the incremental upgrade and fresh install produced identical checksums across 45 tables. Both paths could be reapplied. The five read-only exception queries returned no rows.
- Build 70077 and the world dump matched 107 quest IDs and the identities and storage fields of 163 objective rows. The disguise retains the native objective order, with the hidden optional Alliance objective last. The fixture also matched the map, encounter, phase, scene, movie and spell references used by the migration.
- The first live client run should exercise both routes in order. The fixture cannot verify cinematic playback, dungeon combat timing or movement against live collision.
