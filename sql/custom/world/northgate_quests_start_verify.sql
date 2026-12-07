-- Read-only. Run against world before applying the patch and again afterwards.
-- Send the result sets with the character's race, class, level, area and quest
-- IDs shown on the map. A cropped screenshot with the map pin tooltips is useful.

-- Check the actual start coordinates and NPE routing of each playable combination.
SELECT `race`, `class`, `map`, `position_x`, `position_y`, `position_z`,
       `npe_map`, `npe_position_x`, `npe_position_y`, `npe_position_z`, `npe_transport_guid`
FROM `playercreateinfo`
ORDER BY `race`, `class`;

-- Validate the corrected parent quest, offer and turn-in, including effective
-- spawn flags. By design, the two Exile follow-ups have different faction masks.
WITH expected AS (
    SELECT 55639 AS quest, 55965 AS parent, 156803 AS starter, 156807 AS ender, 2175 AS map, 13816 AS starter_phase, 13835 AS ender_phase
    UNION ALL SELECT 59949, 59948, 167225, 167212, 2175, 15337, 15485
    UNION ALL SELECT 55196, 55194, 156833, 156859, 2175, 13809, 13811
    UNION ALL SELECT 55764, 55196, 156860, 156860, 2175, 13811, 13811
    UNION ALL SELECT 55881, 55196, 156859, 156859, 2175, 13811, 13811
    UNION ALL SELECT 55882, NULL, 156859, 156807, 2175, 13811, 13835
    UNION ALL SELECT 59943, 59950, 167219, 167291, 2175, 15353, 15354
    UNION ALL SELECT 59944, 59943, 167290, 167182, 2175, 15354, NULL
    UNION ALL SELECT 59945, 59943, 167291, 167291, 2175, 15354, 15354
    UNION ALL SELECT 59946, 59943, 167291, 167291, 2175, 15354, 15354
    UNION ALL SELECT 59947, NULL, 167290, 167212, 2175, 15354, 15485
    UNION ALL SELECT 31135, 27674, 42396, 63238, 0, NULL, NULL
    UNION ALL SELECT 31137, 31135, 63238, 42317, 0, NULL, NULL
    UNION ALL SELECT 41217, 27674, 42396, 103614, 0, NULL, NULL
    UNION ALL SELECT 41218, 41217, 103614, 42317, 0, NULL, NULL
    UNION ALL SELECT 38766, 39050, 93759, 93127, 1481, 5095, 5160
    UNION ALL SELECT 37444, 10302, 16535, 16535, 530, NULL, NULL
    UNION ALL SELECT 37445, 10302, 17071, 17071, 530, NULL, NULL
    UNION ALL SELECT 79200, 0, 221839, 224782, 2739, 23759, 23761
    UNION ALL SELECT 90958, 90957, 245102, 245102, 2694, NULL, NULL
)
SELECT x.quest, q.`LogTitle`, x.parent AS expected_parent_id, parent.`LogTitle` AS expected_parent,
       a.`PrevQuestID`, a.`NextQuestID`, a.`ExclusiveGroup`, a.`BreadcrumbForQuestId`,
       q.`RewardNextQuest`, q.`ContentTuningID`, a.`MaxLevel`, q.`AllowableRaces`, a.`AllowableClasses`,
       x.starter, starter.`name` AS starter_name, s.`quest` IS NOT NULL AS has_starter,
       cs.`guid` AS starter_guid, cs.`PhaseId` AS starter_phase, cs.`PhaseGroup` AS starter_phase_group,
       COALESCE(cs.`npcflag`, starter.`npcflag`) AS starter_flags,
       x.ender, ender.`name` AS ender_name, e.`quest` IS NOT NULL AS has_ender,
       ce.`guid` AS ender_guid, ce.`PhaseId` AS ender_phase, ce.`PhaseGroup` AS ender_phase_group,
       COALESCE(ce.`npcflag`, ender.`npcflag`) AS ender_flags
FROM expected x
LEFT JOIN `quest_template` q ON q.`ID` = x.quest
LEFT JOIN `quest_template` parent ON parent.`ID` = x.parent
LEFT JOIN `quest_template_addon` a ON a.`ID` = x.quest
LEFT JOIN `creature_template` starter ON starter.`entry` = x.starter
LEFT JOIN `creature_template` ender ON ender.`entry` = x.ender
LEFT JOIN `creature_queststarter` s ON s.`id` = x.starter AND s.`quest` = x.quest
LEFT JOIN `creature_questender` e ON e.`id` = x.ender AND e.`quest` = x.quest
LEFT JOIN `creature` cs ON cs.`id` = x.starter AND cs.`map` = x.map
    AND (x.starter_phase IS NULL OR cs.`PhaseId` = x.starter_phase)
LEFT JOIN `creature` ce ON ce.`id` = x.ender AND ce.`map` = x.map
    AND (x.ender_phase IS NULL OR ce.`PhaseId` = x.ender_phase)
ORDER BY x.quest, cs.`guid`, ce.`guid`;

-- Multi-quest requirements are stored on the incoming quests.
SELECT a.`NextQuestID`, target.`LogTitle`, a.`ID` AS prerequisite, q.`LogTitle`,
       a.`PrevQuestID`, a.`ExclusiveGroup`, a.`AllowableClasses`, q.`AllowableRaces`
FROM `quest_template_addon` a
JOIN `quest_template` q ON q.`ID` = a.`ID`
JOIN `quest_template` target ON target.`ID` = a.`NextQuestID`
WHERE a.`NextQuestID` IN (9309, 9312, 38813, 55882, 59947, 64866, 79202)
ORDER BY a.`NextQuestID`, a.`ExclusiveGroup`, a.`ID`;

-- Sources and rules for the two reported starts, including quest availability,
-- disables, quests offered via objects and item/auto-push fields.
SELECT q.`ID`, q.`LogTitle`, q.`QuestSortID`, q.`ContentTuningID`,
       q.`AllowableRaces`, a.`AllowableClasses`, a.`MaxLevel`, a.`PrevQuestID`,
       a.`NextQuestID`, a.`ExclusiveGroup`, a.`BreadcrumbForQuestId`, q.`RewardNextQuest`,
       q.`StartItem`, q.`Flags`, q.`FlagsEx`, q.`FlagsEx2`,
       a.`SourceSpellID`, a.`SpecialFlags`, a.`ScriptName`,
       d.`comment` AS disabled_reason,
       (SELECT GROUP_CONCAT(r.`id` ORDER BY r.`id`) FROM `creature_queststarter` r WHERE r.`quest` = q.`ID`) AS npc_starts,
       (SELECT GROUP_CONCAT(r.`id` ORDER BY r.`id`) FROM `creature_questender` r WHERE r.`quest` = q.`ID`) AS npc_ends,
       (SELECT GROUP_CONCAT(r.`id` ORDER BY r.`id`) FROM `gameobject_queststarter` r WHERE r.`quest` = q.`ID`) AS go_starts,
       (SELECT GROUP_CONCAT(r.`id` ORDER BY r.`id`) FROM `gameobject_questender` r WHERE r.`quest` = q.`ID`) AS go_ends
FROM `quest_template` q
LEFT JOIN `quest_template_addon` a ON a.`ID` = q.`ID`
LEFT JOIN `disables` d ON d.`sourceType` = 1 AND d.`entry` = q.`ID`
WHERE q.`QuestSortID` IN (12, 6170, 10424, 6456, 6457, -640)
   OR q.`ID` BETWEEN 90957 AND 90961
   OR q.`ID` IN (64863, 64864, 64865, 64866, 64871, 84423, 84424, 85026)
   OR q.`ID` IN (38765, 38766, 38813, 58877, 58902, 58903, 58956, 58989)
ORDER BY q.`QuestSortID`, q.`ID`;

SELECT co.*
FROM `conditions` co
LEFT JOIN `quest_template` q ON q.`ID` = co.`SourceEntry`
WHERE (co.`SourceTypeOrReferenceId` = 19 AND
       (q.`QuestSortID` IN (12, 6170, 10424, 6457, -640) OR q.`ID` BETWEEN 90957 AND 90961))
   OR (co.`SourceTypeOrReferenceId` = 26 AND co.`SourceGroup` IN
       (13785, 13795, 13809, 13811, 13816, 13831, 13832, 13833, 13835, 15337, 15338, 15354, 15485, 23759, 23761))
ORDER BY co.`SourceTypeOrReferenceId`, co.`SourceGroup`, co.`SourceEntry`, co.`ElseGroup`;

SELECT *
FROM `phase_area`
WHERE `AreaId` IN (9, 12, 24, 59, 6170, 87, 10424, 10527, 10529, 10588, 15355, 15380)
   OR `PhaseId` IN (23759, 23761)
ORDER BY `AreaId`, `PhaseId`;

-- Pit completion requires five faction-appropriate cocoons, Hrun, and the
-- druid escape. Include temporary-summon wiring in the results.
SELECT o.`QuestID`, o.`ID`, o.`Type`, o.`ObjectID`, o.`Amount`, o.`Description`,
       ct.`name` AS creature_name, ct.`AIName`, ct.`ScriptName` AS creature_script,
       gt.`name` AS gameobject_name, gt.`type`, gt.`Data1`, gt.`Data10`,
       gt.`AIName` AS gameobject_ai, gt.`ScriptName` AS gameobject_script,
       (SELECT COUNT(*) FROM `creature` c WHERE c.`id` = ct.`entry` AND c.`map` = 2175) AS creature_spawns,
       (SELECT COUNT(*) FROM `gameobject` g WHERE g.`id` = gt.`entry` AND g.`map` = 2175) AS object_spawns
FROM `quest_objectives` o
LEFT JOIN `creature_template` ct ON o.`Type` = 0 AND ct.`entry` = o.`ObjectID`
LEFT JOIN `gameobject_template` gt ON o.`Type` = 2 AND gt.`entry` = o.`ObjectID`
WHERE o.`QuestID` IN (55639, 59949)
ORDER BY o.`QuestID`, o.`Order`;

SELECT * FROM `npc_spellclick_spells` WHERE `npc_entry` IN (156929, 167254);
SELECT * FROM `spell_target_position` WHERE `ID` = 312548;
SELECT * FROM `spell_script_names` WHERE ABS(`spell_id`) IN (312548, 313324, 325524, 316983, 316999, 317000);
SELECT *
FROM `conditions`
WHERE `SourceTypeOrReferenceId` = 18 AND `SourceGroup` IN (156929, 167254)
ORDER BY `SourceGroup`, `SourceEntry`, `ElseGroup`, `ConditionValue1`;

-- Check the source spawns, fallback GUIDs and existing variants.
SELECT `guid`, `id`, `map`, `areaId`, `PhaseId`, `PhaseGroup`, `phaseUseFlags`, `StringId`,
       `position_x`, `position_y`, `position_z`, `ScriptName`
FROM `gameobject`
WHERE (`id` IN (339568, 350796) AND `map` = 2175) OR `guid` BETWEEN 95021750 AND 95021754
ORDER BY `guid`;

SELECT t.`SpawnTrackingId`, t.`MapId`, t.`PhaseId`, o.`QuestObjectiveId`,
       s.`SpawnId`, s.`QuestObjectiveIds`, v.`State`, v.`Visible`
FROM `spawn_tracking_template` t
LEFT JOIN `spawn_tracking_quest_objective` o USING (`SpawnTrackingId`)
LEFT JOIN `spawn_tracking` s USING (`SpawnTrackingId`)
LEFT JOIN `spawn_tracking_state` v ON v.`SpawnType` = s.`SpawnType` AND v.`SpawnId` = s.`SpawnId`
WHERE t.`SpawnTrackingId` BETWEEN 95021750 AND 95021754
   OR (s.`SpawnType` = 1 AND s.`SpawnId` BETWEEN 8000022 AND 8000026)
ORDER BY t.`SpawnTrackingId`, v.`State`;

SELECT `guid`, `id`, `map`, `areaId`, `PhaseId`, `PhaseGroup`, `npcflag`, `StringId`,
       `position_x`, `position_y`, `position_z`, `ScriptName`
FROM `creature`
WHERE (`id` IN (156900, 156929, 167254) AND `map` = 2175) OR `guid` BETWEEN 95021756 AND 95021758
ORDER BY `guid`;

SELECT * FROM `smart_scripts`
WHERE `entryOrGuid` IN (156900, 156929, 167254, 339568, 350796, -1051406)
ORDER BY `source_type`, `entryOrGuid`, `id`;

-- Compare explicit map offers, the questline mapping, and objective POI.
-- 37 is Elwynn, 425 is Northshire and 1409 is Exile's Reach in 70077.
SELECT m.*, q.`LogTitle`,
       EXISTS (SELECT 1 FROM `creature_queststarter` s WHERE s.`quest` = m.`QuestId`) AS npc_start,
       EXISTS (SELECT 1 FROM `gameobject_queststarter` s WHERE s.`quest` = m.`QuestId`) AS object_start
FROM `ui_map_quest` m
LEFT JOIN `quest_template` q ON q.`ID` = m.`QuestId`
WHERE m.`UiMapId` IN (37, 425, 1409)
ORDER BY m.`UiMapId`, m.`QuestId`;

SELECT * FROM `ui_map_quest_line`
WHERE `UiMapId` IN (37, 425, 1409)
ORDER BY `UiMapId`, `QuestLineId`;

SELECT p.`UiMapID`, p.`QuestID`, q.`LogTitle`, p.`BlobIndex`, p.`ObjectiveIndex`,
       p.`QuestObjectiveID`, p.`PlayerConditionID`, p.`NavigationPlayerConditionID`,
       p.`SpawnTrackingID`, p.`Flags`, st.`SpawnType`, st.`SpawnId`
FROM `quest_poi` p
LEFT JOIN `quest_template` q ON q.`ID` = p.`QuestID`
LEFT JOIN `spawn_tracking` st ON st.`SpawnTrackingId` = p.`SpawnTrackingID`
WHERE p.`UiMapID` IN (37, 425, 1409)
  AND (p.`ObjectiveIndex` IN (-1, 32) OR q.`ID` IS NULL OR p.`QuestID` IN (55965, 55639, 59948, 59949))
ORDER BY p.`UiMapID`, p.`QuestID`, p.`BlobIndex`;

-- NPCs with the questgiver bit set but no usable relation are candidates for
-- inspection. Scripted givers and phase clones can legitimately appear here.
SELECT c.`guid`, c.`id`, t.`name`, t.`AIName`, t.`ScriptName`, c.`map`,
       c.`zoneId`, c.`areaId`, c.`PhaseId`, c.`PhaseGroup`,
       COALESCE(c.`npcflag`, t.`npcflag`) AS npc_flags
FROM `creature` c
JOIN `creature_template` t ON t.`entry` = c.`id`
WHERE (c.`map` = 2175 OR (c.`map` = 0 AND (c.`zoneId` = 12 OR c.`areaId` IN (9, 12, 24, 59, 87, 6170))))
  AND (COALESCE(c.`npcflag`, t.`npcflag`) & 2) <> 0
  AND NOT EXISTS (SELECT 1 FROM `creature_queststarter` s JOIN `quest_template` q ON q.`ID` = s.`quest` WHERE s.`id` = c.`id`)
  AND NOT EXISTS (SELECT 1 FROM `creature_questender` e JOIN `quest_template` q ON q.`ID` = e.`quest` WHERE e.`id` = c.`id`)
ORDER BY c.`map`, c.`areaId`, c.`id`, c.`guid`;

-- Check specific phased cast members and capital arrivals with missing
-- endpoints in the export. Templates here can have multiple phase variants.
SELECT t.`entry`, t.`name`, t.`npcflag`, t.`AIName`, t.`ScriptName`,
       c.`guid`, c.`map`, c.`areaId`, c.`PhaseId`, c.`PhaseGroup`, c.`StringId`,
       c.`position_x`, c.`position_y`, c.`position_z`,
       (SELECT GROUP_CONCAT(r.`quest` ORDER BY r.`quest`) FROM `creature_queststarter` r WHERE r.`id` = t.`entry`) AS starts,
       (SELECT GROUP_CONCAT(r.`quest` ORDER BY r.`quest`) FROM `creature_questender` r WHERE r.`id` = t.`entry`) AS ends
FROM `creature_template` t
LEFT JOIN `creature` c ON c.`id` = t.`entry`
WHERE t.`entry` IN (93826, 131326, 133362, 133407, 146335, 156833, 156859, 156860, 160452,
                    167032, 167182, 167219, 167290, 167291, 167596,
                    181056, 181494, 181594, 182069, 182168, 184269, 187223,
                    221839, 221841, 224782, 224783, 229075,
                    245090, 245096, 245097, 245102)
   OR (t.`name` IN ('Mayla Highmountain', 'First Arcanist Thalyssra', 'Queen Talanji',
                    'Overlord Geya''rah', 'Nilsa', 'Orweyna', 'Speaker Kuldas', 'Adhelda')
       AND c.`guid` IS NOT NULL)
ORDER BY t.`entry`, c.`map`, c.`guid`;

-- Check available objective bindings for the still-unverified scenes and
-- portals. Include rows with no world template or spawn in the result.
WITH expected AS (
    SELECT 55763 AS quest UNION ALL SELECT 59944 UNION ALL SELECT 56344 UNION ALL SELECT 59975
    UNION ALL SELECT 49773 UNION ALL SELECT 49933 UNION ALL SELECT 51485 UNION ALL SELECT 55137
    UNION ALL SELECT 58122 UNION ALL SELECT 50319 UNION ALL SELECT 50303 UNION ALL SELECT 53502
    UNION ALL SELECT 55138 UNION ALL SELECT 58124 UNION ALL SELECT 58956 UNION ALL SELECT 95215
    UNION ALL SELECT 64863 UNION ALL SELECT 64865 UNION ALL SELECT 64866 UNION ALL SELECT 64871
    UNION ALL SELECT 84423 UNION ALL SELECT 84424 UNION ALL SELECT 85026
    UNION ALL SELECT 90959 UNION ALL SELECT 90960 UNION ALL SELECT 90961
)
SELECT x.quest, q.`LogTitle`, a.`ScriptName`, o.`ID` AS objective_id,
       o.`Type`, o.`ObjectID`, o.`Description`, s.`SpawnTrackingId`, s.`SpawnType`, s.`SpawnId`
FROM expected x
LEFT JOIN `quest_template` q ON q.`ID` = x.quest
LEFT JOIN `quest_template_addon` a ON a.`ID` = x.quest
LEFT JOIN `quest_objectives` o ON o.`QuestID` = x.quest
LEFT JOIN `spawn_tracking_quest_objective` st ON st.`QuestObjectiveId` = o.`ID`
LEFT JOIN `spawn_tracking` s ON s.`SpawnTrackingId` = st.`SpawnTrackingId`
ORDER BY x.quest, o.`Order`, s.`SpawnId`;
