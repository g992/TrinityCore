-- Apply to the world database after the original northgate_exiles_reach.sql.
START TRANSACTION;

-- Restore build 70077's sequence. The hidden optional /point goes last.
UPDATE `quest_objectives` SET `Order`=CASE `ID`
    WHEN 390205 THEN 2 WHEN 389971 THEN 3 WHEN 389972 THEN 4 WHEN 389973 THEN 5 WHEN 389970 THEN 6 END
WHERE `QuestID`=55981 AND `ID` IN (390205,389971,389972,389973,389970);

-- What's Your Specialty? gives the faction mount. The quest script teaches Apprentice Riding.
UPDATE `quest_template` SET `RewardItem1`=CASE `ID` WHEN 87547 THEN 25470 ELSE 25474 END,
    `RewardAmount1`=1
WHERE `ID` IN (87547,90840);

-- Use the finale's native localized dialogue from the 69497 hotfix data.
UPDATE `creature_text` SET `BroadcastTextId`=185555,`Text`='Puny vermin! You will not stop the ritual! Not after all we have done!'
WHERE (`CreatureID`,`GroupID`,`ID`)=(156814,0,0) AND `comment`='Darkmaul Citadel - Gor''groth engages';
UPDATE `creature_text` SET `BroadcastTextId`=185559,`Text`='We... will be... the final sacrifice!'
WHERE (`CreatureID`,`GroupID`,`ID`)=(156814,1,0) AND `comment`='Darkmaul Citadel - Gor''groth sacrifices himself';
UPDATE `creature_text` SET `BroadcastTextId`=291073,`Text`='I can''t... control my actions! Survive while I... dispel this foul magic!'
WHERE (`CreatureID`,`GroupID`,`ID`)=(156501,0,0) AND `comment`='Darkmaul Citadel - Kalecgos under the ritual';
UPDATE `creature_text` SET `BroadcastTextId`=291074,`Text`='Free at last! Let us leave this place at once!'
WHERE (`CreatureID`,`GroupID`,`ID`)=(156501,1,0) AND `comment`='Darkmaul Citadel - Kalecgos freed';

-- Use the same shaman quest and wolf tracking for both factions.
DELETE FROM `creature_queststarter` WHERE `quest`=59969;
DELETE FROM `creature_questender` WHERE `quest`=59969;
UPDATE `quest_template` SET `AllowableRaces`=6130900294268439629 | 12261800583900083122 WHERE `ID`=59002;
UPDATE `quest_template_addon` SET `PrevQuestID`=0 WHERE `ID`=59002;
UPDATE `quest_template_addon` SET `PrevQuestID`=0 WHERE `ID`=59969 AND `PrevQuestID`=59949;
INSERT IGNORE INTO `conditions`
(`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionValue1`,`NegativeCondition`,`Comment`) VALUES
(19,0,59002,0,6,469,0,'A Shaman''s Duty - Alliance'),
(19,0,59002,0,8,55194,0,'A Shaman''s Duty - After Alliance Stocking Up on Supplies'),
(19,0,59002,1,6,67,0,'A Shaman''s Duty - Horde'),
(19,0,59002,1,8,59950,0,'A Shaman''s Duty - After Horde Stocking Up on Supplies'),
(19,0,59002,1,8,59969,1,'A Shaman''s Duty - Already rewarded on the old Horde quest');
DELETE o FROM `spawn_tracking_quest_objective` o
JOIN `spawn_tracking` t ON t.`SpawnTrackingId`=o.`SpawnTrackingId` AND t.`SpawnType`=0
JOIN `creature` c ON c.`guid`=t.`SpawnId`
WHERE c.`map`=2175 AND c.`id`=163338 AND o.`QuestObjectiveId`=397337;
UPDATE `spawn_tracking` t JOIN `creature` c ON c.`guid`=t.`SpawnId`
SET t.`QuestObjectiveIds`='395318'
WHERE t.`SpawnType`=0 AND c.`map`=2175 AND c.`id`=163338 AND t.`QuestObjectiveIds`='395318 397337';

-- Retarget Northgate's existing spawns in place to preserve their GUIDs.
UPDATE `creature` SET `id`=156965,`npcflag`=3
WHERE `map`=2175 AND `id`=156954 AND `StringId`='northgate_exiles_kelra_terrace';
UPDATE `creature` SET `id`=238913 WHERE `map`=2444 AND `id`=244496 AND `StringId`='northgate_exiles_kalecgos_alliance_wild_coast';
UPDATE `creature` SET `id`=189022 WHERE `map`=2444 AND `id`=189077 AND `StringId`='northgate_exiles_toddy_wild_coast';
UPDATE `creature` SET `id`=166575,`PhaseId`=15389
WHERE `map`=2175 AND `id`=167262 AND `StringId`='northgate_exiles_crenna_camp';
UPDATE `creature` SET `id`=167308,`ScriptName`='' WHERE `map`=2175 AND `id`=167291 AND `StringId`='northgate_exiles_bo_camp';
UPDATE `creature` SET `id`=167537,`ScriptName`='' WHERE `map`=2175 AND `id`=167291 AND `StringId`='northgate_exiles_bo_lesson';
UPDATE `creature` SET `id`=163024 WHERE `map`=2175 AND `id`=162972 AND `StringId`='northgate_exiles_coulston';
UPDATE `creature` SET `id`=167586 WHERE `map`=2175 AND `id`=167184 AND `StringId`='northgate_exiles_drizza';

SET @NorthgateCreature := (SELECT COALESCE(MAX(`guid`),0) FROM `creature`);
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`npcflag`,`StringId`,`spawnDifficulties`)
SELECT @NorthgateCreature+1,156960,2175,10424,10530,13842,712,-1873,187,3.6,2,'northgate_exiles_wrathion_terrace','0'
WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `map`=2175 AND `id`=156960 AND `PhaseId`=13842);

DELETE FROM `creature_queststarter` WHERE (`id`,`quest`) IN
((156941,55989),(156954,55992),(244496,87547),(244496,87555),(244496,87562),
 (167291,59956),(167291,59957),(167262,59951),(162972,58933),(167184,59968));
DELETE FROM `creature_questender` WHERE (`id`,`quest`) IN
((156941,55989),(156954,55990),(244496,55991),(244496,87547),(244496,87555),(189077,87562),
 (164835,59349),(167291,59956),(167216,59957),(162972,58917),(167184,59967));
INSERT IGNORE INTO `creature_queststarter` (`id`,`quest`) VALUES
(156960,55989),(156965,55992),(238913,87547),(238913,87555),(238913,87562),
(167308,59956),(167537,59957),(166575,59951),(163024,58933),(167586,59968);
INSERT IGNORE INTO `creature_questender` (`id`,`quest`) VALUES
(156960,55989),(156965,55990),(238913,55991),(238913,87547),(238913,87555),(189022,87562),
(156807,59349),(167308,59956),(167212,59957),(163024,58917),(167586,59967);

UPDATE `creature_template` SET `ScriptName`='',`npcflag`=`npcflag` & ~1
WHERE `entry`=156954 AND `ScriptName`='npc_northgate_citadel_entrance';
UPDATE `creature_template` SET `ScriptName`='' WHERE `entry` IN (162972,167184) AND `ScriptName`='npc_northgate_class_lesson';
UPDATE `creature_template` SET `npcflag`=`npcflag`|2,`faction`=IF(`faction`=0,35,`faction`)
WHERE `entry` IN (156960,166575,189022,238913,156965,167308,167537,163024,167586);
UPDATE `creature_template` SET `ScriptName`='npc_northgate_citadel_entrance',`npcflag`=`npcflag`|1 WHERE `entry`=156965;
UPDATE `creature_template` SET `ScriptName`='npc_northgate_kalecgos_travel',`npcflag`=`npcflag`|1 WHERE `entry`=238913;
UPDATE `creature_template` SET `ScriptName`='npc_northgate_class_lesson',`npcflag`=`npcflag`|1
WHERE `entry` IN (167308,167537,163024,167586);

-- Phase the Alliance totems and their tracked spawns to the Alliance.
INSERT IGNORE INTO `phase_area` (`AreaId`,`PhaseId`,`Comment`) VALUES (10424,15356,'Alliance harpy totems');
INSERT IGNORE INTO `conditions`
(`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ConditionTypeOrReference`,`ConditionValue1`,`Comment`) VALUES
(26,15356,0,6,469,'Alliance harpy totems');
UPDATE `gameobject` SET `PhaseId`=15356,`PhaseGroup`=0 WHERE `map`=2175 AND `id`=327146;
UPDATE `spawn_tracking_template` s
JOIN `spawn_tracking` t ON t.`SpawnTrackingId`=s.`SpawnTrackingId` AND t.`SpawnType`=1
JOIN `gameobject` g ON g.`guid`=t.`SpawnId`
SET s.`PhaseId`=15356,s.`PhaseGroup`=0
WHERE g.`map`=2175 AND g.`id`=327146;

-- The Harpy Roost report has its own captain phase. Phase 13832 is the pit return.
INSERT IGNORE INTO `phase_area` (`AreaId`,`PhaseId`,`Comment`) VALUES (10424,13852,'Alliance captain at the Harpy Roost report');
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=13832 AND `SourceEntry`=10424
    AND `ElseGroup`=20 AND `ConditionTypeOrReference`=47 AND `ConditionValue1`=55882;
DELETE FROM `phase_area` WHERE `AreaId`=10424 AND `PhaseId`=13832 AND `Comment`='Alliance report and pit return camp';
UPDATE `creature` SET `PhaseId`=13852 WHERE `map`=2175 AND `id`=245394
    AND `StringId`='exiles_reach_harpy_report_captain_245394';
INSERT IGNORE INTO `conditions`
(`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,
 `ConditionValue3`,`NegativeCondition`,`Comment`) VALUES
(26,13852,10424,0,6,469,0,0,0,'Alliance captain at the Harpy Roost report'),
(26,13852,10424,0,47,55882,10,0,0,'Camp report from the Harpy Roost'),
(26,13840,10424,20,48,390131,0,1,1,'Alliance at Darkmaul Bridge before taking the disguise');

-- Class lessons open alongside the roost and pit. The rescued druids and
-- mages still require their respective rescue before offering their lesson.
UPDATE `quest_template_addon` SET `PrevQuestID`=55194 WHERE `ID` IN (59355,59347,58923,58953,58917,58962,58914);
UPDATE `quest_template_addon` SET `PrevQuestID`=59950 WHERE `ID` IN (59952,59956,59958,59961,59967,59970,59971);
UPDATE `conditions` SET `ConditionValue1`=55194
WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup` IN (13848,13851) AND `SourceEntry`=10424
  AND `ElseGroup`=20 AND `ConditionTypeOrReference`=47 AND `ConditionValue1`=55639;
UPDATE `conditions` SET `ConditionValue1`=59950
WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup` IN (15385,15387) AND `SourceEntry`=10424
  AND `ElseGroup`=20 AND `ConditionTypeOrReference`=47 AND `ConditionValue1`=59949;
UPDATE `creature` SET `PhaseId`=13848 WHERE `map`=2175 AND `id`=156885 AND `PhaseId`=13318;
-- Keep the rescued trainers at camp on their own quest phases.
INSERT IGNORE INTO `phase_area` (`AreaId`,`PhaseId`,`Comment`) VALUES
(10424,15388,'Herbert at the Ogre Ruins'),
(10424,15389,'Crenna at the Ogre Ruins');
INSERT IGNORE INTO `conditions`
(`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`NegativeCondition`,`Comment`) VALUES
(26,15388,10424,6,67,0,0,'Herbert at the Ogre Ruins'),
(26,15388,10424,8,59947,0,0,'Herbert returns from the Harpy Roost'),
(26,15389,10424,6,67,0,0,'Crenna at the Ogre Ruins'),
(26,15389,10424,8,59949,0,0,'Crenna returns from the pit'),
(26,15389,10424,47,59951,10,1,'Crenna moves to the Druid Stone during the lesson');
UPDATE `creature` SET `PhaseId`=15388 WHERE `map`=2175 AND `id`=167309 AND `StringId`='northgate_exiles_herbert_camp';
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup` IN (15011,15447)
    AND `SourceEntry`=10424 AND `ElseGroup`=20 AND `ConditionTypeOrReference`=47 AND `ConditionValue1` IN (55639,59949);

-- Archived Dragonflight transport templates. Their native paths 8658 and
-- 8659 both still connect to Wild Coast in build 70077.
INSERT INTO `gameobject_template`
(`entry`,`type`,`displayId`,`name`,`size`,`Data0`,`Data1`,`Data2`,`Data5`,`Data6`,`Data7`,`VerifiedBuild`) VALUES
(375041,15,75394,'The Defiant Dragonscale',1,8658,30,1,61,2523,21511,46924),
(375073,15,51679,'The Rugged Dragonscale',1,8659,30,1,1,2524,21511,46924)
AS transport
ON DUPLICATE KEY UPDATE `type`=transport.`type`,`displayId`=transport.`displayId`,`Data0`=transport.`Data0`,
    `Data1`=transport.`Data1`,`Data2`=transport.`Data2`,`Data5`=transport.`Data5`,`Data6`=transport.`Data6`,`Data7`=transport.`Data7`;
INSERT IGNORE INTO `gameobject_template_addon` (`entry`,`flags`) VALUES (375041,0x100028),(375073,0x100028);
SET @NorthgateTransport := (SELECT COALESCE(MAX(`guid`),0) FROM `transports`);
INSERT IGNORE INTO `transports` (`guid`,`entry`,`name`) VALUES
(@NorthgateTransport+1,375041,'Durotar and Waking Shores (The Defiant Dragonscale)'),
(@NorthgateTransport+2,375073,'Stormwind and Waking Shores (The Rugged Dragonscale)');

COMMIT;

-- Second audit corrections (independent review, 2026-12-09).
-- Private Cole: retail shows phase 15011 only in the camp subareas (gated on 55879);
-- the zone-wide row made it unconditional for everyone.
DELETE FROM `phase_area` WHERE `AreaId`=10424 AND `PhaseId`=15011;
-- Monk trainers return to camp only after their Harpy Roost rescue.
UPDATE `creature` SET `PhaseId`=13318 WHERE `map`=2175 AND `id`=156885 AND `PhaseId`=13848;
UPDATE `quest_template_addon` SET `PrevQuestID`=55882 WHERE `ID`=59347;
UPDATE `quest_template_addon` SET `PrevQuestID`=59947 WHERE `ID`=59956;
UPDATE `creature` SET `PhaseId`=15388 WHERE `map`=2175 AND `StringId`='northgate_exiles_bo_camp';
-- Keep terrace Wrathion off the ward rune.
UPDATE `creature` SET `position_x`=717,`position_y`=-1879 WHERE `map`=2175 AND `StringId`='northgate_exiles_wrathion_terrace';
