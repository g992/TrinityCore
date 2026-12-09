-- TrinityCore world, 12.1.5. Run northgate_quests_start_verify.sql first.
-- Source: the NAS world dump and the retail quest/NPC records in the audit.
START TRANSACTION;

-- Exile's Reach: Alaria and Lana at Hrun's Burrow offer the faction follow-ups
-- after Westward Bound. The camp turn-ins are Jaina and Thrall.
-- Leave Westward Bound's own quest script and its pit phases in place.
INSERT INTO `creature_queststarter` (`id`, `quest`) VALUES
(156803, 55639),
(167225, 59949),
-- The parallel harpy branch starts in camp and fans out at the roost.
(156833, 55196), (156859, 55763), (156860, 55764), (156859, 55881),
(167219, 59943), (167290, 59944), (167291, 59945), (167291, 59946),
(156859, 55882), (167290, 59947),
-- New Tinkertown: Nevin at the surface and the respective class trainers.
(42396, 31135), (63238, 31137),
(42396, 41217), (103614, 41218),
-- The Ammen Vale variants converge before the Blood Elf Spy and Emitter steps.
(16535, 37444), (17071, 37445),
-- Both members of the Shivarra branch are required for Orders for Your Captains.
(93759, 38766),
-- Stormwind Chromie offers the non-Evoker Dracthyr introduction's last quest.
(167032, 85026),
-- Horde allied-race embassy handoffs use the same ambassador.
(133407, 50319), (133407, 50303), (133407, 53502),
(133407, 55138), (133407, 58124), (133407, 81889)
ON DUPLICATE KEY UPDATE `quest` = `creature_queststarter`.`quest`;

INSERT INTO `creature_questender` (`id`, `quest`) VALUES
(156807, 55639),
(167212, 59949),
(156859, 55196), (156860, 55764), (156859, 55881),
(156807, 55882),
(167032, 84424), (167032, 85026),
-- The phased Dawn in the Awakening Machine replaces the original on accept.
(224782, 79200),
(245102, 90958),
(133407, 49773), (133407, 49933), (133407, 51485),
(133407, 55137), (133407, 58122), (133407, 81888),
(133362, 81886), (133362, 90961), (133407, 90961)
ON DUPLICATE KEY UPDATE `quest` = `creature_questender`.`quest`;

INSERT INTO `quest_template_addon` (`ID`, `PrevQuestID`) VALUES
(55639, 55965),
(59949, 59948),
(55196, 55194), (55763, 55196), (55764, 55196), (55881, 55196),
(59943, 59950), (59944, 59943), (59945, 59943), (59946, 59943),
(50319, 49773), (50303, 49933), (53502, 51485),
(55138, 55137), (58124, 58122),
(79203, 79202), (79204, 79203),
(81886, 79204), (81887, 81886), (81888, 79204), (81889, 81888),
(84424, 84423), (85026, 84424),
(90959, 90958),
(90960, 90959),
(90961, 90960) AS expected
ON DUPLICATE KEY UPDATE `PrevQuestID` = expected.`PrevQuestID`;

-- All three roost quests must be rewarded before Message to Base.
INSERT INTO `quest_template_addon` (`ID`, `NextQuestID`, `ExclusiveGroup`) VALUES
(55763, 55882, -55882), (55764, 55882, -55882), (55881, 55882, -55882),
(59944, 59947, -59947), (59945, 59947, -59947), (59946, 59947, -59947) AS expected
ON DUPLICATE KEY UPDATE `NextQuestID` = expected.`NextQuestID`,
    `ExclusiveGroup` = expected.`ExclusiveGroup`;

-- The Missing Scout accepts either racial version of Inoculation. The
-- Emitter requires Blood Elf Spy and either version of Spare Parts.
INSERT INTO `quest_template_addon` (`ID`, `PrevQuestID`, `NextQuestID`, `ExclusiveGroup`) VALUES
(9303, 10302, 9309, 0), (37444, 10302, 9309, 0), (9309, 0, 0, 0),
(9305, 10302, 9312, 9305), (37445, 10302, 9312, 9305),
(9311, 10303, 0, 0), (9312, 9311, 0, 0) AS expected
ON DUPLICATE KEY UPDATE `PrevQuestID` = expected.`PrevQuestID`,
    `NextQuestID` = expected.`NextQuestID`, `ExclusiveGroup` = expected.`ExclusiveGroup`;

UPDATE `quest_template` SET `AllowableRaces` = 1 << 10 WHERE `ID` = 9303;
UPDATE `quest_template` SET `AllowableRaces` = 6130900294268439629 & ~(1 << 10) WHERE `ID` = 37444;

-- Exile's Reach classes. The class lessons are parallel to the main quest;
-- only same-class lesson sequences impose a prerequisite.
INSERT INTO `quest_template_addon` (`ID`, `AllowableClasses`) VALUES
(58914, 1), (58915, 1), (59971, 1), (59972, 1),        -- Warrior
(58923, 2), (58946, 2), (59958, 2), (60174, 2),        -- Paladin
(59355, 4), (59356, 4), (60168, 4),                    -- Hunter, Alliance
(59952, 4), (59953, 4), (60162, 4),                    -- Hunter, Horde
(58917, 8), (58933, 8), (59967, 8), (59968, 8),        -- Rogue
(58953, 16), (58960, 16), (59961, 16), (59965, 16),    -- Priest
(59002, 64), (59969, 64),                              -- Shaman
(59352, 128), (59354, 128), (59954, 128), (59955, 128), -- Mage
(58962, 256), (59970, 256),                            -- Warlock
(59347, 512), (59349, 512), (59956, 512), (59957, 512), -- Monk
(59350, 1024), (59951, 1024) AS expected               -- Druid
ON DUPLICATE KEY UPDATE `AllowableClasses` = expected.`AllowableClasses`;

UPDATE `quest_template_addon`
SET `PrevQuestID` = CASE `ID`
    WHEN 58915 THEN 58914 WHEN 59972 THEN 59971
    WHEN 58946 THEN 58923 WHEN 60174 THEN 59958
    WHEN 59356 THEN 59355 WHEN 60168 THEN 59356
    WHEN 59953 THEN 59952 WHEN 60162 THEN 59953
    WHEN 58933 THEN 58917 WHEN 59968 THEN 59967
    WHEN 58960 THEN 58953 WHEN 59965 THEN 59961
    WHEN 59354 THEN 59352 WHEN 59955 THEN 59954
    WHEN 59349 THEN 59347 WHEN 59957 THEN 59956
    WHEN 59350 THEN 55639 WHEN 59951 THEN 59949
END
WHERE `ID` IN (58915, 59972, 58946, 60174, 59356, 60162, 59953, 60168,
               58933, 59968, 58960, 59965, 59354, 59955, 59349, 59957, 59350, 59951);

-- Both Haranir variants. These masks use TrinityCore's race-bit mapping,
-- where races 91 and 86 map to bits 19 and 20.
UPDATE `quest_template`
SET `AllowableRaces` = (1 << 19) | (1 << 20)
WHERE `ID` BETWEEN 90957 AND 90961;

-- Hall of Awakening quests for both Earthen races. The embassy variants
-- already have their individual faction race masks.
UPDATE `quest_template`
SET `AllowableRaces` = (1 << 17) | (1 << 18)
WHERE `ID` IN (79200, 79201, 83328, 79202, 79203, 79204);

-- The Hunter interface awards a pet. Either interface opens Rock Beats Rock.
INSERT INTO `quest_template_addon` (`ID`, `PrevQuestID`, `NextQuestID`, `AllowableClasses`) VALUES
(79201, 79200, 79202, 8187),
(83328, 79200, 79202, 4) AS expected
ON DUPLICATE KEY UPDATE `PrevQuestID` = expected.`PrevQuestID`,
    `NextQuestID` = expected.`NextQuestID`, `AllowableClasses` = expected.`AllowableClasses`;

-- Evokers use the original creche campaign. Their two early tasks run in
-- parallel and must both be rewarded before Into the Cauldron.
INSERT INTO `quest_template_addon` (`ID`, `PrevQuestID`, `NextQuestID`, `ExclusiveGroup`, `AllowableClasses`) VALUES
(64864, 0, 0, 0, 4096),
(64863, 64864, 64866, -64866, 4096),
(64865, 64864, 64866, -64866, 4096),
(64866, 0, 0, 0, 4096),
(64871, 64866, 0, 0, 4096) AS expected
ON DUPLICATE KEY UPDATE `PrevQuestID` = expected.`PrevQuestID`,
    `NextQuestID` = expected.`NextQuestID`, `ExclusiveGroup` = expected.`ExclusiveGroup`,
    `AllowableClasses` = expected.`AllowableClasses`;

UPDATE `quest_template` SET `AllowableRaces` = 98304
WHERE `ID` IN (84423, 84424, 85026);

INSERT INTO `quest_template_addon` (`ID`, `AllowableClasses`) VALUES
(84423, 413), (84424, 413), (85026, 413),
(58877, 32), (58902, 32), (58903, 32), (58989, 32),
(38766, 2048) AS expected
ON DUPLICATE KEY UPDATE `AllowableClasses` = expected.`AllowableClasses`;

-- This Mardum variant requires a Night Elf or Blood Elf Demon Hunter.
UPDATE `quest_template` SET `AllowableRaces` = (1 << 3) | (1 << 9)
WHERE `ID` = 38766;

UPDATE `creature_template` SET `npcflag` = `npcflag` | 2
WHERE `entry` = 224782;

-- A spawn-level override, if present, takes precedence over the template.
UPDATE `creature` SET `npcflag` = `npcflag` | 2
WHERE `id` = 224782 AND `map` = 2739 AND `PhaseId` = 23761 AND `npcflag` IS NOT NULL;

-- Match the existing faction masks in the dump (e.g. quests 54 and 59926).
-- UiMap questlines check CanTakeQuest without checking the giver, so apply
-- the same faction and class restrictions to both the map and NPC offers.
UPDATE `quest_template`
SET `AllowableRaces` = 6130900294268439629
WHERE `ID` IN (55196, 55639, 55763, 55764, 55881, 55882, 55965, 58914, 58915, 58917, 58923, 58933, 58946,
               58953, 58960, 58962, 59347, 59349, 59350, 59352,
               59354, 59355, 59356, 60168);

UPDATE `quest_template`
SET `AllowableRaces` = 12261800583900083122
WHERE `ID` IN (59943, 59944, 59945, 59946, 59947, 59948, 59949, 59951, 59952, 59953, 59954, 59955, 59956,
               59957, 59958, 59961, 59965, 59967, 59968, 59969, 59970,
               59971, 59972, 60162, 60174);

-- Both factions use A Shaman's Duty.
UPDATE `quest_template` SET `AllowableRaces` = 6130900294268439629 | 12261800583900083122 WHERE `ID` = 59002;

-- Bo and Shuja already have roost spawns in phase 15354. The phase must
-- come on when The Harpy Problem is accepted and persist until the handoff.
INSERT INTO `phase_area` (`AreaId`, `PhaseId`, `Comment`)
VALUES (10424, 15354, 'Northgate: Shuja and Bo at the Harpy Roost')
ON DUPLICATE KEY UPDATE `Comment` = `phase_area`.`Comment`;

INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`,
    `ConditionTypeOrReference`, `ConditionValue1`, `ConditionValue2`, `NegativeCondition`, `Comment`) VALUES
(26, 15354, 10424, 47, 59943, 74, 0, 'Northgate: Harpy Problem is active, complete or rewarded'),
(26, 15354, 10424, 47, 59947, 1, 0, 'Northgate: Horde Message to Base has not been taken')
ON DUPLICATE KEY UPDATE `Comment` = `conditions`.`Comment`;

-- Keep the Alliance roost givers visible between accepting all three quests
-- and completing the first one. Preserve the original phase alternatives.
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`,
    `ElseGroup`, `ConditionTypeOrReference`, `ConditionValue1`, `ConditionValue2`, `Comment`)
SELECT 26, 13811, a.`AreaId`, 6, 47, q.`QuestId`, q.`StatusMask`, 'Northgate: Alliance roost before Message to Base'
FROM `phase_area` a
CROSS JOIN (SELECT 55196 AS `QuestId`, 64 AS `StatusMask` UNION ALL SELECT 55882, 1) q
WHERE a.`PhaseId` = 13811 AND a.`AreaId` IN (10528, 10529, 10588)
ON DUPLICATE KEY UPDATE `Comment` = `conditions`.`Comment`;

-- The ambassador's 70077 handoff POI is in the Orgrimmar Embassy.
-- Preserve a native spawn if one has been installed.
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `position_x`, `position_y`, `position_z`, `StringId`)
SELECT 95021758, 133407, 1, 1637, 1564, -4192, 54, 'northgate_horde_embassy'
FROM `creature_template` t
WHERE t.`entry` = 133407
  AND NOT EXISTS (SELECT 1 FROM `creature` c WHERE c.`guid` = 95021758 OR (c.`id` = 133407 AND c.`map` = 1));

-- Hrun's Burrow. The five Horde POIs match the positions of the five
-- existing Alliance cocoon spawns. Use the Horde object template and phase.
-- Use the archived spawn GUIDs only when all five survive on this world.
INSERT INTO `gameobject` (`guid`, `id`, `map`, `zoneId`, `areaId`,
    `spawnDifficulties`, `phaseUseFlags`, `PhaseId`, `terrainSwapMap`,
    `position_x`, `position_y`, `position_z`, `orientation`,
    `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecs`, `animprogress`, `state`, `StringId`)
SELECT a.`guid` + (95021750 - 8000022), 350796, a.`map`, a.`zoneId`, a.`areaId`,
       a.`spawnDifficulties`, 0, 15337, a.`terrainSwapMap`,
       a.`position_x`, a.`position_y`, a.`position_z`, a.`orientation`,
       a.`rotation0`, a.`rotation1`, a.`rotation2`, a.`rotation3`,
       a.`spawntimesecs`, a.`animprogress`, a.`state`, 'northgate_pit_cocoon'
FROM `gameobject` a
JOIN `gameobject_template` t ON t.`entry` = 350796 AND t.`type` = 10
WHERE a.`guid` BETWEEN 8000022 AND 8000026 AND a.`id` = 339568 AND a.`map` = 2175
  AND (SELECT COUNT(*) FROM `gameobject` g WHERE g.`guid` BETWEEN 8000022 AND 8000026
         AND g.`id` = 339568 AND g.`map` = 2175) = 5
  AND NOT EXISTS (SELECT 1 FROM `gameobject` g WHERE g.`id` = 350796 AND g.`map` = 2175)
  AND NOT EXISTS (SELECT 1 FROM `gameobject` g WHERE g.`guid` BETWEEN 95021750 AND 95021754)
  AND NOT EXISTS (SELECT 1 FROM `spawn_tracking_template` t WHERE t.`SpawnTrackingId` BETWEEN 95021750 AND 95021754);

-- Use the same per-player tracking states as the Alliance objects, with a
-- separate tracking ID and the Horde objective on each object.
INSERT INTO `spawn_tracking_template` (`SpawnTrackingId`, `MapId`, `PhaseId`, `PhaseGroup`, `PhaseUseFlags`)
SELECT g.`guid`, g.`map`, g.`PhaseId`, g.`PhaseGroup`, g.`phaseUseFlags`
FROM `gameobject` g
WHERE g.`guid` BETWEEN 95021750 AND 95021754 AND g.`id` = 350796 AND g.`StringId` = 'northgate_pit_cocoon'
ON DUPLICATE KEY UPDATE `SpawnTrackingId` = `spawn_tracking_template`.`SpawnTrackingId`;

INSERT INTO `spawn_tracking_quest_objective` (`SpawnTrackingId`, `QuestObjectiveId`)
SELECT g.`guid`, 397290 FROM `gameobject` g
WHERE g.`guid` BETWEEN 95021750 AND 95021754 AND g.`id` = 350796 AND g.`StringId` = 'northgate_pit_cocoon'
ON DUPLICATE KEY UPDATE `QuestObjectiveId` = `spawn_tracking_quest_objective`.`QuestObjectiveId`;

INSERT INTO `spawn_tracking` (`SpawnTrackingId`, `SpawnType`, `SpawnId`, `QuestObjectiveIds`)
SELECT g.`guid`, 1, g.`guid`, '397290' FROM `gameobject` g
WHERE g.`guid` BETWEEN 95021750 AND 95021754 AND g.`id` = 350796 AND g.`StringId` = 'northgate_pit_cocoon'
ON DUPLICATE KEY UPDATE `SpawnId` = `spawn_tracking`.`SpawnId`;

INSERT INTO `spawn_tracking_state` (`SpawnType`, `SpawnId`, `State`, `Visible`, `StateAnimKitId`, `StateWorldEffects`)
SELECT 1, g.`guid`, s.`State`, s.`Visible`, s.`AnimKit`, s.`WorldEffects`
FROM `gameobject` g
CROSS JOIN (SELECT 0 AS `State`, 0 AS `Visible`, NULL AS `AnimKit`, '' AS `WorldEffects`
            UNION ALL SELECT 1, 1, NULL, '13200' UNION ALL SELECT 2, 0, 19119, '13200') s
WHERE g.`guid` BETWEEN 95021750 AND 95021754 AND g.`id` = 350796 AND g.`StringId` = 'northgate_pit_cocoon'
ON DUPLICATE KEY UPDATE `SpawnId` = `spawn_tracking_state`.`SpawnId`;

-- Restore the client escape spell's original destination. When a druid
-- already has a spawn or spell-click setup, retain that implementation.
INSERT INTO `spell_target_position` (`ID`, `EffectIndex`, `OrderIndex`, `MapID`, `PositionX`, `PositionY`, `PositionZ`, `VerifiedBuild`)
VALUES (312548, 0, 0, 2175, 108.800003, -2271.300049, 97.099998, 41488)
ON DUPLICATE KEY UPDATE `ID` = `spell_target_position`.`ID`;

-- Coordinates are the ride-objective POIs from build 70077. The druid
-- uses the actual escape spell, whose two personal credit effects satisfy
-- the faction-appropriate objective on the player.
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `PhaseId`,
    `position_x`, `position_y`, `position_z`, `npcflag`, `StringId`)
WITH druids AS (
    SELECT 95021756 AS guid, 156929 AS entry, 13816 AS phase_id, 73 AS x
    UNION ALL SELECT 95021757, 167254, 15337, 74
)
SELECT d.guid, d.entry, 2175, 10424, 10527, d.phase_id, d.x, -2134, -30, 0x01000000, 'northgate_pit_escape'
FROM druids d
JOIN `creature_template` t ON t.`entry` = d.entry
WHERE NOT EXISTS (SELECT 1 FROM `creature` c WHERE c.`guid` = d.guid OR (c.`id` = d.entry AND c.`map` = 2175))
  AND NOT EXISTS (SELECT 1 FROM `npc_spellclick_spells` s WHERE s.`npc_entry` = d.entry);

INSERT INTO `npc_spellclick_spells` (`npc_entry`, `spell_id`, `cast_flags`, `user_type`)
SELECT c.`id`, 312548, 3, 0
FROM `creature` c
WHERE c.`guid` IN (95021756, 95021757) AND c.`StringId` = 'northgate_pit_escape' AND c.`map` = 2175
ON DUPLICATE KEY UPDATE `spell_id` = `npc_spellclick_spells`.`spell_id`;

-- All three checks apply to the clicker. Require the five cocoon rescues,
-- Hrun credit, and no previous escape credit, including on a resumed quest.
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`,
    `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue3`, `Comment`)
WITH requirements AS (
    SELECT 156929 AS entry, 391939 AS objective, 5 AS progress
    UNION ALL SELECT 156929, 391940, 1
    UNION ALL SELECT 156929, 393740, 0
    UNION ALL SELECT 167254, 397290, 5
    UNION ALL SELECT 167254, 397291, 1
    UNION ALL SELECT 167254, 397292, 0
)
SELECT 18, r.entry, 312548, 48, 0, r.objective, r.progress, 'Northgate: Hrun escape objective requirement'
FROM requirements r
JOIN `creature` c ON c.`id` = r.entry AND c.`guid` IN (95021756, 95021757)
    AND c.`StringId` = 'northgate_pit_escape' AND c.`map` = 2175
ON DUPLICATE KEY UPDATE `Comment` = `conditions`.`Comment`;

-- Discard stale direct map entries for missing world templates in the
-- reported areas. Item, spell and scripted quests with a template remain.
DELETE m FROM `ui_map_quest` m
LEFT JOIN `quest_template` q ON q.`ID` = m.`QuestId`
WHERE m.`UiMapId` IN (37, 425, 1409) AND q.`ID` IS NULL;

COMMIT;
