# Starting quest audit for 12.1.5

World data comes from the NAS snapshot in `questdump`. Client records come from the extracted `WOWSTATIC_12_1_5_70077` DB2 files. The quest templates in the snapshot generally carry build 69497. Wowhead's current retail quest records and available 12.1.5 snapshots were used to check the route and the repaired endpoints. The appendix records DB2 order alongside the NAS relations and gates.

## The reported blockage

**Confirmed.** “На запад!” is Alliance quest **55965**, Westward Bound, on **Exile’s Reach** (map 2175, UI map 1409). Its Horde equivalent is **59948**. Alliance goes from Bjorn Stouthands at the ruins (154300) to Bjorn at the pit (156891), then from Alaria at the pit (156803) to Lady Jaina Proudmoore at camp (156807) for **55639**, Who Lurks in the Pit. Horde uses Lana Jordan (167221 → 167225) and then Lana at the pit (167225) → Thrall at camp (167212) for **59949**. The snapshot had neither pit starter and lacked the Alliance turn-in. Both templates and all six objective rows exist. [Russian title](https://www.wowhead.com/ru/quest=55965), [Alliance source NPC](https://www.wowhead.com/npc=156803/alaria), [Alliance follow-up](https://www.wowhead.com/quest=55639/who-lurks-in-the-pit), [Horde source NPC](https://www.wowhead.com/npc=167225/lana-jordan), [Horde follow-up](https://www.wowhead.com/quest=59949/who-lurks-in-the-pit)

The patch adds those quest relations and requires the appropriate rewarded Westward Bound quest. The static Alaria and Lana at the pit already have the questgiver flag and are in phases 13816 and 15337, spawn GUIDs 1051889 and 8000057. The phase rules already allow rewarded Westward Bound and keep those phases until the follow-up is complete or rewarded. The runners spawned on Westward Bound acceptance are personal clones. The existing Lana runner AI removes its questgiver flag, so the permanent pit NPC is the offer and turn-in target for the handoff. Jaina's camp phase 13835 comes from rewarded 55879, and Thrall's phase 15485 comes from rewarded 59942.

The object export has five Alliance cocoons (339568) and zero static Horde cocoons (350796). The two quests have matching sets of cocoon POIs in 70077. The patch copies the five verified Alliance placements to phased Horde objects when the Horde set is absent and gives each Horde object independent per-player tracking for objective 397290. The original Alliance objects keep their tracking and phase rules. Hrun (156900) already has a spawn. Ralia (156929) and Crenna (167254) had templates and zero static spawns. For entries without a spawn or spell-click setup, the patch places the appropriate druid at the 70077 ride-credit POI. Players can interact after five rescues and Hrun credit. The client spell 312548 grants escape credit and takes the player to the destination from TrinityCore’s archived 2022-01-10 world update. This fallback uses the escape teleport in place of the cinematic ride. In-game verification still needs to cover cocoon use, the druid click, the teleport landing, and quest turn-in. [Alliance cocoon](https://www.wowhead.com/object=339568/thick-cocoon), [Horde cocoon](https://www.wowhead.com/object=350796/thick-cocoon), [Alliance narrative and mechanics](https://www.wowhead.com/guide/exiles-reach-alliance-story-lore), [Horde narrative and mechanics](https://www.wowhead.com/guide/exiles-reach-horde-story-lore)

The parallel Harpy Problem quests had no starters. The patch adds the camp and roost relations, gates the three roost offers behind the faction’s intro quest, and activates the existing Horde roost spawns in phase 15354. It connects both Message to Base handoffs after all three roost quests are rewarded. The Alliance roost givers also stay visible between accepting all three quests and completing the first one. Meredy’s Alliance rescue turn-in needs the roost scene. The static Meredy at camp is in a phase gated by Message to Base, so binding that NPC as the roost ender would create a cycle. Both rescue encounters still require live verification of their event and credit. [Alliance Harpy Problem](https://www.wowhead.com/quest=55196/the-harpy-problem), [Horde Harpy Problem](https://www.wowhead.com/quest=59943/the-harpy-problem), [Meredy rescue](https://www.wowhead.com/quest=55763/the-rescue-of-meredy-huntswell), [Herbert rescue](https://warcraft.wiki.gg/wiki/The_Rescue_of_Herbert_Gloomburst), [Alliance Message to Base](https://www.wowhead.com/ptr-2/quest=55882/message-to-base), [Horde Message to Base](https://www.wowhead.com/quest=59947/message-to-base)

## Northshire and Elwynn

All 49 quests in DB2 line 1226 have a world template and both relations. Northshire uses parallel class variants of Beating Them Back!, Lions for Lambs, Join the Battle!, They Sent Assassins and The Rear is Clear. The principal giver moves from Marshal McBride (197) to Sergeant Willem (823) and back. The variants converge on Blackrock Invasion (26389), then Ending the Invasion! (26390), then Report to Goldshire (54), ending at Marshal Dughan (240). Fear No Evil and Extinguishing Hope are side offers. The addon predecessors and incoming links support the convergence. Quest 26389's reward follow-up points to 26390 and 26390's addon independently requires 26389. The starter tuning 1476 has minimum 1. [Northshire](https://www.wowhead.com/zone=6170/northshire), [Northshire chain example](https://www.wowhead.com/quest=28766/beating-them-back), [Report to Goldshire](https://www.wowhead.com/quest=54/report-to-goldshire)

Goldshire already has the primary mine sequence, 62 → 76, as well as the separate 40 → 35 → 37 → 45 → 71 → 59 route. The Westbrook breadcrumb 239 is optional and points to Riverpaw Gnoll Bounty (11). The one missing starter in DB2 line 566, The Collector (123), starts from a dropped item. Condition 19 on 62 temporarily hides it while 54 is complete and unclaimed. That condition ceases to match on reward. The snapshot does not corroborate a Northshire chain break. [The Fargodeep Mine](https://www.wowhead.com/quest=62/the-fargodeep-mine), [The Jasperlode Mine](https://www.wowhead.com/quest=76/the-jasperlode-mine), [Discover Rolf's Fate](https://www.wowhead.com/quest=45/discover-rolfs-fate), [The Collector](https://www.wowhead.com/quest=123/the-collector)

## Map markers and level gates

- The branch's `HandleUiMapQuestLinesRequest` takes the world `ui_map_quest_line` assignments, reads membership from `QuestLineXQuest.db2`, and sends IDs for quests that pass `CanTakeQuest`. It does the equivalent for direct `ui_map_quest` assignments. Neither loop asks whether a quest has an actual visible giver. Archived migrations assign Dark Ritual lines 5367 and 5370 to UI map 1409 and Northshire line 1226 to maps 37 and 425. The verification SQL retrieves the live assignments.
- Client DB2 additionally contains objective and completion POI for the four pit quest IDs. Blob 448731 is the Alliance follow-up's index -1 in UI map 1409, and 456875 is its Horde counterpart. SQL `quest_poi` and `spawn_tracking` are separate data and were missing from the dump. A template missing from world is skipped by the map handler even if the client has a DB2 row.
- A creature questgiver flag enables normal interaction and status updates. `GetQuestDialogStatus` derives the status from eligible quest relations or an AI override. A flag by itself yields no stock dialog marker. The verification file supplies a candidate list for inspecting those flags and the quests on the map.
- The patch reduces false offers through eligibility gates. It restricts the pit, harpy and class quests to their respective factions, applies the class masks to the ten class branches, adds their dependent follow-ups, and applies the Haranir, Earthen and Dracthyr race and class gates to their introductions. It also removes invalid direct map assignments for missing templates on maps 37, 425 and 1409. Questline membership, objective POI and scripted offer visibility require the corresponding live rows and the reported pin IDs to trace individual remaining markers.
- The branch computes minimum level from ContentTuning and its conditional redirects, with any maximum from `quest_template_addon.MaxLevel`. World `quest_template` has no `MinLevel` column. Target rows use 955 (min 6), 741 (min 1, for Exile’s Reach class lessons), 1479 (min 1, New Tinkertown), and 863 (min 10, allied starts) in the extracted build.

## Applying and testing

Run [the verification SQL](northgate_quests_start_verify.sql) before [the patch](northgate_quests_start.sql). Check that the five source cocoons, the phase and giver rows, and the expected quest objectives match the snapshot. Check the listed custom GUIDs for collisions. Return the result sets for the pit objective and map queries along with the character’s map, level, class and any quest IDs from remaining pins. After applying the patch, restart the worldserver to load quest relations, masks, phases and spawn flags. Retest on a character who already rewarded Westward Bound, as well as a fresh character approaching the pit. The expected Alliance offer is from Alaria, and the expected Horde offer is from Lana. Continue through cocoon, Hrun and escape credit before checking the camp turn-in.

The test uses isolated MySQL 8.4 with the dumped quest tables, creature/object TSV data and the checked-in world schema for omitted tables. The fixture supplies the five cocoon GUIDs, exact archived placements and object types because the NAS object export omits those details. The verification queries ran in read-only transactions before and after the patch. Two patch runs passed 23 assertions and produced identical checksums across all 16 patched tables. The audit checked 105 changed or prerequisite quest IDs against both 70077 and the world snapshot, plus 22 NPC IDs, the cocoon objects, objective IDs, phases and escape spell. Character creation routing, client rendering, event credit and full zone playthroughs still need server or client evidence.

## Starting routes by race and class

| Route | DB2 lines | Findings | Retail reference |
| --- | --- | --- | --- |
| Human • Northshire and Elwynn | 1226, 566 | All Northshire relations are present. Elwynn item starts are documented above. | [Northshire](https://www.wowhead.com/zone=6170/northshire) |
| Dwarf • Coldridge Valley | 5395 | All 17 quests have both relations. The first is Hold the Line! and the last leads out of Coldridge. | [Hold the Line!](https://www.wowhead.com/quest=24469/hold-the-line) |
| Gnome • Gnomeregan and New Tinkertown | 5398 | Restores the Monk and Hunter offers at Nevin (42396), then Xi (63238) or Muffinus (103614). The existing links and turn-ins carry both class routes to Mekkatorque (42317). | [Gnome route](https://www.wowhead.com/guide/story-gnome-starting-area-lore), [Monk](https://www.wowhead.com/ptr-2/quest=31137/meet-the-high-tinker), [Hunter](https://www.wowhead.com/quest=41217/the-future-of-gnomeregan) |
| Night Elf • Shadowglen | 5396 | All 13 quests have both relations. The route leads out of Shadowglen toward Dolanaar. | [The Balance of Nature](https://www.wowhead.com/quest=28713/the-balance-of-nature) |
| Draenei • Ammen Vale | 5404 | Restores Aldar’s non-Draenei Inoculation and Zhanaa’s Spare Parts. The Missing Scout accepts either racial Inoculation. The Emitter accepts either Spare Parts alongside Blood Elf Spy. Blood Elf Plans begins from dropped item 24414. | [Ammen Vale](https://www.wowhead.com/zone=6456/ammen-vale), [Inoculation](https://www.wowhead.com/ptr-2/quest=37444/inoculation), [Spare Parts](https://www.wowhead.com/quest=37445/spare-parts), [Blood Elf Plans](https://www.wowhead.com/quest=9798/blood-elf-plans) |
| Worgen • Gilneas | 572 | All 100 quests have both relations. Confirm the evacuation and the transition out of phased Gilneas in-game. | [Gilneas](https://www.wowhead.com/zone=4714/gilneas) |
| Orc • Valley of Trials | 1227 | All 10 quests have both relations. Your Place In The World starts the route and Report to Sen’jin Village is the exit. | [Valley of Trials](https://www.wowhead.com/zone=6451/valley-of-trials) |
| Undead • Deathknell | 5406 | All 17 quests have both relations, starting with Fresh out of the Grave. | [Fresh out of the Grave](https://www.wowhead.com/quest=24959/fresh-out-of-the-grave) |
| Tauren • Red Cloud Mesa / Camp Narache | 5407 | All 12 quests have both relations, beginning with The First Step and including the three rites. | [The First Step](https://www.wowhead.com/quest=14449/the-first-step) |
| Troll • Echo Isles | 5430 | All 57 quests have both relations, including the introductory phases and class variants. | [Echo Isles](https://www.wowhead.com/zone=6453/echo-isles) |
| Blood Elf • Sunstrider Isle | 1199 | All eight quests in the level-1 storyline have both relations. | [Sunstrider Isle](https://www.wowhead.com/zone=6455/sunstrider-isle) |
| Blood Elf • Midnight Sunstrider Isle | 5781, 5937 | The separate Midnight training lines contain gaps in relations. Confirm actual creation routing before substituting the expansion route for the level-1 route. | [A Path Not Yet Chosen](https://www.wowhead.com/quest=91284/a-path-not-yet-chosen) |
| Goblin • Kezan and Lost Isles | 5439, 571 | Four quests lack a relation, including Footbomb and the post-wreck start. Vehicle and quest-push behavior needs live verification. | [Kezan](https://www.wowhead.com/zone=4737/kezan), [Lost Isles](https://www.wowhead.com/zone=4720/the-lost-isles) |
| Pandaren • Wandering Isle | 573 | Of 74 quests, 39 lack at least one relation. Intro variants and the faction choice require spawn, script and exit verification. | [The Wandering Isle](https://www.wowhead.com/zone=5736/the-wandering-isle) |
| Void Elf • Telogrus Rift | 578 | Both spawn-to-embassy quests have relations. Check the Demon Hunter creation path independently. | [For the Alliance](https://www.wowhead.com/quest=49772/for-the-alliance) |
| Lightforged Draenei • Vindicaar | 579 | Both spawn-to-embassy quests have relations. | [For the Alliance](https://www.wowhead.com/quest=49788/for-the-alliance) |
| Dark Iron Dwarf • Shadowforge | 783 | Both quests have relations. The addon leads to 53500 even though 51486 retains a different client reward-next value. | [Fer the Alliance](https://www.wowhead.com/quest=51486/fer-the-alliance) |
| Kul Tiran • Boralus | 917 | Both spawn-to-embassy quests have relations. | [For the Alliance](https://www.wowhead.com/quest=55142/for-the-alliance) |
| Mechagnome • Mechagon | 5405 | Both spawn-to-embassy quests have relations. | [For the Alliance](https://www.wowhead.com/quest=58146/for-the-alliance) |
| Highmountain Tauren • Thunder Totem | 580 | Both quests lack both relations. The retail first pair is Mayla Highmountain → Ambassador Blackguard. The standard ambassador (133407) has no static spawn in the dump. | [For the Horde](https://www.wowhead.com/quest=49773/for-the-horde) |
| Nightborne • Suramar | 581 | Both quests lack both relations. The first pair is First Arcanist Thalyssra → Ambassador Blackguard. The route requires portal credit and the ambassador spawn. | [For the Horde](https://www.wowhead.com/quest=49933/for-the-horde) |
| Mag’har Orc • Orgrimmar | 784 | Both quests lack both relations. The first pair is Overlord Geya’rah → Ambassador Blackguard. | [For the Horde](https://www.wowhead.com/quest=51485/for-the-horde) |
| Zandalari Troll • The Great Seal | 918 | Both quests lack both relations. The first pair is Queen Talanji → Ambassador Blackguard, with portal credit. | [For the Horde](https://www.wowhead.com/quest=55137/for-the-horde) |
| Vulpera • Orgrimmar | 1042 | Both quests lack both relations. The first pair is Nilsa → Ambassador Blackguard. | [For the Horde](https://www.wowhead.com/quest=58122/for-the-horde) |
| Earthen • Hall of Awakening | 5593 | Adds race masks and the first turn-in to Dawn (224782) in the phase entered on accepting 79200. The Analysis Interface forks into 79201 and Hunter-specific 83328, then rejoins at Rock Beats Rock. Interface events and faction portal and embassy spawns need verification. | [Who am I?](https://www.wowhead.com/ptr-2/quest=79200/who-am-i), [Hunter branch](https://www.wowhead.com/ptr-2/quest=83328/the-analysis-interface) |
| Haranir • Harandar | 5996 | Restricts the line to Haranir, restores the 90958 turn-in to Dalnir, and sets prerequisites through 90961. Later retail endpoints are Orweyna → Orweyna, Hagar → Hagar, and Hagar → Ambassador Moorgard or Blackguard. The phased IDs, scenes and rootway transitions need live evidence. | [Initiation Day](https://www.wowhead.com/quest=90957/initiation-day), [Stranger in a New Land](https://www.wowhead.com/quest=90961/stranger-in-a-new-land) |
| Death Knight • Acherus and the Scarlet Enclave | 5453 | All 58 rows have both relations. The standard route starts with the Lich King (25462) and Razuvious (28357) and ends at the faction capital. | [In Service Of The Lich King](https://www.wowhead.com/quest=12593/in-service-of-the-lich-king) |
| Death Knight • Icecrown | 1035 | The route serves Pandaren and eligible allied-race Death Knights. The server has Death’s Power Grows and two Defender of Azeroth variants. Check the Runeforging branch and faction exit. The client lists 58956 without a world template. | [Death’s Power Grows](https://www.wowhead.com/quest=58877/deaths-power-grows) |
| Demon Hunter • Mardum and Vault of the Wardens | 90, 150, 6059 | Night Elf and Blood Elf follow the original route through Mardum and the Vault. Multiple later steps lack NPC/object starters. Realm routing and the Void Elf exit require separate verification, including variant 95215. The Void Elf unlock is a separate account prerequisite. | [Original route](https://www.wowhead.com/guide/classes/demon-hunter/starting-quests), [Void Elf unlock](https://www.wowhead.com/news/how-to-unlock-void-elf-demon-hunters-in-the-midnight-pre-patch-380028) |
| Evoker • The Forbidden Reach | 1261, 1270, 1271, 1272, 1274, 1275, 1276, 1311 | The route begins with 64864. Four early follow-ups have enders and no starters, and their endpoint NPC templates are absent from static spawns. Verify scenes, phases and both exits. | [Evoker walkthrough](https://www.wowhead.com/guide/classes/evoker/forbidden-reach-starting-zone) |
| Dracthyr, other classes • The Forbidden Reach | 5676 | Warrior, Hunter, Rogue, Priest, Mage and Warlock have the brief Emberthal introduction and a capital handoff. 84423 has an ender only, 84424 has a starter only and 85026 has neither. Verify the quest push and teleport bindings. | [Dracthyr opening](https://www.wowhead.com/news/new-dracthyr-starting-quests-unique-dialogue-for-class-choice-346484) |
| Exile’s Reach • Alliance and Horde | 5366, 5369, 5367, 5370, 1071, 1072, 1083, 926, 1107, 5459 | The opening leads to the parallel harpy and pit sequences, then Darkmaul Citadel and the Dragon Isles handoff. The pit offer and Alliance turn-in are restored. Many other quests after the ogre-ruins camp lack NPC/object relations or depend on scenes. | [Exile’s Reach walkthrough](https://www.wowhead.com/guide/exiles-reach-walkthroughs-analysis) |

The patch adds the shared Horde embassy handoff at Ambassador Blackguard (133407) at the 70077 turn-in POI. It restores turn-ins and next offers for the five Horde allied-race pairs, sets their links, and supplies the ambassador portion of the Earthen and Haranir exits. The original Horde starting NPC variants, portal credit and the second quest's final capital-endpoint variants still need verification. [Highmountain handoff](https://www.wowhead.com/quest=49773/for-the-horde), [Nightborne handoff](https://www.wowhead.com/quest=49933/for-the-horde), [Mag’har handoff](https://www.wowhead.com/quest=51485/for-the-horde), [Zandalari handoff](https://www.wowhead.com/quest=55137/for-the-horde), [Vulpera handoff](https://www.wowhead.com/quest=58122/for-the-horde)

The Earthen patch links both versions of The Analysis Interface to Rock Beats Rock, restricts the pet variant to Hunters, and links the remaining stages through the embassy arrivals. The Evoker patch gates Into the Cauldron on both Arcane Guardians and Gear Up. Non-Evoker Dracthyr get their own prerequisite chain and Chromie endpoints. The checked-in spawn list confirms Chromie in Stormwind. The corresponding Orgrimmar spawn and portal script need live confirmation. [Earthen Hunter variant](https://www.wowhead.com/quest=83328/the-analysis-interface), [Evoker walkthrough](https://www.wowhead.com/guide/classes/evoker/forbidden-reach-starting-zone), [Forward, to Adventure!](https://www.wowhead.com/quest=84424/forward-to-adventure), [Chromie](https://www.wowhead.com/npc=167032/chromie)

Mardum's Before We’re Overrun (38766) is required alongside Enter the Illidari: Shivarra for Orders for Your Captains. The missing starter was a hard stop even though the prerequisite group and turn-in were already configured. The patch restores Jace Darkweaver (93759) as the giver and uses the retail Night Elf and Blood Elf Demon Hunter requirement. In the allied Death Knight route, TrinityCore intentionally removed the Lich King as a Defender of Azeroth turn-in and uses a faction-specific Death Gate. The patch applies the Death Knight class mask to the four available quests in that route. [Before We’re Overrun](https://www.wowhead.com/ptr-2/quest=38766/before-were-overrun), [Jace Darkweaver](https://www.wowhead.com/npc=93759/jace-darkweaver), [Defender of Azeroth](https://www.wowhead.com/quest=58902/defender-of-azeroth)

### Exile’s Reach class lessons

| Class | Alliance quest IDs | Horde quest IDs |
| --- | --- | --- |
| Warrior | 58914 → 58915 | 59971 → 59972 |
| Paladin | 58923 → 58946 | 59958 → 60174 |
| Hunter | Early 59342, then 59355 → 59356 → 60168 | Early 59937, then 59952 → 59953 → 60162 |
| Rogue | 58917 → 58933 | 59967 → 59968 |
| Priest | 58953 → 58960 | 59961 → 59965 |
| Shaman | 59002 | 59969 |
| Mage | 59352 → 59354 | 59954 → 59955 |
| Warlock | 58962 | 59970 |
| Monk | Early 59339, then 59347 → 59349 | Early 59934, then 59956 → 59957 |
| Druid | 59350 after 55639 | 59951 after 59949 |
| Death Knight | Acherus or Icecrown | Acherus or Icecrown |
| Demon Hunter | Demon Hunter or Void Elf route | Demon Hunter route |
| Evoker | Forbidden Reach | Forbidden Reach |

### Quest records by route

Each row shows the 70077 client order and the **pre-patch** world data. Alternate variants, breadcrumbs and parallel objectives can share a line. A missing start can be legitimate for an item, spell or scripted quest. C prefixes NPC entries and G prefixes gameobject entries. Links show previous, next, exclusive group, breadcrumb and client reward-next IDs. C19 counts availability conditions. The tuning minimum is the base DB2 value.

#### Northshire and Elwynn

| DB2 line / step | Quest | Giver in dump | Turn-in in dump | Race | Class | Tuning (min) | Links | C19 | Wowhead |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| 1226 / 1 | 28767 Beating Them Back! | Marshal McBride (C197) | Marshal McBride (C197) | Human, Kul Tiran | Hunter | 1476 (1) | 0 / 0 / 0 / 0 / 28759 | 0 | [Quest record](https://www.wowhead.com/quest=28767) |
| 1226 / 2 | 28757 Beating Them Back! | Marshal McBride (C197) | Marshal McBride (C197) | Human, Kul Tiran | Mage | 1476 (1) | 0 / 0 / 0 / 0 / 28769 | 0 | [Quest record](https://www.wowhead.com/quest=28757) |
| 1226 / 3 | 31139 Beating Them Back! | Marshal McBride (C197) | Marshal McBride (C197) | Human, Kul Tiran | Death Knight, Shaman, Monk, Druid | 1476 (1) | 0 / 0 / 0 / 0 / 31140 | 0 | [Quest record](https://www.wowhead.com/quest=31139) |
| 1226 / 4 | 29078 Beating Them Back! | Marshal McBride (C197) | Marshal McBride (C197) | Dwarf, Night Elf, Gnome, Draenei, Dark Iron, Dracthyr (A), Earthen (A), Worgen, Pandaren (A), Void Elf, Lightforged | Any | 1476 (1) | 0 / 0 / 0 / 0 / 29079 | 0 | [Quest record](https://www.wowhead.com/quest=29078) |
| 1226 / 5 | 28762 Beating Them Back! | Marshal McBride (C197) | Marshal McBride (C197) | Human, Kul Tiran | Paladin | 1476 (1) | 0 / 0 / 0 / 0 / 28770 | 0 | [Quest record](https://www.wowhead.com/quest=28762) |
| 1226 / 6 | 28763 Beating Them Back! | Marshal McBride (C197) | Marshal McBride (C197) | Human, Kul Tiran | Priest | 1476 (1) | 0 / 0 / 0 / 0 / 28771 | 0 | [Quest record](https://www.wowhead.com/quest=28763) |
| 1226 / 7 | 28764 Beating Them Back! | Marshal McBride (C197) | Marshal McBride (C197) | Human, Kul Tiran | Rogue | 1476 (1) | 0 / 0 / 0 / 0 / 28772 | 0 | [Quest record](https://www.wowhead.com/quest=28764) |
| 1226 / 8 | 28765 Beating Them Back! | Marshal McBride (C197) | Marshal McBride (C197) | Human, Kul Tiran | Warlock | 1476 (1) | 0 / 0 / 0 / 0 / 28773 | 0 | [Quest record](https://www.wowhead.com/quest=28765) |
| 1226 / 9 | 28766 Beating Them Back! | Marshal McBride (C197) | Marshal McBride (C197) | Human, Kul Tiran | Warrior | 1476 (1) | 0 / 0 / 0 / 0 / 28774 | 0 | [Quest record](https://www.wowhead.com/quest=28766) |
| 1226 / 10 | 28759 Lions for Lambs | Marshal McBride (C197) | Marshal McBride (C197) | Human, Kul Tiran | Hunter | 1476 (1) | 28767 / 0 / 0 / 0 / 28780 | 0 | [Quest record](https://www.wowhead.com/quest=28759) |
| 1226 / 11 | 28769 Lions for Lambs | Marshal McBride (C197) | Marshal McBride (C197) | Human, Kul Tiran | Mage | 1476 (1) | 28757 / 0 / 0 / 0 / 28784 | 0 | [Quest record](https://www.wowhead.com/quest=28769) |
| 1226 / 12 | 31140 Lions for Lambs | Marshal McBride (C197) | Marshal McBride (C197) | Human, Kul Tiran | Death Knight, Shaman, Monk, Druid | 1476 (1) | 31139 / 0 / 0 / 0 / 31143 | 0 | [Quest record](https://www.wowhead.com/quest=31140) |
| 1226 / 13 | 29079 Lions for Lambs | Marshal McBride (C197) | Marshal McBride (C197) | Dwarf, Night Elf, Gnome, Draenei, Dark Iron, Dracthyr (A), Earthen (A), Worgen, Pandaren (A), Void Elf, Lightforged | Any | 1476 (1) | 29078 / 0 / 0 / 0 / 29080 | 0 | [Quest record](https://www.wowhead.com/quest=29079) |
| 1226 / 14 | 28770 Lions for Lambs | Marshal McBride (C197) | Marshal McBride (C197) | Human, Kul Tiran | Paladin | 1476 (1) | 28762 / 0 / 0 / 0 / 28785 | 0 | [Quest record](https://www.wowhead.com/quest=28770) |
| 1226 / 15 | 28771 Lions for Lambs | Marshal McBride (C197) | Marshal McBride (C197) | Human, Kul Tiran | Priest | 1476 (1) | 28763 / 0 / 0 / 0 / 28786 | 0 | [Quest record](https://www.wowhead.com/quest=28771) |
| 1226 / 16 | 28772 Lions for Lambs | Marshal McBride (C197) | Marshal McBride (C197) | Human, Kul Tiran | Rogue | 1476 (1) | 28764 / 0 / 0 / 0 / 28787 | 0 | [Quest record](https://www.wowhead.com/quest=28772) |
| 1226 / 17 | 28773 Lions for Lambs | Marshal McBride (C197) | Marshal McBride (C197) | Human, Kul Tiran | Warlock | 1476 (1) | 28765 / 0 / 0 / 0 / 28788 | 0 | [Quest record](https://www.wowhead.com/quest=28773) |
| 1226 / 18 | 28774 Lions for Lambs | Marshal McBride (C197) | Marshal McBride (C197) | Human, Kul Tiran | Warrior | 1476 (1) | 28766 / 0 / 0 / 0 / 28789 | 0 | [Quest record](https://www.wowhead.com/quest=28774) |
| 1226 / 19 | 28780 Join the Battle! | Marshal McBride (C197) | Sergeant Willem (C823) | Human, Kul Tiran | Hunter | 1476 (1) | 28759 / 0 / 0 / 0 / 28791 | 0 | [Quest record](https://www.wowhead.com/quest=28780) |
| 1226 / 20 | 28784 Join the Battle! | Marshal McBride (C197) | Sergeant Willem (C823) | Human, Kul Tiran | Mage | 1476 (1) | 28769 / 0 / 0 / 0 / 28792 | 0 | [Quest record](https://www.wowhead.com/quest=28784) |
| 1226 / 21 | 31143 Join the Battle! | Marshal McBride (C197) | Sergeant Willem (C823) | Human, Kul Tiran | Death Knight, Shaman, Monk, Druid | 1476 (1) | 31140 / 0 / 0 / 0 / 31144 | 0 | [Quest record](https://www.wowhead.com/quest=31143) |
| 1226 / 22 | 29080 Join the Battle! | Marshal McBride (C197) | Sergeant Willem (C823) | Dwarf, Night Elf, Gnome, Draenei, Dark Iron, Dracthyr (A), Earthen (A), Worgen, Pandaren (A), Void Elf, Lightforged | Any | 1476 (1) | 29079 / 0 / 0 / 0 / 29081 | 0 | [Quest record](https://www.wowhead.com/quest=29080) |
| 1226 / 23 | 28785 Join the Battle! | Marshal McBride (C197) | Sergeant Willem (C823) | Human, Kul Tiran | Paladin | 1476 (1) | 28770 / 0 / 0 / 0 / 28793 | 0 | [Quest record](https://www.wowhead.com/quest=28785) |
| 1226 / 24 | 28786 Join the Battle! | Marshal McBride (C197) | Sergeant Willem (C823) | Human, Kul Tiran | Priest | 1476 (1) | 28771 / 0 / 0 / 0 / 28794 | 0 | [Quest record](https://www.wowhead.com/quest=28786) |
| 1226 / 25 | 28787 Join the Battle! | Marshal McBride (C197) | Sergeant Willem (C823) | Human, Kul Tiran | Rogue | 1476 (1) | 28772 / 0 / 0 / 0 / 28795 | 0 | [Quest record](https://www.wowhead.com/quest=28787) |
| 1226 / 26 | 28788 Join the Battle! | Marshal McBride (C197) | Sergeant Willem (C823) | Human, Kul Tiran | Warlock | 1476 (1) | 28773 / 0 / 0 / 0 / 28796 | 0 | [Quest record](https://www.wowhead.com/quest=28788) |
| 1226 / 27 | 28789 Join the Battle! | Marshal McBride (C197) | Sergeant Willem (C823) | Human, Kul Tiran | Warrior | 1476 (1) | 28774 / 0 / 0 / 0 / 28797 | 0 | [Quest record](https://www.wowhead.com/quest=28789) |
| 1226 / 28 | 28791 They Sent Assassins | Sergeant Willem (C823) | Sergeant Willem (C823) | Human, Kul Tiran | Hunter | 1476 (1) | 28780 / 0 / 0 / 0 / 28817 | 0 | [Quest record](https://www.wowhead.com/quest=28791) |
| 1226 / 29 | 28792 They Sent Assassins | Sergeant Willem (C823) | Sergeant Willem (C823) | Human, Kul Tiran | Mage | 1476 (1) | 28784 / 0 / 0 / 0 / 28818 | 0 | [Quest record](https://www.wowhead.com/quest=28792) |
| 1226 / 30 | 31144 They Sent Assassins | Sergeant Willem (C823) | Sergeant Willem (C823) | Human, Kul Tiran | Death Knight, Shaman, Monk, Druid | 1476 (1) | 31143 / 31145 / 0 / 0 / 31145 | 0 | [Quest record](https://www.wowhead.com/quest=31144) |
| 1226 / 31 | 29081 They Sent Assassins | Sergeant Willem (C823) | Sergeant Willem (C823) | Dwarf, Night Elf, Gnome, Draenei, Dark Iron, Dracthyr (A), Earthen (A), Worgen, Pandaren (A), Void Elf, Lightforged | Any | 1476 (1) | 29080 / 0 / 0 / 0 / 29083 | 0 | [Quest record](https://www.wowhead.com/quest=29081) |
| 1226 / 32 | 28793 They Sent Assassins | Sergeant Willem (C823) | Sergeant Willem (C823) | Human, Kul Tiran | Paladin | 1476 (1) | 28785 / 0 / 0 / 0 / 28819 | 0 | [Quest record](https://www.wowhead.com/quest=28793) |
| 1226 / 33 | 28794 They Sent Assassins | Sergeant Willem (C823) | Sergeant Willem (C823) | Human, Kul Tiran | Priest | 1476 (1) | 28786 / 0 / 0 / 0 / 28820 | 0 | [Quest record](https://www.wowhead.com/quest=28794) |
| 1226 / 34 | 28795 They Sent Assassins | Sergeant Willem (C823) | Sergeant Willem (C823) | Human, Kul Tiran | Rogue | 1476 (1) | 28787 / 0 / 0 / 0 / 28821 | 0 | [Quest record](https://www.wowhead.com/quest=28795) |
| 1226 / 35 | 28796 They Sent Assassins | Sergeant Willem (C823) | Sergeant Willem (C823) | Human, Kul Tiran | Warlock | 1476 (1) | 28788 / 0 / 0 / 0 / 28822 | 0 | [Quest record](https://www.wowhead.com/quest=28796) |
| 1226 / 36 | 28797 They Sent Assassins | Sergeant Willem (C823) | Sergeant Willem (C823) | Human, Kul Tiran | Warrior | 1476 (1) | 28789 / 0 / 0 / 0 / 28823 | 0 | [Quest record](https://www.wowhead.com/quest=28797) |
| 1226 / 37 | 28817 The Rear is Clear | Sergeant Willem (C823) | Marshal McBride (C197) | Human, Kul Tiran | Hunter | 1476 (1) | 28791 / 26389 / 0 / 0 / 26389 | 0 | [Quest record](https://www.wowhead.com/quest=28817) |
| 1226 / 38 | 28818 The Rear is Clear | Sergeant Willem (C823) | Marshal McBride (C197) | Human, Kul Tiran | Mage | 1476 (1) | 28792 / 26389 / 0 / 0 / 26389 | 0 | [Quest record](https://www.wowhead.com/quest=28818) |
| 1226 / 39 | 31145 The Rear is Clear | Sergeant Willem (C823) | Marshal McBride (C197) | Human, Kul Tiran | Death Knight, Shaman, Monk, Druid | 1476 (1) | 31144 / 26389 / 0 / 0 / 26389 | 0 | [Quest record](https://www.wowhead.com/quest=31145) |
| 1226 / 40 | 29083 The Rear is Clear | Sergeant Willem (C823) | Marshal McBride (C197) | Dwarf, Night Elf, Gnome, Draenei, Dark Iron, Dracthyr (A), Earthen (A), Worgen, Pandaren (A), Void Elf, Lightforged | Any | 1476 (1) | 29081 / 26389 / 0 / 0 / 26389 | 0 | [Quest record](https://www.wowhead.com/quest=29083) |
| 1226 / 41 | 28819 The Rear is Clear | Sergeant Willem (C823) | Marshal McBride (C197) | Human, Kul Tiran | Paladin | 1476 (1) | 28793 / 26389 / 0 / 0 / 26389 | 0 | [Quest record](https://www.wowhead.com/quest=28819) |
| 1226 / 42 | 28820 The Rear is Clear | Sergeant Willem (C823) | Marshal McBride (C197) | Human, Kul Tiran | Priest | 1476 (1) | 28794 / 26389 / 0 / 0 / 26389 | 0 | [Quest record](https://www.wowhead.com/quest=28820) |
| 1226 / 43 | 28821 The Rear is Clear | Sergeant Willem (C823) | Marshal McBride (C197) | Human, Kul Tiran | Rogue | 1476 (1) | 28795 / 26389 / 0 / 0 / 26389 | 0 | [Quest record](https://www.wowhead.com/quest=28821) |
| 1226 / 44 | 28822 The Rear is Clear | Sergeant Willem (C823) | Marshal McBride (C197) | Human, Kul Tiran | Warlock | 1476 (1) | 28796 / 26389 / 0 / 0 / 26389 | 0 | [Quest record](https://www.wowhead.com/quest=28822) |
| 1226 / 45 | 28823 The Rear is Clear | Sergeant Willem (C823) | Marshal McBride (C197) | Human, Kul Tiran | Warrior | 1476 (1) | 28797 / 26389 / 0 / 0 / 26389 | 0 | [Quest record](https://www.wowhead.com/quest=28823) |
| 1226 / 46 | 26389 Blackrock Invasion | Marshal McBride (C197) | Marshal McBride (C197) | Alliance | Any | 1476 (1) | 0 / 0 / 0 / 0 / 26390 | 0 | [Quest record](https://www.wowhead.com/quest=26389) |
| 1226 / 47 | 26391 Extinguishing Hope | Milly Osworth (C9296) | Milly Osworth (C9296) | Alliance | Any | 1476 (1) | — | 9 | [Quest record](https://www.wowhead.com/quest=26391) |
| 1226 / 48 | 26390 Ending the Invasion! | Marshal McBride (C197), Kurtok the Slayer (C42938) | Marshal McBride (C197) | Any | Any | 1476 (1) | 26389 / 0 / 0 / 0 / 54 | 0 | [Quest record](https://www.wowhead.com/quest=26390) |
| 1226 / 49 | 54 Report to Goldshire | Marshal McBride (C197) | Marshal Dughan (C240) | Alliance | Any | 1476 (1) | 26390 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=54) |
| 566 / 1 | 37112 Rest and Relaxation | Falkhaan Isenstrider (C6774) | Innkeeper Farley (C295) | Alliance | Any | 73 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=37112) |
| 566 / 2 | 47 Gold Dust Exchange | Remy "Two Times" (C241) | Remy "Two Times" (C241) | Alliance | Any | 73 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=47) |
| 566 / 3 | 60 Kobold Candles | William Pestle (C253) | William Pestle (C253) | Alliance | Any | 73 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=60) |
| 566 / 4 | 62 The Fargodeep Mine | Marshal Dughan (C240) | Marshal Dughan (C240) | Alliance | Any | 73 (1) | 0 / 0 / 0 / 0 / 76 | 1 | [Quest record](https://www.wowhead.com/quest=62) |
| 566 / 5 | 106 Young Lovers | Maybell Maclure (C251) | Tommy Joe Stonefield (C252) | Alliance | Any | 73 (1) | 0 / 0 / 0 / 0 / 111 | 0 | [Quest record](https://www.wowhead.com/quest=106) |
| 566 / 6 | 88 Princess Must Die! | Ma Stonefield (C244) | Ma Stonefield (C244) | Alliance | Any | 73 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=88) |
| 566 / 7 | 85 Lost Necklace | "Auntie" Bernice Stonefield (C246) | Billy Maclure (C247) | Alliance | Any | 73 (1) | 0 / 0 / 0 / 0 / 86 | 0 | [Quest record](https://www.wowhead.com/quest=85) |
| 566 / 8 | 86 Pie for Billy | Billy Maclure (C247) | "Auntie" Bernice Stonefield (C246) | Alliance | Any | 73 (1) | 85 / 0 / 0 / 0 / 84 | 0 | [Quest record](https://www.wowhead.com/quest=86) |
| 566 / 9 | 84 Back to Billy | "Auntie" Bernice Stonefield (C246) | Billy Maclure (C247) | Alliance | Any | 73 (1) | 86 / 0 / 0 / 0 / 87 | 0 | [Quest record](https://www.wowhead.com/quest=84) |
| 566 / 10 | 87 Goldtooth | Billy Maclure (C247) | "Auntie" Bernice Stonefield (C246) | Alliance | Any | 73 (1) | 84 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=87) |
| 566 / 11 | 111 Speak with Gramma | Tommy Joe Stonefield (C252) | Gramma Stonefield (C248) | Alliance | Any | 73 (1) | 106 / 0 / 0 / 0 / 107 | 0 | [Quest record](https://www.wowhead.com/quest=111) |
| 566 / 12 | 107 Note to William | Gramma Stonefield (C248) | William Pestle (C253) | Alliance | Any | 73 (1) | 111 / 0 / 0 / 0 / 112 | 0 | [Quest record](https://www.wowhead.com/quest=107) |
| 566 / 13 | 112 Collecting Kelp | William Pestle (C253) | William Pestle (C253) | Alliance | Any | 73 (1) | 107 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=112) |
| 566 / 14 | 114 The Escape | William Pestle (C253) | Maybell Maclure (C251) | Alliance | Any | 73 (1) | 112 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=114) |
| 566 / 15 | 76 The Jasperlode Mine | Marshal Dughan (C240) | Marshal Dughan (C240) | Alliance | Any | 73 (1) | 62 / 239 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=76) |
| 566 / 16 | 40 A Fishy Peril | Remy "Two Times" (C241) | Marshal Dughan (C240) | Alliance | Any | 73 (1) | 0 / 0 / 0 / 0 / 35 | 0 | [Quest record](https://www.wowhead.com/quest=40) |
| 566 / 17 | 35 Further Concerns | Marshal Dughan (C240) | Guard Thomas (C261) | Alliance | Any | 73 (1) | 40 / 0 / 0 / 0 / 37 | 0 | [Quest record](https://www.wowhead.com/quest=35) |
| 566 / 18 | 46 Bounty on Murlocs | Bounty Board (G203733) | Guard Thomas (C261) | Alliance | Any | 73 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=46) |
| 566 / 19 | 26152 WANTED: James Clark | Bounty Board (G203733) | Marshal Patterson (C42256) | Alliance | Any | 73 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=26152) |
| 566 / 20 | 52 Protect the Frontier | Guard Thomas (C261) | Guard Thomas (C261) | Alliance | Any | 73 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=52) |
| 566 / 21 | 83 Fine Linen Goods | Sara Timberlain (C278) | Sara Timberlain (C278) | Alliance | Any | 73 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=83) |
| 566 / 22 | 5545 A Bundle of Trouble | Supervisor Raelen (C10616) | Supervisor Raelen (C10616) | Alliance | Any | 73 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=5545) |
| 566 / 23 | 123 The Collector | — | Marshal Patterson (C42256) | Alliance | Any | 73 (1) | 0 / 0 / 0 / 0 / 147 | 0 | [Quest record](https://www.wowhead.com/quest=123) |
| 566 / 24 | 147 Manhunt | Marshal Patterson (C42256) | Marshal Patterson (C42256) | Alliance | Any | 73 (1) | 123 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=147) |
| 566 / 25 | 37 Find the Lost Guards | Guard Thomas (C261) | A half-eaten body (G55) | Alliance | Any | 73 (1) | 35 / 0 / 0 / 0 / 45 | 0 | [Quest record](https://www.wowhead.com/quest=37) |
| 566 / 26 | 45 Discover Rolf's Fate | A half-eaten body (G55) | Rolf's corpse (G56) | Alliance | Any | 73 (1) | 37 / 0 / 0 / 0 / 71 | 0 | [Quest record](https://www.wowhead.com/quest=45) |
| 566 / 27 | 71 Report to Thomas | Rolf's corpse (G56) | Guard Thomas (C261) | Alliance | Any | 73 (1) | 45 / 0 / 0 / 0 / 59 | 0 | [Quest record](https://www.wowhead.com/quest=71) |
| 566 / 28 | 59 Cloth and Leather Armor | Guard Thomas (C261) | Sara Timberlain (C278) | Alliance | Any | 73 (1) | 71 / 239 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=59) |
| 566 / 29 | 11 Riverpaw Gnoll Bounty | Deputy Rainer (C963) | Deputy Rainer (C963) | Alliance | Any | 73 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=11) |
| 566 / 30 | 176 WANTED:  "Hogger" | Wanted Poster (G68), Wanted Poster (G156561) | Marshal Dughan (C240) | Alliance | Any | 73 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=176) |

#### Coldridge Valley

| DB2 line / step | Quest | Giver in dump | Turn-in in dump | Race | Class | Tuning (min) | Links | C19 | Wowhead |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| 5395 / 1 | 24469 Hold the Line! | Joren Ironstock (C37081) | Joren Ironstock (C37081) | Alliance | Any | 1477 (1) | 0 / 0 / 0 / 0 / 24470 | 0 | [Quest record](https://www.wowhead.com/quest=24469) |
| 5395 / 2 | 24470 Give 'em What-For | Joren Ironstock (C37081) | Joren Ironstock (C37081) | Alliance | Any | 1477 (1) | 24469 / 24473 / -24470 / 0 / 24473 | 0 | [Quest record](https://www.wowhead.com/quest=24470) |
| 5395 / 3 | 24471 Aid for the Wounded | Sten Stoutarm (C658) | Sten Stoutarm (C658) | Any | Any | 1477 (1) | 24469 / 24473 / -24470 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=24471) |
| 5395 / 4 | 24473 Lockdown in Anvilmar | Joren Ironstock (C37081) | Jona Ironstock (C37087) | Alliance | Any | 1477 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=24473) |
| 5395 / 5 | 24474 First Things First: We're Gonna Need Some Beer | Jona Ironstock (C37087) | Jona Ironstock (C37087) | Alliance | Any | 1477 (1) | 24473 / 0 / 0 / 0 / 24475 | 0 | [Quest record](https://www.wowhead.com/quest=24474) |
| 5395 / 6 | 24475 All the Other Stuff | Jona Ironstock (C37087) | Jona Ironstock (C37087) | Alliance | Any | 1477 (1) | 24474 / 24487 / -24475 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=24475) |
| 5395 / 7 | 24477 Dwarven Artifacts | Grundel Harkin (C1104) | Grundel Harkin (C1104) | Alliance | Any | 1477 (1) | 24473 / 0 / 0 / 0 / 24486 | 0 | [Quest record](https://www.wowhead.com/quest=24477) |
| 5395 / 8 | 24486 Make Hay While the Sun Shines | Grundel Harkin (C1104) | Grundel Harkin (C1104) | Alliance | Any | 1477 (1) | 24477 / 24487 / -24475 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=24486) |
| 5395 / 9 | 24487 Whitebeard Needs Ye | Jona Ironstock (C37087) | Grelin Whitebeard (C786) | Alliance | Any | 1477 (1) | 0 / 0 / 0 / 0 / 182 | 0 | [Quest record](https://www.wowhead.com/quest=24487) |
| 5395 / 10 | 182 The Troll Menace | Grelin Whitebeard (C786) | Grelin Whitebeard (C786) | Alliance | Any | 1477 (1) | 24487 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=182) |
| 5395 / 11 | 24489 Trolling for Information | Apprentice Soren (C1354) | Apprentice Soren (C1354) | Alliance | Any | 1477 (1) | 24487 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=24489) |
| 5395 / 12 | 3361 A Refugee's Quandary | Felix Whindlebolt (C8416) | Felix Whindlebolt (C8416) | Any | Any | 1477 (1) | 24487 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=3361) |
| 5395 / 13 | 218 Ice and Fire | Grelin Whitebeard (C786), Grik'nir's Servant (C37514) | Grelin Whitebeard (C786) | Alliance | Any | 1477 (1) | 24489 / 0 / 0 / 0 / 24490 | 0 | [Quest record](https://www.wowhead.com/quest=218) |
| 5395 / 14 | 24490 A Trip to Ironforge | Grelin Whitebeard (C786) | Hands Springsprocket (C6782) | Alliance | Any | 1477 (1) | 218 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=24490) |
| 5395 / 15 | 24491 Follow that Gyro-Copter! | Hands Springsprocket (C6782) | Milo Geartwinge (C37113) | Alliance | Any | 1477 (1) | 24490 / 0 / 0 / 0 / 24492 | 0 | [Quest record](https://www.wowhead.com/quest=24491) |
| 5395 / 16 | 24492 Pack Your Bags | Milo Geartwinge (C37113) | Milo Geartwinge (C37113) | Alliance | Any | 1477 (1) | 24491 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=24492) |
| 5395 / 17 | 24493 Don't Forget About Us | Jona Ironstock (C37087) | Tharek Blackstone (C1872) | Alliance | Any | 1477 (1) | — | 1 | [Quest record](https://www.wowhead.com/quest=24493) |

#### Gnomeregan and New Tinkertown

| DB2 line / step | Quest | Giver in dump | Turn-in in dump | Race | Class | Tuning (min) | Links | C19 | Wowhead |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| 5398 / 1 | 27670 Pinned Down | Nevin Twistwrench (C45966) | Nevin Twistwrench (C45966) | Gnome, Mechagnome | Any | 1479 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=27670) |
| 5398 / 2 | 28167 Report to Carvo Blastbolt | Nevin Twistwrench (C45966) | Carvo Blastbolt (C47250) | Gnome, Mechagnome | Any | 1479 (1) | 27670 / 0 / 0 / 0 / 27671 | 0 | [Quest record](https://www.wowhead.com/quest=28167) |
| 5398 / 3 | 27671 See to the Survivors | Survivor (C46268), Carvo Blastbolt (C47250) | Carvo Blastbolt (C47250) | Gnome, Mechagnome | Any | 1479 (1) | 28167 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=27671) |
| 5398 / 4 | 28169 Withdraw to the Loading Room! | Carvo Blastbolt (C47250) | Gaffer Coilspring (C46274) | Gnome, Mechagnome | Any | 1479 (1) | 27671 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=28169) |
| 5398 / 5 | 27635 Decontamination | Gaffer Coilspring (C46274) | Technician Braggle (C46255) | Gnome, Mechagnome | Any | 1479 (1) | 28169 / 0 / 0 / 0 / 27674 | 0 | [Quest record](https://www.wowhead.com/quest=27635) |
| 5398 / 6 | 27674 To the Surface | Technician Braggle (C46255) | Nevin Twistwrench (C42396) | Gnome, Mechagnome | Any | 1479 (1) | 27635 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=27674) |
| 5398 / 7 | 26197 The Future of Gnomeregan | Nevin Twistwrench (C42396) | Bipsi Frostflinger (C42331) | Alliance | Mage | 1479 (1) | 27674 / 0 / 0 / 0 / 26421 | 0 | [Quest record](https://www.wowhead.com/quest=26197) |
| 5398 / 8 | 26199 The Future of Gnomeregan | Nevin Twistwrench (C42396) | "Doc" Cogspin (C42323) | Alliance | Priest | 1479 (1) | 27674 / 0 / 0 / 0 / 26422 | 0 | [Quest record](https://www.wowhead.com/quest=26199) |
| 5398 / 9 | 26202 The Future of Gnomeregan | Nevin Twistwrench (C42396) | Alamar Grimm (C460) | Alliance | Warlock | 1479 (1) | 27674 / 0 / 0 / 0 / 26424 | 0 | [Quest record](https://www.wowhead.com/quest=26202) |
| 5398 / 10 | 26203 The Future of Gnomeregan | Nevin Twistwrench (C42396) | Drill Sergeant Steamcrank (C42324) | Alliance | Warrior | 1479 (1) | 27674 / 0 / 0 / 0 / 26425 | 0 | [Quest record](https://www.wowhead.com/quest=26203) |
| 5398 / 11 | 26206 The Future of Gnomeregan | Nevin Twistwrench (C42396) | Kelsey Steelspark (C42366) | Alliance | Rogue | 1479 (1) | 27674 / 0 / 0 / 0 / 26423 | 0 | [Quest record](https://www.wowhead.com/quest=26206) |
| 5398 / 12 | 31135 The Future of Gnomeregan | — | Xi, Friend to the Small (C63238) | Alliance | Monk | 1479 (1) | 27674 / 0 / 0 / 0 / 31137 | 0 | [Quest record](https://www.wowhead.com/quest=31135) |
| 5398 / 13 | 41217 The Future of Gnomeregan | — | Muffinus Chromebrew (C103614) | Alliance | Hunter | 1479 (1) | 27674 / 0 / 0 / 0 / 41218 | 0 | [Quest record](https://www.wowhead.com/quest=41217) |
| 5398 / 14 | 26421 Meet the High Tinker | Bipsi Frostflinger (C42331) | High Tinker Mekkatorque (C42317) | Gnome, Mechagnome | Mage | 1479 (1) | 26197 / 26208 / 0 / 0 / 26208 | 0 | [Quest record](https://www.wowhead.com/quest=26421) |
| 5398 / 15 | 26422 Meet the High Tinker | "Doc" Cogspin (C42323) | High Tinker Mekkatorque (C42317) | Gnome, Mechagnome | Priest | 1479 (1) | 26199 / 26208 / 0 / 0 / 26208 | 0 | [Quest record](https://www.wowhead.com/quest=26422) |
| 5398 / 16 | 26423 Meet the High Tinker | Kelsey Steelspark (C42366) | High Tinker Mekkatorque (C42317) | Gnome, Mechagnome | Rogue | 1479 (1) | 26206 / 26208 / 0 / 0 / 26208 | 0 | [Quest record](https://www.wowhead.com/quest=26423) |
| 5398 / 17 | 26424 Meet the High Tinker | Alamar Grimm (C460) | High Tinker Mekkatorque (C42317) | Gnome, Mechagnome | Warlock | 1479 (1) | 26202 / 26208 / 0 / 0 / 26208 | 0 | [Quest record](https://www.wowhead.com/quest=26424) |
| 5398 / 18 | 26425 Meet the High Tinker | Drill Sergeant Steamcrank (C42324) | High Tinker Mekkatorque (C42317) | Gnome, Mechagnome | Warrior | 1479 (1) | 26203 / 26208 / 0 / 0 / 26208 | 0 | [Quest record](https://www.wowhead.com/quest=26425) |
| 5398 / 19 | 31137 Meet the High Tinker | — | High Tinker Mekkatorque (C42317) | Gnome, Mechagnome | Monk | 1479 (1) | 31135 / 26208 / 0 / 0 / 26208 | 0 | [Quest record](https://www.wowhead.com/quest=31137) |
| 5398 / 20 | 41218 Meet the High Tinker | — | High Tinker Mekkatorque (C42317) | Gnome, Mechagnome | Hunter | 1479 (1) | 41217 / 26208 / 0 / 0 / 26208 | 0 | [Quest record](https://www.wowhead.com/quest=41218) |
| 5398 / 21 | 26208 The Fight Continues | High Tinker Mekkatorque (C42317) | High Tinker Mekkatorque (C42317) | Alliance | Any | 1479 (1) | 0 / 0 / 0 / 0 / 26566 | 0 | [Quest record](https://www.wowhead.com/quest=26208) |
| 5398 / 22 | 26566 A Triumph of Gnomish Ingenuity | High Tinker Mekkatorque (C42317) | Engineer Grindspark (C42553) | Alliance | Any | 1479 (1) | 26208 / 0 / 0 / 0 / 26222 | 0 | [Quest record](https://www.wowhead.com/quest=26566) |
| 5398 / 23 | 26222 Scrounging for Parts | Engineer Grindspark (C42553) | Engineer Grindspark (C42553) | Alliance | Any | 1479 (1) | 26566 / 0 / 0 / 0 / 26205 | 0 | [Quest record](https://www.wowhead.com/quest=26222) |
| 5398 / 24 | 26205 A Job for the Multi-Bot | Engineer Grindspark (C42553) | Engineer Grindspark (C42553) | Alliance | Any | 1479 (1) | 26222 / 26316 / -26205 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=26205) |
| 5398 / 25 | 26264 What's Left Behind | Tock Sprysprocket (C42611) | Tock Sprysprocket (C42611) | Alliance | Any | 1479 (1) | 26222 / 26316 / -26205 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=26264) |
| 5398 / 26 | 26265 Dealing with the Fallout | Corporal Fizzwhistle (C42630) | Corporal Fizzwhistle (C42630) | Alliance | Any | 1479 (1) | 26222 / 26316 / -26205 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=26265) |
| 5398 / 27 | 26316 What's Keeping Kharmarn? | Captain Tread Sparknozzle (C42489) | Kharmarn Palegrip (C42708) | Alliance | Any | 1479 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=26316) |
| 5398 / 28 | 26284 Missing in Action | Kharmarn Palegrip (C42708) | Kharmarn Palegrip (C42708) | Alliance | Any | 1479 (1) | 26316 / 26318 / -26284 / 0 / 26318 | 0 | [Quest record](https://www.wowhead.com/quest=26284) |
| 5398 / 29 | 26285 Get Me Explosives Back! | Kharmarn Palegrip (C42708) | Kharmarn Palegrip (C42708) | Alliance | Any | 1479 (1) | 26316 / 26318 / -26284 / 0 / 26318 | 0 | [Quest record](https://www.wowhead.com/quest=26285) |
| 5398 / 30 | 26318 Finishin' the Job | Kharmarn Palegrip (C42708) | Kharmarn Palegrip (C42708) | Alliance | Any | 1479 (1) | 0 / 0 / 0 / 0 / 26329 | 0 | [Quest record](https://www.wowhead.com/quest=26318) |
| 5398 / 31 | 26329 One More Thing | Kharmarn Palegrip (C42708) | High Tinker Mekkatorque (C42317) | Alliance | Any | 1479 (1) | 26318 / 0 / 0 / 0 / 26331 | 0 | [Quest record](https://www.wowhead.com/quest=26329) |
| 5398 / 32 | 26331 Crushcog's Minions | High Tinker Mekkatorque (C42317) | High Tinker Mekkatorque (C42317) | Alliance | Any | 1479 (1) | 26329 / 26339 / -26331 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=26331) |
| 5398 / 33 | 26333 No Tanks! | Hinkles Fastblast (C42491) | Hinkles Fastblast (C42491) | Alliance | Any | 1479 (1) | 26329 / 26339 / -26331 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=26333) |
| 5398 / 34 | 26339 Staging in Brewnall | Kelsey Steelspark (C42366) | Jarvi Shadowstep (C42353) | Alliance | Any | 1479 (1) | 0 / 0 / 0 / 0 / 26342 | 0 | [Quest record](https://www.wowhead.com/quest=26339) |
| 5398 / 35 | 26342 Paint it Black | Jarvi Shadowstep (C42353) | Jarvi Shadowstep (C42353) | Alliance | Any | 1479 (1) | 26339 / 0 / 0 / 0 / 26364 | 0 | [Quest record](https://www.wowhead.com/quest=26342) |
| 5398 / 36 | 26364 Down with Crushcog! | Jarvi Shadowstep (C42353) | Jarvi Shadowstep (C42353) | Alliance | Any | 1479 (1) | 26342 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=26364) |
| 5398 / 37 | 26373 On to Kharanos | Jarvi Shadowstep (C42353) | Captain Tharran (C40950) | Alliance | Any | 1479 (1) | 26364 / 0 / 0 / 25724 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=26373) |

#### Shadowglen

| DB2 line / step | Quest | Giver in dump | Turn-in in dump | Race | Class | Tuning (min) | Links | C19 | Wowhead |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| 5396 / 1 | 28713 The Balance of Nature | Ilthalaine (C2079) | Ilthalaine (C2079) | Any | Any | 1478 (1) | 0 / 0 / 0 / 0 / 28714 | 0 | [Quest record](https://www.wowhead.com/quest=28713) |
| 5396 / 2 | 28714 Fel Moss Corruption | Ilthalaine (C2079) | Ilthalaine (C2079) | Any | Any | 1478 (1) | 28713 / 28723 / -28714 / 0 / 28734 | 0 | [Quest record](https://www.wowhead.com/quest=28714) |
| 5396 / 3 | 28734 A Favor for Melithar | Ilthalaine (C2079) | Melithar Staghelm (C2077) | Any | Any | 1478 (1) | 28714 / 0 / 0 / 28715 / 28715 | 0 | [Quest record](https://www.wowhead.com/quest=28734) |
| 5396 / 4 | 28715 Demonic Thieves | Melithar Staghelm (C2077) | Melithar Staghelm (C2077) | Any | Any | 1478 (1) | 28713 / 28723 / -28714 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=28715) |
| 5396 / 5 | 28723 Priestess of the Moon | Ilthalaine (C2079) | Dentaria Silverglade (C49479) | Any | Any | 1478 (1) | 0 / 0 / 0 / 0 / 28724 | 0 | [Quest record](https://www.wowhead.com/quest=28723) |
| 5396 / 6 | 28724 Iverron's Antidote | Dentaria Silverglade (C49479) | Dentaria Silverglade (C49479) | Any | Any | 1478 (1) | 28723 / 0 / 0 / 0 / 28725 | 0 | [Quest record](https://www.wowhead.com/quest=28724) |
| 5396 / 7 | 28730 Precious Waters | Dentaria Silverglade (C49479) | Tenaron Stormgrip (C3514) | Any | Any | 1478 (1) | 28729 / 0 / 0 / 0 / 28731 | 0 | [Quest record](https://www.wowhead.com/quest=28730) |
| 5396 / 8 | 28725 The Woodland Protector | Dentaria Silverglade (C49479) | Tarindrella (C49480) | Any | Any | 1478 (1) | 28724 / 0 / 0 / 0 / 28726 | 0 | [Quest record](https://www.wowhead.com/quest=28725) |
| 5396 / 9 | 28726 Webwood Corruption | Tarindrella (C49480) | Tarindrella (C49480) | Any | Any | 1478 (1) | 28725 / 0 / 0 / 0 / 28727 | 0 | [Quest record](https://www.wowhead.com/quest=28726) |
| 5396 / 10 | 28727 Vile Touch | Tarindrella (C49480) | Tarindrella (C49480) | Alliance | Any | 1478 (1) | 28726 / 0 / 0 / 0 / 28728 | 0 | [Quest record](https://www.wowhead.com/quest=28727) |
| 5396 / 11 | 28728 Signs of Things to Come | Tarindrella (C49480) | Dentaria Silverglade (C49479) | Any | Any | 1478 (1) | 28727 / 0 / 0 / 0 / 28729 | 0 | [Quest record](https://www.wowhead.com/quest=28728) |
| 5396 / 12 | 28729 Teldrassil: Crown of Azeroth | Dentaria Silverglade (C49479) | Dentaria Silverglade (C49479) | Any | Any | 1478 (1) | 28728 / 0 / 0 / 0 / 28730 | 0 | [Quest record](https://www.wowhead.com/quest=28729) |
| 5396 / 13 | 28731 Teldrassil: Passing Awareness | Tenaron Stormgrip (C3514) | Corithras Moonrage (C3515) | Any | Any | 1478 (1) | 28730 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=28731) |

#### Ammen Vale

| DB2 line / step | Quest | Giver in dump | Turn-in in dump | Race | Class | Tuning (min) | Links | C19 | Wowhead |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| 5404 / 1 | 9279 You Survived! | Megelon (C16475) | Proenitus (C16477) | Draenei | Any | 1480 (1) | 0 / 0 / 0 / 9280 / 9280 | 0 | [Quest record](https://www.wowhead.com/quest=9279) |
| 5404 / 2 | 9280 Replenishing the Healing Crystals | Proenitus (C16477) | Proenitus (C16477) | Draenei | Any | 1480 (1) | 0 / 9409 / 0 / 0 / 9409 | 0 | [Quest record](https://www.wowhead.com/quest=9280) |
| 5404 / 3 | 9369 Replenishing the Healing Crystals | Proenitus (C16477) | Proenitus (C16477) | Human, Dwarf, Night Elf, Gnome, Dark Iron, Mechagnome, Dracthyr (A), Earthen (A), Haranir (A), Worgen, Pandaren (A), Void Elf, Lightforged, Kul Tiran | Any | 1480 (1) | 0 / 9409 / 0 / 0 / 9409 | 0 | [Quest record](https://www.wowhead.com/quest=9369) |
| 5404 / 4 | 9409 Urgent Delivery! | Proenitus (C16477) | Zalduun (C16502) | Alliance | Any | 1480 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=9409) |
| 5404 / 5 | 9283 Rescue the Survivors! | Draenei Survivor (C16483), Zalduun (C16502) | Zalduun (C16502) | Draenei | Any | 1480 (1) | 9409 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=9283) |
| 5404 / 6 | 9371 Botanist Taerix | Proenitus (C16477) | Botanist Taerix (C16514) | Alliance | Any | 1480 (1) | 9409 / 0 / 0 / 10302 / 10302 | 0 | [Quest record](https://www.wowhead.com/quest=9371) |
| 5404 / 7 | 10302 Volatile Mutations | Botanist Taerix (C16514) | Botanist Taerix (C16514) | Any | Any | 1480 (1) | 0 / 0 / 0 / 0 / 9293 | 2 | [Quest record](https://www.wowhead.com/quest=10302) |
| 5404 / 8 | 9293 What Must Be Done... | Botanist Taerix (C16514) | Botanist Taerix (C16514) | Alliance | Any | 1480 (1) | 10302 / 0 / 0 / 0 / 9293 | 0 | [Quest record](https://www.wowhead.com/quest=9293) |
| 5404 / 9 | 9799 Botanical Legwork | Apprentice Vishael (C20233) | Apprentice Vishael (C20233) | Alliance | Any | 1480 (1) | 10302 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=9799) |
| 5404 / 10 | 9294 Healing the Lake | Botanist Taerix (C16514) | Botanist Taerix (C16514) | Alliance | Any | 1480 (1) | 9293 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=9294) |
| 5404 / 11 | 10304 Vindicator Aldar | Botanist Taerix (C16514) | Vindicator Aldar (C16535) | Any | Any | 1480 (1) | 9294 / 0 / 0 / 9303 / 9303 | 0 | [Quest record](https://www.wowhead.com/quest=10304) |
| 5404 / 12 | 9303 Inoculation | Inoculated Nestlewood Owlkin (C16534), Vindicator Aldar (C16535) | Vindicator Aldar (C16535) | Alliance | Any | 1480 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=9303) |
| 5404 / 13 | 37444 Inoculation | — | Vindicator Aldar (C16535) | Alliance | Any | 1480 (1) | 10302 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=37444) |
| 5404 / 14 | 9309 The Missing Scout | Vindicator Aldar (C16535) | Tolaan (C16546) | Alliance | Any | 1480 (1) | 37444 / 0 / 0 / 0 / 10303 | 0 | [Quest record](https://www.wowhead.com/quest=9309) |
| 5404 / 15 | 10303 The Blood Elves | Tolaan (C16546) | Tolaan (C16546) | Any | Any | 1480 (1) | 9309 / 0 / 0 / 0 / 9311 | 0 | [Quest record](https://www.wowhead.com/quest=10303) |
| 5404 / 16 | 9311 Blood Elf Spy | Tolaan (C16546) | Vindicator Aldar (C16535) | Alliance | Any | 1480 (1) | 10303 / 9312 / -9311 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=9311) |
| 5404 / 17 | 9798 Blood Elf Plans | — | Vindicator Aldar (C16535) | Alliance | Any | 1480 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=9798) |
| 5404 / 18 | 9305 Spare Parts | Technician Zhanaa (C17071) | Technician Zhanaa (C17071) | Alliance | Any | 1480 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=9305) |
| 5404 / 19 | 37445 Spare Parts | — | Technician Zhanaa (C17071) | Alliance | Any | 1480 (1) | 10302 / 9312 / -9311 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=37445) |
| 5404 / 20 | 9312 The Emitter | Vindicator Aldar (C16535) | Technician Zhanaa (C17071) | Alliance | Any | 1480 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=9312) |
| 5404 / 21 | 9313 Travel to Azure Watch | Technician Zhanaa (C17071) | Technician Dyvuun (C16551) | Alliance | Any | 76 (1) | 9312 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=9313) |
| 5404 / 22 | 9314 Word from Azure Watch | Aeun (C16554) | Caregiver Chellan (C16553) | Alliance | Any | 76 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=9314) |

#### Gilneas

| DB2 line / step | Quest | Giver in dump | Turn-in in dump | Race | Class | Tuning (min) | Links | C19 | Wowhead |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| 572 / 1 | 14078 Lockdown! | Prince Liam Greymane (C34850) | Lieutenant Walden (C34863) | Worgen | Any | 78 (1) | 0 / 0 / 0 / 0 / 14091 | 0 | [Quest record](https://www.wowhead.com/quest=14078) |
| 572 / 2 | 14091 Something's Amiss | Lieutenant Walden (C34863) | Prince Liam Greymane (C34913) | Worgen | Any | 78 (1) | 14078 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=14091) |
| 572 / 3 | 14093 All Hell Breaks Loose | Prince Liam Greymane (C34913) | Prince Liam Greymane (C34913) | Worgen | Any | 78 (1) | 14091 / 14099 / -14093 / 0 / 14099 | 0 | [Quest record](https://www.wowhead.com/quest=14093) |
| 572 / 4 | 14098 Evacuate the Merchant Square | Prince Liam Greymane (C34913), Gilneas Evacuation Facing Marker (First) (C35830) | Prince Liam Greymane (C34913) | Worgen | Any | 78 (1) | 14091 / 14099 / -14093 / 0 / 14099 | 0 | [Quest record](https://www.wowhead.com/quest=14098) |
| 572 / 5 | 14094 Salvage the Supplies | Gwen Armstead (C34936) | Gwen Armstead (C34936) | Worgen | Any | 78 (1) | 0 / 14099 / -14093 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=14094) |
| 572 / 6 | 14099 Royal Orders | Prince Liam Greymane (C34913) | Gwen Armstead (C35840) | Worgen | Any | 78 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=14099) |
| 572 / 7 | 14280 The Winds Know Your Name... Apparently | Gwen Armstead (C35840) | Celestine of the Harvest (C35873) | Worgen | Druid | 78 (1) | 0 / 0 / 0 / 0 / 14291 | 2 | [Quest record](https://www.wowhead.com/quest=14280) |
| 572 / 8 | 14275 Someone's Keeping Track of You | Gwen Armstead (C35840) | Huntsman Blake (C35874) | Worgen | Hunter | 78 (1) | 0 / 0 / 0 / 0 / 14290 | 2 | [Quest record](https://www.wowhead.com/quest=14275) |
| 572 / 9 | 14277 Arcane Inquiries | Gwen Armstead (C35840) | Myriam Spellwaker (C35872) | Worgen | Mage | 78 (1) | 0 / 0 / 0 / 0 / 14288 | 2 | [Quest record](https://www.wowhead.com/quest=14277) |
| 572 / 10 | 14278 Seek the Sister | Gwen Armstead (C35840) | Sister Almyra (C35870) | Worgen | Priest | 78 (1) | 0 / 0 / 0 / 0 / 14289 | 2 | [Quest record](https://www.wowhead.com/quest=14278) |
| 572 / 11 | 14269 Someone's Looking for You | Gwen Armstead (C35840) | Loren the Fence (C35871) | Worgen | Rogue | 78 (1) | 0 / 0 / 0 / 0 / 14285 | 2 | [Quest record](https://www.wowhead.com/quest=14269) |
| 572 / 12 | 14273 Shady Associates | Gwen Armstead (C35840) | Vitus Darkwalker (C35869) | Worgen | Warlock | 78 (1) | 0 / 0 / 0 / 0 / 14287 | 2 | [Quest record](https://www.wowhead.com/quest=14273) |
| 572 / 13 | 14265 Your Instructor | Gwen Armstead (C35840) | Sergeant Cleese (C35839) | Worgen | Warrior | 78 (1) | 0 / 0 / 0 / 0 / 14286 | 2 | [Quest record](https://www.wowhead.com/quest=14265) |
| 572 / 14 | 75190 Ready and Abel | Gwen Armstead (C35840) | Todd Abel (C203258) | Worgen | Any | 78 (1) | 0 / 0 / 0 / 0 / 75189 | 2 | [Quest record](https://www.wowhead.com/quest=75190) |
| 572 / 15 | 14291 Safety in Numbers | Celestine of the Harvest (C35873) | King Genn Greymane (C35112) | Worgen | Any | 78 (1) | 14280 / 0 / 0 / 0 / 14157 | 0 | [Quest record](https://www.wowhead.com/quest=14291) |
| 572 / 16 | 14290 Safety in Numbers | Huntsman Blake (C35874) | King Genn Greymane (C35112) | Worgen | Any | 78 (1) | 14275 / 0 / 0 / 0 / 14157 | 0 | [Quest record](https://www.wowhead.com/quest=14290) |
| 572 / 17 | 14288 Safety in Numbers | Myriam Spellwaker (C35872) | King Genn Greymane (C35112) | Worgen | Any | 78 (1) | 14277 / 0 / 0 / 0 / 14157 | 0 | [Quest record](https://www.wowhead.com/quest=14288) |
| 572 / 18 | 14289 Safety in Numbers | Sister Almyra (C35870) | King Genn Greymane (C35112) | Worgen | Any | 78 (1) | 14278 / 0 / 0 / 0 / 14157 | 0 | [Quest record](https://www.wowhead.com/quest=14289) |
| 572 / 19 | 14285 Safety in Numbers | Loren the Fence (C35871) | King Genn Greymane (C35112) | Worgen | Any | 78 (1) | 14269 / 0 / 0 / 0 / 14157 | 0 | [Quest record](https://www.wowhead.com/quest=14285) |
| 572 / 20 | 14287 Safety in Numbers | Vitus Darkwalker (C35869) | King Genn Greymane (C35112) | Worgen | Any | 78 (1) | 14273 / 0 / 0 / 0 / 14157 | 0 | [Quest record](https://www.wowhead.com/quest=14287) |
| 572 / 21 | 14286 Safety in Numbers | Sergeant Cleese (C35839) | King Genn Greymane (C35112) | Worgen | Any | 78 (1) | 14265 / 0 / 0 / 0 / 14157 | 0 | [Quest record](https://www.wowhead.com/quest=14286) |
| 572 / 22 | 75189 Safety in Numbers | Todd Abel (C203258) | King Genn Greymane (C35112) | Worgen | Any | 78 (1) | 75190 / 0 / 0 / 0 / 14157 | 0 | [Quest record](https://www.wowhead.com/quest=75189) |
| 572 / 23 | 14157 Old Divisions | King Genn Greymane (C35112) | Captain Broderick (C50371) | Worgen | Any | 78 (1) | 0 / 0 / 0 / 0 / 28850 | 8 | [Quest record](https://www.wowhead.com/quest=14157) |
| 572 / 24 | 24930 While You're At It | Lord Godfrey (C35115), Bloodfang Worgen (C35118) | Lord Godfrey (C35115) | Worgen | Any | 78 (1) | 0 / 14159 / -24930 / 0 / 0 | 8 | [Quest record](https://www.wowhead.com/quest=24930) |
| 572 / 25 | 28850 The Prison Rooftop | Captain Broderick (C50371) | Lord Darius Crowley (C35077) | Worgen | Any | 78 (1) | 14157 / 0 / 0 / 0 / 14154 | 0 | [Quest record](https://www.wowhead.com/quest=28850) |
| 572 / 26 | 14154 By the Skin of His Teeth | Lord Darius Crowley (C35077) | Lord Darius Crowley (C35077) | Worgen | Any | 78 (1) | 28850 / 0 / 0 / 0 / 26129 | 0 | [Quest record](https://www.wowhead.com/quest=14154) |
| 572 / 27 | 26129 Brothers In Arms | Lord Darius Crowley (C35077) | King Genn Greymane (C35112) | Worgen | Any | 78 (1) | 14154 / 14159 / -24930 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=26129) |
| 572 / 28 | 14159 The Rebel Lord's Arsenal | King Genn Greymane (C35112) | Josiah Avery (C35369) | Worgen | Any | 78 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=14159) |
| 572 / 29 | 14204 From the Shadows | Lorna Crowley (C35378), Bloodfang Lurker (C35463) | Lorna Crowley (C35378) | Worgen | Any | 78 (1) | 14159 / 0 / 0 / 0 / 14214 | 0 | [Quest record](https://www.wowhead.com/quest=14204) |
| 572 / 30 | 14214 Message to Greymane | Lorna Crowley (C35378) | King Genn Greymane (C35550) | Worgen | Any | 78 (1) | 14204 / 0 / 0 / 0 / 14293 | 0 | [Quest record](https://www.wowhead.com/quest=14214) |
| 572 / 31 | 14293 Save Krennan Aranas | King Genn Greymane (C35550) | Lord Godfrey (C35906) | Worgen | Any | 78 (1) | 14214 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=14293) |
| 572 / 32 | 14294 Time to Regroup | Lord Godfrey (C35906) | King Genn Greymane (C35911) | Worgen | Any | 78 (1) | 14293 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=14294) |
| 572 / 33 | 14212 Sacrifices | Lord Darius Crowley (C35552) | Tobias Mistmantle (C35618) | Worgen | Any | 78 (1) | 14294 / 0 / 0 / 0 / 14218 | 0 | [Quest record](https://www.wowhead.com/quest=14212) |
| 572 / 34 | 14218 By Blood and Ash | Bloodfang Stalker (C35229), Tobias Mistmantle (C35618) | Tobias Mistmantle (C35618) | Worgen | Any | 78 (1) | 14212 / 0 / 0 / 0 / 14221 | 0 | [Quest record](https://www.wowhead.com/quest=14218) |
| 572 / 35 | 14221 Never Surrender, Sometimes Retreat | Tobias Mistmantle (C35618) | Lord Darius Crowley (C35566) | Worgen | Any | 78 (1) | 14218 / 0 / 0 / 0 / 14222 | 0 | [Quest record](https://www.wowhead.com/quest=14221) |
| 572 / 36 | 14222 Last Stand | Lord Darius Crowley (C35566), Frenzied Stalker (C35627) | Lord Darius Crowley (C35566) | Worgen | Any | 78 (1) | 14221 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=14222) |
| 572 / 37 | 14375 Last Chance at Humanity | King Genn Greymane (C36332) | King Genn Greymane (C36332) | Worgen | Any | 78 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=14375) |
| 572 / 38 | 14313 Among Humans Again | Lord Godfrey (C36170) | Krennan Aranas (C36132) | Worgen | Any | 78 (1) | 0 / 14320 / 14313 / 0 / 14320 | 0 | [Quest record](https://www.wowhead.com/quest=14313) |
| 572 / 39 | 14320 In Need of Ingredients | Krennan Aranas (C36132) | Crate of Mandrake Essence (G196394) | Worgen | Any | 78 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=14320) |
| 572 / 40 | 14321 Invasion | Slain Watchman (C36205) | Gwen Armstead (C34571) | Worgen | Any | 78 (1) | 0 / 0 / 0 / 0 / 14336 | 0 | [Quest record](https://www.wowhead.com/quest=14321) |
| 572 / 41 | 14336 Kill or Be Killed | Gwen Armstead (C34571) | Prince Liam Greymane (C36140) | Worgen | Any | 78 (1) | 14321 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=14336) |
| 572 / 42 | 14347 Hold the Line | Prince Liam Greymane (C36140) | Prince Liam Greymane (C36140) | Worgen | Any | 78 (1) | 0 / 14366 / 14347 / 0 / 14366 | 0 | [Quest record](https://www.wowhead.com/quest=14347) |
| 572 / 43 | 14348 You Can't Take 'Em Alone | Prince Liam Greymane (C36140) | Prince Liam Greymane (C36140) | Worgen | Any | 78 (1) | 0 / 14366 / 14347 / 0 / 14366 | 0 | [Quest record](https://www.wowhead.com/quest=14348) |
| 572 / 44 | 14366 Holding Steady | Prince Liam Greymane (C36140) | Gwen Armstead (C34571) | Worgen | Any | 78 (1) | 0 / 0 / 0 / 0 / 14367 | 0 | [Quest record](https://www.wowhead.com/quest=14366) |
| 572 / 45 | 14367 The Allens' Storm Cellar | Gwen Armstead (C34571) | Lord Godfrey (C36290) | Worgen | Any | 78 (1) | 14366 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=14367) |
| 572 / 46 | 14369 Unleash the Beast | Lord Godfrey (C36290) | Lord Godfrey (C36290) | Worgen | Any | 78 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=14369) |
| 572 / 47 | 14368 Save the Children! | Melinda Hammond (C36291) | Melinda Hammond (C36291) | Worgen | Any | 78 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=14368) |
| 572 / 48 | 14382 Two By Sea | Lord Godfrey (C36290) | Lord Godfrey (C36290) | Worgen | Any | 78 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=14382) |
| 572 / 49 | 14386 Leader of the Pack | Lord Godfrey (C36290) | Lord Godfrey (C36290) | Worgen | Any | 78 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=14386) |
| 572 / 50 | 14396 As the Land Shatters | Lord Godfrey (C36290) | Prince Liam Greymane (C36451) | Worgen | Any | 78 (1) | 0 / 0 / 0 / 0 / 14395 | 0 | [Quest record](https://www.wowhead.com/quest=14396) |
| 572 / 51 | 14395 Gasping for Breath | Prince Liam Greymane (C36451) | Prince Liam Greymane (C36451) | Worgen | Any | 78 (1) | 14396 / 0 / 0 / 0 / 14397 | 0 | [Quest record](https://www.wowhead.com/quest=14395) |
| 572 / 52 | 14397 Evacuation | Prince Liam Greymane (C36451) | Gwen Armstead (C36452) | Worgen | Any | 78 (1) | 14395 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=14397) |
| 572 / 53 | 14398 Grandma Wahl | Gwen Armstead (C36452) | Grandma Wahl (C36458) | Worgen | Any | 78 (1) | 0 / 0 / 0 / 0 / 14399 | 0 | [Quest record](https://www.wowhead.com/quest=14398) |
| 572 / 54 | 14399 Grandma's Lost It Alright | Grandma Wahl (C36458) | Grandma Wahl (C36458) | Worgen | Any | 78 (1) | 14398 / 0 / 0 / 0 / 14400 | 0 | [Quest record](https://www.wowhead.com/quest=14399) |
| 572 / 55 | 14400 I Can't Wear This | Grandma Wahl (C36458) | Grandma Wahl (C36458) | Worgen | Any | 78 (1) | 14399 / 14401 / 14400 / 0 / 14401 | 0 | [Quest record](https://www.wowhead.com/quest=14400) |
| 572 / 56 | 14401 Grandma's Cat | Grandma Wahl (C36458) | Grandma Wahl (C36458) | Worgen | Any | 78 (1) | 0 / 14402 / 14401 / 0 / 14402 | 0 | [Quest record](https://www.wowhead.com/quest=14401) |
| 572 / 57 | 14403 The Hayward Brothers | Gwen Armstead (C36452) | Sebastian Hayward (C36456) | Worgen | Any | 78 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=14403) |
| 572 / 58 | 14404 Not Quite Shipshape | Sebastian Hayward (C36456) | Sebastian Hayward (C36456) | Worgen | Any | 78 (1) | 0 / 14402 / 14401 / 0 / 14405 | 0 | [Quest record](https://www.wowhead.com/quest=14404) |
| 572 / 59 | 14412 Washed Up | Sebastian Hayward (C36456) | Sebastian Hayward (C36456) | Worgen | Any | 78 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=14412) |
| 572 / 60 | 14406 The Crowley Orchard | Gwen Armstead (C36452) | Lorna Crowley (C36457) | Worgen | Any | 78 (1) | 14399 / 14401 / 14400 / 0 / 14416 | 0 | [Quest record](https://www.wowhead.com/quest=14406) |
| 572 / 61 | 14416 The Hungry Ettin | Lorna Crowley (C36457) | Lorna Crowley (C36457) | Worgen | Any | 78 (1) | 0 / 14402 / 14401 / 0 / 14463 | 0 | [Quest record](https://www.wowhead.com/quest=14416) |
| 572 / 62 | 14463 Horses for Duskhaven | Lorna Crowley (C36457) | Gwen Armstead (C36452) | Worgen | Any | 78 (1) | 0 / 14465 / 14402 / 0 / 14465 | 0 | [Quest record](https://www.wowhead.com/quest=14463) |
| 572 / 63 | 14402 Ready to Go | Grandma Wahl (C36458) | Gwen Armstead (C36452) | Worgen | Any | 78 (1) | 0 / 14465 / 14402 / 0 / 14465 | 0 | [Quest record](https://www.wowhead.com/quest=14402) |
| 572 / 64 | 14405 Escape By Sea | Sebastian Hayward (C36456) | Gwen Armstead (C36452) | Worgen | Any | 78 (1) | 0 / 14465 / 14402 / 0 / 14465 | 0 | [Quest record](https://www.wowhead.com/quest=14405) |
| 572 / 65 | 14465 To Greymane Manor | Gwen Armstead (C36452) | Queen Mia Greymane (C36606) | Any | Any | 78 (1) | 0 / 0 / 0 / 0 / 14466 | 0 | [Quest record](https://www.wowhead.com/quest=14465) |
| 572 / 66 | 14466 The King's Observatory | Queen Mia Greymane (C36606) | King Genn Greymane (C36743) | Worgen | Any | 78 (1) | 14465 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=14466) |
| 572 / 67 | 14467 Alas, Gilneas! | King Genn Greymane (C36743) | King Genn Greymane (C36743) | Worgen | Any | 78 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=14467) |
| 572 / 68 | 24438 Exodus | King Genn Greymane (C36743) | Prince Liam Greymane (C37065) | Any | Any | 78 (1) | 0 / 0 / 0 / 0 / 24468 | 0 | [Quest record](https://www.wowhead.com/quest=24438) |
| 572 / 69 | 24468 Stranded at the Marsh | Prince Liam Greymane (C37065) | Prince Liam Greymane (C37065) | Worgen | Any | 78 (1) | 24438 / 0 / 0 / 0 / 24472 | 0 | [Quest record](https://www.wowhead.com/quest=24468) |
| 572 / 70 | 24472 Introductions Are in Order | Prince Liam Greymane (C37065) | Prince Liam Greymane (C37065) | Worgen | Any | 78 (1) | 24468 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=24472) |
| 572 / 71 | 24483 Stormglen | Prince Liam Greymane (C37065) | Gwen Armstead (C37102) | Worgen | Any | 78 (1) | 0 / 0 / 0 / 0 / 24484 | 0 | [Quest record](https://www.wowhead.com/quest=24483) |
| 572 / 72 | 24484 Pest Control | Gwen Armstead (C37102) | Gwen Armstead (C37102) | Worgen | Any | 78 (1) | 24483 / 0 / 0 / 0 / 24501 | 0 | [Quest record](https://www.wowhead.com/quest=24484) |
| 572 / 73 | 24501 Queen-Sized Troubles | Gwen Armstead (C37102) | Gwen Armstead (C37102) | Worgen | Any | 78 (1) | 24484 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=24501) |
| 572 / 74 | 24495 Pieces of the Past | Lorna Crowley (C37815) | Lorna Crowley (C37815) | Worgen | Any | 78 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=24495) |
| 572 / 75 | 24578 The Blackwald | Lorna Crowley (C37815) | Belysra Starbreeze (C37822) | Worgen | Any | 78 (1) | 0 / 0 / 0 / 0 / 24616 | 0 | [Quest record](https://www.wowhead.com/quest=24578) |
| 572 / 76 | 24616 Losing Your Tail | Belysra Starbreeze (C37822) | Belysra Starbreeze (C37822) | Worgen | Any | 78 (1) | 24578 / 0 / 0 / 0 / 24617 | 0 | [Quest record](https://www.wowhead.com/quest=24616) |
| 572 / 77 | 24617 Tal'doren, the Wild Home | Belysra Starbreeze (C37822) | Lord Darius Crowley (C37195) | Worgen | Any | 78 (1) | 24616 / 0 / 0 / 0 / 24627 | 0 | [Quest record](https://www.wowhead.com/quest=24617) |
| 572 / 78 | 24627 At Our Doorstep | Lord Darius Crowley (C37195) | Lord Darius Crowley (C37195) | Worgen | Any | 78 (1) | 24617 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=24627) |
| 572 / 79 | 24628 Preparations | Vassandra Stormclaw (C37873) | Vassandra Stormclaw (C37873) | Worgen | Any | 78 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=24628) |
| 572 / 80 | 24646 Take Back What's Ours | Lord Darius Crowley (C37195) | Lord Darius Crowley (C37195) | Worgen | Any | 78 (1) | 0 / 0 / 0 / 0 / 24593 | 0 | [Quest record](https://www.wowhead.com/quest=24646) |
| 572 / 81 | 24593 Neither Human Nor Beast | Lord Darius Crowley (C37195) | Lord Darius Crowley (C37195) | Worgen | Any | 78 (1) | 24646 / 0 / 0 / 0 / 24673 | 0 | [Quest record](https://www.wowhead.com/quest=24593) |
| 572 / 82 | 24673 Return to Stormglen | Lord Darius Crowley (C37195) | Gwen Armstead (C37102) | Worgen | Any | 78 (1) | 24593 / 0 / 0 / 0 / 24672 | 0 | [Quest record](https://www.wowhead.com/quest=24673) |
| 572 / 83 | 24672 Onwards and Upwards | Gwen Armstead (C37102) | Krennan Aranas (C37874) | Worgen | Any | 78 (1) | 24673 / 0 / 0 / 0 / 24592 | 0 | [Quest record](https://www.wowhead.com/quest=24672) |
| 572 / 84 | 24592 Betrayal at Tempest's Reach | Krennan Aranas (C37874) | King Genn Greymane (C37876) | Worgen | Any | 78 (1) | 24672 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=24592) |
| 572 / 85 | 24677 Flank the Forsaken | King Genn Greymane (C37876) | Lorna Crowley (C37783) | Worgen | Any | 78 (1) | 0 / 0 / 0 / 0 / 24575 | 0 | [Quest record](https://www.wowhead.com/quest=24677) |
| 572 / 86 | 24575 Liberation Day | Lorna Crowley (C37783) | Lorna Crowley (C37783) | Worgen | Any | 78 (1) | 24677 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=24575) |
| 572 / 87 | 24674 Slaves to No One | Marcus (C37803) | Marcus (C37803) | Worgen | Any | 78 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=24674) |
| 572 / 88 | 24675 Last Meal | Magda Whitewall (C38143) | Magda Whitewall (C38143) | Worgen | Any | 78 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=24675) |
| 572 / 89 | 24676 Push Them Out | Lorna Crowley (C37783) | Lorna Crowley (C37783) | Worgen | Any | 78 (1) | 0 / 0 / 0 / 0 / 24904 | 0 | [Quest record](https://www.wowhead.com/quest=24676) |
| 572 / 90 | 24904 The Battle for Gilneas City | Lorna Crowley (C37783) | Lorna Crowley (C38611) | Worgen | Any | 78 (1) | 24676 / 0 / 0 / 0 / 24902 | 0 | [Quest record](https://www.wowhead.com/quest=24904) |
| 572 / 91 | 24902 The Hunt For Sylvanas | Lorna Crowley (C38611) | Lorna Crowley (C38611) | Worgen | Any | 78 (1) | 24904 / 0 / 0 / 0 / 24903 | 0 | [Quest record](https://www.wowhead.com/quest=24902) |
| 572 / 92 | 24903 Vengeance or Survival | Lorna Crowley (C38611) | King Genn Greymane (C38539) | Worgen | Any | 78 (1) | 24902 / 0 / 0 / 0 / 24920 | 0 | [Quest record](https://www.wowhead.com/quest=24903) |
| 572 / 93 | 24920 Slowing the Inevitable | King Genn Greymane (C38539) | King Genn Greymane (C38539) | Worgen | Any | 78 (1) | 24903 / 0 / 0 / 0 / 24678 | 0 | [Quest record](https://www.wowhead.com/quest=24920) |
| 572 / 94 | 24678 Knee-Deep | King Genn Greymane (C38539) | Krennan Aranas (C38144) | Worgen | Any | 78 (1) | 24920 / 0 / 0 / 0 / 24602 | 0 | [Quest record](https://www.wowhead.com/quest=24678) |
| 572 / 95 | 24602 Laid to Rest | Krennan Aranas (C38144) | Krennan Aranas (C38144) | Worgen | Any | 78 (1) | 24678 / 0 / 0 / 0 / 24679 | 0 | [Quest record](https://www.wowhead.com/quest=24602) |
| 572 / 96 | 24679 Patriarch's Blessing | Krennan Aranas (C38144) | Krennan Aranas (C38144) | Worgen | Any | 78 (1) | 24602 / 0 / 0 / 0 / 24680 | 0 | [Quest record](https://www.wowhead.com/quest=24679) |
| 572 / 97 | 24680 Keel Harbor | Krennan Aranas (C38144) | Lord Darius Crowley (C38149) | Worgen | Any | 78 (1) | 24679 / 0 / 0 / 0 / 24681 | 0 | [Quest record](https://www.wowhead.com/quest=24680) |
| 572 / 98 | 24681 They Have Allies, But So Do We | Lord Darius Crowley (C38149) | Lord Darius Crowley (C38149) | Worgen | Any | 78 (1) | 24680 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=24681) |
| 572 / 99 | 26706 Endgame | Lorna Crowley (C43727) | Lorna Crowley (C43727) | Worgen | Any | 78 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=26706) |
| 572 / 100 | 14434 Rut'theran Village | Admiral Nightwind (C36616) | Admiral Nightwind (C36616) | Worgen | Any | 78 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=14434) |

#### Valley of Trials

| DB2 line / step | Quest | Giver in dump | Turn-in in dump | Race | Class | Tuning (min) | Links | C19 | Wowhead |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| 1227 / 1 | 25152 Your Place In The World | Kaltunk (C10176) | Gornek (C3143) | Horde | Any | 1481 (1) | 0 / 0 / 0 / 0 / 25126 | 0 | [Quest record](https://www.wowhead.com/quest=25152) |
| 1227 / 2 | 25126 Cutting Teeth | Gornek (C3143) | Gornek (C3143) | Horde | Any | 1481 (1) | 25152 / 0 / 0 / 0 / 25172 | 0 | [Quest record](https://www.wowhead.com/quest=25126) |
| 1227 / 3 | 25172 Invaders in Our Home | Gornek (C3143) | Gornek (C3143) | Horde | Any | 1481 (1) | 25126 / 0 / 0 / 0 / 25127 | 0 | [Quest record](https://www.wowhead.com/quest=25172) |
| 1227 / 4 | 25136 Galgar's Cactus Apple Surprise | Galgar (C9796) | Galgar (C9796) | Horde | Any | 1481 (1) | 25126 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=25136) |
| 1227 / 5 | 25127 Sting of the Scorpid | Gornek (C3143) | Gornek (C3143) | Horde | Any | 1481 (1) | 25172 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=25127) |
| 1227 / 6 | 37446 Lazy Peons | Foreman Thazz'ril (C11378) | Foreman Thazz'ril (C11378) | Horde | Any | 1481 (1) | 25172 / 25132 / -25131 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=37446) |
| 1227 / 7 | 25131 Vile Familiars | Zureetha Fargaze (C3145) | Zureetha Fargaze (C3145) | Horde | Any | 1481 (1) | 25127 / 25132 / -25131 / 0 / 25132 | 0 | [Quest record](https://www.wowhead.com/quest=25131) |
| 1227 / 8 | 25132 Burning Blade Medallion | Zureetha Fargaze (C3145) | Zureetha Fargaze (C3145) | Horde | Any | 1481 (1) | 0 / 0 / 0 / 0 / 25133 | 0 | [Quest record](https://www.wowhead.com/quest=25132) |
| 1227 / 9 | 25135 Thazz'ril's Pick | Foreman Thazz'ril (C11378) | Foreman Thazz'ril (C11378) | Horde | Any | 1481 (1) | 25131 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=25135) |
| 1227 / 10 | 25133 Report to Sen'jin Village | Zureetha Fargaze (C3145) | Master Gadrin (C3188) | Horde | Any | 1481 (1) | 25132 / 0 / 0 / 0 / 25167 | 0 | [Quest record](https://www.wowhead.com/quest=25133) |

#### Deathknell

| DB2 line / step | Quest | Giver in dump | Turn-in in dump | Race | Class | Tuning (min) | Links | C19 | Wowhead |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| 5406 / 1 | 24959 Fresh out of the Grave | Agatha (C49044) | Undertaker Mordo (C1568) | Undead | Any | 1482 (1) | 0 / 0 / 0 / 0 / 28608 | 0 | [Quest record](https://www.wowhead.com/quest=24959) |
| 5406 / 2 | 28608 The Shadow Grave | Undertaker Mordo (C1568) | Undertaker Mordo (C1568) | Undead | Any | 1482 (1) | 24959 / 0 / 0 / 0 / 26799 | 0 | [Quest record](https://www.wowhead.com/quest=28608) |
| 5406 / 3 | 26799 Those That Couldn't Be Saved | Undertaker Mordo (C1568) | Undertaker Mordo (C1568) | Undead | Any | 1482 (1) | 28608 / 0 / 0 / 0 / 28652 | 0 | [Quest record](https://www.wowhead.com/quest=26799) |
| 5406 / 4 | 28652 Caretaker Caice | Undertaker Mordo (C1568) | Caretaker Caice (C2307) | Undead | Any | 1482 (1) | 26799 / 0 / 0 / 24960 / 24960 | 0 | [Quest record](https://www.wowhead.com/quest=28652) |
| 5406 / 5 | 24960 The Wakening | Caretaker Caice (C2307), Lilian Voss (C38895), Marshal Redpath (C49230), Valdred Moray (C49231) | Caretaker Caice (C2307) | Undead | Any | 1482 (1) | 28608 / 0 / 0 / 0 / 25089 | 0 | [Quest record](https://www.wowhead.com/quest=24960) |
| 5406 / 6 | 25089 Beyond the Graves | Caretaker Caice (C2307) | Deathguard Saltain (C1740) | Undead | Any | 1482 (1) | 24960 / 0 / 0 / 0 / 26800 | 0 | [Quest record](https://www.wowhead.com/quest=25089) |
| 5406 / 7 | 26800 Recruitment | Deathguard Saltain (C1740), Scarlet Corpse (C49340) | Deathguard Saltain (C1740) | Horde | Any | 1482 (1) | 25089 / 0 / 0 / 0 / 28653 | 0 | [Quest record](https://www.wowhead.com/quest=26800) |
| 5406 / 8 | 28653 Shadow Priest Sarvis | Deathguard Saltain (C1740) | Shadow Priest Sarvis (C1569) | Horde | Any | 1482 (1) | 26800 / 0 / 0 / 26801 / 26801 | 0 | [Quest record](https://www.wowhead.com/quest=28653) |
| 5406 / 9 | 26801 Scourge on our Perimeter | Shadow Priest Sarvis (C1569) | Shadow Priest Sarvis (C1569) | Horde | Any | 1482 (1) | 0 / 0 / 0 / 0 / 28651 | 0 | [Quest record](https://www.wowhead.com/quest=26801) |
| 5406 / 10 | 28651 Novice Elreth | David Trias (C2122), Dark Cleric Duesten (C2123), Isabella (C2124), Maximillion (C2126), Xavier the Huntsman (C38911) | Novice Elreth (C1661) | Horde | Any | 1482 (1) | 26801 / 0 / 0 / 0 / 24961 | 0 | [Quest record](https://www.wowhead.com/quest=28651) |
| 5406 / 11 | 24961 The Truth of the Grave | Novice Elreth (C1661) | Novice Elreth (C1661) | Horde | Any | 1482 (1) | 28651 / 0 / 0 / 0 / 28672 | 0 | [Quest record](https://www.wowhead.com/quest=24961) |
| 5406 / 12 | 28672 The Executor In the Field | Novice Elreth (C1661) | Executor Arren (C1570) | Horde | Any | 1482 (1) | 24961 / 0 / 0 / 0 / 26802 | 0 | [Quest record](https://www.wowhead.com/quest=28672) |
| 5406 / 13 | 26802 The Damned | Executor Arren (C1570) | Executor Arren (C1570) | Horde | Any | 1482 (1) | 28672 / 0 / 0 / 0 / 24973 | 0 | [Quest record](https://www.wowhead.com/quest=26802) |
| 5406 / 14 | 24973 Night Web's Hollow | Executor Arren (C1570) | Executor Arren (C1570) | Horde | Any | 1482 (1) | 26802 / 0 / 0 / 0 / 24970 | 0 | [Quest record](https://www.wowhead.com/quest=24973) |
| 5406 / 15 | 24970 No Better Than the Zombies | Executor Arren (C1570) | Darnell (C49425) | Horde | Any | 1482 (1) | 24973 / 0 / 0 / 0 / 24971 | 0 | [Quest record](https://www.wowhead.com/quest=24970) |
| 5406 / 16 | 24971 Assault on the Rotbrain Encampment | Darnell (C49425) | Shadow Priest Sarvis (C1569) | Horde | Any | 1482 (1) | 24970 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=24971) |
| 5406 / 17 | 24972 Vital Intelligence | Shadow Priest Sarvis (C1569) | Deathguard Simmer (C1519) | Horde | Any | 1482 (1) | 24971 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=24972) |

#### Red Cloud Mesa

| DB2 line / step | Quest | Giver in dump | Turn-in in dump | Race | Class | Tuning (min) | Links | C19 | Wowhead |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| 5407 / 1 | 14449 The First Step | Chief Hawkwind (C2981) | Grull Hawkwind (C2980) | Horde | Any | 1483 (1) | 0 / 0 / 0 / 0 / 14452 | 0 | [Quest record](https://www.wowhead.com/quest=14449) |
| 5407 / 2 | 14452 Rite of Strength | Grull Hawkwind (C2980) | Grull Hawkwind (C2980) | Horde | Any | 1483 (1) | 14449 / 0 / 0 / 0 / 24852 | 0 | [Quest record](https://www.wowhead.com/quest=14452) |
| 5407 / 3 | 24852 Our Tribe, Imprisoned | Grull Hawkwind (C2980) | Grull Hawkwind (C2980) | Horde | Any | 1483 (1) | 14452 / 0 / 0 / 0 / 14458 | 0 | [Quest record](https://www.wowhead.com/quest=24852) |
| 5407 / 4 | 14458 Go to Adana | Grull Hawkwind (C2980) | Adana Thunderhorn (C36694) | Horde | Any | 1483 (1) | 24852 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=14458) |
| 5407 / 5 | 14455 Stop the Thorncallers | Adana Thunderhorn (C36694) | Adana Thunderhorn (C36694) | Horde | Any | 1483 (1) | 14458 / 14459 / -14455 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=14455) |
| 5407 / 6 | 14456 Rite of Courage | Adana Thunderhorn (C36694) | Adana Thunderhorn (C36694) | Horde | Any | 1483 (1) | 14458 / 14459 / -14455 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=14456) |
| 5407 / 7 | 14459 The Battleboars | Adana Thunderhorn (C36694) | Adana Thunderhorn (C36694) | Horde | Any | 1483 (1) | 0 / 14460 / -14459 / 0 / 14460 | 0 | [Quest record](https://www.wowhead.com/quest=14459) |
| 5407 / 8 | 14461 Feed of Evil | Adana Thunderhorn (C36694) | Adana Thunderhorn (C36694) | Horde | Any | 1483 (1) | 0 / 14460 / -14459 / 0 / 14460 | 2 | [Quest record](https://www.wowhead.com/quest=14461) |
| 5407 / 9 | 14460 Rite of Honor | Adana Thunderhorn (C36694) | Chief Hawkwind (C2981) | Horde | Any | 1483 (1) | 0 / 0 / 0 / 0 / 24861 | 0 | [Quest record](https://www.wowhead.com/quest=14460) |
| 5407 / 10 | 24861 Last Rites, First Rites | Chief Hawkwind (C2981) | Chief Hawkwind (C2981) | Horde | Any | 71 (1) | 14460 / 0 / 0 / 0 / 23733 | 0 | [Quest record](https://www.wowhead.com/quest=24861) |
| 5407 / 11 | 23733 Rites of the Earthmother | Chief Hawkwind (C2981) | Dyami Windsoar (C36803) | Horde | Any | 71 (1) | 24861 / 0 / 0 / 0 / 24215 | 0 | [Quest record](https://www.wowhead.com/quest=23733) |
| 5407 / 12 | 24215 Rite of the Winds | Dyami Windsoar (C36803) | Ahmo Thunderhorn (C36644) | Horde | Any | 71 (1) | 23733 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=24215) |

#### Echo Isles

| DB2 line / step | Quest | Giver in dump | Turn-in in dump | Race | Class | Tuning (min) | Links | C19 | Wowhead |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| 5430 / 1 | 24607 The Rise of the Darkspear | Jin'thala (C37951) | Nortet (C38037) | Horde | Warrior | 1484 (1) | 0 / 0 / 0 / 0 / 24639 | 0 | [Quest record](https://www.wowhead.com/quest=24607) |
| 5430 / 2 | 24750 The Rise of the Darkspear | Jin'thala (C37951) | Soratha (C38246) | Horde | Mage | 1484 (1) | 0 / 0 / 0 / 0 / 24751 | 0 | [Quest record](https://www.wowhead.com/quest=24750) |
| 5430 / 3 | 24758 The Rise of the Darkspear | Jin'thala (C37951) | Nekali (C38242) | Horde | Shaman | 1484 (1) | 0 / 0 / 0 / 0 / 24759 | 0 | [Quest record](https://www.wowhead.com/quest=24758) |
| 5430 / 4 | 24764 The Rise of the Darkspear | Jin'thala (C37951) | Zen'tabra (C38243) | Horde | Druid | 1484 (1) | 0 / 0 / 0 / 0 / 24765 | 0 | [Quest record](https://www.wowhead.com/quest=24764) |
| 5430 / 5 | 24770 The Rise of the Darkspear | Jin'thala (C37951) | Legati (C38244) | Horde | Rogue | 1484 (1) | 0 / 0 / 0 / 0 / 24771 | 0 | [Quest record](https://www.wowhead.com/quest=24770) |
| 5430 / 6 | 24776 The Rise of the Darkspear | Jin'thala (C37951) | Ortezza (C38247) | Horde | Hunter | 1484 (1) | 0 / 0 / 0 / 0 / 24777 | 0 | [Quest record](https://www.wowhead.com/quest=24776) |
| 5430 / 7 | 24782 The Rise of the Darkspear | Jin'thala (C37951) | Tunari (C38245) | Horde | Priest | 1484 (1) | 0 / 0 / 0 / 0 / 24783 | 0 | [Quest record](https://www.wowhead.com/quest=24782) |
| 5430 / 8 | 26272 The Rise of the Darkspear | Jin'thala (C37951) | Voldreka (C42618) | Horde | Warlock | 1484 (1) | 0 / 0 / 0 / 0 / 26273 | 0 | [Quest record](https://www.wowhead.com/quest=26272) |
| 5430 / 9 | 31159 The Rise of the Darkspear | Jin'thala (C37951) | Zabrax (C63310) | Horde | Monk | 1484 (1) | 0 / 0 / 0 / 0 / 31158 | 0 | [Quest record](https://www.wowhead.com/quest=31159) |
| 5430 / 10 | 24639 The Basics: Hitting Things | Nortet (C38037) | Nortet (C38037) | Any | Warrior | 1484 (1) | 24607 / 0 / 0 / 0 / 24641 | 0 | [Quest record](https://www.wowhead.com/quest=24639) |
| 5430 / 11 | 24751 The Basics: Hitting Things | Soratha (C38246) | Soratha (C38246) | Any | Mage | 1484 (1) | 24750 / 0 / 0 / 0 / 24753 | 0 | [Quest record](https://www.wowhead.com/quest=24751) |
| 5430 / 12 | 24759 The Basics: Hitting Things | Nekali (C38242) | Nekali (C38242) | Any | Shaman | 1484 (1) | 24758 / 0 / 0 / 0 / 24761 | 0 | [Quest record](https://www.wowhead.com/quest=24759) |
| 5430 / 13 | 24771 The Basics: Hitting Things | Legati (C38244) | Legati (C38244) | Any | Rogue | 1484 (1) | 24770 / 0 / 0 / 0 / 24773 | 0 | [Quest record](https://www.wowhead.com/quest=24771) |
| 5430 / 14 | 24783 The Basics: Hitting Things | Tunari (C38245) | Tunari (C38245) | Any | Priest | 1484 (1) | 24782 / 0 / 0 / 0 / 24785 | 0 | [Quest record](https://www.wowhead.com/quest=24783) |
| 5430 / 15 | 31158 The Basics: Hitting Things | Zabrax (C63310) | Zabrax (C63310) | Any | Monk | 1484 (1) | 31159 / 0 / 0 / 0 / 31160 | 0 | [Quest record](https://www.wowhead.com/quest=31158) |
| 5430 / 16 | 26273 The Basics: Hitting Things | Voldreka (C42618) | Voldreka (C42618) | Any | Warlock | 1484 (1) | 26272 / 0 / 0 / 0 / 26275 | 0 | [Quest record](https://www.wowhead.com/quest=26273) |
| 5430 / 17 | 24765 The Basics: Hitting Things | Zen'tabra (C38243) | Zen'tabra (C38243) | Any | Druid | 1484 (1) | 24764 / 0 / 0 / 0 / 24767 | 0 | [Quest record](https://www.wowhead.com/quest=24765) |
| 5430 / 18 | 24777 The Basics: Hitting Things | Ortezza (C38247) | Ortezza (C38247) | Any | Hunter | 1484 (1) | 24776 / 0 / 0 / 0 / 24779 | 0 | [Quest record](https://www.wowhead.com/quest=24777) |
| 5430 / 19 | 24641 A Rough Start | Nortet (C38037) | Nortet (C38037) | Any | Warrior | 1484 (1) | 24639 / 0 / 0 / 0 / 24642 | 0 | [Quest record](https://www.wowhead.com/quest=24641) |
| 5430 / 20 | 24753 A Rough Start | Soratha (C38246) | Soratha (C38246) | Any | Mage | 1484 (1) | 24751 / 0 / 0 / 0 / 24754 | 0 | [Quest record](https://www.wowhead.com/quest=24753) |
| 5430 / 21 | 24761 A Rough Start | Nekali (C38242) | Nekali (C38242) | Any | Shaman | 1484 (1) | 24759 / 0 / 0 / 0 / 24762 | 0 | [Quest record](https://www.wowhead.com/quest=24761) |
| 5430 / 22 | 24767 A Rough Start | Zen'tabra (C38243) | Zen'tabra (C38243) | Any | Druid | 1484 (1) | 24765 / 0 / 0 / 0 / 24768 | 0 | [Quest record](https://www.wowhead.com/quest=24767) |
| 5430 / 23 | 24773 A Rough Start | Legati (C38244) | Legati (C38244) | Any | Rogue | 1484 (1) | 24771 / 0 / 0 / 0 / 24774 | 0 | [Quest record](https://www.wowhead.com/quest=24773) |
| 5430 / 24 | 24779 A Rough Start | Ortezza (C38247) | Ortezza (C38247) | Any | Hunter | 1484 (1) | 24777 / 0 / 0 / 0 / 24780 | 0 | [Quest record](https://www.wowhead.com/quest=24779) |
| 5430 / 25 | 24785 A Rough Start | Tunari (C38245) | Tunari (C38245) | Any | Priest | 1484 (1) | 24783 / 0 / 0 / 0 / 24786 | 0 | [Quest record](https://www.wowhead.com/quest=24785) |
| 5430 / 26 | 26275 A Rough Start | Voldreka (C42618) | Voldreka (C42618) | Any | Warlock | 1484 (1) | 26273 / 0 / 0 / 0 / 26276 | 0 | [Quest record](https://www.wowhead.com/quest=26275) |
| 5430 / 27 | 31160 A Rough Start | Zabrax (C63310) | Zabrax (C63310) | Any | Monk | 1484 (1) | 31158 / 0 / 0 / 0 / 31161 | 0 | [Quest record](https://www.wowhead.com/quest=31160) |
| 5430 / 28 | 24642 Proving Pit | Nortet (C38037) | Nortet (C38037) | Any | Warrior | 1484 (1) | 24641 / 0 / 0 / 0 / 24643 | 0 | [Quest record](https://www.wowhead.com/quest=24642) |
| 5430 / 29 | 24754 Proving Pit | Soratha (C38246) | Soratha (C38246) | Any | Mage | 1484 (1) | 24753 / 0 / 0 / 0 / 24755 | 0 | [Quest record](https://www.wowhead.com/quest=24754) |
| 5430 / 30 | 24762 Proving Pit | Nekali (C38242) | Nekali (C38242) | Any | Shaman | 1484 (1) | 24761 / 0 / 0 / 0 / 24763 | 0 | [Quest record](https://www.wowhead.com/quest=24762) |
| 5430 / 31 | 24768 Proving Pit | Zen'tabra (C38243) | Zen'tabra (C38243) | Any | Druid | 1484 (1) | 24767 / 0 / 0 / 0 / 24769 | 0 | [Quest record](https://www.wowhead.com/quest=24768) |
| 5430 / 32 | 24774 Proving Pit | Legati (C38244) | Legati (C38244) | Any | Rogue | 1484 (1) | 24773 / 0 / 0 / 0 / 24775 | 0 | [Quest record](https://www.wowhead.com/quest=24774) |
| 5430 / 33 | 24780 Proving Pit | Ortezza (C38247) | Ortezza (C38247) | Any | Hunter | 1484 (1) | 24779 / 0 / 0 / 0 / 24781 | 0 | [Quest record](https://www.wowhead.com/quest=24780) |
| 5430 / 34 | 24786 Proving Pit | Tunari (C38245) | Tunari (C38245) | Any | Priest | 1484 (1) | 24785 / 0 / 0 / 0 / 24787 | 0 | [Quest record](https://www.wowhead.com/quest=24786) |
| 5430 / 35 | 26276 Proving Pit | Voldreka (C42618) | Voldreka (C42618) | Any | Warlock | 1484 (1) | 26275 / 0 / 0 / 0 / 26277 | 0 | [Quest record](https://www.wowhead.com/quest=26276) |
| 5430 / 36 | 31161 Proving Pit | Zabrax (C63310) | Zabrax (C63310) | Any | Monk | 1484 (1) | 31160 / 0 / 0 / 0 / 31163 | 0 | [Quest record](https://www.wowhead.com/quest=31161) |
| 5430 / 37 | 24643 More Than Expected | Nortet (C38037) | Vol'jin (C38966) | Any | Warrior | 1484 (1) | 24642 / 25064 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=24643) |
| 5430 / 38 | 24755 More Than Expected | Soratha (C38246) | Vol'jin (C38966) | Any | Mage | 1484 (1) | 24754 / 25064 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=24755) |
| 5430 / 39 | 24763 More Than Expected | Nekali (C38242) | Vol'jin (C38966) | Any | Shaman | 1484 (1) | 24762 / 25064 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=24763) |
| 5430 / 40 | 24769 More Than Expected | Zen'tabra (C38243) | Vol'jin (C38966) | Any | Druid | 1484 (1) | 24768 / 25064 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=24769) |
| 5430 / 41 | 24775 More Than Expected | Legati (C38244) | Vol'jin (C38966) | Any | Rogue | 1484 (1) | 24774 / 25064 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=24775) |
| 5430 / 42 | 24781 More Than Expected | Ortezza (C38247) | Vol'jin (C38966) | Any | Hunter | 1484 (1) | 24780 / 25064 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=24781) |
| 5430 / 43 | 24787 More Than Expected | Tunari (C38245) | Vol'jin (C38966) | Any | Priest | 1484 (1) | 24786 / 25064 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=24787) |
| 5430 / 44 | 26277 More Than Expected | Voldreka (C42618) | Vol'jin (C38966) | Any | Warlock | 1484 (1) | 26276 / 25064 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=26277) |
| 5430 / 45 | 31163 More Than Expected | Zabrax (C63310) | Vol'jin (C38966) | Any | Monk | 1484 (1) | 31161 / 25064 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=31163) |
| 5430 / 46 | 25064 Moraya | Vol'jin (C38966) | Moraya (C38005) | Any | Any | 1484 (1) | 0 / 0 / 0 / 0 / 24622 | 0 | [Quest record](https://www.wowhead.com/quest=25064) |
| 5430 / 47 | 24622 A Troll's Truest Companion | Moraya (C38005) | Kijara (C37969) | Any | Any | 1484 (1) | 25064 / 0 / 0 / 0 / 24623 | 0 | [Quest record](https://www.wowhead.com/quest=24622) |
| 5430 / 48 | 24623 Saving the Young | Kijara (C37969) | Kijara (C37969) | Any | Any | 1484 (1) | 24622 / 24626 / -24623 / 0 / 24626 | 0 | [Quest record](https://www.wowhead.com/quest=24623) |
| 5430 / 49 | 24624 Mercy for the Lost | Tegashi (C37987) | Tegashi (C37987) | Any | Any | 1484 (1) | 24622 / 24626 / -24623 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=24624) |
| 5430 / 50 | 24625 Consort of the Sea Witch | Tegashi (C37987) | Tegashi (C37987) | Any | Any | 1484 (1) | 24622 / 24626 / -24623 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=24625) |
| 5430 / 51 | 24626 Young and Vicious | Kijara (C37969), Swiftclaw (C37989), Swiftclaw (C38002) | Moraya (C38005) | Any | Any | 1484 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=24626) |
| 5430 / 52 | 25037 Crab Fishin' | Tora'jin (C39007) | Tora'jin (C39007) | Any | Any | 1484 (1) | — | 9 | [Quest record](https://www.wowhead.com/quest=25037) |
| 5430 / 53 | 25035 Breaking the Line | Tortunga (C38440) | Morakki (C38442) | Any | Any | 1484 (1) | 24626 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=25035) |
| 5430 / 54 | 24812 No More Mercy | Morakki (C38442) | Morakki (C38442) | Any | Any | 1484 (1) | 25035 / 24814 / -24812 / 0 / 24814 | 0 | [Quest record](https://www.wowhead.com/quest=24812) |
| 5430 / 55 | 24813 Territorial Fetish | Morakki (C38442) | Morakki (C38442) | Any | Any | 1484 (1) | 25035 / 24814 / -24812 / 0 / 24814 | 0 | [Quest record](https://www.wowhead.com/quest=24813) |
| 5430 / 56 | 24814 An Ancient Enemy | Vol'jin (C38225), Zar'jira (C38306), Morakki (C38442) | Vol'jin (C38966) | Any | Any | 1484 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=24814) |
| 5430 / 57 | 25073 Sen'jin Village | Vol'jin (C38966) | Master Gadrin (C3188) | Any | Any | 1484 (1) | 24814 / 0 / 0 / 25167 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=25073) |

#### Sunstrider Isle

| DB2 line / step | Quest | Giver in dump | Turn-in in dump | Race | Class | Tuning (min) | Links | C19 | Wowhead |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| 1199 / 1 | 8325 Reclaiming Sunstrider Isle | Magistrix Erona (C15278) | Magistrix Erona (C15278) | Blood Elf | Any | 1485 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=8325) |
| 1199 / 2 | 8326 Unfortunate Measures | Magistrix Erona (C15278) | Magistrix Erona (C15278) | Blood Elf | Any | 1485 (1) | 8325 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=8326) |
| 1199 / 3 | 8334 Aggression | Lanthan Perilon (C15281), Feral Tender (C15294) | Lanthan Perilon (C15281) | Blood Elf | Any | 1485 (1) | 8327 / 0 / 0 / 0 / 8335 | 0 | [Quest record](https://www.wowhead.com/quest=8334) |
| 1199 / 4 | 8335 Felendren the Banished | Arcane Wraith (C15273), Lanthan Perilon (C15281), Tainted Arcane Wraith (C15298) | Lanthan Perilon (C15281) | Blood Elf | Any | 1485 (1) | 8334 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=8335) |
| 1199 / 5 | 8347 Aiding the Outrunners | Lanthan Perilon (C15281) | Outrunner Alarion (C15301) | Blood Elf | Any | 1485 (1) | 8335 / 0 / 0 / 9704 / 9704 | 0 | [Quest record](https://www.wowhead.com/quest=8347) |
| 1199 / 6 | 9704 Slain by the Wretched | Outrunner Alarion (C15301) | Slain Outrunner (C17849) | Horde | Any | 1485 (1) | 0 / 0 / 0 / 0 / 9705 | 0 | [Quest record](https://www.wowhead.com/quest=9704) |
| 1199 / 7 | 9705 Package Recovery | Slain Outrunner (C17849) | Outrunner Alarion (C15301) | Horde | Any | 1485 (1) | 9704 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=9705) |
| 1199 / 8 | 8350 Completing the Delivery | Outrunner Alarion (C15301) | Innkeeper Delaniel (C15433) | Horde | Any | 1485 (1) | 9705 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=8350) |
| 5781 / 1 | 94396 Down a Peg | — | Tytalor Goldenblade (C237873) | Any | Any | 3085 (80) | — | 0 | [Quest record](https://www.wowhead.com/quest=94396) |
| 5781 / 2 | 86997 Spellbook Scuffle | — | Tytalor Goldenblade (C237904) | Any | Any | 3085 (80) | — | 0 | [Quest record](https://www.wowhead.com/quest=86997) |
| 5781 / 3 | 86998 Training Arc | — | Tytalor Goldenblade (C237905) | Any | Any | 3085 (80) | — | 0 | [Quest record](https://www.wowhead.com/quest=86998) |
| 5781 / 4 | 87002 Academic Aspirations | — | Tytalor Goldenblade (C237907) | Any | Any | 3085 (80) | — | 0 | [Quest record](https://www.wowhead.com/quest=87002) |
| 5937 / 1 | 94393 Career Counseling | — | Kyltus Bloodburn (C245192) | Any | Any | 3085 (80) | — | 0 | [Quest record](https://www.wowhead.com/quest=94393) |
| 5937 / 2 | 91284 A Path Not Yet Chosen | — | Kyltus Bloodburn (C246557) | Any | Any | 3085 (80) | — | 0 | [Quest record](https://www.wowhead.com/quest=91284) |
| 5937 / 3 | 91288 A Test of the Hunt | — | Ranger Hannovia (C245202) | Any | Any | 3085 (80) | — | 0 | [Quest record](https://www.wowhead.com/quest=91288) |
| 5937 / 4 | 91291 A Test of Blood | — | Jesthenis Sunstriker (C245200) | Any | Any | 3085 (80) | — | 0 | [Quest record](https://www.wowhead.com/quest=91291) |
| 5937 / 5 | 91292 A Test of the Arcane | — | Magister Jaronis (C245201) | Any | Any | 3085 (80) | — | 0 | [Quest record](https://www.wowhead.com/quest=91292) |
| 5937 / 6 | 91301 How to Train Your Protege | — | Instructor Thalendir (C245285) | Any | Any | 3085 (80) | — | 0 | [Quest record](https://www.wowhead.com/quest=91301) |

#### Kezan and Lost Isles

| DB2 line / step | Quest | Giver in dump | Turn-in in dump | Race | Class | Tuning (min) | Links | C19 | Wowhead |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| 5439 / 1 | 14138 Taking Care of Business | Sassy Hardwrench (C34668) | Foreman Dampwick (C34872) | Goblin | Any | 79 (1) | 0 / 14069 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=14138) |
| 5439 / 2 | 14075 Trouble in the Mines | Foreman Dampwick (C34872) | Foreman Dampwick (C34872) | Goblin | Any | 79 (1) | 14138 / 25473 / -14069 / 0 / 25473 | 0 | [Quest record](https://www.wowhead.com/quest=14075) |
| 5439 / 3 | 14069 Good Help is Hard to Find | Foreman Dampwick (C34872) | Foreman Dampwick (C34872) | Goblin | Any | 79 (1) | 14138 / 25473 / -14069 / 0 / 25473 | 0 | [Quest record](https://www.wowhead.com/quest=14069) |
| 5439 / 4 | 25473 Kaja'Cola | Foreman Dampwick (C34872) | Sassy Hardwrench (C34668) | Goblin | Any | 79 (1) | 0 / 0 / 0 / 0 / 28349 | 0 | [Quest record](https://www.wowhead.com/quest=25473) |
| 5439 / 5 | 28349 Megs in Marketing | Sassy Hardwrench (C34668) | Megs Dreadshredder (C34874) | Goblin | Any | 79 (1) | 25473 / 0 / 0 / 0 / 14071 | 0 | [Quest record](https://www.wowhead.com/quest=28349) |
| 5439 / 6 | 90869 It's All in the Image | — | — | Goblin | Any | 79 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=90869) |
| 5439 / 7 | 14071 Rolling with my Homies | Megs Dreadshredder (C34874), Ace (C34957), Gobber (C34958), Izzy (C34959) | Megs Dreadshredder (C34874) | Goblin | Any | 79 (1) | 28349 / 0 / 0 / 0 / 24567 | 0 | [Quest record](https://www.wowhead.com/quest=14071) |
| 5439 / 8 | 26711 Off to the Bank | Chip Endale (C35054) | FBoK Bank Teller (C35120) | Goblin | Any | 79 (1) | 0 / 0 / 0 / 0 / 14110 | 0 | [Quest record](https://www.wowhead.com/quest=26711) |
| 5439 / 9 | 26712 Off to the Bank | Candy Cane (C35053) | FBoK Bank Teller (C35120) | Goblin | Any | 79 (1) | 0 / 0 / 0 / 0 / 14109 | 0 | [Quest record](https://www.wowhead.com/quest=26712) |
| 5439 / 10 | 14110 The New You | FBoK Bank Teller (C35120) | Chip Endale (C35054) | Goblin | Any | 79 (1) | 26711 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=14110) |
| 5439 / 11 | 14109 The New You | FBoK Bank Teller (C35120) | Candy Cane (C35053) | Goblin | Any | 79 (1) | 26712 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=14109) |
| 5439 / 12 | 14070 Do it Yourself | Sassy Hardwrench (C34668) | Sassy Hardwrench (C34668) | Goblin | Any | 79 (1) | 14071 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=14070) |
| 5439 / 13 | 24567 Report for Tryouts | Megs Dreadshredder (C34874) | Coach Crosscheck (C37106) | Goblin | Any | 79 (1) | 14071 / 0 / 0 / 0 / 24488 | 0 | [Quest record](https://www.wowhead.com/quest=24567) |
| 5439 / 14 | 24488 The Replacements | Coach Crosscheck (C37106) | Coach Crosscheck (C37106) | Goblin | Any | 79 (1) | 24567 / 0 / 0 / 0 / 24502 | 0 | [Quest record](https://www.wowhead.com/quest=24488) |
| 5439 / 15 | 24502 Necessary Roughness | Coach Crosscheck (C37106), Steamwheedle Shark (C37114) | — | Goblin | Any | 79 (1) | 24488 / 0 / 0 / 0 / 24503 | 0 | [Quest record](https://www.wowhead.com/quest=24502) |
| 5439 / 16 | 24503 Fourth and Goal | — | Coach Crosscheck (C37106) | Goblin | Any | 79 (1) | 24502 / 24520 / 24503 / 0 / 24520 | 0 | [Quest record](https://www.wowhead.com/quest=24503) |
| 5439 / 17 | 28414 Fourth and Goal | Coach Crosscheck (C37106) | Coach Crosscheck (C37106) | Goblin | Any | 79 (1) | 24502 / 24520 / 24503 / 0 / 24520 | 0 | [Quest record](https://www.wowhead.com/quest=28414) |
| 5439 / 18 | 24520 Give Sassy the News | Coach Crosscheck (C37106) | Sassy Hardwrench (C34668) | Goblin | Any | 79 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=24520) |
| 5439 / 19 | 14113 Life of the Party | Candy Cane (C35053) | Sassy Hardwrench (C34668) | Goblin | Any | 79 (1) | 0 / 14115 / 14113 / 0 / 14115 | 0 | [Quest record](https://www.wowhead.com/quest=14113) |
| 5439 / 20 | 14153 Life of the Party | Chip Endale (C35054) | Sassy Hardwrench (C34668) | Goblin | Any | 79 (1) | 0 / 14115 / 14113 / 0 / 14115 | 0 | [Quest record](https://www.wowhead.com/quest=14153) |
| 5439 / 21 | 14115 Pirate Party Crashers | Sassy Hardwrench (C34668) | Sassy Hardwrench (C34668) | Goblin | Any | 79 (1) | 0 / 0 / 0 / 0 / 14116 | 0 | [Quest record](https://www.wowhead.com/quest=14115) |
| 5439 / 22 | 14116 The Uninvited Guest | Sassy Hardwrench (C34668) | Trade Prince Gallywix (C35222) | Goblin | Any | 79 (1) | 14115 / 0 / 0 / 0 / 14120 | 0 | [Quest record](https://www.wowhead.com/quest=14116) |
| 5439 / 23 | 14120 A Bazillion Macaroons?! | Trade Prince Gallywix (C35222) | Sassy Hardwrench (C34668) | Goblin | Any | 79 (1) | 14116 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=14120) |
| 5439 / 24 | 14122 The Great Bank Heist | Sassy Hardwrench (C34668), First Bank of Kezan Vault (C35486) | Sassy Hardwrench (C34668) | Goblin | Any | 79 (1) | 14120 / 14125 / -14124 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=14122) |
| 5439 / 25 | 14121 Robbing Hoods | Megs Dreadshredder (C34874) | Megs Dreadshredder (C34874) | Goblin | Any | 79 (1) | 14120 / 14125 / -14124 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=14121) |
| 5439 / 26 | 14123 Waltz Right In | Slinky Sharpshiv (C34693) | Slinky Sharpshiv (C34693) | Goblin | Any | 79 (1) | 14120 / 14125 / -14124 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=14123) |
| 5439 / 27 | 14124 Liberate the Kaja'mite | Foreman Dampwick (C34872) | Foreman Dampwick (C34872) | Goblin | Any | 79 (1) | 14120 / 14125 / -14124 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=14124) |
| 5439 / 28 | 14125 447 | Sassy Hardwrench (C34668), Gasbot (C37598) | Claims Adjuster (C37602) | Goblin | Any | 79 (1) | 0 / 14126 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=14125) |
| 5439 / 29 | 14126 Life Savings | Sassy Hardwrench (C34668) | Trade Prince Gallywix (C35222) | Goblin | Any | 79 (1) | 14125 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=14126) |
| 571 / 1 | 14239 Don't Go Into the Light! | — | Doc Zapnozzle (C36608) | Goblin | Any | 79 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=14239) |
| 571 / 2 | 14001 Goblin Escape Pods | Geargrinder Gizmo (C36600) | Sassy Hardwrench (C35650) | Goblin | Any | 79 (1) | 0 / 14014 / 14001 / 0 / 14014 | 0 | [Quest record](https://www.wowhead.com/quest=14001) |
| 571 / 3 | 14474 Goblin Escape Pods | Geargrinder Gizmo (C36600) | Sassy Hardwrench (C35650) | Goblin | Any | 79 (1) | 0 / 14014 / 14001 / 0 / 14014 | 0 | [Quest record](https://www.wowhead.com/quest=14474) |
| 571 / 4 | 14014 Get Our Stuff Back! | Sassy Hardwrench (C35650) | Sassy Hardwrench (C35650) | Goblin | Any | 79 (1) | 0 / 0 / 0 / 0 / 14248 | 0 | [Quest record](https://www.wowhead.com/quest=14014) |
| 571 / 5 | 14019 Monkey Business | Bamm Megabomb (C35758) | Bamm Megabomb (C35758) | Goblin | Any | 79 (1) | 14001 / 14248 / -14014 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=14019) |
| 571 / 6 | 14473 It's Our Problem Now | Maxx Avalanche (C35786) | Maxx Avalanche (C35786) | Goblin | Any | 79 (1) | 14001 / 14248 / -14014 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=14473) |
| 571 / 7 | 14248 Help Wanted | Sassy Hardwrench (C35650) | Foreman Dampwick (C35769) | Goblin | Any | 79 (1) | 14014 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=14248) |
| 571 / 8 | 14021 Miner Troubles | Foreman Dampwick (C35769) | Foreman Dampwick (C35769) | Goblin | Any | 79 (1) | 14248 / 14234 / -14031 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=14021) |
| 571 / 9 | 14031 Capturing the Unknown | Foreman Dampwick (C35769) | Sassy Hardwrench (C35650) | Goblin | Any | 79 (1) | 0 / 14234 / 14031 / 0 / 14234 | 0 | [Quest record](https://www.wowhead.com/quest=14031) |
| 571 / 10 | 14233 Orcs Can Write? | Dead Orc Scout (C35837) | Sassy Hardwrench (C35650) | Goblin | Any | 79 (1) | 0 / 14234 / 14031 / 0 / 14234 | 0 | [Quest record](https://www.wowhead.com/quest=14233) |
| 571 / 11 | 14234 The Enemy of My Enemy | Sassy Hardwrench (C35650) | Aggra (C35875) | Goblin | Any | 79 (1) | 0 / 0 / 0 / 0 / 14235 | 0 | [Quest record](https://www.wowhead.com/quest=14234) |
| 571 / 12 | 14235 The Vicious Vale | Aggra (C35875) | Kilag Gorefang (C35893) | Goblin | Any | 79 (1) | 14234 / 0 / 0 / 0 / 14236 | 0 | [Quest record](https://www.wowhead.com/quest=14235) |
| 571 / 13 | 14236 Weed Whacker | Kilag Gorefang (C35893) | Kilag Gorefang (C35893) | Goblin | Any | 79 (1) | 14235 / 0 / 0 / 0 / 14303 | 0 | [Quest record](https://www.wowhead.com/quest=14236) |
| 571 / 14 | 14303 Back to Aggra | Kilag Gorefang (C35893) | Aggra (C35875) | Goblin | Any | 79 (1) | 14236 / 0 / 0 / 0 / 14237 | 0 | [Quest record](https://www.wowhead.com/quest=14303) |
| 571 / 15 | 14237 Forward Movement | Aggra (C35875) | Kilag Gorefang (C35917) | Goblin | Any | 79 (1) | 14303 / 0 / 0 / 0 / 14238 | 0 | [Quest record](https://www.wowhead.com/quest=14237) |
| 571 / 16 | 14238 Infrared = Infradead | Kilag Gorefang (C35917) | Kilag Gorefang (C35917) | Goblin | Any | 79 (1) | 14237 / 0 / 0 / 0 / 14240 | 0 | [Quest record](https://www.wowhead.com/quest=14238) |
| 571 / 17 | 14240 To the Cliffs | Kilag Gorefang (C35917) | Scout Brax (C36112) | Goblin | Any | 79 (1) | 14238 / 0 / 0 / 0 / 14241 | 0 | [Quest record](https://www.wowhead.com/quest=14240) |
| 571 / 18 | 14241 Get to the Gyrochoppa! | Scout Brax (C36112) | Gyrochoppa (C36127) | Goblin | Any | 79 (1) | 14240 / 0 / 0 / 0 / 14242 | 0 | [Quest record](https://www.wowhead.com/quest=14241) |
| 571 / 19 | 14242 Precious Cargo | Gyrochoppa (C36127) | Thrall (C36145) | Goblin | Any | 79 (1) | 14241 / 0 / 0 / 0 / 14326 | 0 | [Quest record](https://www.wowhead.com/quest=14242) |
| 571 / 20 | 14326 Meet Me Up Top | Thrall (C36145) | Thrall (C36161) | Goblin | Any | 79 (1) | 14242 / 0 / 0 / 0 / 14243 | 0 | [Quest record](https://www.wowhead.com/quest=14326) |
| 571 / 21 | 14243 Warchief's Revenge | Thrall (C36161) | Thrall (C36188) | Goblin | Any | 79 (1) | 14326 / 0 / 0 / 0 / 14445 | 0 | [Quest record](https://www.wowhead.com/quest=14243) |
| 571 / 22 | 14445 Farewell, For Now | Thrall (C36188) | Sassy Hardwrench (C36425) | Goblin | Any | 79 (1) | 14243 / 0 / 0 / 0 / 14244 | 0 | [Quest record](https://www.wowhead.com/quest=14445) |
| 571 / 23 | 14244 Up, Up & Away! | Sassy Hardwrench (C36425) | Foreman Dampwick (C36470) | Goblin | Any | 79 (1) | 14445 / 0 / 0 / 0 / 14245 | 0 | [Quest record](https://www.wowhead.com/quest=14244) |
| 571 / 24 | 24671 Cluster Cluck | Hobart Grapplehammer (C38120) | Hobart Grapplehammer (C38120) | Goblin | Any | 79 (1) | 27139 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=24671) |
| 571 / 25 | 24741 Trading Up | Bamm Megabomb (C38122) | Bamm Megabomb (C38122) | Goblin | Any | 79 (1) | 24671 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=24741) |
| 571 / 26 | 24744 The Biggest Egg Ever | Hobart Grapplehammer (C38120) | Hobart Grapplehammer (C38120) | Goblin | Any | 79 (1) | 24741 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=24744) |
| 571 / 27 | 24816 Who's Top of the Food Chain Now? | Hobart Grapplehammer (C38120) | Assistant Greely (C38124) | Goblin | Any | 79 (1) | 0 / 0 / 0 / 0 / 24817 | 0 | [Quest record](https://www.wowhead.com/quest=24816) |
| 571 / 28 | 24817 A Goblin in Shark's Clothing | Assistant Greely (C38124) | Hobart Grapplehammer (C38120) | Goblin | Any | 79 (1) | 24816 / 0 / 0 / 0 / 24856 | 0 | [Quest record](https://www.wowhead.com/quest=24817) |
| 571 / 29 | 24856 Invasion Imminent! | Hobart Grapplehammer (C38120) | Megs Dreadshredder (C38432) | Goblin | Any | 79 (1) | 24817 / 0 / 0 / 0 / 24858 | 0 | [Quest record](https://www.wowhead.com/quest=24856) |
| 571 / 30 | 24858 Bilgewater Cartel Represent | Megs Dreadshredder (C38432) | Megs Dreadshredder (C38432) | Goblin | Any | 79 (1) | 24856 / 0 / 0 / 0 / 24864 | 0 | [Quest record](https://www.wowhead.com/quest=24858) |
| 571 / 31 | 24859 Naga Hide | Brett "Coins" McQuid (C38381) | Brett "Coins" McQuid (C38381) | Goblin | Any | 79 (1) | 24856 / 24864 / -24858 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=24859) |
| 571 / 32 | 24864 Irresistible Pool Pony | Megs Dreadshredder (C38432) | Megs Dreadshredder (C38432) | Goblin | Any | 79 (1) | 24858 / 0 / 0 / 0 / 24868 | 0 | [Quest record](https://www.wowhead.com/quest=24864) |
| 571 / 33 | 24868 Surrender or Else! | Megs Dreadshredder (C38432) | Megs Dreadshredder (C38432) | Goblin | Any | 79 (1) | 24864 / 0 / 0 / 0 / 24897 | 0 | [Quest record](https://www.wowhead.com/quest=24868) |
| 571 / 34 | 24897 Get Back to Town | Megs Dreadshredder (C38432) | Sassy Hardwrench (C38387) | Goblin | Any | 79 (1) | 24868 / 0 / 0 / 0 / 24901 | 0 | [Quest record](https://www.wowhead.com/quest=24897) |
| 571 / 35 | 24901 Town-In-A-Box: Under Attack | Sassy Hardwrench (C38387) | Sassy Hardwrench (C38387) | Goblin | Any | 79 (1) | 24897 / 0 / 0 / 0 / 24924 | 0 | [Quest record](https://www.wowhead.com/quest=24901) |
| 571 / 36 | 24924 Oomlot Village | Sassy Hardwrench (C38387) | Izzy (C38647) | Goblin | Any | 79 (1) | 24901 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=24924) |
| 571 / 37 | 24925 Free the Captives | Izzy (C38647) | Izzy (C38647) | Goblin | Any | 79 (1) | 0 / 24937 / 24925 / 0 / 24937 | 0 | [Quest record](https://www.wowhead.com/quest=24925) |
| 571 / 38 | 24929 Send a Message | Izzy (C38647) | Izzy (C38647) | Goblin | Any | 79 (1) | 0 / 24937 / 24925 / 0 / 24937 | 0 | [Quest record](https://www.wowhead.com/quest=24929) |
| 571 / 39 | 24937 Oomlot Dealt With | Izzy (C38647) | Sassy Hardwrench (C38387) | Goblin | Any | 79 (1) | 0 / 0 / 0 / 0 / 24940 | 0 | [Quest record](https://www.wowhead.com/quest=24937) |
| 571 / 40 | 24940 Up the Volcano | Sassy Hardwrench (C38387) | Coach Crosscheck (C38738) | Goblin | Any | 79 (1) | 24937 / 0 / 0 / 0 / 24942 | 0 | [Quest record](https://www.wowhead.com/quest=24940) |
| 571 / 41 | 24942 Zombies vs. Super Booster Rocket Boots | Coach Crosscheck (C38738) | Coach Crosscheck (C38738) | Goblin | Any | 79 (1) | 24940 / 0 / 0 / 0 / 24952 | 0 | [Quest record](https://www.wowhead.com/quest=24942) |
| 571 / 42 | 24945 Three Little Pygmies | Foreman Dampwick (C36471) | Foreman Dampwick (C36471) | Goblin | Any | 79 (1) | 24940 / 24952 / -24945 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=24945) |
| 571 / 43 | 24946 Rockin' Powder | Assistant Greely (C38124) | Assistant Greely (C38124) | Goblin | Any | 79 (1) | 24940 / 24952 / -24945 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=24946) |
| 571 / 44 | 24952 Rocket Boot Boost | Coach Crosscheck (C38738) | Hobart Grapplehammer (C38120) | Goblin | Any | 79 (1) | 24942 / 0 / 0 / 0 / 24954 | 0 | [Quest record](https://www.wowhead.com/quest=24952) |
| 571 / 45 | 24954 Children of a Turtle God | Hobart Grapplehammer (C38120) | Hobart Grapplehammer (C38120) | Goblin | Any | 79 (1) | 24952 / 0 / 0 / 0 / 24958 | 0 | [Quest record](https://www.wowhead.com/quest=24954) |
| 571 / 46 | 24958 Volcanoth! | Hobart Grapplehammer (C38120) | Sassy Hardwrench (C38928) | Goblin | Any | 79 (1) | 24954 / 0 / 0 / 0 / 25023 | 0 | [Quest record](https://www.wowhead.com/quest=24958) |
| 571 / 47 | 25024 Repel the Paratroopers | Thrall (C38935) | Thrall (C38935) | Goblin | Any | 79 (1) | 25023 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=25024) |
| 571 / 48 | 25058 Mine Disposal, the Goblin Way | Sassy Hardwrench (C38387) | Sassy Hardwrench (C38387) | Goblin | Any | 79 (1) | 0 / 0 / 0 / 0 / 25066 | 0 | [Quest record](https://www.wowhead.com/quest=25058) |
| 571 / 49 | 25066 The Pride of Kezan | Sassy Hardwrench (C38387) | Sassy Hardwrench (C38387) | Goblin | Any | 79 (1) | 25058 / 0 / 0 / 0 / 25098 | 0 | [Quest record](https://www.wowhead.com/quest=25066) |
| 571 / 50 | 25093 The Heads of the SI:7 | Aggra (C39065) | Aggra (C39065) | Goblin | Any | 79 (1) | 25023 / 25066 / -25024 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=25093) |
| 571 / 51 | 25098 The Warchief Wants You | Sassy Hardwrench (C38387) | Thrall (C38935) | Goblin | Any | 79 (1) | 25066 / 0 / 0 / 0 / 25099 | 0 | [Quest record](https://www.wowhead.com/quest=25098) |
| 571 / 52 | 25099 Borrow Bastia | Thrall (C38935) | Kilag Gorefang (C39066) | Goblin | Any | 79 (1) | 25098 / 0 / 0 / 0 / 25100 | 0 | [Quest record](https://www.wowhead.com/quest=25099) |
| 571 / 53 | 25100 Let's Ride | Kilag Gorefang (C39066) | Slinky Sharpshiv (C38517) | Goblin | Any | 79 (1) | 25099 / 0 / 0 / 0 / 25109 | 0 | [Quest record](https://www.wowhead.com/quest=25100) |
| 571 / 54 | 25109 The Gallywix Labor Mine | Slinky Sharpshiv (C38517) | Assistant Greely (C38124) | Goblin | Any | 79 (1) | 25100 / 0 / 0 / 0 / 25110 | 0 | [Quest record](https://www.wowhead.com/quest=25109) |
| 571 / 55 | 25110 Kaja'Cola Gives You IDEAS! (TM) | Assistant Greely (C38124) | Assistant Greely (C38124) | Goblin | Any | 79 (1) | 25109 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=25110) |
| 571 / 56 | 25122 Morale Boost | Assistant Greely (C39199) | Assistant Greely (C39199) | Goblin | Any | 79 (1) | 0 / 25125 / 25122 / 0 / 25125 | 0 | [Quest record](https://www.wowhead.com/quest=25122) |
| 571 / 57 | 25123 Throw It On the Ground! | Assistant Greely (C39199) | Assistant Greely (C39199) | Goblin | Any | 79 (1) | 0 / 25125 / 25122 / 0 / 25125 | 0 | [Quest record](https://www.wowhead.com/quest=25123) |
| 571 / 58 | 25125 Light at the End of the Tunnel | Assistant Greely (C39199) | Mine Cart (C39341) | Goblin | Any | 79 (1) | 0 / 0 / 0 / 0 / 25184 | 0 | [Quest record](https://www.wowhead.com/quest=25125) |
| 571 / 59 | 25184 Wild Mine Cart Ride | Mine Cart (C39341) | Assistant Greely (C38124) | Goblin | Any | 79 (1) | 25125 / 0 / 0 / 0 / 25200 | 0 | [Quest record](https://www.wowhead.com/quest=25184) |
| 571 / 60 | 25200 Shredder Shutdown | Assistant Greely (C38124) | Assistant Greely (C38124) | Goblin | Any | 79 (1) | 25184 / 0 / 0 / 0 / 25204 | 0 | [Quest record](https://www.wowhead.com/quest=25200) |
| 571 / 61 | 25201 The Ultimate Footbomb Uniform | Coach Crosscheck (C38738) | Coach Crosscheck (C38738) | Goblin | Any | 79 (1) | 25184 / 25204 / -25200 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=25201) |
| 571 / 62 | 25202 The Fastest Way to His Heart | Izzy (C38647) | Izzy (C38647) | Goblin | Any | 79 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=25202) |
| 571 / 63 | 25203 What Kind of Name is Chip, Anyway? | Ace (C38441) | Ace (C38441) | Goblin | Any | 79 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=25203) |
| 571 / 64 | 25204 Release the Valves | Assistant Greely (C38124) | Platform Control Panel (G202613) | Goblin | Any | 79 (1) | 25200 / 0 / 0 / 0 / 25207 | 0 | [Quest record](https://www.wowhead.com/quest=25204) |
| 571 / 65 | 25207 Good-bye, Sweet Oil | Platform Control Panel (G202613) | Assistant Greely (C38124) | Goblin | Any | 79 (1) | 25204 / 0 / 0 / 0 / 25213 | 0 | [Quest record](https://www.wowhead.com/quest=25207) |
| 571 / 66 | 25213 The Slave Pits | Assistant Greely (C38124) | Sassy Hardwrench (C38387) | Goblin | Any | 79 (1) | 25207 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=25213) |
| 571 / 67 | 25214 Escape Velocity | Hobart Grapplehammer (C38120) | Hobart Grapplehammer (C38120) | Goblin | Any | 79 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=25214) |
| 571 / 68 | 25243 She Loves Me, She Loves Me NOT! | Sassy Hardwrench (C38387) | Sassy Hardwrench (C38387) | Goblin | Any | 79 (1) | 0 / 25251 / 25243 / 0 / 25251 | 0 | [Quest record](https://www.wowhead.com/quest=25243) |
| 571 / 69 | 25244 What Kind of Name is Candy, Anyway? | Sassy Hardwrench (C38387) | Sassy Hardwrench (C38387) | Goblin | Any | 79 (1) | 0 / 25251 / 25243 / 0 / 25251 | 0 | [Quest record](https://www.wowhead.com/quest=25244) |
| 571 / 70 | 25251 Final Confrontation | Sassy Hardwrench (C38387) | Sassy Hardwrench (C38387) | Goblin | Any | 79 (1) | 0 / 0 / 0 / 0 / 25265 | 0 | [Quest record](https://www.wowhead.com/quest=25251) |
| 571 / 71 | 25265 Victory! | Sassy Hardwrench (C38387) | Thrall (C38935) | Goblin | Any | 79 (1) | 25251 / 0 / 0 / 0 / 25266 | 0 | [Quest record](https://www.wowhead.com/quest=25265) |
| 571 / 72 | 25267 Message for Saurfang | Kor'kron Loyalist (C39609), Darkspear Loyalist (C86884) | High Overlord Saurfang (C14720), Vol'jin (C86832) | Goblin | Any | 79 (1) | 25266 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=25267) |

#### Wandering Isle

| DB2 line / step | Quest | Giver in dump | Turn-in in dump | Race | Class | Tuning (min) | Links | C19 | Wowhead |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| 573 / 1 | 30027 The Lesson of the Iron Bough | Master Shang Xi (C53566) | Master Shang Xi (C53566) | Pandaren (N), Pandaren (A), Pandaren (H) | Monk | 80 (1) | 0 / 29406 / 0 / 0 / 29406 | 0 | [Quest record](https://www.wowhead.com/quest=30027) |
| 573 / 2 | 30033 The Lesson of the Iron Bough | Master Shang Xi (C53566) | Master Shang Xi (C53566) | Pandaren (N), Pandaren (A), Pandaren (H) | Mage, Warlock | 80 (1) | 0 / 29406 / 0 / 0 / 29406 | 0 | [Quest record](https://www.wowhead.com/quest=30033) |
| 573 / 3 | 30034 The Lesson of the Iron Bough | Master Shang Xi (C53566) | Master Shang Xi (C53566) | Pandaren (N), Pandaren (A), Pandaren (H) | Hunter | 80 (1) | 0 / 29406 / 0 / 0 / 29406 | 0 | [Quest record](https://www.wowhead.com/quest=30034) |
| 573 / 4 | 30035 The Lesson of the Iron Bough | Master Shang Xi (C53566) | Master Shang Xi (C53566) | Pandaren (N), Pandaren (A), Pandaren (H) | Priest | 80 (1) | 0 / 29406 / 0 / 0 / 29406 | 0 | [Quest record](https://www.wowhead.com/quest=30035) |
| 573 / 5 | 30036 The Lesson of the Iron Bough | Master Shang Xi (C53566) | Master Shang Xi (C53566) | Pandaren (N), Pandaren (A), Pandaren (H) | Rogue | 80 (1) | 0 / 29406 / 0 / 0 / 29406 | 0 | [Quest record](https://www.wowhead.com/quest=30036) |
| 573 / 6 | 30037 The Lesson of the Iron Bough | Master Shang Xi (C53566) | Master Shang Xi (C53566) | Pandaren (N), Pandaren (A), Pandaren (H) | Shaman | 80 (1) | 0 / 29406 / 0 / 0 / 29406 | 0 | [Quest record](https://www.wowhead.com/quest=30037) |
| 573 / 7 | 30038 The Lesson of the Iron Bough | Master Shang Xi (C53566) | Master Shang Xi (C53566) | Pandaren (N), Pandaren (A), Pandaren (H) | Warrior | 80 (1) | 0 / 29406 / 0 / 0 / 29406 | 0 | [Quest record](https://www.wowhead.com/quest=30038) |
| 573 / 8 | 29406 The Lesson of the Sandy Fist | Master Shang Xi (C53566) | Master Shang Xi (C53566) | Pandaren (N), Pandaren (A), Pandaren (H) | Any | 80 (1) | 0 / 29524 / 0 / 0 / 29524 | 0 | [Quest record](https://www.wowhead.com/quest=29406) |
| 573 / 9 | 29524 The Lesson of Stifled Pride | Master Shang Xi (C53566) | Master Shang Xi (C53566) | Pandaren (N), Pandaren (A), Pandaren (H) | Any | 80 (1) | 29406 / 29408 / 0 / 0 / 29408 | 0 | [Quest record](https://www.wowhead.com/quest=29524) |
| 573 / 10 | 29408 The Lesson of the Burning Scroll | Master Shang Xi (C53566) | Master Shang Xi (C53566) | Pandaren (N), Pandaren (A), Pandaren (H) | Any | 80 (1) | 29524 / 29409 / 0 / 0 / 29409 | 0 | [Quest record](https://www.wowhead.com/quest=29408) |
| 573 / 11 | 29409 The Disciple's Challenge | Master Shang Xi (C53566) | Master Shang Xi (C53566) | Pandaren (N), Pandaren (A), Pandaren (H) | Any | 80 (1) | 29408 / 29410 / 0 / 0 / 29410 | 0 | [Quest record](https://www.wowhead.com/quest=29409) |
| 573 / 12 | 29410 Aysa of the Tushui | Master Shang Xi (C53566) | Merchant Lorvo (C54943) | Pandaren (N), Pandaren (A), Pandaren (H) | Any | 80 (1) | 29409 / 29424 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=29410) |
| 573 / 13 | 29424 Items of Utmost Importance | Merchant Lorvo (C54943) | Merchant Lorvo (C54943) | Pandaren (N), Pandaren (A), Pandaren (H) | Any | 80 (1) | 29410 / 29414 / -29424 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=29424) |
| 573 / 14 | 29419 The Missing Driver | Merchant Lorvo (C54943) | Merchant Lorvo (C54943) | Pandaren (N), Pandaren (A), Pandaren (H) | Any | 80 (1) | 29410 / 29414 / -29424 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=29419) |
| 573 / 15 | 29414 The Way of the Tushui | Aysa Cloudsinger (C54567) | Master Shang Xi (C54608), Master Shang Xi (C54784) | Pandaren (N), Pandaren (A), Pandaren (H) | Any | 80 (1) | 29424 / 29522 / 0 / 0 / 29522 | 0 | [Quest record](https://www.wowhead.com/quest=29414) |
| 573 / 16 | 29522 Ji of the Huojin | Master Shang Xi (C54608) | Ji Firepaw (C54568) | Pandaren (N), Pandaren (A), Pandaren (H) | Any | 80 (1) | 29414 / 29417 / 0 / 0 / 29417 | 0 | [Quest record](https://www.wowhead.com/quest=29522) |
| 573 / 17 | 29417 The Way of the Huojin | Ji Firepaw (C54568) | Ji Firepaw (C54568) | Pandaren (N), Pandaren (A), Pandaren (H) | Any | 80 (1) | 29522 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=29417) |
| 573 / 18 | 29418 Kindling the Fire | Ji Firepaw (C54568) | Ji Firepaw (C54568) | Pandaren (N), Pandaren (A), Pandaren (H) | Any | 80 (1) | 29417 / 29420 / -29418 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=29418) |
| 573 / 19 | 29523 Fanning the Flames | Ji Firepaw (C54568) | Ji Firepaw (C54568) | Pandaren (N), Pandaren (A), Pandaren (H) | Any | 80 (1) | 29417 / 29420 / -29418 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=29523) |
| 573 / 20 | 29420 The Spirit's Guardian | Master Shang Xi (C54609) | Master Li Fei (C54135) | Pandaren (N), Pandaren (A), Pandaren (H) | Any | 80 (1) | 29418 / 0 / 0 / 0 / 29664 | 0 | [Quest record](https://www.wowhead.com/quest=29420) |
| 573 / 21 | 29664 The Challenger's Fires | Master Li Fei (C54135) | Master Li Fei (C54135) | Pandaren (N), Pandaren (A), Pandaren (H) | Any | 80 (1) | 29420 / 0 / 0 / 0 / 29421 | 0 | [Quest record](https://www.wowhead.com/quest=29664) |
| 573 / 22 | 29421 Only the Worthy Shall Pass | Master Li Fei (C54135) | Master Li Fei (C54135) | Pandaren (N), Pandaren (A), Pandaren (H) | Any | 80 (1) | 29664 / 0 / 0 / 0 / 29422 | 0 | [Quest record](https://www.wowhead.com/quest=29421) |
| 573 / 23 | 29422 Huo, the Spirit of Fire | Master Li Fei (C54135) | Huo (C54787), Huo (C57779) | Pandaren (N), Pandaren (A), Pandaren (H) | Any | 80 (1) | 29421 / 0 / 0 / 0 / 29423 | 0 | [Quest record](https://www.wowhead.com/quest=29422) |
| 573 / 24 | 29423 The Passion of Shen-zin Su | Huo (C54787) | Master Shang Xi (C54786) | Pandaren (N), Pandaren (A), Pandaren (H) | Any | 80 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=29423) |
| 573 / 25 | 29521 The Singing Pools | Master Shang Xi (C54786) | Aysa Cloudsinger (C54975) | Pandaren (N), Pandaren (A), Pandaren (H) | Any | 80 (1) | 0 / 0 / 0 / 0 / 29661 | 0 | [Quest record](https://www.wowhead.com/quest=29521) |
| 573 / 26 | 29661 The Lesson of Dry Fur | Aysa Cloudsinger (C54975) | Aysa Cloudsinger (C54975) | Pandaren (N), Pandaren (A), Pandaren (H) | Any | 80 (1) | 0 / 0 / 0 / 0 / 29676 | 0 | [Quest record](https://www.wowhead.com/quest=29661) |
| 573 / 27 | 29663 The Lesson of the Balanced Rock | Aysa Cloudsinger (C54975) | Aysa Cloudsinger (C54975) | Pandaren (N), Pandaren (A), Pandaren (H) | Any | 80 (1) | 0 / 0 / 0 / 0 / 29676 | 0 | [Quest record](https://www.wowhead.com/quest=29663) |
| 573 / 28 | 29662 Stronger Than Reeds | Jojo Ironbrow (C55021) | Jojo Ironbrow (C55021) | Pandaren (N), Pandaren (A), Pandaren (H) | Any | 80 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=29662) |
| 573 / 29 | 29676 Finding an Old Friend | Aysa Cloudsinger (C54975) | Old Man Liang (C55020) | Pandaren (N), Pandaren (A), Pandaren (H) | Any | 80 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=29676) |
| 573 / 30 | 29677 The Sun Pearl | Old Man Liang (C55020) | Old Man Liang (C55020) | Pandaren (N), Pandaren (A), Pandaren (H) | Any | 80 (1) | 0 / 0 / 0 / 0 / 29678 | 0 | [Quest record](https://www.wowhead.com/quest=29677) |
| 573 / 31 | 29666 The Sting of Learning | Old Man Liang (C55020) | Old Man Liang (C55020) | Pandaren (N), Pandaren (A), Pandaren (H) | Any | 80 (1) | 0 / 0 / 0 / 0 / 29678 | 0 | [Quest record](https://www.wowhead.com/quest=29666) |
| 573 / 32 | 29678 Shu, the Spirit of Water | Old Man Liang (C55020) | — | Pandaren (N), Pandaren (A), Pandaren (H) | Any | 80 (1) | 0 / 0 / 0 / 0 / 29679 | 0 | [Quest record](https://www.wowhead.com/quest=29678) |
| 573 / 33 | 29679 A New Friend | — | Aysa Cloudsinger (C54975) | Pandaren (N), Pandaren (A), Pandaren (H) | Any | 80 (1) | 0 / 0 / 0 / 0 / 29680 | 0 | [Quest record](https://www.wowhead.com/quest=29679) |
| 573 / 34 | 29680 The Source of Our Livelihood | — | Ji Firepaw (C55477) | Pandaren (N), Pandaren (A), Pandaren (H) | Any | 80 (1) | 0 / 0 / 0 / 0 / 29769 | 0 | [Quest record](https://www.wowhead.com/quest=29680) |
| 573 / 35 | 29769 Rascals | — | Ji Firepaw (C55477) | Pandaren (N), Pandaren (A), Pandaren (H) | Any | 80 (1) | 0 / 0 / 0 / 0 / 29768 | 0 | [Quest record](https://www.wowhead.com/quest=29769) |
| 573 / 36 | 29770 Still Good! | — | Gao Summerdraft (C55479) | Pandaren (N), Pandaren (A), Pandaren (H) | Any | 80 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=29770) |
| 573 / 37 | 29768 Missing Mallet | — | Ji Firepaw (C55477) | Pandaren (N), Pandaren (A), Pandaren (H) | Any | 80 (1) | 0 / 0 / 0 / 0 / 29772 | 0 | [Quest record](https://www.wowhead.com/quest=29768) |
| 573 / 38 | 29771 Stronger Than Wood | — | Jojo Ironbrow (C55478) | Pandaren (N), Pandaren (A), Pandaren (H) | Any | 80 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=29771) |
| 573 / 39 | 29772 Raucous Rousing | — | Ji Firepaw (C55477) | Pandaren (N), Pandaren (A), Pandaren (H) | Any | 80 (1) | 0 / 0 / 0 / 0 / 29774 | 0 | [Quest record](https://www.wowhead.com/quest=29772) |
| 573 / 40 | 29774 Not In the Face! | — | Ji Firepaw (C55477) | Pandaren (N), Pandaren (A), Pandaren (H) | Any | 80 (1) | 0 / 0 / 0 / 0 / 29775 | 0 | [Quest record](https://www.wowhead.com/quest=29774) |
| 573 / 41 | 29775 The Spirit and Body of Shen-zin Su | — | Master Shang Xi (C54786) | Pandaren (N), Pandaren (A), Pandaren (H) | Any | 80 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=29775) |
| 573 / 42 | 29776 Morning Breeze Village | — | Ji Firepaw (C55583) | Pandaren (N), Pandaren (A), Pandaren (H) | Any | 80 (1) | 0 / 0 / 0 / 0 / 29778 | 0 | [Quest record](https://www.wowhead.com/quest=29776) |
| 573 / 43 | 29777 Tools of the Enemy | — | Elder Shaopai (C55588) | Pandaren (N), Pandaren (A), Pandaren (H) | Any | 80 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=29777) |
| 573 / 44 | 29778 Rewritten Wisdoms | — | Ji Firepaw (C55583) | Pandaren (N), Pandaren (A), Pandaren (H) | Any | 80 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=29778) |
| 573 / 45 | 29783 Stronger Than Stone | — | Jojo Ironbrow (C55585) | Pandaren (N), Pandaren (A), Pandaren (H) | Any | 80 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=29783) |
| 573 / 46 | 29779 The Direct Solution | — | Ji Firepaw (C55583), Ji Firepaw (C56134), Huojin Monk (C65558) | Pandaren (N), Pandaren (A), Pandaren (H) | Any | 80 (1) | 0 / 0 / 0 / 0 / 29784 | 0 | [Quest record](https://www.wowhead.com/quest=29779) |
| 573 / 47 | 29780 Do No Evil | — | Ji Firepaw (C55583), Ji Firepaw (C56134), Huojin Monk (C65558) | Pandaren (N), Pandaren (A), Pandaren (H) | Any | 80 (1) | 0 / 0 / 0 / 0 / 29784 | 0 | [Quest record](https://www.wowhead.com/quest=29780) |
| 573 / 48 | 29781 Monkey Advisory Warning | — | Ji Firepaw (C55583), Ji Firepaw (C56134), Huojin Monk (C65558) | Pandaren (N), Pandaren (A), Pandaren (H) | Any | 80 (1) | 0 / 0 / 0 / 0 / 29784 | 0 | [Quest record](https://www.wowhead.com/quest=29781) |
| 573 / 49 | 29782 Stronger Than Bone | Jade Tiger Pillar (G209673) | Jojo Ironbrow (C55585) | Pandaren (N), Pandaren (A), Pandaren (H) | Any | 80 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=29782) |
| 573 / 50 | 29784 Balanced Perspective | Huojin Monk (C65558) | Aysa Cloudsinger (C55595) | Pandaren (N), Pandaren (A), Pandaren (H) | Any | 80 (1) | 0 / 0 / 0 / 0 / 29785 | 0 | [Quest record](https://www.wowhead.com/quest=29784) |
| 573 / 51 | 29785 Dafeng, the Spirit of Air | — | Dafeng (C55592) | Pandaren (N), Pandaren (A), Pandaren (H) | Any | 80 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=29785) |
| 573 / 52 | 29786 Battle for the Skies | — | Master Shang Xi (C55586) | Pandaren (N), Pandaren (A), Pandaren (H) | Any | 80 (1) | 0 / 0 / 0 / 0 / 29787 | 0 | [Quest record](https://www.wowhead.com/quest=29786) |
| 573 / 53 | 29787 Worthy of Passing | — | Master Shang Xi (C55672) | Pandaren (N), Pandaren (A), Pandaren (H) | Any | 80 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=29787) |
| 573 / 54 | 29789 Small, But Significant | — | Master Shang Xi (C55672) | Pandaren (N), Pandaren (A), Pandaren (H) | Any | 80 (1) | 0 / 0 / 0 / 0 / 29790 | 0 | [Quest record](https://www.wowhead.com/quest=29789) |
| 573 / 55 | 29788 Unwelcome Nature | — | Master Shang Xi (C55672) | Pandaren (N), Pandaren (A), Pandaren (H) | Any | 80 (1) | 0 / 0 / 0 / 0 / 29790 | 0 | [Quest record](https://www.wowhead.com/quest=29788) |
| 573 / 56 | 29790 Passing Wisdom | — | Aysa Cloudsinger (C56662) | Pandaren (N), Pandaren (A), Pandaren (H) | Any | 80 (1) | 0 / 0 / 0 / 0 / 29791 | 0 | [Quest record](https://www.wowhead.com/quest=29790) |
| 573 / 57 | 29791 The Suffering of Shen-zin Su | — | Elder Shaopai (C56012) | Pandaren (N), Pandaren (A), Pandaren (H) | Any | 80 (1) | 0 / 0 / 0 / 0 / 29792 | 0 | [Quest record](https://www.wowhead.com/quest=29791) |
| 573 / 58 | 29792 Bidden to Greatness | — | Wei Palerage (C55943) | Pandaren (N), Pandaren (A), Pandaren (H) | Any | 80 (1) | 0 / 0 / 0 / 0 / 30591 | 0 | [Quest record](https://www.wowhead.com/quest=29792) |
| 573 / 59 | 30591 Preying on the Predators | — | Wei Palerage (C55943) | Pandaren (N), Pandaren (A), Pandaren (H) | Any | 80 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=30591) |
| 573 / 60 | 29795 Stocking Stalks | — | Korga Strongmane (C60042) | Pandaren (N), Pandaren (A), Pandaren (H) | Any | 80 (1) | 0 / 0 / 0 / 0 / 30589 | 0 | [Quest record](https://www.wowhead.com/quest=29795) |
| 573 / 61 | 30589 Wrecking the Wreck | — | Makael Bay (C60055) | Pandaren (N), Pandaren (A), Pandaren (H) | Any | 80 (1) | 0 / 0 / 0 / 0 / 30590 | 0 | [Quest record](https://www.wowhead.com/quest=30589) |
| 573 / 62 | 29793 Evil from the Seas | — | Ji Firepaw (C55942) | Pandaren (N), Pandaren (A), Pandaren (H) | Any | 80 (1) | 0 / 0 / 0 / 0 / 29796 | 0 | [Quest record](https://www.wowhead.com/quest=29793) |
| 573 / 63 | 30590 Handle With Care | — | Makael Bay (C60055) | Pandaren (N), Pandaren (A), Pandaren (H) | Any | 80 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=30590) |
| 573 / 64 | 29796 Urgent News | — | Delora Lionheart (C55944) | Pandaren (N), Pandaren (A), Pandaren (H) | Any | 80 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=29796) |
| 573 / 65 | 29794 None Left Behind | — | Delora Lionheart (C55944) | Pandaren (N), Pandaren (A), Pandaren (H) | Any | 80 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=29794) |
| 573 / 66 | 29797 Medical Supplies | — | Delora Lionheart (C55944) | Pandaren (N), Pandaren (A), Pandaren (H) | Any | 80 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=29797) |
| 573 / 67 | 29665 From Bad to Worse | — | Jojo Ironbrow (C55940) | Pandaren (N), Pandaren (A), Pandaren (H) | Any | 80 (1) | 0 / 0 / 0 / 0 / 29798 | 0 | [Quest record](https://www.wowhead.com/quest=29665) |
| 573 / 68 | 29798 An Ancient Evil | — | Aysa Cloudsinger (C56416) | Pandaren (N), Pandaren (A), Pandaren (H) | Any | 80 (1) | 0 / 0 / 0 / 0 / 30767 | 0 | [Quest record](https://www.wowhead.com/quest=29798) |
| 573 / 69 | 30767 Risking It All | — | Ji Firepaw (C56418) | Pandaren (N), Pandaren (A), Pandaren (H) | Any | 80 (1) | 0 / 0 / 0 / 0 / 29799 | 0 | [Quest record](https://www.wowhead.com/quest=30767) |
| 573 / 70 | 29799 The Healing of Shen-zin Su | — | Ji Firepaw (C56418) | Pandaren (N), Pandaren (A), Pandaren (H) | Any | 80 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=29799) |
| 573 / 71 | 29800 New Allies | — | Spirit of Master Shang Xi (C56013) | Pandaren (N), Pandaren (A), Pandaren (H) | Any | 80 (1) | 0 / 0 / 0 / 0 / 31450 | 0 | [Quest record](https://www.wowhead.com/quest=29800) |
| 573 / 72 | 31450 A New Fate | — | Aysa Cloudsinger (C60566), Ji Firepaw (C60570) | Pandaren (N), Pandaren (A), Pandaren (H) | Any | 80 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=31450) |
| 573 / 73 | 30987 Joining the Alliance | Aysa Cloudsinger (C60566) | King Varian Wrynn (C29611), Anduin Wrynn (C107574) | Pandaren (A) | Any | 80 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=30987) |
| 573 / 74 | 31012 Joining the Horde | Ji Firepaw (C60570) | Garrosh Hellscream (C39605) | Pandaren (H) | Any | 80 (1) | 0 / 0 / 0 / 0 / 31013 | 0 | [Quest record](https://www.wowhead.com/quest=31012) |

#### Alliance allied races

| DB2 line / step | Quest | Giver in dump | Turn-in in dump | Race | Class | Tuning (min) | Links | C19 | Wowhead |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| 578 / 1 | 49772 For the Alliance | Captain Fareeya (C130993) | Ambassador Moorgard (C133362) | Lightforged | Any | 863 (10) | 0 / 50313 / 0 / 0 / 50313 | 0 | [Quest record](https://www.wowhead.com/quest=49772) |
| 578 / 2 | 50313 Stranger in a Strange Land | Ambassador Moorgard (C133362) | Vindicator Minkey (C131334) | Lightforged | Any | 863 (10) | 49772 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=50313) |
| 579 / 1 | 49788 For the Alliance | Alleria Windrunner (C131345) | Ambassador Moorgard (C133362) | Void Elf | Any | 863 (10) | 0 / 50305 / 0 / 0 / 50305 | 0 | [Quest record](https://www.wowhead.com/quest=49788) |
| 579 / 2 | 50305 Stranger in a Strange Land | Ambassador Moorgard (C133362) | Keira Onyxraven (C131347) | Void Elf | Any | 863 (10) | 49788 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=50305) |
| 783 / 1 | 51486 Fer the Alliance | Moira Thaurissan (C144152) | Ambassador Moorgard (C133362) | Dark Iron | Any | 863 (10) | 0 / 53500 / 0 / 0 / 50305 | 0 | [Quest record](https://www.wowhead.com/quest=51486) |
| 783 / 2 | 53500 Stranger in a Strange Land | Ambassador Moorgard (C133362) | Mudrik Leger (C143978) | Dark Iron | Any | 863 (10) | 51486 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=53500) |
| 917 / 1 | 55142 For the Alliance | Katherine Proudmoore (C150941) | Ambassador Moorgard (C133362) | Kul Tiran | Any | 863 (10) | 0 / 55146 / 0 / 0 / 55146 | 0 | [Quest record](https://www.wowhead.com/quest=55142) |
| 917 / 2 | 55146 Stranger in a Strange Land | Ambassador Moorgard (C133362) | Provisioner Fray (C150947) | Kul Tiran | Any | 863 (10) | 55142 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=55146) |
| 5405 / 1 | 58146 For the Alliance | Gelbin Mekkatorque (C159587) | Ambassador Moorgard (C133362) | Mechagnome | Any | 863 (10) | 0 / 58147 / 0 / 0 / 58147 | 0 | [Quest record](https://www.wowhead.com/quest=58146) |
| 5405 / 2 | 58147 Stranger in a Strange Land | Ambassador Moorgard (C133362) | Lulana (C160600) | Mechagnome | Any | 863 (10) | 58146 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=58147) |

#### Horde allied races

| DB2 line / step | Quest | Giver in dump | Turn-in in dump | Race | Class | Tuning (min) | Links | C19 | Wowhead |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| 580 / 1 | 49773 For the Horde | — | — | Highmountain | Any | 863 (10) | 0 / 0 / 0 / 0 / 50319 | 0 | [Quest record](https://www.wowhead.com/quest=49773) |
| 580 / 2 | 50319 Stranger in a Strange Land | — | — | Highmountain | Any | 863 (10) | — | 0 | [Quest record](https://www.wowhead.com/quest=50319) |
| 581 / 1 | 49933 For the Horde | — | — | Nightborne | Any | 863 (10) | 0 / 0 / 0 / 0 / 50303 | 0 | [Quest record](https://www.wowhead.com/quest=49933) |
| 581 / 2 | 50303 Stranger in a Strange Land | — | — | Nightborne | Any | 863 (10) | — | 0 | [Quest record](https://www.wowhead.com/quest=50303) |
| 784 / 1 | 51485 For the Horde | — | — | Mag’har | Any | 863 (10) | 0 / 0 / 0 / 0 / 53502 | 0 | [Quest record](https://www.wowhead.com/quest=51485) |
| 784 / 2 | 53502 Stranger in a Strange Land | — | — | Mag’har | Any | 863 (10) | — | 0 | [Quest record](https://www.wowhead.com/quest=53502) |
| 918 / 1 | 55137 For the Horde | — | — | Zandalari | Any | 863 (10) | — | 0 | [Quest record](https://www.wowhead.com/quest=55137) |
| 918 / 2 | 55138 Stranger in a Strange Land | — | — | Zandalari | Any | 863 (10) | — | 0 | [Quest record](https://www.wowhead.com/quest=55138) |
| 1042 / 1 | 58122 For the Horde | — | — | Vulpera | Any | 863 (10) | 0 / 0 / 0 / 0 / 58124 | 0 | [Quest record](https://www.wowhead.com/quest=58122) |
| 1042 / 2 | 58124 Stranger in a Strange Land | — | — | Vulpera | Any | 863 (10) | — | 0 | [Quest record](https://www.wowhead.com/quest=58124) |

#### Earthen

| DB2 line / step | Quest | Giver in dump | Turn-in in dump | Race | Class | Tuning (min) | Links | C19 | Wowhead |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| 5593 / 1 | 79200 Who am I? | Dawn (C221839) | — | Any | Any | 863 (10) | — | 0 | [Quest record](https://www.wowhead.com/quest=79200) |
| 5593 / 2 | 79201 The Analysis Interface | — | — | Any | Any | 863 (10) | — | 0 | [Quest record](https://www.wowhead.com/quest=79201) |
| 5593 / 3 | 83328 The Analysis Interface | — | — | Any | Any | 863 (10) | — | 0 | [Quest record](https://www.wowhead.com/quest=83328) |
| 5593 / 4 | 79202 Rock Beats Rock | — | — | Any | Any | 863 (10) | — | 0 | [Quest record](https://www.wowhead.com/quest=79202) |
| 5593 / 5 | 79203 Authorization: Negated | — | — | Any | Any | 863 (10) | — | 0 | [Quest record](https://www.wowhead.com/quest=79203) |
| 5593 / 6 | 79204 Whoever You Want to Be | — | — | Any | Any | 863 (10) | — | 0 | [Quest record](https://www.wowhead.com/quest=79204) |
| 5593 / 7 | 81886 For the Alliance | — | — | Earthen (A) | Any | 863 (10) | 0 / 0 / 0 / 0 / 81887 | 0 | [Quest record](https://www.wowhead.com/quest=81886) |
| 5593 / 8 | 81887 Stranger in a Strange Land | — | — | Earthen (A) | Any | 863 (10) | — | 0 | [Quest record](https://www.wowhead.com/quest=81887) |
| 5593 / 9 | 81888 For the Horde | — | — | Earthen (H) | Any | 863 (10) | 0 / 0 / 0 / 0 / 81889 | 0 | [Quest record](https://www.wowhead.com/quest=81888) |
| 5593 / 10 | 81889 Stranger in a Strange Land | — | — | Earthen (H) | Any | 863 (10) | — | 0 | [Quest record](https://www.wowhead.com/quest=81889) |

#### Haranir

| DB2 line / step | Quest | Giver in dump | Turn-in in dump | Race | Class | Tuning (min) | Links | C19 | Wowhead |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| 5996 / 1 | 90957 Initiation Day | Hagar (C245090) | Dalnir (C245102) | Any | Any | 863 (10) | — | 0 | [Quest record](https://www.wowhead.com/quest=90957) |
| 5996 / 2 | 90958 Roots Above All | Dalnir (C245102) | — | Any | Any | 863 (10) | 90957 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=90958) |
| 5996 / 3 | 90959 Traditional Duties | — | — | Any | Any | 863 (10) | — | 0 | [Quest record](https://www.wowhead.com/quest=90959) |
| 5996 / 4 | 90960 My Story, My Legacy | — | — | Any | Any | 863 (10) | — | 0 | [Quest record](https://www.wowhead.com/quest=90960) |
| 5996 / 5 | 90961 Stranger in a New Land | — | — | Any | Any | 863 (10) | — | 0 | [Quest record](https://www.wowhead.com/quest=90961) |

#### Death Knight

| DB2 line / step | Quest | Giver in dump | Turn-in in dump | Race | Class | Tuning (min) | Links | C19 | Wowhead |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| 5453 / 1 | 12593 In Service Of The Lich King | The Lich King (C25462) | Instructor Razuvious (C28357) | Any | Death Knight | 869 (8) | 0 / 0 / 0 / 0 / 12619 | 0 | [Quest record](https://www.wowhead.com/quest=12593) |
| 5453 / 2 | 12619 The Emblazoned Runeblade | Instructor Razuvious (C28357) | Instructor Razuvious (C28357) | Any | Death Knight | 869 (8) | 12593 / 0 / 0 / 0 / 12842 | 0 | [Quest record](https://www.wowhead.com/quest=12619) |
| 5453 / 3 | 12842 Runeforging: Preparation For Battle | Instructor Razuvious (C28357) | Instructor Razuvious (C28357) | Any | Death Knight | 869 (8) | 12619 / 0 / 0 / 0 / 12848 | 0 | [Quest record](https://www.wowhead.com/quest=12842) |
| 5453 / 4 | 12848 The Endless Hunger | Instructor Razuvious (C28357) | Instructor Razuvious (C28357) | Any | Death Knight | 869 (8) | 12842 / 0 / 0 / 0 / 12636 | 0 | [Quest record](https://www.wowhead.com/quest=12848) |
| 5453 / 5 | 12636 The Eye Of Acherus | Instructor Razuvious (C28357) | The Lich King (C25462) | Any | Death Knight | 869 (8) | 12848 / 0 / 0 / 0 / 12641 | 0 | [Quest record](https://www.wowhead.com/quest=12636) |
| 5453 / 6 | 12641 Death Comes From On High | The Lich King (C25462) | The Lich King (C25462) | Any | Death Knight | 869 (8) | 12636 / 0 / 0 / 0 / 12657 | 0 | [Quest record](https://www.wowhead.com/quest=12641) |
| 5453 / 7 | 12657 The Might Of The Scourge | The Lich King (C25462) | Highlord Darion Mograine (C28444) | Any | Death Knight | 869 (8) | 12641 / 0 / 0 / 0 / 12850 | 0 | [Quest record](https://www.wowhead.com/quest=12657) |
| 5453 / 8 | 12849 The Power Of Blood, Frost And Unholy | Lord Thorval (C28472) | Lord Thorval (C28472) | Any | Death Knight | 869 (8) | 12657 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=12849) |
| 5453 / 9 | 12850 Report To Scourge Commander Thalanor | Highlord Darion Mograine (C28444) | Scourge Commander Thalanor (C28510) | Any | Death Knight | 869 (8) | 12657 / 0 / 0 / 0 / 12670 | 0 | [Quest record](https://www.wowhead.com/quest=12850) |
| 5453 / 10 | 12670 The Scarlet Harvest | Scourge Commander Thalanor (C28510) | Prince Valanar (C28377) | Any | Death Knight | 869 (8) | 12850 / 0 / 0 / 0 / 12678 | 0 | [Quest record](https://www.wowhead.com/quest=12670) |
| 5453 / 11 | 12678 If Chaos Drives, Let Suffering Hold The Reins | Prince Valanar (C28377) | Prince Valanar (C28377) | Any | Death Knight | 869 (8) | 12670 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=12678) |
| 5453 / 12 | 12680 Grand Theft Palomino | Salanar the Horseman (C28653) | Salanar the Horseman (C28653) | Any | Death Knight | 869 (8) | 0 / 0 / 0 / 0 / 12687 | 0 | [Quest record](https://www.wowhead.com/quest=12680) |
| 5453 / 13 | 12687 Into the Realm of Shadows | Salanar the Horseman (C28653) | Salanar the Horseman (C28653) | Any | Death Knight | 869 (8) | 12680 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=12687) |
| 5453 / 14 | 12679 Tonight We Dine In Havenshire | Orithos the Sky Darkener (C28647) | Orithos the Sky Darkener (C28647) | Any | Death Knight | 869 (8) | 12670 / 12697 / -12733 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=12679) |
| 5453 / 15 | 12711 Abandoned Mail | Abandoned Mail (G190917) | Abandoned Mail (G190917) | Any | Death Knight | 869 (8) | 12670 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=12711) |
| 5453 / 16 | 12733 Death's Challenge | Olrun the Battlecaller (C29047) | Olrun the Battlecaller (C29047) | Any | Death Knight | 869 (8) | 12670 / 12697 / -12733 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=12733) |
| 5453 / 17 | 12697 Gothik the Harvester | Gothik the Harvester (C28658) | Gothik the Harvester (C28658) | Any | Death Knight | 869 (8) | 0 / 0 / 0 / 0 / 12698 | 0 | [Quest record](https://www.wowhead.com/quest=12697) |
| 5453 / 18 | 12698 The Gift That Keeps On Giving | Gothik the Harvester (C28658) | Gothik the Harvester (C28658) | Any | Death Knight | 869 (8) | 12697 / 0 / 0 / 0 / 12700 | 0 | [Quest record](https://www.wowhead.com/quest=12698) |
| 5453 / 19 | 12700 An Attack Of Opportunity | Gothik the Harvester (C28658) | Prince Valanar (C28377) | Any | Death Knight | 869 (8) | 12698 / 0 / 0 / 0 / 12701 | 0 | [Quest record](https://www.wowhead.com/quest=12700) |
| 5453 / 20 | 12701 Massacre At Light's Point | Prince Valanar (C28377) | Prince Valanar (C28377) | Any | Death Knight | 869 (8) | 12700 / 0 / 0 / 0 / 12706 | 0 | [Quest record](https://www.wowhead.com/quest=12701) |
| 5453 / 21 | 12706 Victory At Death's Breach! | Prince Valanar (C28377) | Highlord Darion Mograine (C28444) | Any | Death Knight | 869 (8) | 12701 / 0 / 0 / 0 / 12714 | 0 | [Quest record](https://www.wowhead.com/quest=12706) |
| 5453 / 22 | 12714 The Will Of The Lich King | Highlord Darion Mograine (C28444) | Prince Valanar (C28907) | Any | Death Knight | 869 (8) | 12706 / 0 / 0 / 0 / 12715 | 0 | [Quest record](https://www.wowhead.com/quest=12714) |
| 5453 / 23 | 12715 The Crypt of Remembrance | Prince Valanar (C28907) | Prince Keleseth (C28911) | Any | Death Knight | 869 (8) | 12714 / 0 / 0 / 0 / 12719 | 0 | [Quest record](https://www.wowhead.com/quest=12715) |
| 5453 / 24 | 12719 Nowhere To Run And Nowhere To Hide | Prince Keleseth (C28911) | Prince Keleseth (C28911) | Any | Death Knight | 869 (8) | 12715 / 0 / 0 / 0 / 12720 | 0 | [Quest record](https://www.wowhead.com/quest=12719) |
| 5453 / 25 | 12722 Lambs To The Slaughter | Baron Rivendare (C28910) | Baron Rivendare (C28910) | Any | Death Knight | 869 (8) | 12715 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=12722) |
| 5453 / 26 | 12716 The Plaguebringer's Request | Noth the Plaguebringer (C28919) | Noth the Plaguebringer (C28919) | Any | Death Knight | 869 (8) | 0 / 0 / 0 / 0 / 12717 | 0 | [Quest record](https://www.wowhead.com/quest=12716) |
| 5453 / 27 | 12717 Noth's Special Brew | Noth the Plaguebringer (C28919) | Plague Cauldron (G190936) | Any | Death Knight | 869 (8) | 12716 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=12717) |
| 5453 / 28 | 12720 How To Win Friends And Influence Enemies | Prince Keleseth (C28911) | Prince Keleseth (C28911) | Any | Death Knight | 869 (8) | 12719 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=12720) |
| 5453 / 29 | 12723 Behind Scarlet Lines | Prince Keleseth (C28911) | Orbaz Bloodbane (C28914) | Any | Death Knight | 869 (8) | 0 / 0 / 0 / 0 / 12724 | 0 | [Quest record](https://www.wowhead.com/quest=12723) |
| 5453 / 30 | 12724 The Path Of The Righteous Crusader | Orbaz Bloodbane (C28914) | Orbaz Bloodbane (C28914) | Any | Death Knight | 869 (8) | 12723 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=12724) |
| 5453 / 31 | 12725 Brothers In Death | Thassarian (C28913) | Koltira Deathweaver (C28912) | Any | Death Knight | 869 (8) | 0 / 0 / 0 / 0 / 12727 | 0 | [Quest record](https://www.wowhead.com/quest=12725) |
| 5453 / 32 | 12727 Bloody Breakout | Koltira Deathweaver (C28912) | Thassarian (C28913) | Any | Death Knight | 869 (8) | 12725 / 0 / 0 / 0 / 12738 | 0 | [Quest record](https://www.wowhead.com/quest=12727) |
| 5453 / 33 | 12738 A Cry For Vengeance! | Thassarian (C28913) | Knight Commander Plaguefist (C29053) | Any | Death Knight | 869 (8) | 12727 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=12738) |
| 5453 / 34 | 12739 A Special Surprise | Knight Commander Plaguefist (C29053) | Knight Commander Plaguefist (C29053) | Tauren | Death Knight | 869 (8) | 0 / 12751 / 12739 / 0 / 12751 | 0 | [Quest record](https://www.wowhead.com/quest=12739) |
| 5453 / 35 | 12742 A Special Surprise | Knight Commander Plaguefist (C29053) | Knight Commander Plaguefist (C29053) | Human, Kul Tiran | Death Knight | 869 (8) | 0 / 12751 / 12739 / 0 / 12751 | 0 | [Quest record](https://www.wowhead.com/quest=12742) |
| 5453 / 36 | 12743 A Special Surprise | Knight Commander Plaguefist (C29053) | Knight Commander Plaguefist (C29053) | Night Elf | Death Knight | 869 (8) | 0 / 12751 / 12739 / 0 / 12751 | 0 | [Quest record](https://www.wowhead.com/quest=12743) |
| 5453 / 37 | 12744 A Special Surprise | Knight Commander Plaguefist (C29053) | Knight Commander Plaguefist (C29053) | Dwarf, Dark Iron | Death Knight | 869 (8) | 0 / 12751 / 12739 / 0 / 12751 | 0 | [Quest record](https://www.wowhead.com/quest=12744) |
| 5453 / 38 | 12745 A Special Surprise | Knight Commander Plaguefist (C29053) | Knight Commander Plaguefist (C29053) | Gnome | Death Knight | 869 (8) | 0 / 12751 / 12739 / 0 / 12751 | 0 | [Quest record](https://www.wowhead.com/quest=12745) |
| 5453 / 39 | 12746 A Special Surprise | Knight Commander Plaguefist (C29053) | Knight Commander Plaguefist (C29053) | Draenei | Death Knight | 869 (8) | 0 / 12751 / 12739 / 0 / 12751 | 0 | [Quest record](https://www.wowhead.com/quest=12746) |
| 5453 / 40 | 12750 A Special Surprise | Knight Commander Plaguefist (C29053) | Knight Commander Plaguefist (C29053) | Undead | Death Knight | 869 (8) | 0 / 12751 / 12739 / 0 / 12751 | 0 | [Quest record](https://www.wowhead.com/quest=12750) |
| 5453 / 41 | 28650 A Special Surprise | Knight Commander Plaguefist (C29053) | Knight Commander Plaguefist (C29053) | Goblin | Death Knight | 869 (8) | 0 / 12751 / 12739 / 0 / 12751 | 0 | [Quest record](https://www.wowhead.com/quest=28650) |
| 5453 / 42 | 12747 A Special Surprise | Knight Commander Plaguefist (C29053) | Knight Commander Plaguefist (C29053) | Blood Elf | Death Knight | 869 (8) | 0 / 12751 / 12739 / 0 / 12751 | 0 | [Quest record](https://www.wowhead.com/quest=12747) |
| 5453 / 43 | 12748 A Special Surprise | Knight Commander Plaguefist (C29053) | Knight Commander Plaguefist (C29053) | Orc, Mag’har | Death Knight | 869 (8) | 0 / 12751 / 12739 / 0 / 12751 | 0 | [Quest record](https://www.wowhead.com/quest=12748) |
| 5453 / 44 | 12749 A Special Surprise | Knight Commander Plaguefist (C29053) | Knight Commander Plaguefist (C29053) | Troll, Zandalari | Death Knight | 869 (8) | 0 / 12751 / 12739 / 0 / 12751 | 0 | [Quest record](https://www.wowhead.com/quest=12749) |
| 5453 / 45 | 28649 A Special Surprise | Knight Commander Plaguefist (C29053) | Knight Commander Plaguefist (C29053) | Worgen | Death Knight | 869 (8) | 0 / 12751 / 12739 / 0 / 12751 | 0 | [Quest record](https://www.wowhead.com/quest=28649) |
| 5453 / 46 | 12751 A Sort Of Homecoming | Knight Commander Plaguefist (C29053) | Thassarian (C28913) | Any | Death Knight | 869 (8) | — | 0 | [Quest record](https://www.wowhead.com/quest=12751) |
| 5453 / 47 | 12754 Ambush At The Overlook | Orbaz Bloodbane (C28914) | Orbaz Bloodbane (C28914) | Any | Death Knight | 869 (8) | 0 / 0 / 0 / 0 / 12755 | 0 | [Quest record](https://www.wowhead.com/quest=12754) |
| 5453 / 48 | 12755 A Meeting With Fate | Orbaz Bloodbane (C28914) | High General Abbendis (C29077) | Any | Death Knight | 869 (8) | 12754 / 0 / 0 / 0 / 12756 | 0 | [Quest record](https://www.wowhead.com/quest=12755) |
| 5453 / 49 | 12756 The Scarlet Onslaught Emerges | High General Abbendis (C29077) | Orbaz Bloodbane (C28914) | Any | Death Knight | 869 (8) | 12755 / 0 / 0 / 0 / 12757 | 0 | [Quest record](https://www.wowhead.com/quest=12756) |
| 5453 / 50 | 12757 Scarlet Armies Approach... | Orbaz Bloodbane (C28914) | Highlord Darion Mograine (C28444) | Any | Death Knight | 869 (8) | 12756 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=12757) |
| 5453 / 51 | 12778 The Scarlet Apocalypse | Highlord Darion Mograine (C28444) | The Lich King (C29110) | Any | Death Knight | 869 (8) | 0 / 0 / 0 / 0 / 12779 | 0 | [Quest record](https://www.wowhead.com/quest=12778) |
| 5453 / 52 | 12779 An End To All Things... | The Lich King (C25462) | The Lich King (C29110) | Any | Death Knight | 869 (8) | 12778 / 0 / 0 / 0 / 12800 | 0 | [Quest record](https://www.wowhead.com/quest=12779) |
| 5453 / 53 | 12800 The Lich King's Command | The Lich King (C29110) | Scourge Commander Thalanor (C31082) | Any | Death Knight | 869 (8) | 12779 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=12800) |
| 5453 / 54 | 12801 The Light of Dawn | Scourge Commander Thalanor (C31082) | Highlord Darion Mograine (C29173) | Any | Death Knight | 869 (8) | 0 / 0 / 0 / 0 / 13165 | 0 | [Quest record](https://www.wowhead.com/quest=12801) |
| 5453 / 55 | 13165 Taking Back Acherus | Highlord Darion Mograine (C29173) | Highlord Darion Mograine (C31084) | Any | Death Knight | 869 (8) | 12801 / 0 / 0 / 0 / 13166 | 0 | [Quest record](https://www.wowhead.com/quest=13165) |
| 5453 / 56 | 13166 The Battle For The Ebon Hold | Highlord Darion Mograine (C31084) | Highlord Darion Mograine (C31084) | Any | Death Knight | 869 (8) | 13165 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=13166) |
| 5453 / 57 | 13188 Where Kings Walk | Highlord Darion Mograine (C31084) | King Varian Wrynn (C29611), Anduin Wrynn (C107574) | Alliance | Death Knight | 869 (8) | 13166 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=13188) |
| 5453 / 58 | 13189 Saurfang's Blessing | Highlord Darion Mograine (C31084) | High Overlord Saurfang (C14720), Vol'jin (C86832) | Horde | Death Knight | 869 (8) | 13166 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=13189) |
| 1035 / 1 | 58877 Death's Power Grows | The Lich King (C163016) | The Lich King (C163016) | Dark Iron, Vulpera, Mag’har, Mechagnome, Pandaren (A), Pandaren (H), Nightborne, Highmountain, Void Elf, Lightforged, Zandalari, Kul Tiran | Any | 961 (10) | — | 0 | [Quest record](https://www.wowhead.com/quest=58877) |
| 1035 / 2 | 58902 Defender of Azeroth | The Lich King (C163016) | — | Dark Iron, Mechagnome, Pandaren (A), Void Elf, Lightforged, Kul Tiran | Any | 961 (10) | 58877 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=58902) |
| 1035 / 3 | 58903 Defender of Azeroth | The Lich King (C163016) | — | Vulpera, Mag’har, Pandaren (H), Nightborne, Highmountain, Zandalari | Any | 961 (10) | 58877 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=58903) |
| 1035 / 4 | 58989 Runeforging 101 | — | — | Dark Iron, Vulpera, Mag’har, Mechagnome, Pandaren (A), Pandaren (H), Nightborne, Highmountain, Void Elf, Lightforged, Zandalari, Kul Tiran | Any | 961 (10) | — | 0 | [Quest record](https://www.wowhead.com/quest=58989) |
| 1035 / 5 | 58956 missing world template | — | — | — | — | — | — | 0 | [Quest record](https://www.wowhead.com/quest=58956) |

#### Demon Hunter

| DB2 line / step | Quest | Giver in dump | Turn-in in dump | Race | Class | Tuning (min) | Links | C19 | Wowhead |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| 90 / 1 | 40077 The Invasion Begins | Kayn Sunfury (C93011) | Kayn Sunfury (C98229) | Any | Any | 699 (8) | — | 0 | [Quest record](https://www.wowhead.com/quest=40077) |
| 90 / 2 | 40378 Enter the Illidari: Ashtongue | Kayn Sunfury (C98229) | Allari the Souleater (C94410) | Any | Any | 699 (8) | 40077 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=40378) |
| 90 / 3 | 40379 Enter the Illidari: Coilskar | Sevis Brightflame (C100982) | Jace Darkweaver (C93759) | Any | Any | 699 (8) | 40378 / 39050 / -40379 / 0 / 39050 | 0 | [Quest record](https://www.wowhead.com/quest=40379) |
| 90 / 4 | 38759 Set Them Free | Allari the Souleater (C94410) | Jace Darkweaver (C93759) | Any | Any | 699 (8) | 40378 / 39050 / -40379 / 0 / 39050 | 0 | [Quest record](https://www.wowhead.com/quest=38759) |
| 90 / 5 | 39049 Eye On the Prize | Allari the Souleater (C94410) | Jace Darkweaver (C93759) | Any | Any | 699 (8) | 40378 / 39050 / -40379 / 0 / 39050 | 0 | [Quest record](https://www.wowhead.com/quest=39049) |
| 90 / 6 | 39050 Meeting With the Queen | Jace Darkweaver (C93759) | Jace Darkweaver (C93759) | Any | Any | 699 (8) | — | 0 | [Quest record](https://www.wowhead.com/quest=39050) |
| 90 / 7 | 38765 Enter the Illidari: Shivarra | Jace Darkweaver (C93759) | Kayn Sunfury (C93127) | Any | Any | 699 (8) | 39050 / 38813 / -38765 / 0 / 38813 | 0 | [Quest record](https://www.wowhead.com/quest=38765) |
| 90 / 8 | 38766 Before We're Overrun | — | Kayn Sunfury (C93127) | Any | Any | 699 (8) | 39050 / 38813 / -38765 / 0 / 38813 | 0 | [Quest record](https://www.wowhead.com/quest=38766) |
| 90 / 9 | 38813 Orders for Your Captains | Kayn Sunfury (C93127) | Kayn Sunfury (C93127) | Any | Any | 699 (8) | 0 / 0 / 0 / 0 / 39262 | 0 | [Quest record](https://www.wowhead.com/quest=38813) |
| 90 / 10 | 39262 Give Me Sight Beyond Sight | Kayn Sunfury (C93127) | Jace Darkweaver (C96436) | Any | Any | 699 (8) | 38813 / 0 / 0 / 0 / 39495 | 0 | [Quest record](https://www.wowhead.com/quest=39262) |
| 90 / 11 | 39495 Hidden No More | Jace Darkweaver (C96436) | Kayn Sunfury (C93127) | Any | Any | 699 (8) | 39262 / 0 / 0 / 0 / 38727 | 0 | [Quest record](https://www.wowhead.com/quest=39495) |
| 90 / 12 | 38727 Stop the Bombardment | Kayn Sunfury (C93127) | Kayn Sunfury (C93127) | Any | Any | 699 (8) | 39495 / 0 / 0 / 0 / 39663 | 0 | [Quest record](https://www.wowhead.com/quest=38727) |
| 90 / 13 | 38819 Their Numbers Are Legion | Cyana Nightglaive (C96420) | Kayn Sunfury (C93127) | Any | Any | 699 (8) | 39495 / 0 / 0 / 0 / 39663 | 0 | [Quest record](https://www.wowhead.com/quest=38819) |
| 90 / 14 | 38725 Into the Foul Creche | Allari the Souleater (C96655) | Kor'vas Bloodthorn (C98711) | Any | Any | 699 (8) | 39495 / 0 / 0 / 0 / 40222 | 0 | [Quest record](https://www.wowhead.com/quest=38725) |
| 90 / 15 | 40222 The Imp Mother's Tome | — | Kor'vas Bloodthorn (C99045) | Any | Any | 699 (8) | 0 / 0 / 0 / 0 / 40051 | 0 | [Quest record](https://www.wowhead.com/quest=40222) |
| 90 / 16 | 40051 Fel Secrets | — | Kayn Sunfury (C93127) | Any | Any | 699 (8) | — | 0 | [Quest record](https://www.wowhead.com/quest=40051) |
| 90 / 17 | 39516 Cry Havoc and Let Slip the Illidari! | — | Kayn Sunfury (C93127) | Any | Any | 699 (8) | 0 / 0 / 0 / 0 / 39663 | 0 | [Quest record](https://www.wowhead.com/quest=39516) |
| 90 / 18 | 39515 Vengeance Will Be Mine! | — | Kayn Sunfury (C93127) | Any | Any | 699 (8) | 0 / 0 / 0 / 0 / 39663 | 0 | [Quest record](https://www.wowhead.com/quest=39515) |
| 90 / 19 | 39663 On Felbat Wings | — | Cyana Nightglaive (C97297) | Any | Any | 699 (8) | 0 / 0 / 0 / 0 / 38728 | 0 | [Quest record](https://www.wowhead.com/quest=39663) |
| 90 / 20 | 38728 The Keystone | — | Kayn Sunfury (C97303) | Any | Any | 699 (8) | — | 0 | [Quest record](https://www.wowhead.com/quest=38728) |
| 90 / 21 | 38729 Return to the Black Temple | — | Fel Portal (G244466) | Any | Any | 699 (8) | — | 0 | [Quest record](https://www.wowhead.com/quest=38729) |
| 150 / 1 | 38672 Breaking Out | — | Lever (G244923) | Any | Any | 699 (8) | — | 0 | [Quest record](https://www.wowhead.com/quest=38672) |
| 150 / 2 | 38689 Fel Infusion | — | Altruis the Sufferer (C92986) | Any | Any | 699 (8) | — | 0 | [Quest record](https://www.wowhead.com/quest=38689) |
| 150 / 3 | 38690 Rise of the Illidari | — | Kayn Sunfury (C96665) | Any | Any | 699 (8) | — | 0 | [Quest record](https://www.wowhead.com/quest=38690) |
| 150 / 4 | 38723 Stop Gul'dan! | — | Kayn Sunfury (C96665) | Any | Any | 699 (8) | 0 / 0 / 0 / 0 / 39682 | 0 | [Quest record](https://www.wowhead.com/quest=38723) |
| 150 / 5 | 40253 Stop Gul'dan! | — | Kayn Sunfury (C96665) | Any | Any | 699 (8) | 0 / 0 / 0 / 0 / 39682 | 0 | [Quest record](https://www.wowhead.com/quest=40253) |
| 150 / 6 | 39682 Grand Theft Felbat | — | Kor'vas Bloodthorn (C97643) | Any | Any | 699 (8) | — | 0 | [Quest record](https://www.wowhead.com/quest=39682) |
| 150 / 7 | 39683 Forged in Fire | — | Allari the Souleater (C96675) | Any | Any | 699 (8) | — | 0 | [Quest record](https://www.wowhead.com/quest=39683) |
| 150 / 8 | 40254 Forged in Fire | — | Allari the Souleater (C96675) | Any | Any | 699 (8) | — | 0 | [Quest record](https://www.wowhead.com/quest=40254) |
| 150 / 9 | 39684 Beam Me Up | — | Allari the Souleater (C96675) | Any | Any | 699 (8) | — | 0 | [Quest record](https://www.wowhead.com/quest=39684) |
| 150 / 10 | 39685 Frozen in Time | — | Allari the Souleater (C96675) | Any | Any | 699 (8) | — | 0 | [Quest record](https://www.wowhead.com/quest=39685) |
| 150 / 11 | 39686 All The Way Up | — | Kor'vas Bloodthorn (C97644) | Any | Any | 699 (8) | — | 0 | [Quest record](https://www.wowhead.com/quest=39686) |
| 150 / 12 | 40373 A New Direction | — | Kor'vas Bloodthorn (C97644) | Any | Any | 699 (8) | — | 0 | [Quest record](https://www.wowhead.com/quest=40373) |
| 150 / 13 | 95215 A New Direction | — | — | Any | Any | 699 (8) | 0 / 0 / 0 / 0 / 39691 | 0 | [Quest record](https://www.wowhead.com/quest=95215) |
| 150 / 14 | 39687 missing world template | — | — | — | — | — | — | 0 | [Quest record](https://www.wowhead.com/quest=39687) |
| 150 / 15 | 39688 Between Us and Freedom | — | Kayn Sunfury (C96666), Altruis the Sufferer (C96669) | Alliance | Any | 699 (8) | — | 0 | [Quest record](https://www.wowhead.com/quest=39688) |
| 150 / 16 | 40255 Between Us and Freedom | — | Kayn Sunfury (C96666), Altruis the Sufferer (C96669) | Alliance | Any | 699 (8) | — | 0 | [Quest record](https://www.wowhead.com/quest=40255) |
| 150 / 17 | 39694 Between Us and Freedom | — | Kayn Sunfury (C96666), Altruis the Sufferer (C96669) | Horde | Any | 699 (8) | — | 0 | [Quest record](https://www.wowhead.com/quest=39694) |
| 150 / 18 | 40256 Between Us and Freedom | — | Kayn Sunfury (C96666), Altruis the Sufferer (C96669) | Horde | Any | 699 (8) | — | 0 | [Quest record](https://www.wowhead.com/quest=40256) |
| 150 / 19 | 39689 Illidari, We Are Leaving | — | Archmage Khadgar (C97978) | Alliance | Any | 699 (8) | — | 0 | [Quest record](https://www.wowhead.com/quest=39689) |
| 150 / 20 | 39690 Illidari, We Are Leaving | — | Archmage Khadgar (C97978) | Horde | Any | 699 (8) | — | 0 | [Quest record](https://www.wowhead.com/quest=39690) |
| 6059 / 1 | 38725 Into the Foul Creche | Allari the Souleater (C96655) | Kor'vas Bloodthorn (C98711) | Any | Any | 699 (8) | 39495 / 0 / 0 / 0 / 40222 | 0 | [Quest record](https://www.wowhead.com/quest=38725) |
| 6059 / 2 | 38727 Stop the Bombardment | Kayn Sunfury (C93127) | Kayn Sunfury (C93127) | Any | Any | 699 (8) | 39495 / 0 / 0 / 0 / 39663 | 0 | [Quest record](https://www.wowhead.com/quest=38727) |
| 6059 / 3 | 38759 Set Them Free | Allari the Souleater (C94410) | Jace Darkweaver (C93759) | Any | Any | 699 (8) | 40378 / 39050 / -40379 / 0 / 39050 | 0 | [Quest record](https://www.wowhead.com/quest=38759) |
| 6059 / 4 | 38813 Orders for Your Captains | Kayn Sunfury (C93127) | Kayn Sunfury (C93127) | Any | Any | 699 (8) | 0 / 0 / 0 / 0 / 39262 | 0 | [Quest record](https://www.wowhead.com/quest=38813) |
| 6059 / 5 | 38819 Their Numbers Are Legion | Cyana Nightglaive (C96420) | Kayn Sunfury (C93127) | Any | Any | 699 (8) | 39495 / 0 / 0 / 0 / 39663 | 0 | [Quest record](https://www.wowhead.com/quest=38819) |
| 6059 / 6 | 39516 Cry Havoc and Let Slip the Illidari! | — | Kayn Sunfury (C93127) | Any | Any | 699 (8) | 0 / 0 / 0 / 0 / 39663 | 0 | [Quest record](https://www.wowhead.com/quest=39516) |
| 6059 / 7 | 40379 Enter the Illidari: Coilskar | Sevis Brightflame (C100982) | Jace Darkweaver (C93759) | Any | Any | 699 (8) | 40378 / 39050 / -40379 / 0 / 39050 | 0 | [Quest record](https://www.wowhead.com/quest=40379) |
| 6059 / 8 | 38765 Enter the Illidari: Shivarra | Jace Darkweaver (C93759) | Kayn Sunfury (C93127) | Any | Any | 699 (8) | 39050 / 38813 / -38765 / 0 / 38813 | 0 | [Quest record](https://www.wowhead.com/quest=38765) |
| 6059 / 9 | 38766 Before We're Overrun | — | Kayn Sunfury (C93127) | Any | Any | 699 (8) | 39050 / 38813 / -38765 / 0 / 38813 | 0 | [Quest record](https://www.wowhead.com/quest=38766) |
| 6059 / 10 | 39049 Eye On the Prize | Allari the Souleater (C94410) | Jace Darkweaver (C93759) | Any | Any | 699 (8) | 40378 / 39050 / -40379 / 0 / 39050 | 0 | [Quest record](https://www.wowhead.com/quest=39049) |
| 6059 / 11 | 39050 Meeting With the Queen | Jace Darkweaver (C93759) | Jace Darkweaver (C93759) | Any | Any | 699 (8) | — | 0 | [Quest record](https://www.wowhead.com/quest=39050) |
| 6059 / 12 | 39262 Give Me Sight Beyond Sight | Kayn Sunfury (C93127) | Jace Darkweaver (C96436) | Any | Any | 699 (8) | 38813 / 0 / 0 / 0 / 39495 | 0 | [Quest record](https://www.wowhead.com/quest=39262) |
| 6059 / 13 | 39495 Hidden No More | Jace Darkweaver (C96436) | Kayn Sunfury (C93127) | Any | Any | 699 (8) | 39262 / 0 / 0 / 0 / 38727 | 0 | [Quest record](https://www.wowhead.com/quest=39495) |
| 6059 / 14 | 40077 The Invasion Begins | Kayn Sunfury (C93011) | Kayn Sunfury (C98229) | Any | Any | 699 (8) | — | 0 | [Quest record](https://www.wowhead.com/quest=40077) |
| 6059 / 15 | 40378 Enter the Illidari: Ashtongue | Kayn Sunfury (C98229) | Allari the Souleater (C94410) | Any | Any | 699 (8) | 40077 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=40378) |
| 6059 / 16 | 40051 Fel Secrets | — | Kayn Sunfury (C93127) | Any | Any | 699 (8) | — | 0 | [Quest record](https://www.wowhead.com/quest=40051) |
| 6059 / 17 | 40222 The Imp Mother's Tome | — | Kor'vas Bloodthorn (C99045) | Any | Any | 699 (8) | 0 / 0 / 0 / 0 / 40051 | 0 | [Quest record](https://www.wowhead.com/quest=40222) |
| 6059 / 18 | 38672 Breaking Out | — | Lever (G244923) | Any | Any | 699 (8) | — | 0 | [Quest record](https://www.wowhead.com/quest=38672) |
| 6059 / 19 | 38689 Fel Infusion | — | Altruis the Sufferer (C92986) | Any | Any | 699 (8) | — | 0 | [Quest record](https://www.wowhead.com/quest=38689) |
| 6059 / 20 | 38690 Rise of the Illidari | — | Kayn Sunfury (C96665) | Any | Any | 699 (8) | — | 0 | [Quest record](https://www.wowhead.com/quest=38690) |
| 6059 / 21 | 38723 Stop Gul'dan! | — | Kayn Sunfury (C96665) | Any | Any | 699 (8) | 0 / 0 / 0 / 0 / 39682 | 0 | [Quest record](https://www.wowhead.com/quest=38723) |
| 6059 / 22 | 39663 On Felbat Wings | — | Cyana Nightglaive (C97297) | Any | Any | 699 (8) | 0 / 0 / 0 / 0 / 38728 | 0 | [Quest record](https://www.wowhead.com/quest=39663) |
| 6059 / 23 | 38728 The Keystone | — | Kayn Sunfury (C97303) | Any | Any | 699 (8) | — | 0 | [Quest record](https://www.wowhead.com/quest=38728) |
| 6059 / 24 | 38729 Return to the Black Temple | — | Fel Portal (G244466) | Any | Any | 699 (8) | — | 0 | [Quest record](https://www.wowhead.com/quest=38729) |
| 6059 / 25 | 39682 Grand Theft Felbat | — | Kor'vas Bloodthorn (C97643) | Any | Any | 699 (8) | — | 0 | [Quest record](https://www.wowhead.com/quest=39682) |
| 6059 / 26 | 39683 Forged in Fire | — | Allari the Souleater (C96675) | Any | Any | 699 (8) | — | 0 | [Quest record](https://www.wowhead.com/quest=39683) |
| 6059 / 27 | 39684 Beam Me Up | — | Allari the Souleater (C96675) | Any | Any | 699 (8) | — | 0 | [Quest record](https://www.wowhead.com/quest=39684) |
| 6059 / 28 | 39685 Frozen in Time | — | Allari the Souleater (C96675) | Any | Any | 699 (8) | — | 0 | [Quest record](https://www.wowhead.com/quest=39685) |
| 6059 / 29 | 39686 All The Way Up | — | Kor'vas Bloodthorn (C97644) | Any | Any | 699 (8) | — | 0 | [Quest record](https://www.wowhead.com/quest=39686) |
| 6059 / 30 | 39688 Between Us and Freedom | — | Kayn Sunfury (C96666), Altruis the Sufferer (C96669) | Alliance | Any | 699 (8) | — | 0 | [Quest record](https://www.wowhead.com/quest=39688) |
| 6059 / 31 | 39689 Illidari, We Are Leaving | — | Archmage Khadgar (C97978) | Alliance | Any | 699 (8) | — | 0 | [Quest record](https://www.wowhead.com/quest=39689) |
| 6059 / 32 | 39694 Between Us and Freedom | — | Kayn Sunfury (C96666), Altruis the Sufferer (C96669) | Horde | Any | 699 (8) | — | 0 | [Quest record](https://www.wowhead.com/quest=39694) |

#### Evoker

| DB2 line / step | Quest | Giver in dump | Turn-in in dump | Race | Class | Tuning (min) | Links | C19 | Wowhead |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| 1261 / 1 | 64864 Awaken, Dracthyr | Dervishian (C181494), Kodethi (C187223) | Scalecommander Azurathel (C181056) | Dracthyr (H), Dracthyr (A) | Any | 2150 (10) | — | 0 | [Quest record](https://www.wowhead.com/quest=64864) |
| 1261 / 2 | 64863 Arcane Guardians | — | Dervishian (C182069) | Dracthyr (H), Dracthyr (A) | Any | 2150 (10) | — | 0 | [Quest record](https://www.wowhead.com/quest=64863) |
| 1261 / 3 | 64865 Gear Up | — | Scalecommander Azurathel (C181594) | Dracthyr (H), Dracthyr (A) | Any | 2150 (10) | — | 0 | [Quest record](https://www.wowhead.com/quest=64865) |
| 1261 / 4 | 64866 Into the Cauldron | — | Scalecommander Azurathel (C182168) | Dracthyr (H), Dracthyr (A) | Any | 2150 (10) | — | 0 | [Quest record](https://www.wowhead.com/quest=64866) |
| 1261 / 5 | 64871 The Dragon at the Door | — | Scalecommander Cindrethresh (C184269) | Dracthyr (H), Dracthyr (A) | Any | 2150 (10) | — | 0 | [Quest record](https://www.wowhead.com/quest=64871) |
| 1270 / 1 | 65615 Arcane Intrusion | — | — | Dracthyr (H), Dracthyr (A) | Any | 2150 (10) | — | 0 | [Quest record](https://www.wowhead.com/quest=65615) |
| 1270 / 2 | 64872 The Fire Within | — | — | Dracthyr (H), Dracthyr (A) | Any | 2150 (10) | — | 0 | [Quest record](https://www.wowhead.com/quest=64872) |
| 1270 / 3 | 64873 Stretch Your Wings | — | — | Dracthyr (H), Dracthyr (A) | Any | 2150 (10) | — | 0 | [Quest record](https://www.wowhead.com/quest=64873) |
| 1270 / 4 | 65036 Train Like We Fight | — | — | Dracthyr (H), Dracthyr (A) | Any | 2150 (10) | — | 0 | [Quest record](https://www.wowhead.com/quest=65036) |
| 1271 / 1 | 65045 Stormsunder Crater | — | — | Dracthyr (H), Dracthyr (A) | Any | 2150 (10) | — | 0 | [Quest record](https://www.wowhead.com/quest=65045) |
| 1271 / 2 | 72263 Cavalry Has Its Place | — | — | Any | Any | 2418 (10) | — | 0 | [Quest record](https://www.wowhead.com/quest=72263) |
| 1271 / 3 | 65046 The Primalists | — | — | Dracthyr (H), Dracthyr (A) | Any | 2150 (10) | — | 0 | [Quest record](https://www.wowhead.com/quest=65046) |
| 1271 / 4 | 65049 Tangle with the Tarasek | — | — | Dracthyr (H), Dracthyr (A) | Any | 2150 (10) | — | 0 | [Quest record](https://www.wowhead.com/quest=65049) |
| 1271 / 5 | 65050 Conjured Army | — | — | Dracthyr (H), Dracthyr (A) | Any | 2150 (10) | — | 0 | [Quest record](https://www.wowhead.com/quest=65050) |
| 1271 / 6 | 65052 The Ebon Scales | — | — | Dracthyr (H), Dracthyr (A) | Any | 2150 (10) | — | 0 | [Quest record](https://www.wowhead.com/quest=65052) |
| 1271 / 7 | 65057 Rally to Emberthal | — | — | Dracthyr (H), Dracthyr (A) | Any | 2150 (10) | — | 0 | [Quest record](https://www.wowhead.com/quest=65057) |
| 1272 / 1 | 65060 Caldera of the Menders | — | — | Dracthyr (H), Dracthyr (A) | Any | 2150 (10) | — | 0 | [Quest record](https://www.wowhead.com/quest=65060) |
| 1272 / 2 | 65063 Into the Hive | — | — | Dracthyr (H), Dracthyr (A) | Any | 2150 (10) | — | 0 | [Quest record](https://www.wowhead.com/quest=65063) |
| 1272 / 3 | 65073 A Toxic Problem | — | — | Dracthyr (H), Dracthyr (A) | Any | 2150 (10) | — | 0 | [Quest record](https://www.wowhead.com/quest=65073) |
| 1272 / 4 | 65074 Easy Prey | — | — | Dracthyr (H), Dracthyr (A) | Any | 2150 (10) | — | 0 | [Quest record](https://www.wowhead.com/quest=65074) |
| 1272 / 5 | 65307 Mercy First | — | — | Dracthyr (H), Dracthyr (A) | Any | 2150 (10) | — | 0 | [Quest record](https://www.wowhead.com/quest=65307) |
| 1272 / 6 | 66324 Never Forgotten | — | — | Dracthyr (H), Dracthyr (A) | Any | 2150 (10) | — | 0 | [Quest record](https://www.wowhead.com/quest=66324) |
| 1272 / 7 | 65075 The Healing Wings | — | — | Dracthyr (H), Dracthyr (A) | Any | 2150 (10) | — | 0 | [Quest record](https://www.wowhead.com/quest=65075) |
| 1274 / 1 | 65701 Preservation, Augmentation, or Devastation | — | — | Any | Any | 2150 (10) | 0 / 0 / 0 / 0 / 65084 | 0 | [Quest record](https://www.wowhead.com/quest=65701) |
| 1274 / 2 | 65084 The Froststone Vault | — | — | Dracthyr (H), Dracthyr (A) | Any | 2150 (10) | — | 0 | [Quest record](https://www.wowhead.com/quest=65084) |
| 1274 / 3 | 65087 The Prize Inside | — | — | Any | Any | 2150 (10) | — | 0 | [Quest record](https://www.wowhead.com/quest=65087) |
| 1275 / 1 | 65097 Run! | — | — | Dracthyr (H), Dracthyr (A) | Any | 2150 (10) | — | 0 | [Quest record](https://www.wowhead.com/quest=65097) |
| 1275 / 2 | 65098 The Consequence of Courage | — | — | Any | Any | 2150 (10) | — | 0 | [Quest record](https://www.wowhead.com/quest=65098) |
| 1275 / 3 | 65100 Final Orders | — | — | Any | Any | 2150 (10) | — | 0 | [Quest record](https://www.wowhead.com/quest=65100) |
| 1276 / 1 | 65286 Draconic Connections | — | — | Any | Any | 2150 (10) | — | 0 | [Quest record](https://www.wowhead.com/quest=65286) |
| 1276 / 2 | 66513 Ground Leave | — | — | Dracthyr (A) | Any | 2150 (10) | — | 0 | [Quest record](https://www.wowhead.com/quest=66513) |
| 1276 / 3 | 66577 Aspectral Invitation | Wrathion (C189569) | Wrathion (C189569) | Alliance | Any | 2573 (10) | 65436 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=66577) |
| 1276 / 4 | 65101 An Iconic, Draconic Look | — | — | Dracthyr (A) | Any | 2150 (10) | — | 0 | [Quest record](https://www.wowhead.com/quest=65101) |
| 1311 / 1 | 66237 Spiritual Allies | — | — | Dracthyr (H) | Any | 2150 (10) | — | 0 | [Quest record](https://www.wowhead.com/quest=66237) |
| 1311 / 2 | 66534 Ground Leave | — | — | Dracthyr (H) | Any | 2150 (10) | — | 0 | [Quest record](https://www.wowhead.com/quest=66534) |
| 1311 / 3 | 65437 Aspectral Invitation | — | Ebyssian (C190239) | Horde | Any | 2573 (10) | — | 0 | [Quest record](https://www.wowhead.com/quest=65437) |
| 1311 / 4 | 65613 An Iconic, Draconic Look | — | — | Dracthyr (H) | Any | 2150 (10) | — | 0 | [Quest record](https://www.wowhead.com/quest=65613) |

#### Dracthyr, other classes

| DB2 line / step | Quest | Giver in dump | Turn-in in dump | Race | Class | Tuning (min) | Links | C19 | Wowhead |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| 5676 / 1 | 84423 Shaking the Dust Off | — | Scalecommander Emberthal (C229075) | Any | Any | 2991 (10) | — | 0 | [Quest record](https://www.wowhead.com/quest=84423) |
| 5676 / 2 | 84424 Forward, to Adventure! | Scalecommander Emberthal (C229075) | — | Any | Any | 2991 (10) | 0 / 0 / 0 / 0 / 85026 | 0 | [Quest record](https://www.wowhead.com/quest=84424) |
| 5676 / 3 | 85026 Where Legends are Made | — | — | Any | Any | 2991 (10) | — | 0 | [Quest record](https://www.wowhead.com/quest=85026) |

#### Exile’s Reach

| DB2 line / step | Quest | Giver in dump | Turn-in in dump | Race | Class | Tuning (min) | Links | C19 | Wowhead |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| 5366 / 1 | 56775 Warming Up | Lady Jaina Proudmoore (C156280) | Lady Jaina Proudmoore (C156280) | Any | Any | 957 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=56775) |
| 5366 / 2 | 58209 Stand Your Ground | Private Cole (C160664) | Private Cole (C160664) | Any | Any | 957 (1) | 56775 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=58209) |
| 5366 / 3 | 58208 Brace for Impact | Private Cole (C160664) | Lady Jaina Proudmoore (C156280) | Any | Any | 957 (1) | 58209 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=58208) |
| 5366 / 4 | 55122 Murloc Mania | Lady Jaina Proudmoore (C156626) | Lady Jaina Proudmoore (C156626) | Any | Any | 957 (1) | 0 / 54951 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=55122) |
| 5366 / 5 | 54951 Emergency First Aid | Lady Jaina Proudmoore (C156626) | Lady Jaina Proudmoore (C156626) | Any | Any | 957 (1) | 0 / 54952 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=54951) |
| 5366 / 6 | 54952 Finding the Lost Expedition | Lady Jaina Proudmoore (C156626) | Alaria (C156607) | Any | Any | 957 (1) | 0 / 55174 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=54952) |
| 5366 / 7 | 55174 Cooking Meat | Captain Garrick (C156651) | Alaria (C156607) | Any | Any | 957 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=55174) |
| 5366 / 8 | 59254 Enhanced Combat Tactics | Captain Garrick (C156651) | Captain Garrick (C156651) | Any | Warrior, Paladin, Rogue, Priest, Shaman, Mage, Warlock, Druid | 957 (1) | 55174 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=59254) |
| 5366 / 9 | 59339 Enhanced Combat Tactics | Captain Garrick (C156651) | Captain Garrick (C156651) | Any | Monk | 957 (1) | 55174 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=59339) |
| 5366 / 10 | 55173 Northbound | Alaria (C175031) | Austin Huxworth (C154327) | Any | Any | 957 (1) | — | 3 | [Quest record](https://www.wowhead.com/quest=55173) |
| 5366 / 11 | 59342 Taming the Wilds | Austin Huxworth (C154327) | Austin Huxworth (C154327) | Any | Hunter | 957 (1) | 55173 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=59342) |
| 5366 / 12 | 55186 Down with the Quilboar | Austin Huxworth (C154327) | Lindie Springstock (C149899) | Any | Any | 957 (1) | — | 3 | [Quest record](https://www.wowhead.com/quest=55186) |
| 5366 / 13 | 55184 Quilboar Shadow Magic | Austin Huxworth (C154327) | Austin Huxworth (C149915) | Any | Any | 957 (1) | — | 3 | [Quest record](https://www.wowhead.com/quest=55184) |
| 5366 / 14 | 55193 The Scout-o-Matic 5000 | Lindie Springstock (C149899) | Lindie Springstock (C149899) | Any | Any | 957 (1) | — | 2 | [Quest record](https://www.wowhead.com/quest=55193) |
| 5366 / 15 | 56034 Re-sizing the Situation | Lindie Springstock (C149899) | Lady Jaina Proudmoore (C156280) | Any | Any | 957 (1) | 55193 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=56034) |
| 5366 / 16 | 55879 Ride of the Scientifically Enhanced Boar | Lady Jaina Proudmoore (C156280) | Wrathion (C156799) | Any | Any | 957 (1) | 56034 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=55879) |
| 5369 / 1 | 59926 Warming Up | Thrall (C166573) | Thrall (C166573) | Horde | Any | 957 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=59926) |
| 5369 / 2 | 59927 Stand Your Ground | Grunt Throg (C166583) | Grunt Throg (C166583) | Any | Any | 957 (1) | 59926 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=59927) |
| 5369 / 3 | 59928 Brace for Impact | Grunt Throg (C166583) | Thrall (C166827) | Any | Any | 957 (1) | 59927 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=59928) |
| 5369 / 4 | 59929 Murloc Mania | Thrall (C166782) | Thrall (C166782) | Any | Any | 957 (1) | 0 / 59930 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=59929) |
| 5369 / 5 | 59930 Emergency First Aid | Thrall (C166782) | Thrall (C166782) | Any | Any | 957 (1) | 0 / 59931 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=59930) |
| 5369 / 6 | 59931 Finding the Lost Expedition | Thrall (C166782) | Won'sa (C166854), Warlord Breka Grimaxe (C166906) | Any | Any | 957 (1) | 0 / 59932 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=59931) |
| 5369 / 7 | 59932 Cooking Meat | Warlord Breka Grimaxe (C166906) | Won'sa (C166854) | Any | Any | 957 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=59932) |
| 5369 / 8 | 59933 Enhanced Combat Tactics | Warlord Breka Grimaxe (C166906) | Warlord Breka Grimaxe (C166906) | Any | Warrior, Paladin, Rogue, Priest, Shaman, Mage, Warlock, Druid | 957 (1) | 59932 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=59933) |
| 5369 / 9 | 59934 Enhanced Combat Tactics | Warlord Breka Grimaxe (C166906) | Warlord Breka Grimaxe (C166906) | Any | Monk | 957 (1) | 59932 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=59934) |
| 5369 / 10 | 59935 Northbound | Won'sa (C175030) | Mithdran Dawntracker (C166996) | Any | Any | 957 (1) | — | 3 | [Quest record](https://www.wowhead.com/quest=59935) |
| 5369 / 11 | 59937 Taming the Wilds | Mithdran Dawntracker (C166996) | Mithdran Dawntracker (C166996) | Horde | Hunter | 957 (1) | 59935 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=59937) |
| 5369 / 12 | 59938 Down with the Quilboar | Mithdran Dawntracker (C166996) | Cork Fizzlepop (C167019) | Any | Any | 957 (1) | — | 3 | [Quest record](https://www.wowhead.com/quest=59938) |
| 5369 / 13 | 59939 Forbidden Quilboar Shadow Magic | Mithdran Dawntracker (C166996) | Mithdran Dawntracker (C167020) | Any | Any | 957 (1) | — | 3 | [Quest record](https://www.wowhead.com/quest=59939) |
| 5369 / 14 | 59940 The Choppy Booster Mk. 5 | Cork Fizzlepop (C167019) | Cork Fizzlepop (C167019) | Any | Any | 957 (1) | — | 2 | [Quest record](https://www.wowhead.com/quest=59940) |
| 5369 / 15 | 59941 Re-sizing the Situation | Cork Fizzlepop (C167019) | Thrall (C167021) | Any | Any | 957 (1) | 59940 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=59941) |
| 5369 / 16 | 59942 The Re-Deather | Cork Fizzlepop (C167019) | Wrathion (C167126), Wrathion (C167128) | Any | Any | 957 (1) | 59941 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=59942) |
| 5367 / 1 | 55879 Ride of the Scientifically Enhanced Boar | Lady Jaina Proudmoore (C156280) | Wrathion (C156799) | Any | Any | 957 (1) | 56034 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=55879) |
| 5367 / 2 | 85678 Repair Yourself | — | — | Any | Any | 741 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=85678) |
| 5367 / 3 | 55194 Stocking Up on Supplies | Lady Jaina Proudmoore (C156807) | Lady Jaina Proudmoore (C156807) | Any | Any | 741 (1) | 55879 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=55194) |
| 5367 / 4 | 55196 The Harpy Problem | — | — | Any | Any | 955 (6) | — | 0 | [Quest record](https://www.wowhead.com/quest=55196) |
| 5367 / 5 | 55763 The Rescue of Meredy Huntswell | — | — | Any | Any | 955 (6) | — | 0 | [Quest record](https://www.wowhead.com/quest=55763) |
| 5367 / 6 | 58914 A Warrior's End | — | — | Any | Any | 741 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=58914) |
| 5367 / 7 | 58915 Hjalmar's Final Execution | — | — | Any | Any | 741 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=58915) |
| 5367 / 8 | 58917 A Rogue's End | — | — | Any | Any | 741 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=58917) |
| 5367 / 9 | 58923 A Paladin's Service | — | — | Any | Any | 741 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=58923) |
| 5367 / 10 | 58933 The Deadliest of Poisons | — | — | Any | Any | 741 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=58933) |
| 5367 / 11 | 58946 The Divine's Shield | — | — | Any | Any | 741 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=58946) |
| 5367 / 12 | 58953 A Priest's End | — | — | Any | Any | 741 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=58953) |
| 5367 / 13 | 58960 Resurrecting the Recruits | — | — | Any | Any | 741 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=58960) |
| 5367 / 14 | 58962 A Warlock's Bargain | — | — | Any | Any | 741 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=58962) |
| 5367 / 15 | 59347 A Monk's Focus | — | — | Any | Any | 741 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=59347) |
| 5367 / 16 | 59349 One Last Spar | — | — | Any | Any | 741 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=59349) |
| 5367 / 17 | 59350 A Druid's Form | Ralia Dreamchaser (C156932) | Ralia Dreamchaser (C164907) | Any | Any | 741 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=59350) |
| 5367 / 18 | 59352 A Mage's Knowledge | — | — | Any | Any | 741 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=59352) |
| 5367 / 19 | 59002 A Shaman's Duty | — | — | Any | Any | 741 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=59002) |
| 5367 / 20 | 59355 A Hunter's Trap | — | — | Any | Any | 741 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=59355) |
| 5367 / 21 | 59354 The Best Way to Use Sheep | — | — | Any | Any | 741 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=59354) |
| 5367 / 22 | 55639 Who Lurks in the Pit | — | — | Any | Any | 955 (6) | — | 0 | [Quest record](https://www.wowhead.com/quest=55639) |
| 5367 / 23 | 59356 Hunting the Stalker | — | — | Any | Any | 741 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=59356) |
| 5367 / 24 | 60168 The Art of Taming | — | — | Any | Any | 741 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=60168) |
| 5367 / 25 | 55764 Harpy Culling | — | — | Any | Any | 955 (6) | — | 0 | [Quest record](https://www.wowhead.com/quest=55764) |
| 5367 / 26 | 55881 Purge the Totems | — | — | Any | Any | 955 (6) | — | 0 | [Quest record](https://www.wowhead.com/quest=55881) |
| 5367 / 27 | 55882 Message to Base | — | — | Any | Any | 955 (6) | — | 0 | [Quest record](https://www.wowhead.com/quest=55882) |
| 5367 / 28 | 55965 Westward Bound | Bjorn Stouthands (C154300) | Bjorn Stouthands (C156891) | Any | Any | 955 (6) | 55194 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=55965) |
| 5367 / 29 | 56344 To Darkmaul Citadel | — | — | Any | Any | 956 (7) | — | 0 | [Quest record](https://www.wowhead.com/quest=56344) |
| 5367 / 30 | 55981 Right Beneath Their Eyes | — | — | Any | Any | 956 (7) | — | 0 | [Quest record](https://www.wowhead.com/quest=55981) |
| 5367 / 31 | 55988 Like Ogres to the Slaughter | — | — | Any | Any | 956 (7) | — | 0 | [Quest record](https://www.wowhead.com/quest=55988) |
| 5367 / 32 | 55989 Catapult Destruction | — | — | Any | Any | 956 (7) | — | 0 | [Quest record](https://www.wowhead.com/quest=55989) |
| 5367 / 33 | 55990 Controlling their Stones | — | — | Any | Any | 956 (7) | — | 0 | [Quest record](https://www.wowhead.com/quest=55990) |
| 5367 / 34 | 55992 Dungeon: Darkmaul Citadel | — | — | Any | Any | 956 (7) | — | 0 | [Quest record](https://www.wowhead.com/quest=55992) |
| 5367 / 35 | 55991 An End to Beginnings | — | — | Any | Any | 956 (7) | — | 0 | [Quest record](https://www.wowhead.com/quest=55991) |
| 5370 / 1 | 59943 The Harpy Problem | — | Bo (C167291) | Any | Any | 955 (6) | — | 0 | [Quest record](https://www.wowhead.com/quest=59943) |
| 5370 / 2 | 59944 The Rescue of Herbert Gloomburst | — | Herbert Gloomburst (C167182) | Any | Any | 955 (6) | — | 0 | [Quest record](https://www.wowhead.com/quest=59944) |
| 5370 / 3 | 59945 Harpy Culling | — | Bo (C167291) | Any | Any | 955 (6) | — | 0 | [Quest record](https://www.wowhead.com/quest=59945) |
| 5370 / 4 | 59946 Purge the Totems | — | Bo (C167291) | Any | Any | 955 (6) | — | 0 | [Quest record](https://www.wowhead.com/quest=59946) |
| 5370 / 5 | 59947 Message to Base | — | Thrall (C167212) | Any | Any | 955 (6) | — | 0 | [Quest record](https://www.wowhead.com/quest=59947) |
| 5370 / 6 | 59948 Westward Bound | Lana Jordan (C167221) | Lana Jordan (C167225) | Any | Any | 955 (6) | 59950 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=59948) |
| 5370 / 7 | 59949 Who Lurks in the Pit | — | Thrall (C167212) | Any | Any | 955 (6) | — | 0 | [Quest record](https://www.wowhead.com/quest=59949) |
| 5370 / 8 | 59950 Stocking Up on Supplies | Thrall (C167212) | Thrall (C167212) | Any | Any | 741 (1) | 59942 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=59950) |
| 5370 / 8 | 85679 Repair Yourself | — | Thrall (C167212) | Any | Any | 741 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=85679) |
| 5370 / 9 | 59951 A Druid's Form | — | — | Any | Any | 741 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=59951) |
| 5370 / 10 | 59952 A Hunter's Trap | — | — | Any | Any | 741 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=59952) |
| 5370 / 11 | 59953 Hunting the Stalker | — | — | Any | Any | 741 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=59953) |
| 5370 / 12 | 59954 A Mage's Knowledge | — | — | Any | Any | 741 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=59954) |
| 5370 / 13 | 59955 The Best Way to Use Sheep | — | — | Any | Any | 741 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=59955) |
| 5370 / 14 | 59956 A Monk's Focus | — | — | Any | Any | 741 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=59956) |
| 5370 / 15 | 59957 One Last Spar | — | — | Any | Any | 741 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=59957) |
| 5370 / 16 | 59958 A Paladin's Service | — | — | Any | Any | 741 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=59958) |
| 5370 / 17 | 59961 A Priest's End | — | — | Any | Any | 741 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=59961) |
| 5370 / 18 | 59965 Resurrecting the Recruits | — | — | Any | Any | 741 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=59965) |
| 5370 / 19 | 59967 A Rogue's End | — | — | Any | Any | 741 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=59967) |
| 5370 / 20 | 59968 The Deadliest of Poisons | — | — | Any | Any | 741 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=59968) |
| 5370 / 21 | 59970 A Warlock's Bargain | — | Summoned Voidwalker (C167481) | Any | Any | 741 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=59970) |
| 5370 / 22 | 59971 A Warrior's End | — | — | Any | Any | 741 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=59971) |
| 5370 / 23 | 59972 Hjalmar's Final Execution | — | — | Any | Any | 741 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=59972) |
| 5370 / 24 | 59975 To Darkmaul Citadel | — | Thrall (C167596) | Any | Any | 956 (7) | — | 0 | [Quest record](https://www.wowhead.com/quest=59975) |
| 5370 / 25 | 59978 Right Beneath Their Eyes | — | Thrall (C167633) | Any | Any | 956 (7) | — | 0 | [Quest record](https://www.wowhead.com/quest=59978) |
| 5370 / 26 | 59979 Like Ogres to the Slaughter | — | Breka Grimaxe (C167632) | Any | Any | 956 (7) | — | 0 | [Quest record](https://www.wowhead.com/quest=59979) |
| 5370 / 27 | 59980 Catapult Destruction | — | Shuja Grimaxe (C167630) | Any | Any | 956 (7) | — | 0 | [Quest record](https://www.wowhead.com/quest=59980) |
| 5370 / 28 | 59981 Controlling their Stones | — | Warlord Mulgrin Thunderwalker (C167183) | Any | Any | 956 (7) | — | 0 | [Quest record](https://www.wowhead.com/quest=59981) |
| 5370 / 29 | 59984 Dungeon: Darkmaul Citadel | — | Thrall (C167675) | Any | Any | 956 (7) | — | 0 | [Quest record](https://www.wowhead.com/quest=59984) |
| 5370 / 30 | 59985 An End to Beginnings | — | Kalecgos (C244496) | Any | Any | 956 (7) | — | 0 | [Quest record](https://www.wowhead.com/quest=59985) |
| 5370 / 31 | 60162 The Art of Taming | — | — | Any | Any | 741 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=60162) |
| 5370 / 32 | 60174 The Divine's Shield | — | — | Any | Any | 741 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=60174) |
| 1071 / 1 | 55196 The Harpy Problem | — | — | Any | Any | 955 (6) | — | 0 | [Quest record](https://www.wowhead.com/quest=55196) |
| 1071 / 2 | 55763 The Rescue of Meredy Huntswell | — | — | Any | Any | 955 (6) | — | 0 | [Quest record](https://www.wowhead.com/quest=55763) |
| 1071 / 3 | 55764 Harpy Culling | — | — | Any | Any | 955 (6) | — | 0 | [Quest record](https://www.wowhead.com/quest=55764) |
| 1071 / 4 | 55881 Purge the Totems | — | — | Any | Any | 955 (6) | — | 0 | [Quest record](https://www.wowhead.com/quest=55881) |
| 1071 / 5 | 55882 Message to Base | — | — | Any | Any | 955 (6) | — | 0 | [Quest record](https://www.wowhead.com/quest=55882) |
| 1072 / 1 | 55194 Stocking Up on Supplies | Lady Jaina Proudmoore (C156807) | Lady Jaina Proudmoore (C156807) | Any | Any | 741 (1) | 55879 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=55194) |
| 1072 / 1 | 85678 Repair Yourself | — | — | Any | Any | 741 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=85678) |
| 1072 / 2 | 55965 Westward Bound | Bjorn Stouthands (C154300) | Bjorn Stouthands (C156891) | Any | Any | 955 (6) | 55194 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=55965) |
| 1072 / 3 | 55639 Who Lurks in the Pit | — | — | Any | Any | 955 (6) | — | 0 | [Quest record](https://www.wowhead.com/quest=55639) |
| 1083 / 1 | 56344 To Darkmaul Citadel | — | — | Any | Any | 956 (7) | — | 0 | [Quest record](https://www.wowhead.com/quest=56344) |
| 1083 / 2 | 55981 Right Beneath Their Eyes | — | — | Any | Any | 956 (7) | — | 0 | [Quest record](https://www.wowhead.com/quest=55981) |
| 1083 / 3 | 55988 Like Ogres to the Slaughter | — | — | Any | Any | 956 (7) | — | 0 | [Quest record](https://www.wowhead.com/quest=55988) |
| 1083 / 4 | 55989 Catapult Destruction | — | — | Any | Any | 956 (7) | — | 0 | [Quest record](https://www.wowhead.com/quest=55989) |
| 1083 / 5 | 55990 Controlling their Stones | — | — | Any | Any | 956 (7) | — | 0 | [Quest record](https://www.wowhead.com/quest=55990) |
| 1083 / 6 | 55992 Dungeon: Darkmaul Citadel | — | — | Any | Any | 956 (7) | — | 0 | [Quest record](https://www.wowhead.com/quest=55992) |
| 1083 / 7 | 55991 An End to Beginnings | — | — | Any | Any | 956 (7) | — | 0 | [Quest record](https://www.wowhead.com/quest=55991) |
| 926 / 1 | 56775 Warming Up | Lady Jaina Proudmoore (C156280) | Lady Jaina Proudmoore (C156280) | Any | Any | 957 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=56775) |
| 926 / 2 | 58209 Stand Your Ground | Private Cole (C160664) | Private Cole (C160664) | Any | Any | 957 (1) | 56775 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=58209) |
| 926 / 3 | 58208 Brace for Impact | Private Cole (C160664) | Lady Jaina Proudmoore (C156280) | Any | Any | 957 (1) | 58209 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=58208) |
| 926 / 4 | 55122 Murloc Mania | Lady Jaina Proudmoore (C156626) | Lady Jaina Proudmoore (C156626) | Any | Any | 957 (1) | 0 / 54951 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=55122) |
| 926 / 5 | 54951 Emergency First Aid | Lady Jaina Proudmoore (C156626) | Lady Jaina Proudmoore (C156626) | Any | Any | 957 (1) | 0 / 54952 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=54951) |
| 926 / 6 | 54952 Finding the Lost Expedition | Lady Jaina Proudmoore (C156626) | Alaria (C156607) | Any | Any | 957 (1) | 0 / 55174 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=54952) |
| 926 / 7 | 55174 Cooking Meat | Captain Garrick (C156651) | Alaria (C156607) | Any | Any | 957 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=55174) |
| 926 / 8 | 59254 Enhanced Combat Tactics | Captain Garrick (C156651) | Captain Garrick (C156651) | Any | Warrior, Paladin, Rogue, Priest, Shaman, Mage, Warlock, Druid | 957 (1) | 55174 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=59254) |
| 926 / 9 | 59339 Enhanced Combat Tactics | Captain Garrick (C156651) | Captain Garrick (C156651) | Any | Monk | 957 (1) | 55174 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=59339) |
| 926 / 10 | 55173 Northbound | Alaria (C175031) | Austin Huxworth (C154327) | Any | Any | 957 (1) | — | 3 | [Quest record](https://www.wowhead.com/quest=55173) |
| 926 / 11 | 59342 Taming the Wilds | Austin Huxworth (C154327) | Austin Huxworth (C154327) | Any | Hunter | 957 (1) | 55173 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=59342) |
| 926 / 12 | 55186 Down with the Quilboar | Austin Huxworth (C154327) | Lindie Springstock (C149899) | Any | Any | 957 (1) | — | 3 | [Quest record](https://www.wowhead.com/quest=55186) |
| 926 / 13 | 55184 Quilboar Shadow Magic | Austin Huxworth (C154327) | Austin Huxworth (C149915) | Any | Any | 957 (1) | — | 3 | [Quest record](https://www.wowhead.com/quest=55184) |
| 926 / 14 | 55193 The Scout-o-Matic 5000 | Lindie Springstock (C149899) | Lindie Springstock (C149899) | Any | Any | 957 (1) | — | 2 | [Quest record](https://www.wowhead.com/quest=55193) |
| 926 / 15 | 56034 Re-sizing the Situation | Lindie Springstock (C149899) | Lady Jaina Proudmoore (C156280) | Any | Any | 957 (1) | 55193 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=56034) |
| 926 / 16 | 55879 Ride of the Scientifically Enhanced Boar | Lady Jaina Proudmoore (C156280) | Wrathion (C156799) | Any | Any | 957 (1) | 56034 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=55879) |
| 926 / 17 | 55196 The Harpy Problem | — | — | Any | Any | 955 (6) | — | 0 | [Quest record](https://www.wowhead.com/quest=55196) |
| 926 / 18 | 55965 Westward Bound | Bjorn Stouthands (C154300) | Bjorn Stouthands (C156891) | Any | Any | 955 (6) | 55194 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=55965) |
| 926 / 19 | 58914 A Warrior's End | — | — | Any | Any | 741 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=58914) |
| 926 / 20 | 58917 A Rogue's End | — | — | Any | Any | 741 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=58917) |
| 926 / 21 | 55194 Stocking Up on Supplies | Lady Jaina Proudmoore (C156807) | Lady Jaina Proudmoore (C156807) | Any | Any | 741 (1) | 55879 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=55194) |
| 926 / 22 | 85678 Repair Yourself | — | — | Any | Any | 741 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=85678) |
| 926 / 23 | 56344 To Darkmaul Citadel | — | — | Any | Any | 956 (7) | — | 0 | [Quest record](https://www.wowhead.com/quest=56344) |
| 926 / 24 | 55981 Right Beneath Their Eyes | — | — | Any | Any | 956 (7) | — | 0 | [Quest record](https://www.wowhead.com/quest=55981) |
| 926 / 25 | 55988 Like Ogres to the Slaughter | — | — | Any | Any | 956 (7) | — | 0 | [Quest record](https://www.wowhead.com/quest=55988) |
| 926 / 26 | 55989 Catapult Destruction | — | — | Any | Any | 956 (7) | — | 0 | [Quest record](https://www.wowhead.com/quest=55989) |
| 926 / 27 | 55990 Controlling their Stones | — | — | Any | Any | 956 (7) | — | 0 | [Quest record](https://www.wowhead.com/quest=55990) |
| 926 / 28 | 55992 Dungeon: Darkmaul Citadel | — | — | Any | Any | 956 (7) | — | 0 | [Quest record](https://www.wowhead.com/quest=55992) |
| 926 / 29 | 55639 Who Lurks in the Pit | — | — | Any | Any | 955 (6) | — | 0 | [Quest record](https://www.wowhead.com/quest=55639) |
| 926 / 30 | 55763 The Rescue of Meredy Huntswell | — | — | Any | Any | 955 (6) | — | 0 | [Quest record](https://www.wowhead.com/quest=55763) |
| 926 / 31 | 55764 Harpy Culling | — | — | Any | Any | 955 (6) | — | 0 | [Quest record](https://www.wowhead.com/quest=55764) |
| 926 / 32 | 55881 Purge the Totems | — | — | Any | Any | 955 (6) | — | 0 | [Quest record](https://www.wowhead.com/quest=55881) |
| 926 / 33 | 55882 Message to Base | — | — | Any | Any | 955 (6) | — | 0 | [Quest record](https://www.wowhead.com/quest=55882) |
| 926 / 34 | 58915 Hjalmar's Final Execution | — | — | Any | Any | 741 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=58915) |
| 926 / 35 | 58923 A Paladin's Service | — | — | Any | Any | 741 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=58923) |
| 926 / 36 | 58933 The Deadliest of Poisons | — | — | Any | Any | 741 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=58933) |
| 926 / 37 | 58946 The Divine's Shield | — | — | Any | Any | 741 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=58946) |
| 926 / 38 | 58953 A Priest's End | — | — | Any | Any | 741 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=58953) |
| 926 / 39 | 58960 Resurrecting the Recruits | — | — | Any | Any | 741 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=58960) |
| 926 / 40 | 58962 A Warlock's Bargain | — | — | Any | Any | 741 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=58962) |
| 926 / 41 | 59002 A Shaman's Duty | — | — | Any | Any | 741 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=59002) |
| 926 / 42 | 59347 A Monk's Focus | — | — | Any | Any | 741 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=59347) |
| 926 / 43 | 59349 One Last Spar | — | — | Any | Any | 741 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=59349) |
| 926 / 44 | 59350 A Druid's Form | Ralia Dreamchaser (C156932) | Ralia Dreamchaser (C164907) | Any | Any | 741 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=59350) |
| 926 / 45 | 59352 A Mage's Knowledge | — | — | Any | Any | 741 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=59352) |
| 926 / 46 | 59354 The Best Way to Use Sheep | — | — | Any | Any | 741 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=59354) |
| 926 / 47 | 59355 A Hunter's Trap | — | — | Any | Any | 741 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=59355) |
| 926 / 48 | 59356 Hunting the Stalker | — | — | Any | Any | 741 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=59356) |
| 926 / 49 | 55991 An End to Beginnings | — | — | Any | Any | 956 (7) | — | 0 | [Quest record](https://www.wowhead.com/quest=55991) |
| 926 / 50 | 58908 Finding Your Way | — | — | Alliance | Any | 956 (7) | — | 0 | [Quest record](https://www.wowhead.com/quest=58908) |
| 926 / 51 | 87560 missing world template | — | — | — | — | — | — | 0 | [Quest record](https://www.wowhead.com/quest=87560) |
| 926 / 52 | 58909 License to Ride | — | — | Alliance | Any | 956 (7) | — | 0 | [Quest record](https://www.wowhead.com/quest=58909) |
| 926 / 53 | 58910 What's Your Specialty? | — | — | Alliance | Any | 956 (7) | — | 0 | [Quest record](https://www.wowhead.com/quest=58910) |
| 926 / 54 | 58911 Home Is Where the Hearth Is | — | — | Alliance | Any | 956 (7) | — | 0 | [Quest record](https://www.wowhead.com/quest=58911) |
| 926 / 55 | 59583 Welcome to Stormwind | — | — | Alliance | Any | 956 (7) | 0 / 0 / 0 / 0 / 58908 | 0 | [Quest record](https://www.wowhead.com/quest=59583) |
| 926 / 56 | 59586 What's Your Specialty? | — | — | Alliance | Any | 956 (7) | — | 0 | [Quest record](https://www.wowhead.com/quest=59586) |
| 926 / 57 | 59587 What's Your Specialty? | — | — | Alliance | Any | 956 (7) | — | 0 | [Quest record](https://www.wowhead.com/quest=59587) |
| 926 / 58 | 87547 What's Your Specialty? | — | — | Alliance | Any | 956 (7) | — | 0 | [Quest record](https://www.wowhead.com/quest=87547) |
| 926 / 59 | 59588 What's Your Specialty? | — | — | Alliance | Any | 956 (7) | — | 0 | [Quest record](https://www.wowhead.com/quest=59588) |
| 926 / 60 | 59589 What's Your Specialty? | — | — | Alliance | Any | 956 (7) | — | 0 | [Quest record](https://www.wowhead.com/quest=59589) |
| 926 / 61 | 59590 What's Your Specialty? | — | — | Alliance | Any | 956 (7) | — | 0 | [Quest record](https://www.wowhead.com/quest=59590) |
| 926 / 62 | 59591 What's Your Specialty? | — | — | Alliance | Any | 956 (7) | — | 0 | [Quest record](https://www.wowhead.com/quest=59591) |
| 926 / 63 | 59592 What's Your Specialty? | — | — | Alliance | Any | 956 (7) | — | 0 | [Quest record](https://www.wowhead.com/quest=59592) |
| 926 / 64 | 59593 What's Your Specialty? | — | — | Alliance | Any | 956 (7) | — | 0 | [Quest record](https://www.wowhead.com/quest=59593) |
| 926 / 65 | 59594 What's Your Specialty? | — | — | Alliance | Any | 956 (7) | — | 0 | [Quest record](https://www.wowhead.com/quest=59594) |
| 926 / 66 | 56839 Killclaw the Terrible | — | Hidden Treasure Chest (C155733) | Any | Any | 956 (7) | — | 0 | [Quest record](https://www.wowhead.com/quest=56839) |
| 926 / 67 | 54933 Freeing the Light | — | Lightspawn (C157114) | Any | Any | 955 (6) | — | 0 | [Quest record](https://www.wowhead.com/quest=54933) |
| 926 / 68 | 60168 The Art of Taming | — | — | Any | Any | 741 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=60168) |
| 926 / 69 | 87555 Home Is Where the Hearth Is | — | — | Alliance | Any | 956 (7) | — | 0 | [Quest record](https://www.wowhead.com/quest=87555) |
| 926 / 70 | 87562 Aiding the Dragon Isles | — | — | Alliance | Any | 956 (7) | — | 0 | [Quest record](https://www.wowhead.com/quest=87562) |
| 1107 / 1 | 59926 Warming Up | Thrall (C166573) | Thrall (C166573) | Horde | Any | 957 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=59926) |
| 1107 / 2 | 90840 What's Your Specialty? | — | Kalecgos (C244496) | Horde | Any | 956 (7) | — | 0 | [Quest record](https://www.wowhead.com/quest=90840) |
| 1107 / 3 | 59927 Stand Your Ground | Grunt Throg (C166583) | Grunt Throg (C166583) | Any | Any | 957 (1) | 59926 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=59927) |
| 1107 / 4 | 59928 Brace for Impact | Grunt Throg (C166583) | Thrall (C166827) | Any | Any | 957 (1) | 59927 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=59928) |
| 1107 / 5 | 59929 Murloc Mania | Thrall (C166782) | Thrall (C166782) | Any | Any | 957 (1) | 0 / 59930 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=59929) |
| 1107 / 6 | 59930 Emergency First Aid | Thrall (C166782) | Thrall (C166782) | Any | Any | 957 (1) | 0 / 59931 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=59930) |
| 1107 / 7 | 59931 Finding the Lost Expedition | Thrall (C166782) | Won'sa (C166854), Warlord Breka Grimaxe (C166906) | Any | Any | 957 (1) | 0 / 59932 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=59931) |
| 1107 / 8 | 59932 Cooking Meat | Warlord Breka Grimaxe (C166906) | Won'sa (C166854) | Any | Any | 957 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=59932) |
| 1107 / 9 | 59933 Enhanced Combat Tactics | Warlord Breka Grimaxe (C166906) | Warlord Breka Grimaxe (C166906) | Any | Warrior, Paladin, Rogue, Priest, Shaman, Mage, Warlock, Druid | 957 (1) | 59932 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=59933) |
| 1107 / 10 | 59934 Enhanced Combat Tactics | Warlord Breka Grimaxe (C166906) | Warlord Breka Grimaxe (C166906) | Any | Monk | 957 (1) | 59932 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=59934) |
| 1107 / 11 | 59935 Northbound | Won'sa (C175030) | Mithdran Dawntracker (C166996) | Any | Any | 957 (1) | — | 3 | [Quest record](https://www.wowhead.com/quest=59935) |
| 1107 / 12 | 59937 Taming the Wilds | Mithdran Dawntracker (C166996) | Mithdran Dawntracker (C166996) | Horde | Hunter | 957 (1) | 59935 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=59937) |
| 1107 / 13 | 59938 Down with the Quilboar | Mithdran Dawntracker (C166996) | Cork Fizzlepop (C167019) | Any | Any | 957 (1) | — | 3 | [Quest record](https://www.wowhead.com/quest=59938) |
| 1107 / 14 | 59939 Forbidden Quilboar Shadow Magic | Mithdran Dawntracker (C166996) | Mithdran Dawntracker (C167020) | Any | Any | 957 (1) | — | 3 | [Quest record](https://www.wowhead.com/quest=59939) |
| 1107 / 15 | 59940 The Choppy Booster Mk. 5 | Cork Fizzlepop (C167019) | Cork Fizzlepop (C167019) | Any | Any | 957 (1) | — | 2 | [Quest record](https://www.wowhead.com/quest=59940) |
| 1107 / 16 | 59941 Re-sizing the Situation | Cork Fizzlepop (C167019) | Thrall (C167021) | Any | Any | 957 (1) | 59940 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=59941) |
| 1107 / 17 | 59942 The Re-Deather | Cork Fizzlepop (C167019) | Wrathion (C167126), Wrathion (C167128) | Any | Any | 957 (1) | 59941 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=59942) |
| 1107 / 18 | 59943 The Harpy Problem | — | Bo (C167291) | Any | Any | 955 (6) | — | 0 | [Quest record](https://www.wowhead.com/quest=59943) |
| 1107 / 19 | 59944 The Rescue of Herbert Gloomburst | — | Herbert Gloomburst (C167182) | Any | Any | 955 (6) | — | 0 | [Quest record](https://www.wowhead.com/quest=59944) |
| 1107 / 20 | 59945 Harpy Culling | — | Bo (C167291) | Any | Any | 955 (6) | — | 0 | [Quest record](https://www.wowhead.com/quest=59945) |
| 1107 / 21 | 59946 Purge the Totems | — | Bo (C167291) | Any | Any | 955 (6) | — | 0 | [Quest record](https://www.wowhead.com/quest=59946) |
| 1107 / 22 | 59947 Message to Base | — | Thrall (C167212) | Any | Any | 955 (6) | — | 0 | [Quest record](https://www.wowhead.com/quest=59947) |
| 1107 / 23 | 59948 Westward Bound | Lana Jordan (C167221) | Lana Jordan (C167225) | Any | Any | 955 (6) | 59950 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=59948) |
| 1107 / 24 | 59949 Who Lurks in the Pit | — | Thrall (C167212) | Any | Any | 955 (6) | — | 0 | [Quest record](https://www.wowhead.com/quest=59949) |
| 1107 / 25 | 59950 Stocking Up on Supplies | Thrall (C167212) | Thrall (C167212) | Any | Any | 741 (1) | 59942 / 0 / 0 / 0 / 0 | 0 | [Quest record](https://www.wowhead.com/quest=59950) |
| 1107 / 26 | 85679 Repair Yourself | — | Thrall (C167212) | Any | Any | 741 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=85679) |
| 1107 / 27 | 59951 A Druid's Form | — | — | Any | Any | 741 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=59951) |
| 1107 / 28 | 59952 A Hunter's Trap | — | — | Any | Any | 741 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=59952) |
| 1107 / 29 | 59953 Hunting the Stalker | — | — | Any | Any | 741 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=59953) |
| 1107 / 30 | 59954 A Mage's Knowledge | — | — | Any | Any | 741 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=59954) |
| 1107 / 31 | 59955 The Best Way to Use Sheep | — | — | Any | Any | 741 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=59955) |
| 1107 / 32 | 59956 A Monk's Focus | — | — | Any | Any | 741 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=59956) |
| 1107 / 33 | 59957 One Last Spar | — | — | Any | Any | 741 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=59957) |
| 1107 / 34 | 59958 A Paladin's Service | — | — | Any | Any | 741 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=59958) |
| 1107 / 35 | 59961 A Priest's End | — | — | Any | Any | 741 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=59961) |
| 1107 / 36 | 59965 Resurrecting the Recruits | — | — | Any | Any | 741 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=59965) |
| 1107 / 37 | 59967 A Rogue's End | — | — | Any | Any | 741 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=59967) |
| 1107 / 38 | 59968 The Deadliest of Poisons | — | — | Any | Any | 741 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=59968) |
| 1107 / 39 | 59002 A Shaman's Duty | — | — | Any | Any | 741 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=59002) |
| 1107 / 40 | 59970 A Warlock's Bargain | — | Summoned Voidwalker (C167481) | Any | Any | 741 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=59970) |
| 1107 / 41 | 59971 A Warrior's End | — | — | Any | Any | 741 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=59971) |
| 1107 / 42 | 59972 Hjalmar's Final Execution | — | — | Any | Any | 741 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=59972) |
| 1107 / 43 | 59975 To Darkmaul Citadel | — | Thrall (C167596) | Any | Any | 956 (7) | — | 0 | [Quest record](https://www.wowhead.com/quest=59975) |
| 1107 / 44 | 59978 Right Beneath Their Eyes | — | Thrall (C167633) | Any | Any | 956 (7) | — | 0 | [Quest record](https://www.wowhead.com/quest=59978) |
| 1107 / 45 | 59979 Like Ogres to the Slaughter | — | Breka Grimaxe (C167632) | Any | Any | 956 (7) | — | 0 | [Quest record](https://www.wowhead.com/quest=59979) |
| 1107 / 46 | 59980 Catapult Destruction | — | Shuja Grimaxe (C167630) | Any | Any | 956 (7) | — | 0 | [Quest record](https://www.wowhead.com/quest=59980) |
| 1107 / 47 | 59981 Controlling their Stones | — | Warlord Mulgrin Thunderwalker (C167183) | Any | Any | 956 (7) | — | 0 | [Quest record](https://www.wowhead.com/quest=59981) |
| 1107 / 48 | 59984 Dungeon: Darkmaul Citadel | — | Thrall (C167675) | Any | Any | 956 (7) | — | 0 | [Quest record](https://www.wowhead.com/quest=59984) |
| 1107 / 49 | 59985 An End to Beginnings | — | Kalecgos (C244496) | Any | Any | 956 (7) | — | 0 | [Quest record](https://www.wowhead.com/quest=59985) |
| 1107 / 50 | 90840 What's Your Specialty? | — | Kalecgos (C244496) | Horde | Any | 956 (7) | — | 0 | [Quest record](https://www.wowhead.com/quest=90840) |
| 1107 / 51 | 90842 Home Is Where the Hearth Is | — | Kalecgos (C244496) | Horde | Any | 956 (7) | — | 0 | [Quest record](https://www.wowhead.com/quest=90842) |
| 1107 / 52 | 90843 Aiding the Dragon Isles | — | Naleidea Rivergleam (C184841) | Horde | Any | 956 (7) | — | 0 | [Quest record](https://www.wowhead.com/quest=90843) |
| 1107 / 53 | 60162 The Art of Taming | — | — | Any | Any | 741 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=60162) |
| 1107 / 54 | 60174 The Divine's Shield | — | — | Any | Any | 741 (1) | — | 0 | [Quest record](https://www.wowhead.com/quest=60174) |
| 1107 / 55 | 60343 Welcome to Orgrimmar | — | — | Horde | Any | 956 (7) | 0 / 0 / 0 / 0 / 60344 | 0 | [Quest record](https://www.wowhead.com/quest=60343) |
| 1107 / 56 | 60344 Finding Your Way | — | — | Horde | Any | 956 (7) | — | 0 | [Quest record](https://www.wowhead.com/quest=60344) |
| 1107 / 57 | 60345 License to Ride | — | — | Horde | Any | 956 (7) | — | 0 | [Quest record](https://www.wowhead.com/quest=60345) |
| 1107 / 58 | 60346 What's Your Specialty? | — | — | Horde | Any | 956 (7) | — | 0 | [Quest record](https://www.wowhead.com/quest=60346) |
| 1107 / 59 | 60347 What's Your Specialty? | — | — | Horde | Any | 956 (7) | — | 0 | [Quest record](https://www.wowhead.com/quest=60347) |
| 1107 / 60 | 60348 What's Your Specialty? | — | — | Horde | Any | 956 (7) | — | 0 | [Quest record](https://www.wowhead.com/quest=60348) |
| 1107 / 61 | 60349 What's Your Specialty? | — | — | Horde | Any | 956 (7) | — | 0 | [Quest record](https://www.wowhead.com/quest=60349) |
| 1107 / 62 | 60350 What's Your Specialty? | — | — | Horde | Any | 956 (7) | — | 0 | [Quest record](https://www.wowhead.com/quest=60350) |
| 1107 / 63 | 60351 What's Your Specialty? | — | — | Horde | Any | 956 (7) | — | 0 | [Quest record](https://www.wowhead.com/quest=60351) |
| 1107 / 64 | 60352 What's Your Specialty? | — | — | Horde | Any | 956 (7) | — | 0 | [Quest record](https://www.wowhead.com/quest=60352) |
| 1107 / 65 | 60353 What's Your Specialty? | — | — | Horde | Any | 956 (7) | — | 0 | [Quest record](https://www.wowhead.com/quest=60353) |
| 1107 / 66 | 60355 What's Your Specialty? | — | — | Horde | Any | 956 (7) | — | 0 | [Quest record](https://www.wowhead.com/quest=60355) |
| 1107 / 67 | 60357 What's Your Specialty? | — | — | Horde | Any | 956 (7) | — | 0 | [Quest record](https://www.wowhead.com/quest=60357) |
| 1107 / 68 | 60359 Home Is Where the Hearth Is | — | — | Horde | Any | 956 (7) | — | 0 | [Quest record](https://www.wowhead.com/quest=60359) |
| 5459 / 1 | 90840 What's Your Specialty? | — | Kalecgos (C244496) | Horde | Any | 956 (7) | — | 0 | [Quest record](https://www.wowhead.com/quest=90840) |
| 5459 / 2 | 90842 Home Is Where the Hearth Is | — | Kalecgos (C244496) | Horde | Any | 956 (7) | — | 0 | [Quest record](https://www.wowhead.com/quest=90842) |
| 5459 / 3 | 90843 Aiding the Dragon Isles | — | Naleidea Rivergleam (C184841) | Horde | Any | 956 (7) | — | 0 | [Quest record](https://www.wowhead.com/quest=90843) |

