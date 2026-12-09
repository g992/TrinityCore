-- Northgate, Exile's Reach on 12.1.5 build 70077.
-- Apply after northgate_quests_start.sql. Captured rows retain the source build
-- for provenance. New route integration rows use the schema defaults.
START TRANSACTION;

-- First Aid and scouting vehicles. TrinityCore PRs #32215 and #32200.

-- Quest-item casts on Exile's Reach use the same explicit targets as their scripts.
-- The Source17 sets below are empty at the audited 2ce3ec2 base.
-- Condition type 51 accepts current TYPEID_UNIT=5 without legacy conversion.
INSERT IGNORE INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(17,0,297415,0,0,51,1,5,156609,0,'',0,0,0,'','First Aid - Bjorn Stouthands'),
(17,0,297415,0,1,51,1,5,156610,0,'',0,0,0,'','First Aid - Austin Huxworth'),
(17,0,297415,0,2,51,1,5,156612,0,'',0,0,0,'','First Aid - Kee-La'),
(17,0,297415,0,3,51,1,5,166786,0,'',0,0,0,'','First Aid - Bo'),
(17,0,297415,0,4,51,1,5,166791,0,'',0,0,0,'','First Aid - Mithdran Dawntracker'),
(17,0,297415,0,5,51,1,5,166796,0,'',0,0,0,'','First Aid - Lana Jordan'),
(17,0,305716,0,0,51,1,5,156716,0,'',0,0,0,'','Re-Sizing - Wandering Boar'),
(17,0,325346,0,0,51,1,5,156716,0,'',0,0,0,'','Re-Sizing - Wandering Boar');

-- Interpret the summon effect value as an explicit vehicle ride spell.
-- 305523 / 326624: Scout-o-Matic 5000 / Choppy Booster Mk. 5, properties 4693.
-- 305069: Giant Boar, properties 4694. These effects store 173426 in base points.
INSERT INTO `summon_properties_addon` (`SummonPropertiesId`,`EffectValueType`) VALUES
(4693,4), -- RideSpell
(4694,4) AS scout
ON DUPLICATE KEY UPDATE `EffectValueType`=scout.`EffectValueType`;

-- Ogre Ruins beam presentation from TrinityCore PR #32186. The zone
-- spell script substitutes the captured destination after target selection.
UPDATE `creature` SET `position_x`=188.859375,`position_y`=-2290.22754,`position_z`=81.69565,`orientation`=0.451765
WHERE `id`=156807 AND `map`=2175 AND `PhaseId`=13835;
INSERT INTO `creature_addon` (guid,auras)
SELECT guid,'1239042' FROM `creature` WHERE id=156807 AND map=2175 AND PhaseId=13835
ON DUPLICATE KEY UPDATE `auras`=TRIM(CONCAT(TRIM(REPLACE(CONCAT(' ',COALESCE(`auras`,''),' '),' 1239042 ',' ')),' 1239042'));
INSERT IGNORE INTO `conditions`
(SourceTypeOrReferenceId,SourceGroup,SourceEntry,ConditionTypeOrReference,ConditionValue1,ConditionValue2,Comment)
VALUES (13,1,1239043,51,5,156807,'Use Jaina as target anchor before applying the captured beam destination');
INSERT IGNORE INTO `spell_script_names` (spell_id,ScriptName)
VALUES (1239043,'spell_northgate_camp_beam');
UPDATE `creature` SET `position_x`=183.237854,`position_y`=-2295.269043,`position_z`=82.244217,`orientation`=0.230253175
WHERE `id`=161666 AND `map`=2175 AND `PhaseId`=15017;

-- Restore Alliance totems if the archived TDB world migration is absent.

SET @NorthgateObject := (SELECT COALESCE(MAX(`guid`),0) FROM `gameobject`);
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation2`,`rotation3`,`state`,`animprogress`,`StringId`)
WITH objects (`id`,`area`,`phase`,`x`,`y`,`z`,`o`,`role`) AS (
    SELECT 327146,10528,15356,430.5260314941406,-2487.46533203125,142.30130004882812,1.5873618125915527,'northgate_exiles_327146_0'
    UNION ALL SELECT 327146,10528,15356,481.75,-2452.32470703125,152.03143310546875,0.1265053153038025,'northgate_exiles_327146_1'
    UNION ALL SELECT 327146,10528,15356,465.7204895019531,-2508.295166015625,147.41041564941406,3.1572179794311523,'northgate_exiles_327146_2'
    UNION ALL SELECT 327146,10528,15356,552.9340209960938,-2513.6650390625,154.2525177001953,3.795985698699951,'northgate_exiles_327146_3'
    UNION ALL SELECT 327146,10528,15356,502.0,-2589.651123046875,155.43301391601562,1.9406803846359253,'northgate_exiles_327146_4'
)
SELECT @NorthgateObject + ROW_NUMBER() OVER (ORDER BY a.role),a.id,2175,10424,a.area,a.phase,a.x,a.y,a.z,a.o,
       SIN(a.o/2),COS(a.o/2),1,255,a.role
FROM objects a JOIN `gameobject_template` t ON t.entry=a.id
WHERE NOT EXISTS (
    SELECT 1 FROM `gameobject` g WHERE g.map=2175 AND g.id=a.id AND
        (g.StringId=a.role OR (ABS(g.position_x-a.x)<0.7 AND ABS(g.position_y-a.y)<0.7 AND ABS(g.position_z-a.z)<0.7))
);

SET @NorthgateObject := (SELECT COALESCE(MAX(`guid`),0) FROM `gameobject`);
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation2`,`rotation3`,`state`,`animprogress`,`StringId`)
WITH objects (`id`,`area`,`phase`,`x`,`y`,`z`,`o`,`role`) AS (
    SELECT 329918,10588,0,97.0590286254883,-2497.2744140625,95.8364028930664,2.08935594558716,'northgate_exiles_treasure_329918'
)
SELECT @NorthgateObject + ROW_NUMBER() OVER (ORDER BY a.role),a.id,2175,10424,a.area,a.phase,a.x,a.y,a.z,a.o,
       SIN(a.o/2),COS(a.o/2),1,255,a.role
FROM objects a JOIN `gameobject_template` t ON t.entry=a.id
WHERE NOT EXISTS (
    SELECT 1 FROM `gameobject` g WHERE g.map=2175 AND g.id=a.id AND
        (g.StringId=a.role OR (ABS(g.position_x-a.x)<0.7 AND ABS(g.position_y-a.y)<0.7 AND ABS(g.position_z-a.z)<0.7))
);

SET @NorthgateObject := (SELECT COALESCE(MAX(`guid`),0) FROM `gameobject`);
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation2`,`rotation3`,`state`,`animprogress`,`StringId`)
WITH objects (`id`,`area`,`phase`,`x`,`y`,`z`,`o`,`role`) AS (
    SELECT 329919,0,0,585.4617919921875,-2524.276123046875,157.1179656982422,0.6474065184593201,'northgate_exiles_treasure_329919'
    UNION ALL SELECT 339770,0,0,-108.31944274902344,-2448.069580078125,15.123478889465332,3.8863365650177,'northgate_exiles_treasure_339770'
)
SELECT @NorthgateObject + ROW_NUMBER() OVER (ORDER BY a.role),a.id,2175,10424,a.area,a.phase,a.x,a.y,a.z,a.o,
       SIN(a.o/2),COS(a.o/2),1,255,a.role
FROM objects a JOIN `gameobject_template` t ON t.entry=a.id
WHERE NOT EXISTS (
    SELECT 1 FROM `gameobject` g WHERE g.map=2175 AND g.id=a.id AND
        (g.StringId=a.role OR (ABS(g.position_x-a.x)<0.7 AND ABS(g.position_y-a.y)<0.7 AND ABS(g.position_z-a.z)<0.7))
);

-- Harpy Roost and Alliance report to base, TrinityCore PR #32194 (captured series through ac678296).

-- Harpy Roost: captured Alliance intro, rescue, culling and totem quests.
-- Retail build 71263 source SHA256 76738036fe5dac4d86c3b6efc4a21fa99c494398ede7c772921d46eec4fc1f56.
-- Native objectives, kill-credit aliases and totem spawn tracking stay intact.
SET @CGUID := (SELECT COALESCE(MAX(`guid`),0)+1 FROM `creature`);

INSERT IGNORE INTO `quest_template_addon` (`ID`) VALUES (55196),(55763),(55764),(55881);
UPDATE `quest_template_addon` SET `ScriptName`='quest_harpy_problem' WHERE `ID`=55196;
UPDATE `quest_template_addon` SET `ScriptName`='quest_rescue_meredy' WHERE `ID`=55763;
UPDATE `quest_template_addon` SET `ScriptName`='quest_harpy_culling' WHERE `ID`=55764;
UPDATE `quest_template_addon` SET `ScriptName`='quest_purge_the_totems' WHERE `ID`=55881;
-- Captured intro reward precedes acceptance of all three follow-up quests.
UPDATE `quest_template_addon` SET `PrevQuestID`=55196 WHERE `ID` IN(55763,55764,55881) AND `PrevQuestID`=0;

-- Captured quest starters and directly observed turn-in givers only.
INSERT IGNORE INTO `creature_queststarter` (`id`,`quest`,`VerifiedBuild`) VALUES
(156833,55196,71263),(156859,55763,71263),(156859,55881,71263),(156860,55764,71263);
INSERT IGNORE INTO `creature_questender` (`id`,`quest`,`VerifiedBuild`) VALUES
(156859,55196,71263),(156882,55763,71263);

UPDATE `creature_template` SET `ScriptName`='npc_harpy_departing_questgiver'
WHERE `entry` IN(156833,156804,156859,156860);
UPDATE `creature_template` SET `ScriptName`='npc_meredy_harpy_rescue',`npcflag`=`npcflag`|1 WHERE `entry`=153211;
UPDATE `creature_template` SET `ScriptName`='npc_harpy_rescue_companion' WHERE `entry` IN(155197,155199);
UPDATE `creature_template` SET `ScriptName`='npc_harpy_rescue_enemy' WHERE `entry` IN(153964,155192,169162);
UPDATE `gameobject_template` SET `ScriptName`='go_harpy_totem_once_per_attempt' WHERE `entry`=327146;
UPDATE `creature_template` SET `faction`=35 WHERE `entry` IN(155197,155199,156882) AND `faction`=0;
UPDATE `creature_template` SET `faction`=16 WHERE `entry` IN(155192,169162) AND `faction`=0;
UPDATE `creature_template` SET `BaseAttackTime`=2000 WHERE `entry` IN(155197,155199) AND `BaseAttackTime`=0;
UPDATE `creature_template` SET `npcflag`=`npcflag`|2 WHERE `entry` IN(156833,156859,156860,156882);

-- Exact static coordinates, excluding private depart/return clones atZ+0.0833.
UPDATE `creature` SET `position_x`=251.1197967529297,`position_y`=-2329.357666015625,`position_z`=80.89898681640625,`orientation`=5.188352584838867
WHERE `id`=156804 AND `map`=2175 AND `PhaseId`=13809;
UPDATE `creature` SET `position_x`=254.13368225097656,`position_y`=-2328.142333984375,`position_z`=80.83856201171875,`orientation`=5.244953632354736
WHERE `id`=156833 AND `map`=2175 AND `PhaseId`=13809;
UPDATE `creature` SET `position_x`=392.4947814941406,`position_y`=-2440.421875,`position_z`=125.4952392578125,`orientation`=5.319563388824463
WHERE `id`=156859 AND `map`=2175 AND `PhaseId`=13811;
UPDATE `creature` SET `position_x`=390.8680725097656,`position_y`=-2443.600830078125,`position_z`=125.06433868408203,`orientation`=0.4484108090400696
WHERE `id`=156860 AND `map`=2175 AND `PhaseId`=13811;

-- Captured phases13566 before rescue and13328 after native Bloodbeak credit.
-- The quest-state bindings below are local mappings to those captured stages.
INSERT IGNORE INTO `phase_area` (`AreaId`,`PhaseId`,`Comment`) VALUES
(10424,13566,'Harpy Roost - bound Meredy before rescue'),
(10424,13328,'Harpy Roost - rescued Meredy at the entrance');
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorType`,`ErrorTextId`,`ScriptName`,`Comment`)
SELECT 26,13566,10424,0,0,6,0,469,0,0,0,0,0,'','Harpy Roost Meredy stage - Alliance'
WHERE NOT EXISTS (SELECT 1 FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=13566 AND `SourceEntry`=10424 AND `SourceId`=0 AND `ElseGroup`=0 AND `ConditionTypeOrReference`=6 AND `ConditionTarget`=0 AND `ConditionValue1`=469 AND `ConditionValue2`=0 AND `NegativeCondition`=0);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorType`,`ErrorTextId`,`ScriptName`,`Comment`)
SELECT 26,13566,10424,0,0,47,0,55763,66,0,1,0,0,'','Harpy Roost Meredy stage - native rescue quest complete or rewarded'
WHERE NOT EXISTS (SELECT 1 FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=13566 AND `SourceEntry`=10424 AND `SourceId`=0 AND `ElseGroup`=0 AND `ConditionTypeOrReference`=47 AND `ConditionTarget`=0 AND `ConditionValue1`=55763 AND `ConditionValue2`=66 AND `NegativeCondition`=1);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorType`,`ErrorTextId`,`ScriptName`,`Comment`)
SELECT 26,13566,10424,0,0,47,0,55196,74,0,0,0,0,'','Harpy Roost Meredy stage - intro accepted, complete or rewarded'
WHERE NOT EXISTS (SELECT 1 FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=13566 AND `SourceEntry`=10424 AND `SourceId`=0 AND `ElseGroup`=0 AND `ConditionTypeOrReference`=47 AND `ConditionTarget`=0 AND `ConditionValue1`=55196 AND `ConditionValue2`=74 AND `NegativeCondition`=0);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorType`,`ErrorTextId`,`ScriptName`,`Comment`)
SELECT 26,13328,10424,0,0,6,0,469,0,0,0,0,0,'','Harpy Roost Meredy stage - Alliance'
WHERE NOT EXISTS (SELECT 1 FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=13328 AND `SourceEntry`=10424 AND `SourceId`=0 AND `ElseGroup`=0 AND `ConditionTypeOrReference`=6 AND `ConditionTarget`=0 AND `ConditionValue1`=469 AND `ConditionValue2`=0 AND `NegativeCondition`=0);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorType`,`ErrorTextId`,`ScriptName`,`Comment`)
SELECT 26,13328,10424,0,0,47,0,55763,66,0,0,0,0,'','Harpy Roost Meredy stage - native rescue quest complete or rewarded'
WHERE NOT EXISTS (SELECT 1 FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=13328 AND `SourceEntry`=10424 AND `SourceId`=0 AND `ElseGroup`=0 AND `ConditionTypeOrReference`=47 AND `ConditionTarget`=0 AND `ConditionValue1`=55763 AND `ConditionValue2`=66 AND `NegativeCondition`=0);
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`MovementType`,`VerifiedBuild`)
SELECT @CGUID+0,153211,2175,10424,10528,'0',0,13566,0,-1,0,0,495.4114685058594,-2354.564208984375,163.20782470703125,4.638272285461426,120,0,0,0,71263
WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=@CGUID+0)
 AND NOT EXISTS (SELECT 1 FROM `creature` WHERE `id`=153211 AND `map`=2175 AND `PhaseId`=13566);
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`MovementType`,`VerifiedBuild`)
SELECT @CGUID+1,156882,2175,10424,10528,'0',0,13328,0,-1,0,0,393.21875,-2442.9306640625,125.91344451904297,2.787691593170166,120,0,0,0,71263
WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=@CGUID+1)
 AND NOT EXISTS (SELECT 1 FROM `creature` WHERE `id`=156882 AND `map`=2175 AND `PhaseId`=13328);

-- The captured menu already exists. Correct its native option ID; no new dummy spell.
UPDATE `gossip_menu_option` SET `GossipOptionID`=49526 WHERE `MenuID`=24887 AND `OptionID`=0;
INSERT INTO `gossip_menu_option_locale` (`MenuID`,`OptionID`,`Locale`,`OptionText`,`BoxText`) VALUES
(24887,0,'ruRU','Я буду отбиваться от гарпий. Можешь освободиться с помощью магии?','')
ON DUPLICATE KEY UPDATE `OptionText`=VALUES(`OptionText`),`BoxText`=VALUES(`BoxText`);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorType`,`ErrorTextId`,`ScriptName`,`Comment`)
SELECT 15,24887,0,0,0,47,0,55763,8,0,0,0,0,'','Offer the rescue option only while quest55763 is in progress'
WHERE NOT EXISTS (SELECT 1 FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=24887 AND `SourceEntry`=0 AND `ConditionTypeOrReference`=47 AND `ConditionValue1`=55763 AND `ConditionValue2`=8 AND `NegativeCondition`=0);

-- Fully framed captured conversation layouts; scripts replace private actors beforeStart().
DELETE FROM `conversation_actors` WHERE `ConversationId` IN(12109,12115,11738,11739);
DELETE FROM `conversation_template` WHERE `Id` IN(12109,12115,11738,11739);
INSERT INTO `conversation_template` (`Id`,`FirstLineId`,`TextureKitId`,`Flags`,`ScriptName`,`VerifiedBuild`) VALUES
(11738,29526,0,0,'',71263),
(11739,28397,0,0,'',71263),
(12109,29510,0,0,'',71263),
(12115,29523,0,0,'',71263);
INSERT INTO `conversation_actors` (`ConversationId`,`ConversationActorId`,`ConversationActorGuid`,`Idx`,`CreatureId`,`CreatureDisplayInfoId`,`NoActorObject`,`ActivePlayerObject`,`VerifiedBuild`) VALUES
(11738,70729,0,0,155199,91997,0,0,71263),
(11738,70728,0,1,155197,92751,0,0,71263),
(11739,70729,0,0,155199,91997,0,0,71263),
(11739,70728,0,1,155197,92751,0,0,71263),
(12109,71470,0,0,0,0,0,0,71263),
(12109,71471,0,1,0,0,0,0,71263),
(12115,71478,0,0,0,0,0,0,71263),
(12115,71479,0,1,0,0,0,0,71263);
DELETE FROM `conversation_line_template` WHERE `Id` IN(28395,28397,28398,29510,29511,29523,29524,29526,29527);
INSERT INTO `conversation_line_template` (`Id`,`UiCameraID`,`ActorIdx`,`Flags`,`ChatType`,`VerifiedBuild`) VALUES
(28395,0,1,0,0,71263),
(28397,0,0,0,0,71263),
(28398,0,1,0,0,71263),
(29510,0,0,0,0,71263),
(29511,0,1,0,0,71263),
(29523,0,0,0,0,71263),
(29524,0,1,0,0,71263),
(29526,0,0,0,0,71263),
(29527,0,0,0,0,71263);

-- All38 captured ruRU fields:36 query fields plus two observed reward texts.
-- CRLF normalized to LF only. Other locales, English base text and objectives stay intact.
INSERT INTO `quest_template_locale` (`ID`,`locale`,`LogTitle`,`LogDescription`,`QuestDescription`,`AreaDescription`,`PortraitGiverText`,`PortraitGiverName`,`PortraitTurnInText`,`PortraitTurnInName`,`QuestCompletionLog`,`VerifiedBuild`) VALUES
(55196,'ruRU','Ужасные гарпии','Встретьтесь с Генри Гэрриком у гнездовья гарпий.','Нам нужно найти и спасти оставшихся участников моей экспедиции, пока огры не принесли их в жертву на своем темном ритуале!\n\nОдного из выживших утащили гарпии. Их гнездовье находится на севере.\n\nМы с Кии-Ла пойдем вперед, разведаем обстановку и будем ждать тебя.','','','','','','Встретьтесь с Генри Гэрриком у гнездовья гарпий.',71263),
(55763,'ruRU','Спасение Мереди Крепкая Охота','Остановите некромантический ритуал гарпий и освободите Мереди Крепкую Охоту.','Гарпии захватили Мереди Крепкую Охоту, нашего мага!\n\nНадо прервать их ритуал и спасти Мереди.\n\nТы нападай, а мы с Кии-Ла тебя подстрахуем.','','','','','','Встретьтесь с Мереди Крепкой Охотой у входа в гнездовье гарпий.',71263),
(55764,'ruRU','Смерть гарпиям!','Убейте $1oa |4гарпию и ее:гарпий и их:гарпий и их; союзников.','$n! Гарпии готовятся к массированной атаке.\n\nСобираются напасть на наш лагерь! \n\nОни пикируют с небес, хватают своих жертв и уносят их в гнезда... а потом пожирают.\n\nНадо остановить их! Убивай гарпий и их варгов, чтобы они лишились численного преимущества.','','','','','','',71263),
(55881,'ruRU','Уничтожение тотемов','Подожгите $1oa |4тотем:тотема:тотемов; гарпий.','В этой области множество тотемов гарпий.\n\nГарпии часто прибегают к магии, чтобы осквернять все вокруг. Даже сейчас я слышу их жуткий шепот...\n\nТотемы надо уничтожить, пока кто-нибудь из нас не пал их жертвой!','','','','','','',71263)
ON DUPLICATE KEY UPDATE `LogTitle`=VALUES(`LogTitle`),`LogDescription`=VALUES(`LogDescription`),`QuestDescription`=VALUES(`QuestDescription`),`AreaDescription`=VALUES(`AreaDescription`),`PortraitGiverText`=VALUES(`PortraitGiverText`),`PortraitGiverName`=VALUES(`PortraitGiverName`),`PortraitTurnInText`=VALUES(`PortraitTurnInText`),`PortraitTurnInName`=VALUES(`PortraitTurnInName`),`QuestCompletionLog`=VALUES(`QuestCompletionLog`),`VerifiedBuild`=VALUES(`VerifiedBuild`);
INSERT INTO `quest_offer_reward_locale` (`ID`,`locale`,`RewardText`,`VerifiedBuild`) VALUES
(55196,'ruRU','Гарпии точно что-то затеяли. И без тебя нам их не остановить.',71263),
(55763,'ruRU','Ох! Это был бы ужасный конец! Как маг я всегда думала, что меня прикончит собственная магия, но никак не гарпии!',71263)
ON DUPLICATE KEY UPDATE `RewardText`=VALUES(`RewardText`),`VerifiedBuild`=VALUES(`VerifiedBuild`);

-- Retail 71263 replay directly confirms both original side-quest turn-in givers.
INSERT IGNORE INTO `creature_questender` (`id`,`quest`,`VerifiedBuild`) VALUES
(156859,55881,71263),(156860,55764,71263);
UPDATE `creature_questender` SET `VerifiedBuild`=71263
WHERE (`id`=156859 AND `quest`=55881) OR (`id`=156860 AND `quest`=55764);

-- Horde Harpy Roost, captured quests59943..59946 and native totem identities.
-- Capture SHA256b39c19f974c2d4cbe535dc3300a77e5401e0236884f8c8adae1fe2c512f2f9c3.
-- No scripted duplicate objective credits or synthetic per-attempt counters.
SET @HOGUID := (SELECT COALESCE(MAX(`guid`),0)+1 FROM `gameobject`);
SET @HNTEXT := COALESCE((SELECT `ID` FROM `npc_text` WHERE `BroadcastTextID0`=195056 AND `Probability0`>0 ORDER BY `ID` LIMIT 1),(SELECT COALESCE(MAX(`ID`),0)+1 FROM `npc_text`));

INSERT IGNORE INTO `quest_template_addon` (`ID`) VALUES (59943),(59944),(59945),(59946);
UPDATE `quest_template_addon` SET `ScriptName`='quest_harpy_problem' WHERE `ID`=59943;
UPDATE `quest_template_addon` SET `ScriptName`='quest_rescue_meredy' WHERE `ID`=59944;
UPDATE `quest_template_addon` SET `ScriptName`='quest_harpy_culling' WHERE `ID`=59945;
UPDATE `quest_template_addon` SET `ScriptName`='quest_purge_the_totems' WHERE `ID`=59946;
UPDATE `quest_template_addon` SET `PrevQuestID`=59943 WHERE `ID` IN(59944,59945,59946) AND `PrevQuestID`=0;

-- Every giver/ender relation below is present in the new Horde packet capture.
INSERT IGNORE INTO `creature_queststarter` (`id`,`quest`,`VerifiedBuild`) VALUES
(167219,59943,71263),(167290,59944,71263),(167291,59945,71263),(167291,59946,71263);
INSERT IGNORE INTO `creature_questender` (`id`,`quest`,`VerifiedBuild`) VALUES
(167291,59943,71263),(167182,59944,71263),(167291,59945,71263),(167291,59946,71263);

UPDATE `creature_template` SET `ScriptName`='npc_harpy_departing_questgiver' WHERE `entry` IN(167219,167290,167291);
UPDATE `creature_template` SET `ScriptName`='npc_meredy_harpy_rescue',`npcflag`=`npcflag`|1 WHERE `entry`=167298;
UPDATE `creature_template` SET `ScriptName`='npc_harpy_rescue_companion' WHERE `entry` IN(167300,167301);
UPDATE `gameobject_template` SET `ScriptName`='go_harpy_totem_once_per_attempt' WHERE `entry`=350803;
UPDATE `creature_template` SET `ScriptName`='npc_harpy_rescue_enemy' WHERE `entry` IN(153964,155192,169162);
UPDATE `creature_template` SET `faction`=16 WHERE `entry` IN(155192,169162) AND `faction`=0;
UPDATE `creature_template` SET `faction`=35 WHERE `entry` IN(167298,167182,167300,167301) AND `faction`=0;
UPDATE `creature_template` SET `BaseAttackTime`=2000 WHERE `entry` IN(167300,167301) AND `BaseAttackTime`=0;
UPDATE `creature_template` SET `npcflag`=`npcflag`|2 WHERE `entry` IN(167219,167290,167291,167182);
INSERT IGNORE INTO `creature_template_addon` (`entry`,`auras`) VALUES (167298,'305513');
UPDATE `creature_template_addon` SET `auras`=CONCAT_WS(' ',NULLIF(`auras`,''),'305513')
WHERE `entry`=167298 AND FIND_IN_SET('305513',REPLACE(COALESCE(`auras`,''),' ',','))=0;

-- Exact static anchors. The camp departure clone167290 is not the starter167219.
UPDATE `creature` SET `position_x`=257.2604064941406,`position_y`=-2337.651123046875,`position_z`=81.06317138671875,`orientation`=5.754884243011475
WHERE `id`=167219 AND `map`=2175 AND `PhaseId`=15353;
UPDATE `creature` SET `position_x`=392.46875,`position_y`=-2440.225830078125,`position_z`=125.4717788696289,`orientation`=4.147569179534912
WHERE `id`=167290 AND `map`=2175 AND `PhaseId`=15354;
UPDATE `creature` SET `position_x`=391.2118225097656,`position_y`=-2443.717041015625,`position_z`=125.18903350830078,`orientation`=0.8295288681983948
WHERE `id`=167291 AND `map`=2175 AND `PhaseId`=15354;

-- Intro phase stops when59943 is accepted, as captured. Preserve its59942 reward gate.
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorType`,`ErrorTextId`,`ScriptName`,`Comment`)
SELECT 26,15353,10424,0,0,47,0,59943,74,0,1,0,0,'','Harpy Roost - Horde quest state'
WHERE NOT EXISTS (SELECT 1 FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=15353 AND `SourceEntry`=10424 AND `SourceId`=0 AND `ElseGroup`=0 AND `ConditionTypeOrReference`=47 AND `ConditionTarget`=0 AND `ConditionValue1`=59943 AND `ConditionValue2`=74 AND `NegativeCondition`=1);
INSERT IGNORE INTO `phase_area` (`AreaId`,`PhaseId`,`Comment`) VALUES
(10424,15354,'Harpy Roost - Shuja and Bo at the entrance'),
(10424,15357,'Harpy Roost - Herbert before rescue'),
(10424,15358,'Harpy Roost - Herbert after rescue; local compatibility mapping');
-- Entrance phase is available before all three accepts, and after any objective completes.
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorType`,`ErrorTextId`,`ScriptName`,`Comment`)
SELECT 26,15354,10424,0,0,6,0,67,0,0,0,0,0,'','Harpy Roost - Horde quest state'
WHERE NOT EXISTS (SELECT 1 FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=15354 AND `SourceEntry`=10424 AND `SourceId`=0 AND `ElseGroup`=0 AND `ConditionTypeOrReference`=6 AND `ConditionTarget`=0 AND `ConditionValue1`=67 AND `ConditionValue2`=0 AND `NegativeCondition`=0);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorType`,`ErrorTextId`,`ScriptName`,`Comment`)
SELECT 26,15354,10424,0,0,47,0,59943,74,0,0,0,0,'','Harpy Roost - Horde quest state'
WHERE NOT EXISTS (SELECT 1 FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=15354 AND `SourceEntry`=10424 AND `SourceId`=0 AND `ElseGroup`=0 AND `ConditionTypeOrReference`=47 AND `ConditionTarget`=0 AND `ConditionValue1`=59943 AND `ConditionValue2`=74 AND `NegativeCondition`=0);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorType`,`ErrorTextId`,`ScriptName`,`Comment`)
SELECT 26,15354,10424,0,0,47,0,59944,1,0,0,0,0,'','Harpy Roost - Horde quest state'
WHERE NOT EXISTS (SELECT 1 FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=15354 AND `SourceEntry`=10424 AND `SourceId`=0 AND `ElseGroup`=0 AND `ConditionTypeOrReference`=47 AND `ConditionTarget`=0 AND `ConditionValue1`=59944 AND `ConditionValue2`=1 AND `NegativeCondition`=0);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorType`,`ErrorTextId`,`ScriptName`,`Comment`)
SELECT 26,15354,10424,0,1,6,0,67,0,0,0,0,0,'','Harpy Roost - Horde quest state'
WHERE NOT EXISTS (SELECT 1 FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=15354 AND `SourceEntry`=10424 AND `SourceId`=0 AND `ElseGroup`=1 AND `ConditionTypeOrReference`=6 AND `ConditionTarget`=0 AND `ConditionValue1`=67 AND `ConditionValue2`=0 AND `NegativeCondition`=0);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorType`,`ErrorTextId`,`ScriptName`,`Comment`)
SELECT 26,15354,10424,0,1,47,0,59943,74,0,0,0,0,'','Harpy Roost - Horde quest state'
WHERE NOT EXISTS (SELECT 1 FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=15354 AND `SourceEntry`=10424 AND `SourceId`=0 AND `ElseGroup`=1 AND `ConditionTypeOrReference`=47 AND `ConditionTarget`=0 AND `ConditionValue1`=59943 AND `ConditionValue2`=74 AND `NegativeCondition`=0);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorType`,`ErrorTextId`,`ScriptName`,`Comment`)
SELECT 26,15354,10424,0,1,47,0,59945,1,0,0,0,0,'','Harpy Roost - Horde quest state'
WHERE NOT EXISTS (SELECT 1 FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=15354 AND `SourceEntry`=10424 AND `SourceId`=0 AND `ElseGroup`=1 AND `ConditionTypeOrReference`=47 AND `ConditionTarget`=0 AND `ConditionValue1`=59945 AND `ConditionValue2`=1 AND `NegativeCondition`=0);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorType`,`ErrorTextId`,`ScriptName`,`Comment`)
SELECT 26,15354,10424,0,2,6,0,67,0,0,0,0,0,'','Harpy Roost - Horde quest state'
WHERE NOT EXISTS (SELECT 1 FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=15354 AND `SourceEntry`=10424 AND `SourceId`=0 AND `ElseGroup`=2 AND `ConditionTypeOrReference`=6 AND `ConditionTarget`=0 AND `ConditionValue1`=67 AND `ConditionValue2`=0 AND `NegativeCondition`=0);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorType`,`ErrorTextId`,`ScriptName`,`Comment`)
SELECT 26,15354,10424,0,2,47,0,59943,74,0,0,0,0,'','Harpy Roost - Horde quest state'
WHERE NOT EXISTS (SELECT 1 FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=15354 AND `SourceEntry`=10424 AND `SourceId`=0 AND `ElseGroup`=2 AND `ConditionTypeOrReference`=47 AND `ConditionTarget`=0 AND `ConditionValue1`=59943 AND `ConditionValue2`=74 AND `NegativeCondition`=0);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorType`,`ErrorTextId`,`ScriptName`,`Comment`)
SELECT 26,15354,10424,0,2,47,0,59946,1,0,0,0,0,'','Harpy Roost - Horde quest state'
WHERE NOT EXISTS (SELECT 1 FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=15354 AND `SourceEntry`=10424 AND `SourceId`=0 AND `ElseGroup`=2 AND `ConditionTypeOrReference`=47 AND `ConditionTarget`=0 AND `ConditionValue1`=59946 AND `ConditionValue2`=1 AND `NegativeCondition`=0);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorType`,`ErrorTextId`,`ScriptName`,`Comment`)
SELECT 26,15354,10424,0,3,6,0,67,0,0,0,0,0,'','Harpy Roost - Horde quest state'
WHERE NOT EXISTS (SELECT 1 FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=15354 AND `SourceEntry`=10424 AND `SourceId`=0 AND `ElseGroup`=3 AND `ConditionTypeOrReference`=6 AND `ConditionTarget`=0 AND `ConditionValue1`=67 AND `ConditionValue2`=0 AND `NegativeCondition`=0);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorType`,`ErrorTextId`,`ScriptName`,`Comment`)
SELECT 26,15354,10424,0,3,47,0,59944,66,0,0,0,0,'','Harpy Roost - Horde quest state'
WHERE NOT EXISTS (SELECT 1 FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=15354 AND `SourceEntry`=10424 AND `SourceId`=0 AND `ElseGroup`=3 AND `ConditionTypeOrReference`=47 AND `ConditionTarget`=0 AND `ConditionValue1`=59944 AND `ConditionValue2`=66 AND `NegativeCondition`=0);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorType`,`ErrorTextId`,`ScriptName`,`Comment`)
SELECT 26,15354,10424,0,4,6,0,67,0,0,0,0,0,'','Harpy Roost - Horde quest state'
WHERE NOT EXISTS (SELECT 1 FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=15354 AND `SourceEntry`=10424 AND `SourceId`=0 AND `ElseGroup`=4 AND `ConditionTypeOrReference`=6 AND `ConditionTarget`=0 AND `ConditionValue1`=67 AND `ConditionValue2`=0 AND `NegativeCondition`=0);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorType`,`ErrorTextId`,`ScriptName`,`Comment`)
SELECT 26,15354,10424,0,4,47,0,59945,66,0,0,0,0,'','Harpy Roost - Horde quest state'
WHERE NOT EXISTS (SELECT 1 FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=15354 AND `SourceEntry`=10424 AND `SourceId`=0 AND `ElseGroup`=4 AND `ConditionTypeOrReference`=47 AND `ConditionTarget`=0 AND `ConditionValue1`=59945 AND `ConditionValue2`=66 AND `NegativeCondition`=0);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorType`,`ErrorTextId`,`ScriptName`,`Comment`)
SELECT 26,15354,10424,0,5,6,0,67,0,0,0,0,0,'','Harpy Roost - Horde quest state'
WHERE NOT EXISTS (SELECT 1 FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=15354 AND `SourceEntry`=10424 AND `SourceId`=0 AND `ElseGroup`=5 AND `ConditionTypeOrReference`=6 AND `ConditionTarget`=0 AND `ConditionValue1`=67 AND `ConditionValue2`=0 AND `NegativeCondition`=0);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorType`,`ErrorTextId`,`ScriptName`,`Comment`)
SELECT 26,15354,10424,0,5,47,0,59946,66,0,0,0,0,'','Harpy Roost - Horde quest state'
WHERE NOT EXISTS (SELECT 1 FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=15354 AND `SourceEntry`=10424 AND `SourceId`=0 AND `ElseGroup`=5 AND `ConditionTypeOrReference`=47 AND `ConditionTarget`=0 AND `ConditionValue1`=59946 AND `ConditionValue2`=66 AND `NegativeCondition`=0);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorType`,`ErrorTextId`,`ScriptName`,`Comment`)
SELECT 26,15357,10424,0,0,6,0,67,0,0,0,0,0,'','Harpy Roost - Horde quest state'
WHERE NOT EXISTS (SELECT 1 FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=15357 AND `SourceEntry`=10424 AND `SourceId`=0 AND `ElseGroup`=0 AND `ConditionTypeOrReference`=6 AND `ConditionTarget`=0 AND `ConditionValue1`=67 AND `ConditionValue2`=0 AND `NegativeCondition`=0);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorType`,`ErrorTextId`,`ScriptName`,`Comment`)
SELECT 26,15357,10424,0,0,47,0,59944,66,0,1,0,0,'','Harpy Roost - Horde quest state'
WHERE NOT EXISTS (SELECT 1 FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=15357 AND `SourceEntry`=10424 AND `SourceId`=0 AND `ElseGroup`=0 AND `ConditionTypeOrReference`=47 AND `ConditionTarget`=0 AND `ConditionValue1`=59944 AND `ConditionValue2`=66 AND `NegativeCondition`=1);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorType`,`ErrorTextId`,`ScriptName`,`Comment`)
SELECT 26,15357,10424,0,0,47,0,59943,74,0,0,0,0,'','Harpy Roost Herbert stage - intro accepted, complete or rewarded'
WHERE NOT EXISTS (SELECT 1 FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=15357 AND `SourceEntry`=10424 AND `SourceId`=0 AND `ElseGroup`=0 AND `ConditionTypeOrReference`=47 AND `ConditionTarget`=0 AND `ConditionValue1`=59943 AND `ConditionValue2`=74 AND `NegativeCondition`=0);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorType`,`ErrorTextId`,`ScriptName`,`Comment`)
SELECT 26,15358,10424,0,0,6,0,67,0,0,0,0,0,'','Harpy Roost - Horde quest state'
WHERE NOT EXISTS (SELECT 1 FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=15358 AND `SourceEntry`=10424 AND `SourceId`=0 AND `ElseGroup`=0 AND `ConditionTypeOrReference`=6 AND `ConditionTarget`=0 AND `ConditionValue1`=67 AND `ConditionValue2`=0 AND `NegativeCondition`=0);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorType`,`ErrorTextId`,`ScriptName`,`Comment`)
SELECT 26,15358,10424,0,0,47,0,59944,66,0,0,0,0,'','Harpy Roost - Horde quest state'
WHERE NOT EXISTS (SELECT 1 FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=15358 AND `SourceEntry`=10424 AND `SourceId`=0 AND `ElseGroup`=0 AND `ConditionTypeOrReference`=47 AND `ConditionTarget`=0 AND `ConditionValue1`=59944 AND `ConditionValue2`=66 AND `NegativeCondition`=0);
-- Phase15358 post-rescue binding is a server compatibility choice; capture adds no new phase at rescue.
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`MovementType`,`VerifiedBuild`)
SELECT @CGUID+2,167298,2175,10424,10528,'0',0,15357,0,-1,0,0,495.4114685058594,-2354.564208984375,163.1870574951172,4.638272285461426,120,0,0,0,71263
WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=@CGUID+2)
 AND NOT EXISTS (SELECT 1 FROM `creature` WHERE `id`=167298 AND `map`=2175 AND `PhaseId`=15357);
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`wander_distance`,`currentwaypoint`,`MovementType`,`VerifiedBuild`)
SELECT @CGUID+3,167182,2175,10424,10528,'0',0,15358,0,-1,0,0,393.23089599609375,-2442.885498046875,125.91737365722656,2.835231065750122,120,0,0,0,71263
WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=@CGUID+3)
 AND NOT EXISTS (SELECT 1 FROM `creature` WHERE `id`=167182 AND `map`=2175 AND `PhaseId`=15358);

-- Captured native gossip menu25558, option52949 and BroadcastText195056.
-- npc_text identity is a local allocation only if the native text is not already indexed.
INSERT IGNORE INTO `npc_text` (`ID`,`Probability0`,`BroadcastTextID0`,`VerifiedBuild`) VALUES(@HNTEXT,1,195056,71263);
INSERT IGNORE INTO `gossip_menu` (`MenuID`,`TextID`,`VerifiedBuild`) VALUES(25558,@HNTEXT,71263);
INSERT IGNORE INTO `creature_template_gossip` (`CreatureID`,`MenuID`,`VerifiedBuild`) VALUES(167298,25558,71263);
INSERT INTO `gossip_menu_option` (`MenuID`,`OptionID`,`GossipOptionID`,`OptionNpc`,`OptionText`,`ActionMenuID`,`ActionPoiID`,`BoxCoded`,`BoxMoney`,`BoxText`,`VerifiedBuild`) VALUES
(25558,0,52949,0,'I will fight off the harpies. Can you use your magic to break free?',0,0,0,0,'',71263)
ON DUPLICATE KEY UPDATE `GossipOptionID`=VALUES(`GossipOptionID`);
INSERT INTO `gossip_menu_option_locale` (`MenuID`,`OptionID`,`Locale`,`OptionText`,`BoxText`) VALUES
(25558,0,'ruRU','Я буду отбиваться от гарпий. Можешь освободиться с помощью магии?','')
ON DUPLICATE KEY UPDATE `OptionText`=VALUES(`OptionText`),`BoxText`=VALUES(`BoxText`);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorType`,`ErrorTextId`,`ScriptName`,`Comment`)
SELECT 15,25558,0,0,0,47,0,59944,8,0,0,0,0,'','Harpy Roost - Horde quest state'
WHERE NOT EXISTS (SELECT 1 FROM `conditions` WHERE `SourceTypeOrReferenceId`=15 AND `SourceGroup`=25558 AND `SourceEntry`=0 AND `SourceId`=0 AND `ElseGroup`=0 AND `ConditionTypeOrReference`=47 AND `ConditionTarget`=0 AND `ConditionValue1`=59944 AND `ConditionValue2`=8 AND `NegativeCondition`=0);
DELETE FROM `conversation_actors` WHERE `ConversationId` IN(14559,14560,14573,14572);
DELETE FROM `conversation_template` WHERE `Id` IN(14559,14560,14573,14572);
INSERT INTO `conversation_template` (`Id`,`FirstLineId`,`TextureKitId`,`Flags`,`ScriptName`,`VerifiedBuild`) VALUES
(14559,36478,0,0,'',71263),
(14560,36480,0,0,'',71263),
(14572,36484,0,0,'',71263),
(14573,36486,0,0,'',71263);
INSERT INTO `conversation_actors` (`ConversationId`,`ConversationActorId`,`ConversationActorGuid`,`Idx`,`CreatureId`,`CreatureDisplayInfoId`,`NoActorObject`,`ActivePlayerObject`,`VerifiedBuild`) VALUES
(14559,76392,0,0,0,0,0,0,71263),
(14559,76393,0,1,0,0,0,0,71263),
(14560,76393,0,0,0,0,0,0,71263),
(14560,76394,0,1,0,0,0,0,71263),
(14572,76401,0,0,167300,96318,0,0,71263),
(14572,76402,0,1,167301,96315,0,0,71263),
(14573,76401,0,0,167300,96318,0,0,71263),
(14573,76402,0,1,167301,96315,0,0,71263);
DELETE FROM `conversation_line_template` WHERE `Id` IN(36478,36479,36480,36481,36484,36485,36486,36487,36488);
INSERT INTO `conversation_line_template` (`Id`,`UiCameraID`,`ActorIdx`,`Flags`,`ChatType`,`VerifiedBuild`) VALUES
(36478,0,0,0,0,71263),
(36479,0,1,0,0,71263),
(36480,0,0,0,0,71263),
(36481,0,1,0,0,71263),
(36484,0,0,0,0,71263),
(36485,0,1,0,0,71263),
(36486,0,0,0,0,71263),
(36487,0,0,0,0,71263),
(36488,0,1,0,0,71263);

-- Restore five missing Horde totems at their captured native positions.
-- Preserve the existing350803 template lock/interaction data and team phase15355.
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`VerifiedBuild`)
SELECT @HOGUID+0,350803,2175,10424,10528,'0',0,15355,0,-1,430.5260314941406,-2487.46533203125,142.30130004882812,1.5873618125915527,src.`rotation0`,src.`rotation1`,src.`rotation2`,src.`rotation3`,src.`spawntimesecs`,src.`animprogress`,1,71263
FROM `gameobject` src WHERE src.`id`=327146 AND src.`map`=2175
 AND ABS(src.`position_x`-(430.5260314941406))<0.02 AND ABS(src.`position_y`-(-2487.46533203125))<0.02 AND ABS(src.`position_z`-(142.30130004882812))<0.02
 AND NOT EXISTS (SELECT 1 FROM `gameobject` existing WHERE existing.`guid`=@HOGUID+0)
 AND NOT EXISTS (SELECT 1 FROM `gameobject` existing WHERE existing.`id`=350803 AND existing.`map`=2175 AND ABS(existing.`position_x`-(430.5260314941406))<0.02 AND ABS(existing.`position_y`-(-2487.46533203125))<0.02 AND ABS(existing.`position_z`-(142.30130004882812))<0.02);
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`VerifiedBuild`)
SELECT @HOGUID+1,350803,2175,10424,10528,'0',0,15355,0,-1,465.7204895019531,-2508.295166015625,147.41041564941406,3.1572179794311523,src.`rotation0`,src.`rotation1`,src.`rotation2`,src.`rotation3`,src.`spawntimesecs`,src.`animprogress`,1,71263
FROM `gameobject` src WHERE src.`id`=327146 AND src.`map`=2175
 AND ABS(src.`position_x`-(465.7204895019531))<0.02 AND ABS(src.`position_y`-(-2508.295166015625))<0.02 AND ABS(src.`position_z`-(147.41041564941406))<0.02
 AND NOT EXISTS (SELECT 1 FROM `gameobject` existing WHERE existing.`guid`=@HOGUID+1)
 AND NOT EXISTS (SELECT 1 FROM `gameobject` existing WHERE existing.`id`=350803 AND existing.`map`=2175 AND ABS(existing.`position_x`-(465.7204895019531))<0.02 AND ABS(existing.`position_y`-(-2508.295166015625))<0.02 AND ABS(existing.`position_z`-(147.41041564941406))<0.02);
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`VerifiedBuild`)
SELECT @HOGUID+2,350803,2175,10424,10528,'0',0,15355,0,-1,502.0,-2589.651123046875,155.43301391601562,1.9406803846359253,src.`rotation0`,src.`rotation1`,src.`rotation2`,src.`rotation3`,src.`spawntimesecs`,src.`animprogress`,1,71263
FROM `gameobject` src WHERE src.`id`=327146 AND src.`map`=2175
 AND ABS(src.`position_x`-(502.0))<0.02 AND ABS(src.`position_y`-(-2589.651123046875))<0.02 AND ABS(src.`position_z`-(155.43301391601562))<0.02
 AND NOT EXISTS (SELECT 1 FROM `gameobject` existing WHERE existing.`guid`=@HOGUID+2)
 AND NOT EXISTS (SELECT 1 FROM `gameobject` existing WHERE existing.`id`=350803 AND existing.`map`=2175 AND ABS(existing.`position_x`-(502.0))<0.02 AND ABS(existing.`position_y`-(-2589.651123046875))<0.02 AND ABS(existing.`position_z`-(155.43301391601562))<0.02);
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`VerifiedBuild`)
SELECT @HOGUID+3,350803,2175,10424,10528,'0',0,15355,0,-1,552.9340209960938,-2513.6650390625,154.2525177001953,3.795985698699951,src.`rotation0`,src.`rotation1`,src.`rotation2`,src.`rotation3`,src.`spawntimesecs`,src.`animprogress`,1,71263
FROM `gameobject` src WHERE src.`id`=327146 AND src.`map`=2175
 AND ABS(src.`position_x`-(552.9340209960938))<0.02 AND ABS(src.`position_y`-(-2513.6650390625))<0.02 AND ABS(src.`position_z`-(154.2525177001953))<0.02
 AND NOT EXISTS (SELECT 1 FROM `gameobject` existing WHERE existing.`guid`=@HOGUID+3)
 AND NOT EXISTS (SELECT 1 FROM `gameobject` existing WHERE existing.`id`=350803 AND existing.`map`=2175 AND ABS(existing.`position_x`-(552.9340209960938))<0.02 AND ABS(existing.`position_y`-(-2513.6650390625))<0.02 AND ABS(existing.`position_z`-(154.2525177001953))<0.02);
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,`terrainSwapMap`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation0`,`rotation1`,`rotation2`,`rotation3`,`spawntimesecs`,`animprogress`,`state`,`VerifiedBuild`)
SELECT @HOGUID+4,350803,2175,10424,10528,'0',0,15355,0,-1,481.75,-2452.32470703125,152.03143310546875,0.1265053153038025,src.`rotation0`,src.`rotation1`,src.`rotation2`,src.`rotation3`,src.`spawntimesecs`,src.`animprogress`,1,71263
FROM `gameobject` src WHERE src.`id`=327146 AND src.`map`=2175
 AND ABS(src.`position_x`-(481.75))<0.02 AND ABS(src.`position_y`-(-2452.32470703125))<0.02 AND ABS(src.`position_z`-(152.03143310546875))<0.02
 AND NOT EXISTS (SELECT 1 FROM `gameobject` existing WHERE existing.`guid`=@HOGUID+4)
 AND NOT EXISTS (SELECT 1 FROM `gameobject` existing WHERE existing.`id`=350803 AND existing.`map`=2175 AND ABS(existing.`position_x`-(481.75))<0.02 AND ABS(existing.`position_y`-(-2452.32470703125))<0.02 AND ABS(existing.`position_z`-(152.03143310546875))<0.02);

-- Real tracking IDs1945358..1945362 are decoded from Horde QuestPOIUpdateResponse.
-- The completed-visual/state configuration mirrors existing Alliance totems.
-- This is native quest spawn tracking; no separate player counter table is added.
DROP TEMPORARY TABLE IF EXISTS `horde_harpy_tracking`;
CREATE TEMPORARY TABLE `horde_harpy_tracking` (`TrackingId` int unsigned NOT NULL,`SpawnId` bigint unsigned NOT NULL,PRIMARY KEY(`TrackingId`),UNIQUE KEY(`SpawnId`));
INSERT INTO `horde_harpy_tracking` SELECT 1945358,g.`guid` FROM `gameobject` g WHERE g.`id`=350803 AND g.`map`=2175 AND ABS(g.`position_x`-(430.5260314941406))<0.02 AND ABS(g.`position_y`-(-2487.46533203125))<0.02 AND ABS(g.`position_z`-(142.30130004882812))<0.02;
INSERT INTO `horde_harpy_tracking` SELECT 1945359,g.`guid` FROM `gameobject` g WHERE g.`id`=350803 AND g.`map`=2175 AND ABS(g.`position_x`-(465.7204895019531))<0.02 AND ABS(g.`position_y`-(-2508.295166015625))<0.02 AND ABS(g.`position_z`-(147.41041564941406))<0.02;
INSERT INTO `horde_harpy_tracking` SELECT 1945360,g.`guid` FROM `gameobject` g WHERE g.`id`=350803 AND g.`map`=2175 AND ABS(g.`position_x`-(502.0))<0.02 AND ABS(g.`position_y`-(-2589.651123046875))<0.02 AND ABS(g.`position_z`-(155.43301391601562))<0.02;
INSERT INTO `horde_harpy_tracking` SELECT 1945361,g.`guid` FROM `gameobject` g WHERE g.`id`=350803 AND g.`map`=2175 AND ABS(g.`position_x`-(552.9340209960938))<0.02 AND ABS(g.`position_y`-(-2513.6650390625))<0.02 AND ABS(g.`position_z`-(154.2525177001953))<0.02;
INSERT INTO `horde_harpy_tracking` SELECT 1945362,g.`guid` FROM `gameobject` g WHERE g.`id`=350803 AND g.`map`=2175 AND ABS(g.`position_x`-(481.75))<0.02 AND ABS(g.`position_y`-(-2452.32470703125))<0.02 AND ABS(g.`position_z`-(152.03143310546875))<0.02;
DELETE proposed FROM `horde_harpy_tracking` proposed
WHERE EXISTS(SELECT 1 FROM `spawn_tracking` existing WHERE existing.`SpawnType`=1 AND existing.`SpawnId`=proposed.`SpawnId` AND existing.`SpawnTrackingId`<>proposed.`TrackingId`)
 OR EXISTS(SELECT 1 FROM `spawn_tracking` existing WHERE existing.`SpawnTrackingId`=proposed.`TrackingId` AND (existing.`SpawnType`<>1 OR existing.`SpawnId`<>proposed.`SpawnId`));
INSERT IGNORE INTO `spawn_tracking_template` (`SpawnTrackingId`,`MapId`,`PhaseId`,`PhaseGroup`,`PhaseUseFlags`,`VerifiedBuild`)
SELECT `TrackingId`,2175,15355,0,0,71263 FROM `horde_harpy_tracking`;
INSERT IGNORE INTO `spawn_tracking_quest_objective` (`SpawnTrackingId`,`QuestObjectiveId`,`VerifiedBuild`)
SELECT `TrackingId`,397286,71263 FROM `horde_harpy_tracking`;
INSERT INTO `spawn_tracking` (`SpawnTrackingId`,`SpawnType`,`SpawnId`,`QuestObjectiveIds`)
SELECT `TrackingId`,1,`SpawnId`,'397286' FROM `horde_harpy_tracking`
ON DUPLICATE KEY UPDATE `QuestObjectiveIds`=VALUES(`QuestObjectiveIds`);
INSERT IGNORE INTO `spawn_tracking_state` (`SpawnType`,`SpawnId`,`State`,`Visible`)
SELECT 1,`SpawnId`,0,1 FROM `horde_harpy_tracking`;
INSERT IGNORE INTO `spawn_tracking_state` (`SpawnType`,`SpawnId`,`State`,`Visible`,`StateWorldEffects`)
SELECT 1,`SpawnId`,1,1,'2099' FROM `horde_harpy_tracking`;
INSERT IGNORE INTO `spawn_tracking_state` (`SpawnType`,`SpawnId`,`State`,`Visible`,`StateSpellVisualId`)
SELECT 1,`SpawnId`,2,1,95449 FROM `horde_harpy_tracking`;
DROP TEMPORARY TABLE `horde_harpy_tracking`;

-- Exact Horde ruRU query/reward texts for these four quests only.
-- Repair85679 is handled separately; no Alliance strings are copied or translated here.
INSERT INTO `quest_template_locale` (`ID`,`locale`,`LogTitle`,`LogDescription`,`QuestDescription`,`AreaDescription`,`PortraitGiverText`,`PortraitGiverName`,`PortraitTurnInText`,`PortraitTurnInName`,`QuestCompletionLog`,`VerifiedBuild`) VALUES
(59943,'ruRU','Ужасные гарпии','Встретьтесь с Бо у гнездовья гарпий.','Огры собираются принести остальных членов экспедиции в жертву, чтобы провести темный ритуал и подчинить Калесгоса, лидера синих драконов.\n\nПохоже, одного из выживших увели к холмам на севере отсюда. Бо отправился туда на разведку.\n\nПойдем посмотрим, что он выяснил.','','','','','','Встретьтесь с Бо у гнездовья гарпий.',71263),
(59944,'ruRU','Спасение Герберта Темного Взрыва','Остановите некромантический ритуал гарпий и освободите Герберта Темного Взрыва.','Гарпии собираются принести в жертву мага экспедиции, Отрекшегося по имени Герберт Темный Взрыв.\n\nГерберт... не отличается высокими принципами, но всегда радеет за Орду. Его магия поможет нам против огров.\n\nИдем.','','','','','','Встретьтесь с Гербертом Темным Взрывом у входа в гнездовье гарпий.',71263),
(59945,'ruRU','Смерть гарпиям!','Убейте $1oa |4гарпию и ее:гарпий и их:гарпий и их; союзников.','Гарпии с ограми заодно. Их прибывает все больше и больше – они собираются напасть на наш лагерь.\n\nНадо убить столько, сколько сможем, чтобы предотвратить нападение.\n\nМожет, они наконец усвоят, что не надо трогать Орду.','','','','','','',71263),
(59946,'ruRU','Уничтожение тотемов','Подожгите $1oa |4тотем:тотема:тотемов; гарпий.','Гарпии повсюду установили темные тотемы, которые подпитывают их силы.\n\nЧтобы лишить врага этой силы, нужно их все уничтожить.\n\nВозьми факел и сожги тотемы на своем пути. Мы получим большое преимущество, если ослабим гарпий еще перед битвой.','','Гарпии черпают силу в этих тотемах. Их нужно уничтожить!','Тотем гарпий','','','',71263)
ON DUPLICATE KEY UPDATE `LogTitle`=VALUES(`LogTitle`),`LogDescription`=VALUES(`LogDescription`),`QuestDescription`=VALUES(`QuestDescription`),`AreaDescription`=VALUES(`AreaDescription`),`PortraitGiverText`=VALUES(`PortraitGiverText`),`PortraitGiverName`=VALUES(`PortraitGiverName`),`PortraitTurnInText`=VALUES(`PortraitTurnInText`),`PortraitTurnInName`=VALUES(`PortraitTurnInName`),`QuestCompletionLog`=VALUES(`QuestCompletionLog`),`VerifiedBuild`=VALUES(`VerifiedBuild`);
INSERT INTO `quest_offer_reward_locale` (`ID`,`locale`,`RewardText`,`VerifiedBuild`) VALUES
(59943,'ruRU','Я нашел пропавшего члена экспедиции... но сейчас у нас есть проблемы поважнее.',71263),
(59944,'ruRU','Спасибо за спасение! Им позарез нужны жертвы, раз они решили использовать того, кто уже умер.\n\nЕсли какой-то ритуалист и вытянет из меня жизненную силу, это буду я!',71263),
(59945,'ruRU','Кажется, гарпии отступают к себе в гнездовье. Это даст нам время остановить огров.',71263),
(59946,'ruRU','Без своих тотемов гарпии ослабеют. Будем надеяться, теперь они научатся держаться от Орды подальше.',71263)
ON DUPLICATE KEY UPDATE `RewardText`=VALUES(`RewardText`),`VerifiedBuild`=VALUES(`VerifiedBuild`);

-- Captured Bloodbeak jumps: velocity50yd/s, parabolic height2m.
-- Native jump-charge effect317559 uses params365; landing triggers317561.
INSERT IGNORE INTO `jump_charge_params`
(`id`,`speed`,`treatSpeedAsMoveTimeSeconds`,`unlimitedSpeed`,`minHeight`,`maxHeight`,
`spellVisualId`,`progressCurveId`,`parabolicCurveId`,`triggerSpellId`)
VALUES (365,50,0,0,2,NULL,NULL,NULL,NULL,317561);

-- Re-evaluate the captured entrance/rescue phases when native objectives finish.
-- Alliance: rescue Meredy, cull harpies, burn totems.
-- Horde: rescue Herbert, cull harpies, burn totems.
-- Preserve any existing spell, conversation, event and zone-aura effects.
INSERT INTO `quest_objectives_completion_effect` (`ObjectiveID`, `UpdatePhaseShift`) VALUES
(389775, 1),
(389603, 1),
(389809, 1),
(397282, 1),
(397284, 1),
(397286, 1)
ON DUPLICATE KEY UPDATE `UpdatePhaseShift`=VALUES(`UpdatePhaseShift`);

-- Exact ruRU fields captured in Retail build71263.
-- Alliance327146: packet10636, SHA256 aa30110d7b20ee4eea97971349ae2016c46fd321503b54a5047ebde8e89f48ea.
-- Horde350803: packet11448, SHA256 46d3c3ca53809569b9f69b7e606a30d0017231019aac11adb55315b3cb7654c6.
-- Both fields are captured text, including cast-bar caption; no fallback translation.
INSERT INTO `gameobject_template_locale` (`entry`,`locale`,`name`,`castBarCaption`,`VerifiedBuild`) VALUES
(327146,'ruRU','Тотем гарпий','Поджигание',71263),
(350803,'ruRU','Тотем гарпий','Поджигание',71263)
ON DUPLICATE KEY UPDATE `name`=VALUES(`name`),`castBarCaption`=VALUES(`castBarCaption`),`VerifiedBuild`=VALUES(`VerifiedBuild`);

-- Native BroadcastText and object-sound bindings from Retail 71263.
-- Preserve the exact ruRU fallback and native English hotfix text.
-- SoundPlayType 1 uses the speaking NPC as both source and sound anchor.
-- Only the20 identified rows are replaced; other groups/locales are retained.
DELETE FROM `creature_text` WHERE (`CreatureID`,`GroupID`,`ID`) IN (
(152571,0,0),
(152571,0,1),
(152571,0,2),
(152571,0,3),
(152571,0,4),
(152571,1,0),
(152843,1,0),
(152843,1,1),
(153211,0,0),
(153211,1,0),
(155192,0,0),
(155192,1,0),
(155192,1,1),
(155192,1,2),
(156833,0,0),
(156986,0,0),
(156986,1,0),
(167290,0,0),
(167298,0,0),
(167298,1,0));
INSERT INTO `creature_text` (`CreatureID`,`GroupID`,`ID`,`Text`,`Type`,`Language`,`Probability`,`Emote`,`Duration`,`Sound`,`SoundPlayType`,`BroadcastTextId`,`TextRange`,`comment`) VALUES
(152571,0,0,'I will savor your flesh!',12,0,100,0,0,150245,1,176089,0,'Harpy Roost - Retail 71263 object sound and native BroadcastText'),
(152571,0,1,'Fresh meat!',12,0,100,0,0,150250,1,176094,0,'Harpy Roost - Retail 71263 object sound and native BroadcastText'),
(152571,0,2,'You will sate my hunger!',12,0,100,0,0,150249,1,176093,0,'Harpy Roost - Retail 71263 object sound and native BroadcastText'),
(152571,0,3,'We feast well tonight!',12,0,100,0,0,150248,1,176092,0,'Harpy Roost - Retail 71263 object sound and native BroadcastText'),
(152571,0,4,'More for dinner!',12,0,100,0,0,150246,1,176090,0,'Harpy Roost - Retail 71263 object sound and native BroadcastText'),
(152571,1,0,'Just... a nibble...',12,0,100,0,0,150254,1,176099,0,'Harpy Roost - Retail 71263 object sound and native BroadcastText'),
(152843,1,0,'Just... a nibble...',12,0,100,0,0,150254,1,176099,0,'Harpy Roost - Retail 71263 object sound and native BroadcastText'),
(152843,1,1,'You... would''ve been... delicious...',12,0,100,0,0,150255,1,176100,0,'Harpy Roost - Retail 71263 object sound and native BroadcastText'),
(153211,0,0,'I''ll cast a spell tae get meself outta here. Keep the harpies off of me!',12,0,100,0,0,152953,1,177026,0,'Harpy Roost - Retail 71263 object sound and native BroadcastText'),
(153211,1,0,'Hah! There! Come on, let''s get outta here while we can!',12,0,100,0,0,152954,1,177088,0,'Harpy Roost - Retail 71263 object sound and native BroadcastText'),
(155192,0,0,'You will sate my hunger!',12,0,100,0,0,150249,1,176093,0,'Harpy Roost - Retail 71263 object sound and native BroadcastText'),
(155192,1,0,'You... would''ve been... delicious...',12,0,100,0,0,150255,1,176100,0,'Harpy Roost - Retail 71263 object sound and native BroadcastText'),
(155192,1,1,'Just... a nibble...',12,0,100,0,0,150254,1,176099,0,'Harpy Roost - Retail 71263 object sound and native BroadcastText'),
(155192,1,2,'I only... wanted... a bite...',12,0,100,0,0,150252,1,176097,0,'Harpy Roost - Retail 71263 object sound and native BroadcastText'),
(156833,0,0,'Kee-La and I will scout ahead. We''ll meet you to the north, just outside the harpy den.',12,0,100,0,0,153031,1,178840,0,'Harpy Roost - Retail 71263 object sound and native BroadcastText'),
(156986,0,0,'Me gonna bring you to boss!',12,0,100,0,0,150270,1,178953,0,'Harpy Roost - Retail 71263 object sound and native BroadcastText'),
(156986,1,0,'Boss... counting... on me...',12,0,100,0,0,150272,1,178954,0,'Harpy Roost - Retail 71263 object sound and native BroadcastText'),
(167290,0,0,'I will join Bo farther north, where the harpies roost. Meet me there.',12,0,100,0,0,157157,1,196484,0,'Harpy Roost - Retail 71263 object sound and native BroadcastText'),
(167298,0,0,'A shame I must break such a fascinating spell. Keep the harpies away from me!',12,0,100,0,0,157187,1,196511,0,'Harpy Roost - Retail 71263 object sound and native BroadcastText'),
(167298,1,0,'I''m free! Hahaha! Ahem. Let''s make ourselves scarce, shall we?',12,0,100,0,0,157190,1,196516,0,'Harpy Roost - Retail 71263 object sound and native BroadcastText');
INSERT INTO `creature_text_locale` (`CreatureID`,`GroupID`,`ID`,`Locale`,`Text`) VALUES
(152571,0,0,'ruRU','Я полакомлюсь твоим мясом!'),
(152571,0,1,'ruRU','Свежее мясо!'),
(152571,0,2,'ruRU','Ты утолишь мой голод!'),
(152571,0,3,'ruRU','Ужин будет плотный!'),
(152571,0,4,'ruRU','А вот и ужин!'),
(152571,1,0,'ruRU','Мне бы... хоть кусочек...'),
(152843,1,0,'ruRU','Мне бы... хоть кусочек...'),
(152843,1,1,'ruRU','Так хотелось... попробовать...'),
(153211,0,0,'ruRU','Я освобожусь с помощью магии. Вы только гарпий отгоняйте!'),
(153211,1,0,'ruRU','Ха! Вот так! Идем, надо поскорее убираться отсюда!'),
(155192,0,0,'ruRU','Ты утолишь мой голод!'),
(155192,1,0,'ruRU','Так хотелось... попробовать...'),
(155192,1,1,'ruRU','Мне бы... хоть кусочек...'),
(155192,1,2,'ruRU','Мне бы... только... кусочек...'),
(156833,0,0,'ruRU','Мы с Кии-Ла пойдем вперед. Встретимся к северу отсюда у логова гарпий.'),
(156986,0,0,'ruRU','Притащу тебя к боссу!'),
(156986,1,0,'ruRU','Босс... рассчитывает... на меня...'),
(167290,0,0,'ruRU','Я отправлюсь к Бо, на север, где живут гарпии. Встретимся там.'),
(167298,0,0,'ruRU','Жаль прерывать такое интересное заклинание. Не подпускай ко мне гарпий!'),
(167298,1,0,'ruRU','Ха-ха-ха... Свобода! Кхм... Ну что, не пора ли нам удалиться?')
ON DUPLICATE KEY UPDATE `Text`=VALUES(`Text`);

-- Missing Horde static roles use proposed server GUIDs, not local deployment IDs.
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`StringId`,`VerifiedBuild`)
SELECT @CGUID+4,167219,2175,10424,10528,'0',15353,257.2604064941406,-2337.651123046875,81.06317138671875,5.754884243011475,120,'exiles_reach_harpy_intro_167219',71263
WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=@CGUID+4)
 AND NOT EXISTS (SELECT 1 FROM `creature` WHERE `id`=167219 AND `map`=2175 AND `PhaseId`=15353);
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`StringId`,`VerifiedBuild`)
SELECT @CGUID+5,167290,2175,10424,10528,'0',15354,392.46875,-2440.225830078125,125.4717788696289,4.147569179534912,120,'exiles_reach_harpy_mission_167290',71263
WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=@CGUID+5)
 AND NOT EXISTS (SELECT 1 FROM `creature` WHERE `id`=167290 AND `map`=2175 AND `PhaseId`=15354);
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`spawntimesecs`,`StringId`,`VerifiedBuild`)
SELECT @CGUID+6,167291,2175,10424,10528,'0',15354,391.2118225097656,-2443.717041015625,125.18903350830078,0.8295288681983948,120,'exiles_reach_harpy_mission_167291',71263
WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `guid`=@CGUID+6)
 AND NOT EXISTS (SELECT 1 FROM `creature` WHERE `id`=167291 AND `map`=2175 AND `PhaseId`=15354);

-- Stable semantic roles let C++ find unique static actors without numeric GUIDs.
UPDATE `creature` SET `StringId`='exiles_reach_harpy_intro_156833' WHERE `id`=156833 AND `map`=2175 AND `PhaseId`=13809;
UPDATE `creature` SET `StringId`='exiles_reach_harpy_intro_156804' WHERE `id`=156804 AND `map`=2175 AND `PhaseId`=13809;
UPDATE `creature` SET `StringId`='exiles_reach_harpy_mission_156859' WHERE `id`=156859 AND `map`=2175 AND `PhaseId`=13811;
UPDATE `creature` SET `StringId`='exiles_reach_harpy_mission_156860' WHERE `id`=156860 AND `map`=2175 AND `PhaseId`=13811;
UPDATE `creature` SET `StringId`='exiles_reach_harpy_intro_167219' WHERE `id`=167219 AND `map`=2175 AND `PhaseId`=15353;
UPDATE `creature` SET `StringId`='exiles_reach_harpy_mission_167290' WHERE `id`=167290 AND `map`=2175 AND `PhaseId`=15354;
UPDATE `creature` SET `StringId`='exiles_reach_harpy_mission_167291' WHERE `id`=167291 AND `map`=2175 AND `PhaseId`=15354;

-- Resolve static conversation actor defaults through the same semantic roles.
UPDATE `conversation_actors` SET `ConversationActorGuid`=COALESCE((SELECT `guid` FROM `creature` WHERE `map`=2175 AND `StringId`='exiles_reach_harpy_mission_156860' ORDER BY `guid` LIMIT 1),0) WHERE `ConversationId`=12109 AND `ConversationActorId`=71470;
UPDATE `conversation_actors` SET `ConversationActorGuid`=COALESCE((SELECT `guid` FROM `creature` WHERE `map`=2175 AND `StringId`='exiles_reach_harpy_mission_156859' ORDER BY `guid` LIMIT 1),0) WHERE `ConversationId`=12109 AND `ConversationActorId`=71471;
UPDATE `conversation_actors` SET `ConversationActorGuid`=COALESCE((SELECT `guid` FROM `creature` WHERE `map`=2175 AND `StringId`='exiles_reach_harpy_mission_156859' ORDER BY `guid` LIMIT 1),0) WHERE `ConversationId`=12115 AND `ConversationActorId`=71478;
UPDATE `conversation_actors` SET `ConversationActorGuid`=COALESCE((SELECT `guid` FROM `creature` WHERE `map`=2175 AND `StringId`='exiles_reach_harpy_mission_156860' ORDER BY `guid` LIMIT 1),0) WHERE `ConversationId`=12115 AND `ConversationActorId`=71479;
UPDATE `conversation_actors` SET `ConversationActorGuid`=COALESCE((SELECT `guid` FROM `creature` WHERE `map`=2175 AND `StringId`='exiles_reach_harpy_mission_167291' ORDER BY `guid` LIMIT 1),0) WHERE `ConversationId`=14559 AND `ConversationActorId`=76392;
UPDATE `conversation_actors` SET `ConversationActorGuid`=COALESCE((SELECT `guid` FROM `creature` WHERE `map`=2175 AND `StringId`='exiles_reach_harpy_mission_167290' ORDER BY `guid` LIMIT 1),0) WHERE `ConversationId`=14559 AND `ConversationActorId`=76393;
UPDATE `conversation_actors` SET `ConversationActorGuid`=COALESCE((SELECT `guid` FROM `creature` WHERE `map`=2175 AND `StringId`='exiles_reach_harpy_mission_167290' ORDER BY `guid` LIMIT 1),0) WHERE `ConversationId`=14560 AND `ConversationActorId`=76393;
UPDATE `conversation_actors` SET `ConversationActorGuid`=COALESCE((SELECT `guid` FROM `creature` WHERE `map`=2175 AND `StringId`='exiles_reach_harpy_mission_167291' ORDER BY `guid` LIMIT 1),0) WHERE `ConversationId`=14560 AND `ConversationActorId`=76394;

-- Ordinary combat speech is added by 9999_99_99_40_world.sql. Keep its
-- caster/spawn/callback guards authoritative across the entire update order;
-- this prerequisite must not convert AIs or rewrite existing SmartAI actions.

-- Message to Base (55882): Alliance group departure after Harpy Roost.
-- Requires the Harpy Roost implementation and its rescued Meredy phase13328.
-- Retail build71263, capture SHA2566607bf3419655f5e5e74f714c9be94bd67f73aa380a74ad30a95538efb953d45.

INSERT IGNORE INTO `creature_queststarter` (`id`,`quest`,`VerifiedBuild`) VALUES (156859,55882,71263);
INSERT IGNORE INTO `creature_questender` (`id`,`quest`,`VerifiedBuild`) VALUES (245394,55882,71263);

-- Require all three completed Harpy Roost quests on every existing OR branch.
INSERT IGNORE INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`Comment`)
SELECT 19,0,55882,0,`g`.`ElseGroup`,47,0,55763,64,0,0,'Message to Base requires quest 55763 rewarded'
FROM (SELECT DISTINCT `ElseGroup` FROM `conditions` WHERE `SourceTypeOrReferenceId`=19 AND `SourceGroup`=0 AND `SourceEntry`=55882 AND `SourceId`=0
 UNION SELECT 0 WHERE NOT EXISTS (SELECT 1 FROM `conditions` WHERE `SourceTypeOrReferenceId`=19 AND `SourceGroup`=0 AND `SourceEntry`=55882 AND `SourceId`=0)) AS `g`;
INSERT IGNORE INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`Comment`)
SELECT 19,0,55882,0,`g`.`ElseGroup`,47,0,55764,64,0,0,'Message to Base requires quest 55764 rewarded'
FROM (SELECT DISTINCT `ElseGroup` FROM `conditions` WHERE `SourceTypeOrReferenceId`=19 AND `SourceGroup`=0 AND `SourceEntry`=55882 AND `SourceId`=0
 UNION SELECT 0 WHERE NOT EXISTS (SELECT 1 FROM `conditions` WHERE `SourceTypeOrReferenceId`=19 AND `SourceGroup`=0 AND `SourceEntry`=55882 AND `SourceId`=0)) AS `g`;
INSERT IGNORE INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`Comment`)
SELECT 19,0,55882,0,`g`.`ElseGroup`,47,0,55881,64,0,0,'Message to Base requires quest 55881 rewarded'
FROM (SELECT DISTINCT `ElseGroup` FROM `conditions` WHERE `SourceTypeOrReferenceId`=19 AND `SourceGroup`=0 AND `SourceEntry`=55882 AND `SourceId`=0
 UNION SELECT 0 WHERE NOT EXISTS (SELECT 1 FROM `conditions` WHERE `SourceTypeOrReferenceId`=19 AND `SourceGroup`=0 AND `SourceEntry`=55882 AND `SourceId`=0)) AS `g`;

-- The rescued Meredy has a role independent of its database-assigned GUID.
UPDATE `creature` SET `StringId`='exiles_reach_harpy_report_to_base_156882'
WHERE `id`=156882 AND `map`=2175 AND `PhaseId`=13328
 AND ABS(`position_x`-393.21875)<0.1 AND ABS(`position_y`+2442.9306640625)<0.1
 AND ABS(`position_z`-125.91344451904297)<0.1
 AND (`StringId` IS NULL OR `StringId` IN ('','exiles_reach_harpy_report_to_base_156882'));
UPDATE `creature_template` SET `ScriptName`='npc_harpy_departing_questgiver'
WHERE `entry`=156882 AND `AIName`='' AND `ScriptName` IN ('','npc_harpy_departing_questgiver');

-- Preserve the existing Alliance/rescue conditions. Hide the static original
-- after 55882 is taken; the C++ departure actors are private to their owner.
INSERT IGNORE INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`Comment`)
SELECT 26,13328,10424,0,`g`.`ElseGroup`,47,0,55882,1,0,0,'Rescued Meredy is visible only before Message to Base is taken'
FROM (SELECT DISTINCT `ElseGroup` FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=13328 AND `SourceEntry`=10424 AND `SourceId`=0
 UNION SELECT 0 WHERE NOT EXISTS (SELECT 1 FROM `conditions` WHERE `SourceTypeOrReferenceId`=26 AND `SourceGroup`=13328 AND `SourceEntry`=10424 AND `SourceId`=0)) AS `g`
WHERE EXISTS (SELECT 1 FROM `phase_area` WHERE `AreaId`=10424 AND `PhaseId`=13328) AND EXISTS (SELECT 1 FROM `creature` WHERE `id`=156882 AND `map`=2175 AND `PhaseId`=13328 AND `StringId`='exiles_reach_harpy_report_to_base_156882') AND NOT EXISTS (SELECT 1 FROM `creature` WHERE `map`=2175 AND `PhaseId`=13328 AND `id`<>156882) AND NOT EXISTS (SELECT 1 FROM `gameobject` WHERE `map`=2175 AND `PhaseId`=13328);

-- Group0 must be empty or already contain this same greeting; never replace
-- another dialogue group or choose an arbitrary free group behind the script.
INSERT INTO `creature_text`
(`CreatureID`,`GroupID`,`ID`,`Text`,`Type`,`Language`,`Probability`,`Emote`,`Duration`,`Sound`,`SoundPlayType`,`BroadcastTextId`,`TextRange`,`comment`)
SELECT 156859,0,0,'The captain will be thrilled! Let''s get back to camp and deliver the good news.',12,0,100,0,0,153036,0,178864,0,'Henry Garrick - Message to Base'
WHERE NOT EXISTS (SELECT 1 FROM `creature_text` WHERE `CreatureID`=156859 AND `GroupID`=0
 AND NOT (`ID`=0 AND `BroadcastTextId`=178864))
ON DUPLICATE KEY UPDATE `Text`=VALUES(`Text`),`Type`=VALUES(`Type`),`Language`=VALUES(`Language`),
 `Probability`=VALUES(`Probability`),`Emote`=VALUES(`Emote`),`Duration`=VALUES(`Duration`),
 `Sound`=VALUES(`Sound`),`SoundPlayType`=VALUES(`SoundPlayType`),`BroadcastTextId`=VALUES(`BroadcastTextId`),
 `TextRange`=VALUES(`TextRange`),`comment`=VALUES(`comment`);

-- Report at the Alliance camp after arrival, before turning in55882.
-- Capture#10777 creates Henry156887 and Captain245394;#10871 creates12117.
-- Runtime actor71491/index0=Henry, actor71490/index1=Captain; no spawn-GUID binding.
UPDATE `creature` SET `StringId`='exiles_reach_harpy_camp_henry_156887'
WHERE `id`=156887 AND `map`=2175 AND `PhaseId`=13318
 AND ABS(`position_x`-187.3802032470703)<0.1 AND ABS(`position_y`+2286.43408203125)<0.1
 AND ABS(`position_z`-81.80043029785156)<0.1
 AND (`StringId` IS NULL OR `StringId` IN ('','exiles_reach_harpy_camp_henry_156887'));
-- The native template/model exists, but its camp spawn and quest-giver flags
-- are missing in the target TDB. Captured CREATE#10777 has faction35/npcFlags2.
UPDATE `creature_template` SET `faction`=35 WHERE `entry`=245394 AND `faction`=0;
UPDATE `creature_template` SET `npcflag`=`npcflag`|2 WHERE `entry`=245394;
SET @CGUID := (SELECT COALESCE(MAX(`guid`),0)+1 FROM `creature`);
SET @CaptainAtReportCamp := EXISTS (SELECT 1 FROM `creature` WHERE `id`=245394 AND `map`=2175
 AND `PhaseId` IN (13832,13852) AND ABS(`position_x`-179.73611450195312)<0.1
 AND ABS(`position_y`+2285.69970703125)<0.1 AND ABS(`position_z`-81.93175506591797)<0.1);
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`spawnDifficulties`,`phaseUseFlags`,`PhaseId`,`PhaseGroup`,
 `terrainSwapMap`,`modelid`,`equipment_id`,`position_x`,`position_y`,`position_z`,`orientation`,
 `spawntimesecs`,`wander_distance`,`currentwaypoint`,`MovementType`,`StringId`,`VerifiedBuild`)
SELECT @CGUID,245394,2175,10424,0,'0',0,13852,0,-1,0,0,
 179.73611450195312,-2285.69970703125,81.93175506591797,0.9936105012893677,
 120,0,0,0,'exiles_reach_harpy_report_captain_245394',71263
WHERE NOT @CaptainAtReportCamp;
UPDATE `creature` SET `PhaseId`=13852,`StringId`='exiles_reach_harpy_report_captain_245394'
WHERE `id`=245394 AND `map`=2175 AND `PhaseId`=13832
 AND ABS(`position_x`-179.73611450195312)<0.1 AND ABS(`position_y`+2285.69970703125)<0.1
 AND ABS(`position_z`-81.93175506591797)<0.1
 AND (`StringId` IS NULL OR `StringId` IN ('','exiles_reach_harpy_report_captain_245394'));
UPDATE `creature_template` SET `ScriptName`='npc_message_to_base_arrival'
WHERE `entry`=156887 AND `AIName`='' AND `ScriptName` IN ('','npc_message_to_base_arrival');
INSERT INTO `conversation_template` (`Id`,`FirstLineId`,`TextureKitId`,`Flags`,`ScriptName`,`VerifiedBuild`) VALUES
(12117,29528,0,0,'',71263)
ON DUPLICATE KEY UPDATE `FirstLineId`=VALUES(`FirstLineId`),`TextureKitId`=VALUES(`TextureKitId`),
 `Flags`=VALUES(`Flags`),`VerifiedBuild`=VALUES(`VerifiedBuild`);
INSERT INTO `conversation_line_template` (`Id`,`UiCameraID`,`ActorIdx`,`Flags`,`ChatType`,`VerifiedBuild`) VALUES
(29528,0,0,0,0,71263),(29529,0,1,0,0,71263)
ON DUPLICATE KEY UPDATE `UiCameraID`=VALUES(`UiCameraID`),`ActorIdx`=VALUES(`ActorIdx`),
 `Flags`=VALUES(`Flags`),`ChatType`=VALUES(`ChatType`),`VerifiedBuild`=VALUES(`VerifiedBuild`);

-- Exiles Reach: native SmartAI callbacks for ordinary harpy/ogre combat speech.

-- Only the three reviewed native blank/default templates may opt into SmartAI. Named caster/custom AIs are preserved.

-- Existing SmartAI spell/event rows are never deleted or edited. Spawn-specific overrides block these additions.

-- Callback chances (ordinary aggro50/death25, ogre100) are explicit compatibility policy, not measured Retail odds.


UPDATE `creature_template` AS `c` SET `c`.`AIName`='SmartAI'
WHERE `c`.`entry` IN (152571,152843,156986)
  AND (`c`.`AIName` IS NULL OR `c`.`AIName`='') AND (`c`.`ScriptName` IS NULL OR `c`.`ScriptName`='')
  AND NOT EXISTS (SELECT 1 FROM `creature_template_spell` AS `configured_spell` WHERE `configured_spell`.`CreatureID`=`c`.`entry`)
  AND NOT EXISTS (SELECT 1 FROM `smart_scripts` AS `existing` WHERE `existing`.`entryorguid`=`c`.`entry` AND `existing`.`source_type`=0)
  AND NOT EXISTS (SELECT 1 FROM `smart_scripts` AS `spawn_script` JOIN `creature` AS `spawn` ON `spawn_script`.`entryorguid`=-CAST(`spawn`.`guid` AS SIGNED) AND `spawn_script`.`source_type`=0 WHERE `spawn`.`id`=`c`.`entry`);

INSERT INTO `smart_scripts` (`entryorguid`,`source_type`,`id`,`link`,`event_type`,`event_phase_mask`,`event_chance`,`event_flags`,`action_type`,`action_param1`,`target_type`,`comment`)
SELECT `c`.`entry`,0,900,0,4,0,CASE WHEN `c`.`entry`=156986 THEN 100 ELSE 50 END,0,1,0,0,_utf8mb4'Exiles Reach ordinary harpy/ogre - captured aggro speech; explicit implementation chance' COLLATE utf8mb4_bin
FROM `creature_template` AS `c`
WHERE `c`.`entry` IN (152571,152843,156986)
  AND BINARY `c`.`AIName`=BINARY (_utf8mb4'SmartAI' COLLATE utf8mb4_bin) AND (`c`.`ScriptName` IS NULL OR `c`.`ScriptName`='')
  AND NOT EXISTS (SELECT 1 FROM `smart_scripts` AS `spawn_script` JOIN `creature` AS `spawn` ON `spawn_script`.`entryorguid`=-CAST(`spawn`.`guid` AS SIGNED) AND `spawn_script`.`source_type`=0 WHERE `spawn`.`id`=`c`.`entry`)
  AND NOT EXISTS (SELECT 1 FROM `smart_scripts` AS `occupied` WHERE `occupied`.`entryorguid`=`c`.`entry` AND `occupied`.`source_type`=0 AND `occupied`.`id`=900)
  AND NOT EXISTS (SELECT 1 FROM `smart_scripts` AS `callback` WHERE `callback`.`entryorguid`=`c`.`entry` AND `callback`.`source_type`=0 AND `callback`.`event_type`=4 AND (`callback`.`action_type` IN (1,84,80,87,88) OR `callback`.`link`<>0));

INSERT INTO `smart_scripts` (`entryorguid`,`source_type`,`id`,`link`,`event_type`,`event_phase_mask`,`event_chance`,`event_flags`,`action_type`,`action_param1`,`target_type`,`comment`)
SELECT `c`.`entry`,0,901,0,6,0,CASE WHEN `c`.`entry`=156986 THEN 100 ELSE 25 END,0,1,1,0,_utf8mb4'Exiles Reach ordinary harpy/ogre - captured death speech; explicit implementation chance' COLLATE utf8mb4_bin
FROM `creature_template` AS `c`
WHERE `c`.`entry` IN (152571,152843,156986)
  AND BINARY `c`.`AIName`=BINARY (_utf8mb4'SmartAI' COLLATE utf8mb4_bin) AND (`c`.`ScriptName` IS NULL OR `c`.`ScriptName`='')
  AND NOT EXISTS (SELECT 1 FROM `smart_scripts` AS `spawn_script` JOIN `creature` AS `spawn` ON `spawn_script`.`entryorguid`=-CAST(`spawn`.`guid` AS SIGNED) AND `spawn_script`.`source_type`=0 WHERE `spawn`.`id`=`c`.`entry`)
  AND NOT EXISTS (SELECT 1 FROM `smart_scripts` AS `occupied` WHERE `occupied`.`entryorguid`=`c`.`entry` AND `occupied`.`source_type`=0 AND `occupied`.`id`=901)
  AND NOT EXISTS (SELECT 1 FROM `smart_scripts` AS `callback` WHERE `callback`.`entryorguid`=`c`.`entry` AND `callback`.`source_type`=0 AND `callback`.`event_type`=6 AND (`callback`.`action_type` IN (1,84,80,87,88) OR `callback`.`link`<>0));


-- PR32194 public feature40: native SmartAI ordinary creatures plus owned rescue-encounter AI

-- Packet/native references and explicit policy are in manifest.json.

-- Fill only absent/empty data or exact known prior values. Preserve unrelated rows and custom text/probabilities.

-- Readable UTF-8 literals preserve bytes; explicit binary collation avoids session/table collation differences.


-- Native BroadcastText 176094: Fresh meat!

INSERT INTO `creature_text` (`CreatureID`,`GroupID`,`ID`,`Text`,`Type`,`Language`,`Probability`,`Emote`,`Duration`,`Sound`,`SoundPlayType`,`BroadcastTextId`,`TextRange`,`comment`)
SELECT 152843,0,0,_utf8mb4'Fresh meat!' COLLATE utf8mb4_bin,12,0,100,0,0,0,0,176094,0,_utf8mb4'Exiles Reach - captured combat speech; equal-choice weight is implementation policy' COLLATE utf8mb4_bin
WHERE NOT EXISTS (SELECT 1 FROM `creature_text` WHERE `CreatureID`=152843 AND `GroupID`=0 AND `ID`=0)
  AND EXISTS (SELECT 1 FROM `creature_template` WHERE `entry`=152843 AND BINARY `AIName`=BINARY (_utf8mb4'SmartAI' COLLATE utf8mb4_bin) AND (`ScriptName` IS NULL OR `ScriptName`='') AND NOT EXISTS (SELECT 1 FROM `smart_scripts` AS `spawn_script` JOIN `creature` AS `spawn` ON `spawn_script`.`entryorguid`=-CAST(`spawn`.`guid` AS SIGNED) AND `spawn_script`.`source_type`=0 WHERE `spawn`.`id`=152843))
  AND NOT EXISTS (SELECT 1 FROM `creature_text` WHERE `CreatureID`=152843 AND `GroupID`=0 AND `BroadcastTextId`=176094);

-- Native BroadcastText 176100: You... would've been... delicious...

INSERT INTO `creature_text` (`CreatureID`,`GroupID`,`ID`,`Text`,`Type`,`Language`,`Probability`,`Emote`,`Duration`,`Sound`,`SoundPlayType`,`BroadcastTextId`,`TextRange`,`comment`)
SELECT 152571,1,1,_utf8mb4'You... would''ve been... delicious...' COLLATE utf8mb4_bin,12,0,100,0,0,0,0,176100,0,_utf8mb4'Exiles Reach - captured combat speech; equal-choice weight is implementation policy' COLLATE utf8mb4_bin
WHERE NOT EXISTS (SELECT 1 FROM `creature_text` WHERE `CreatureID`=152571 AND `GroupID`=1 AND `ID`=1)
  AND EXISTS (SELECT 1 FROM `creature_template` WHERE `entry`=152571 AND BINARY `AIName`=BINARY (_utf8mb4'SmartAI' COLLATE utf8mb4_bin) AND (`ScriptName` IS NULL OR `ScriptName`='') AND NOT EXISTS (SELECT 1 FROM `smart_scripts` AS `spawn_script` JOIN `creature` AS `spawn` ON `spawn_script`.`entryorguid`=-CAST(`spawn`.`guid` AS SIGNED) AND `spawn_script`.`source_type`=0 WHERE `spawn`.`id`=152571))
  AND NOT EXISTS (SELECT 1 FROM `creature_text` WHERE `CreatureID`=152571 AND `GroupID`=1 AND `BroadcastTextId`=176100);

-- Native BroadcastText 176098: At least... I won't... starve...

INSERT INTO `creature_text` (`CreatureID`,`GroupID`,`ID`,`Text`,`Type`,`Language`,`Probability`,`Emote`,`Duration`,`Sound`,`SoundPlayType`,`BroadcastTextId`,`TextRange`,`comment`)
SELECT 152843,1,2,_utf8mb4'At least... I won''t... starve...' COLLATE utf8mb4_bin,12,0,100,0,0,0,0,176098,0,_utf8mb4'Exiles Reach - captured combat speech; equal-choice weight is implementation policy' COLLATE utf8mb4_bin
WHERE NOT EXISTS (SELECT 1 FROM `creature_text` WHERE `CreatureID`=152843 AND `GroupID`=1 AND `ID`=2)
  AND EXISTS (SELECT 1 FROM `creature_template` WHERE `entry`=152843 AND BINARY `AIName`=BINARY (_utf8mb4'SmartAI' COLLATE utf8mb4_bin) AND (`ScriptName` IS NULL OR `ScriptName`='') AND NOT EXISTS (SELECT 1 FROM `smart_scripts` AS `spawn_script` JOIN `creature` AS `spawn` ON `spawn_script`.`entryorguid`=-CAST(`spawn`.`guid` AS SIGNED) AND `spawn_script`.`source_type`=0 WHERE `spawn`.`id`=152843))
  AND NOT EXISTS (SELECT 1 FROM `creature_text` WHERE `CreatureID`=152843 AND `GroupID`=1 AND `BroadcastTextId`=176098);

-- Native BroadcastText 176090: More for dinner!

INSERT INTO `creature_text` (`CreatureID`,`GroupID`,`ID`,`Text`,`Type`,`Language`,`Probability`,`Emote`,`Duration`,`Sound`,`SoundPlayType`,`BroadcastTextId`,`TextRange`,`comment`)
SELECT 155192,0,1,_utf8mb4'More for dinner!' COLLATE utf8mb4_bin,12,0,100,0,0,0,0,176090,0,_utf8mb4'Exiles Reach - captured combat speech; equal-choice weight is implementation policy' COLLATE utf8mb4_bin
WHERE NOT EXISTS (SELECT 1 FROM `creature_text` WHERE `CreatureID`=155192 AND `GroupID`=0 AND `ID`=1)
  AND EXISTS (SELECT 1 FROM `creature_template` WHERE `entry`=155192 AND BINARY `ScriptName`=BINARY (_utf8mb4'npc_harpy_rescue_enemy' COLLATE utf8mb4_bin))
  AND NOT EXISTS (SELECT 1 FROM `creature_text` WHERE `CreatureID`=155192 AND `GroupID`=0 AND `BroadcastTextId`=176090);

-- Native BroadcastText 176091: I can always go for seconds!

INSERT INTO `creature_text` (`CreatureID`,`GroupID`,`ID`,`Text`,`Type`,`Language`,`Probability`,`Emote`,`Duration`,`Sound`,`SoundPlayType`,`BroadcastTextId`,`TextRange`,`comment`)
SELECT 155192,0,2,_utf8mb4'I can always go for seconds!' COLLATE utf8mb4_bin,12,0,100,0,0,0,0,176091,0,_utf8mb4'Exiles Reach - captured combat speech; equal-choice weight is implementation policy' COLLATE utf8mb4_bin
WHERE NOT EXISTS (SELECT 1 FROM `creature_text` WHERE `CreatureID`=155192 AND `GroupID`=0 AND `ID`=2)
  AND EXISTS (SELECT 1 FROM `creature_template` WHERE `entry`=155192 AND BINARY `ScriptName`=BINARY (_utf8mb4'npc_harpy_rescue_enemy' COLLATE utf8mb4_bin))
  AND NOT EXISTS (SELECT 1 FROM `creature_text` WHERE `CreatureID`=155192 AND `GroupID`=0 AND `BroadcastTextId`=176091);

-- Native BroadcastText 176089: I will savor your flesh!

INSERT INTO `creature_text` (`CreatureID`,`GroupID`,`ID`,`Text`,`Type`,`Language`,`Probability`,`Emote`,`Duration`,`Sound`,`SoundPlayType`,`BroadcastTextId`,`TextRange`,`comment`)
SELECT 155192,0,3,_utf8mb4'I will savor your flesh!' COLLATE utf8mb4_bin,12,0,100,0,0,0,0,176089,0,_utf8mb4'Exiles Reach - captured combat speech; equal-choice weight is implementation policy' COLLATE utf8mb4_bin
WHERE NOT EXISTS (SELECT 1 FROM `creature_text` WHERE `CreatureID`=155192 AND `GroupID`=0 AND `ID`=3)
  AND EXISTS (SELECT 1 FROM `creature_template` WHERE `entry`=155192 AND BINARY `ScriptName`=BINARY (_utf8mb4'npc_harpy_rescue_enemy' COLLATE utf8mb4_bin))
  AND NOT EXISTS (SELECT 1 FROM `creature_text` WHERE `CreatureID`=155192 AND `GroupID`=0 AND `BroadcastTextId`=176089);

-- Ensure the captured Alliance gossip exists on dumps without the original menu.
SET @NorthgateMeredyText := COALESCE(
    (SELECT MIN(ID) FROM `npc_text` WHERE BroadcastTextID0=178312),
    (SELECT COALESCE(MAX(ID),0)+1 FROM `npc_text`));
INSERT IGNORE INTO `npc_text` (ID,Probability0,BroadcastTextID0) VALUES (@NorthgateMeredyText,1,178312);
INSERT IGNORE INTO `gossip_menu` (MenuID,TextID) VALUES (24887,@NorthgateMeredyText);
INSERT IGNORE INTO `creature_template_gossip` (CreatureID,MenuID) VALUES (153211,24887);
INSERT IGNORE INTO `gossip_menu_option` (MenuID,OptionID,GossipOptionID,OptionText)
VALUES (24887,0,49526,'I can hold off the harpies. Can you break free?');

-- Retain the broad Northgate entrance rule for Horde and add the corresponding
-- Alliance rule at the zone level so all reward orders leave the givers visible.
INSERT IGNORE INTO `phase_area` (AreaId,PhaseId,Comment)
VALUES (10424,13811,'Alliance forward party at the Harpy Roost');
INSERT IGNORE INTO `conditions`
(SourceTypeOrReferenceId,SourceGroup,SourceEntry,ElseGroup,ConditionTypeOrReference,ConditionValue1,ConditionValue2,Comment)
VALUES
(26,13811,10424,20,47,55196,74,'Alliance forward party once the Harpy Problem is accepted'),
(26,13811,10424,20,47,55882,1,'Alliance forward party until Message to Base starts'),
(26,15355,10424,20,47,59946,10,'Horde totems while Purge the Totems is active'),
(26,13835,10424,20,47,55639,74,'Jaina remains available while the pit quest is active and afterward'),
(26,15485,10424,20,47,59949,74,'Thrall remains available while the pit quest is active and afterward');

INSERT IGNORE INTO `phase_area` (AreaId,PhaseId,Comment)
VALUES (10424,15485,'Thrall at the Ogre Ruins and Hrun return');

UPDATE `creature_template` SET `npcflag`=`npcflag`|2 WHERE `entry` IN (156807,167212,156859,167290);
INSERT IGNORE INTO `creature_questender` (id,quest) VALUES (156807,55882),(167212,59947);
UPDATE `creature` SET `npcflag`=`npcflag`|2 WHERE `map`=2175 AND `npcflag` IS NOT NULL
AND `id` IN (156807,167212,156833,156859,156860,156882,167219,167290,167291,167182,245394);

DROP TEMPORARY TABLE IF EXISTS `northgate_exiles_tracking`;
CREATE TEMPORARY TABLE `northgate_exiles_tracking` (`Entry` INT UNSIGNED PRIMARY KEY, `Objective` INT UNSIGNED NOT NULL);
INSERT INTO `northgate_exiles_tracking` VALUES
(327146,389809),
(350803,397286);
-- Preserve physical spawn tracking already installed by TDB.
SET @NorthgateTracking := (SELECT COALESCE(MAX(`SpawnTrackingId`),0) FROM `spawn_tracking_template`);
DROP TEMPORARY TABLE IF EXISTS `northgate_exiles_new_tracking`;
CREATE TEMPORARY TABLE `northgate_exiles_new_tracking`
SELECT @NorthgateTracking + ROW_NUMBER() OVER (ORDER BY g.guid) AS `TrackingId`,
       g.guid AS `SpawnId`, g.PhaseId, t.Objective
FROM `gameobject` g JOIN `northgate_exiles_tracking` t ON t.Entry=g.id
WHERE g.map=2175 AND NOT EXISTS (SELECT 1 FROM `spawn_tracking` st WHERE st.SpawnType=1 AND st.SpawnId=g.guid);
INSERT INTO `spawn_tracking_template` (`SpawnTrackingId`,`MapId`,`PhaseId`)
SELECT TrackingId,2175,PhaseId FROM `northgate_exiles_new_tracking`;
INSERT INTO `spawn_tracking_quest_objective` (`SpawnTrackingId`,`QuestObjectiveId`)
SELECT TrackingId,Objective FROM `northgate_exiles_new_tracking`;
INSERT INTO `spawn_tracking` (`SpawnTrackingId`,`SpawnType`,`SpawnId`,`QuestObjectiveIds`)
SELECT TrackingId,1,SpawnId,CAST(Objective AS CHAR) FROM `northgate_exiles_new_tracking`;
INSERT IGNORE INTO `spawn_tracking_state` (`SpawnType`,`SpawnId`,`State`,`Visible`,`StateSpellVisualId`)
SELECT 1,g.guid,s.state,IF(s.state=2,1,1),IF(s.state=2,95449,0)
FROM `gameobject` g JOIN `northgate_exiles_tracking` t ON t.Entry=g.id
CROSS JOIN (SELECT 0 AS state UNION ALL SELECT 1 UNION ALL SELECT 2) s WHERE g.map=2175;
DROP TEMPORARY TABLE `northgate_exiles_new_tracking`,`northgate_exiles_tracking`;

-- Hrun's Barrow. The archived escape scene 2379 uses client package 2775.

INSERT INTO `scene_template` (SceneId,Flags,ScriptPackageID,ScriptName)
VALUES (2379,17,2775,'scene_northgate_pit_escape') AS scene
ON DUPLICATE KEY UPDATE `ScriptName`=scene.`ScriptName`;
UPDATE `creature`
SET `npcflag`=(COALESCE(`npcflag`,0)&~0x01000000)|1,`ScriptName`='npc_northgate_pit_escape'
WHERE `map`=2175 AND `StringId`='northgate_pit_escape' AND `id` IN (156929,167254);
UPDATE `gameobject_template` SET `ScriptName`='go_northgate_island_object' WHERE `entry` IN (339568,350796);
UPDATE `gameobject_template` SET `displayId`=91251 WHERE `entry`=339568;
INSERT IGNORE INTO `gameobject_template_addon` (entry,flags) VALUES (339568,262144),(350796,262144);
UPDATE `gameobject_template_addon` SET `flags`=(`flags`&~1)|262144 WHERE `entry` IN (339568,350796);
UPDATE `gameobject` SET `state`=1 WHERE `map`=2175 AND `id` IN (339568,350796) AND `state`=0;
INSERT IGNORE INTO `spell_script_names` (spell_id,ScriptName)
VALUES (313324,'spell_northgate_freed_expedition_member'),(325524,'spell_northgate_freed_expedition_member');

SET @NorthgateObject := (SELECT COALESCE(MAX(`guid`),0) FROM `gameobject`);
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation2`,`rotation3`,`state`,`animprogress`,`StringId`)
WITH objects (`id`,`area`,`phase`,`x`,`y`,`z`,`o`,`role`) AS (
    SELECT 339568,10527,13816,80.48090362548828,-2279.5244140625,60.41920471191406,0.021085526794195175,'northgate_exiles_cocoon_339568_0'
    UNION ALL SELECT 339568,10527,13816,36.02951431274414,-2199.451416015625,17.00921058654785,2.142104148864746,'northgate_exiles_cocoon_339568_1'
    UNION ALL SELECT 339568,10527,13816,123.56944274902344,-2238.923583984375,-5.860772132873535,1.3575177192687988,'northgate_exiles_cocoon_339568_2'
    UNION ALL SELECT 339568,10527,13816,111.05728912353516,-2217.923583984375,32.95146942138672,2.8751282691955566,'northgate_exiles_cocoon_339568_3'
    UNION ALL SELECT 339568,10527,13816,65.3420181274414,-2276.59375,-0.662278950214386,0.8205879926681519,'northgate_exiles_cocoon_339568_4'
    UNION ALL SELECT 350796,10527,15337,80.48090362548828,-2279.5244140625,60.41920471191406,0.021085526794195175,'northgate_exiles_cocoon_350796_0'
    UNION ALL SELECT 350796,10527,15337,36.02951431274414,-2199.451416015625,17.00921058654785,2.142104148864746,'northgate_exiles_cocoon_350796_1'
    UNION ALL SELECT 350796,10527,15337,123.56944274902344,-2238.923583984375,-5.860772132873535,1.3575177192687988,'northgate_exiles_cocoon_350796_2'
    UNION ALL SELECT 350796,10527,15337,111.05728912353516,-2217.923583984375,32.95146942138672,2.8751282691955566,'northgate_exiles_cocoon_350796_3'
    UNION ALL SELECT 350796,10527,15337,65.3420181274414,-2276.59375,-0.662278950214386,0.8205879926681519,'northgate_exiles_cocoon_350796_4'
)
SELECT @NorthgateObject + ROW_NUMBER() OVER (ORDER BY a.role),a.id,2175,10424,a.area,a.phase,a.x,a.y,a.z,a.o,
       SIN(a.o/2),COS(a.o/2),1,255,a.role
FROM objects a JOIN `gameobject_template` t ON t.entry=a.id
WHERE NOT EXISTS (
    SELECT 1 FROM `gameobject` g WHERE g.map=2175 AND g.id=a.id AND
        (g.StringId=a.role OR (ABS(g.position_x-a.x)<0.7 AND ABS(g.position_y-a.y)<0.7 AND ABS(g.position_z-a.z)<0.7))
);

DROP TEMPORARY TABLE IF EXISTS `northgate_exiles_tracking`;
CREATE TEMPORARY TABLE `northgate_exiles_tracking` (`Entry` INT UNSIGNED PRIMARY KEY, `Objective` INT UNSIGNED NOT NULL);
INSERT INTO `northgate_exiles_tracking` VALUES
(339568,391939),
(350796,397290);
-- Preserve physical spawn tracking already installed by TDB.
SET @NorthgateTracking := (SELECT COALESCE(MAX(`SpawnTrackingId`),0) FROM `spawn_tracking_template`);
DROP TEMPORARY TABLE IF EXISTS `northgate_exiles_new_tracking`;
CREATE TEMPORARY TABLE `northgate_exiles_new_tracking`
SELECT @NorthgateTracking + ROW_NUMBER() OVER (ORDER BY g.guid) AS `TrackingId`,
       g.guid AS `SpawnId`, g.PhaseId, t.Objective
FROM `gameobject` g JOIN `northgate_exiles_tracking` t ON t.Entry=g.id
WHERE g.map=2175 AND NOT EXISTS (SELECT 1 FROM `spawn_tracking` st WHERE st.SpawnType=1 AND st.SpawnId=g.guid);
INSERT INTO `spawn_tracking_template` (`SpawnTrackingId`,`MapId`,`PhaseId`)
SELECT TrackingId,2175,PhaseId FROM `northgate_exiles_new_tracking`;
INSERT INTO `spawn_tracking_quest_objective` (`SpawnTrackingId`,`QuestObjectiveId`)
SELECT TrackingId,Objective FROM `northgate_exiles_new_tracking`;
INSERT INTO `spawn_tracking` (`SpawnTrackingId`,`SpawnType`,`SpawnId`,`QuestObjectiveIds`)
SELECT TrackingId,1,SpawnId,CAST(Objective AS CHAR) FROM `northgate_exiles_new_tracking`;
INSERT IGNORE INTO `spawn_tracking_state` (`SpawnType`,`SpawnId`,`State`,`Visible`,`StateSpellVisualId`)
SELECT 1,g.guid,s.state,IF(s.state=2,0,1),IF(s.state=2,0,0)
FROM `gameobject` g JOIN `northgate_exiles_tracking` t ON t.Entry=g.id
CROSS JOIN (SELECT 0 AS state UNION ALL SELECT 1 UNION ALL SELECT 2) s WHERE g.map=2175;
DROP TEMPORARY TABLE `northgate_exiles_new_tracking`,`northgate_exiles_tracking`;

-- Repair Yourself: captured native 470045 periodic inventory check.
-- Alliance 85678: Captain 245394, objective455347 MONSTER 156800 storage 2.
-- Horde 85679: Thrall 167212, objective455351 MONSTER 167213 storage 1.
-- Horde second acceptance completes without another RepairAll transaction.

INSERT INTO `creature_queststarter` (`id`,`quest`,`VerifiedBuild`)
SELECT `id`,`quest`,71263 FROM (SELECT 245394 AS `id`,85678 AS `quest`
UNION ALL SELECT 167212,85679) AS `captured`
WHERE NOT EXISTS (SELECT 1 FROM `creature_queststarter` AS `existing`
WHERE `existing`.`id`=`captured`.`id` AND `existing`.`quest`=`captured`.`quest`);
INSERT INTO `creature_questender` (`id`,`quest`,`VerifiedBuild`)
SELECT `id`,`quest`,71263 FROM (SELECT 245394 AS `id`,85678 AS `quest`
UNION ALL SELECT 167212,85679) AS `captured`
WHERE NOT EXISTS (SELECT 1 FROM `creature_questender` AS `existing`
WHERE `existing`.`id`=`captured`.`id` AND `existing`.`quest`=`captured`.`quest`);

INSERT INTO `quest_template_addon` (`ID`,`SourceSpellID`,`ScriptName`)
SELECT `Quest`,470045,'quest_repair_yourself'
FROM (SELECT 85678 AS `Quest` UNION ALL SELECT 85679) AS `captured`
WHERE NOT EXISTS (SELECT 1 FROM `quest_template_addon` WHERE `ID`=`captured`.`Quest`);
UPDATE `quest_template_addon` SET `SourceSpellID`=470045,`ScriptName`='quest_repair_yourself'
WHERE `ID` IN (85678,85679) AND `SourceSpellID` IN (0,470045)
AND `ScriptName` IN ('','quest_repair_yourself');
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`)
SELECT 470045,'spell_repair_yourself_periodic'
WHERE NOT EXISTS (SELECT 1 FROM `spell_script_names`
WHERE `spell_id`=470045 AND `ScriptName`='spell_repair_yourself_periodic');

-- Preserve existing service flags and restore the repair bit only if absent.
UPDATE `creature_template` SET `npcflag`=`npcflag`|4096
WHERE `entry` IN (156800,167213) AND (`npcflag`&4096)=0;

-- Keep the repair quest available after the pit even after the Alliance
-- report captain despawns. Jaina is the stable camp handoff.
INSERT IGNORE INTO `creature_queststarter` (id,quest) VALUES (156807,85678);
INSERT IGNORE INTO `creature_questender` (id,quest) VALUES (156807,85678);

INSERT INTO `quest_template_addon` (`ID`,`PrevQuestID`) VALUES
(85678,55639),
(85679,59949)
AS route
ON DUPLICATE KEY UPDATE `PrevQuestID`=route.`PrevQuestID`;

-- Darkmaul Bridge, the disguised courtyard, the rescue terrace and the exit.

INSERT IGNORE INTO `phase_area` (`AreaId`,`PhaseId`,`Comment`) VALUES
(10424,13840,'Alliance at Darkmaul Bridge'),
(10424,15379,'Horde at Darkmaul Bridge'),
(10424,13842,'Alliance preparing to storm the citadel'),
(10424,15380,'Horde preparing to storm the citadel'),
(10424,13843,'Alliance disguise actors'),
(10424,15381,'Horde disguise actors'),
(10424,13847,'Captain Kelra freed'),
(10424,15384,'Warlord Mulgrin freed'),
(10424,13844,'Alliance citadel exit'),
(10424,15383,'Horde citadel exit');

INSERT IGNORE INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`NegativeCondition`,`Comment`) VALUES
(26,13840,10424,20,6,469,0,0,'Alliance at Darkmaul Bridge'),
(26,13840,10424,20,47,56344,74,0,'Alliance at Darkmaul Bridge'),
(26,13840,10424,20,47,55981,64,1,'Alliance at Darkmaul Bridge'),
(26,15379,10424,20,6,67,0,0,'Horde at Darkmaul Bridge'),
(26,15379,10424,20,47,59975,74,0,'Horde at Darkmaul Bridge'),
(26,15379,10424,20,47,59978,64,1,'Horde at Darkmaul Bridge'),
(26,13842,10424,20,6,469,0,0,'Alliance preparing to storm the citadel'),
(26,13842,10424,20,47,55981,66,0,'Alliance preparing to storm the citadel'),
(26,13842,10424,20,47,55992,64,1,'Alliance preparing to storm the citadel'),
(26,15380,10424,20,6,67,0,0,'Horde preparing to storm the citadel'),
(26,15380,10424,20,47,59978,66,0,'Horde preparing to storm the citadel'),
(26,15380,10424,20,47,59984,64,1,'Horde preparing to storm the citadel'),
(26,13843,10424,20,6,469,0,0,'Alliance disguise actors'),
(26,13843,10424,20,47,55981,8,0,'Alliance disguise actors'),
(26,15381,10424,20,6,67,0,0,'Horde disguise actors'),
(26,15381,10424,20,47,59978,8,0,'Horde disguise actors'),
(26,13847,10424,20,6,469,0,0,'Captain Kelra freed'),
(26,13847,10424,20,47,55990,66,0,'Captain Kelra freed'),
(26,13847,10424,20,47,55992,64,1,'Captain Kelra freed'),
(26,15384,10424,20,6,67,0,0,'Warlord Mulgrin freed'),
(26,15384,10424,20,47,59981,66,0,'Warlord Mulgrin freed'),
(26,15384,10424,20,47,59984,64,1,'Warlord Mulgrin freed'),
(26,13844,10424,20,6,469,0,0,'Alliance citadel exit'),
(26,13844,10424,20,47,55992,66,0,'Alliance citadel exit'),
(26,13844,10424,20,47,55991,64,1,'Alliance citadel exit'),
(26,15383,10424,20,6,67,0,0,'Horde citadel exit'),
(26,15383,10424,20,47,59984,66,0,'Horde citadel exit'),
(26,15383,10424,20,47,59985,64,1,'Horde citadel exit');

SET @NorthgateCreature := (SELECT COALESCE(MAX(`guid`),0) FROM `creature`);
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`npcflag`,`StringId`,`spawnDifficulties`)
WITH actors (`id`,`map`,`zoneId`,`areaId`,`phase`,`x`,`y`,`z`,`o`,`flags`,`role`,`difficulty`) AS (
    SELECT 167596,2175,10424,10568,15379,317.8,-2172.1,106.1,4.9,2,'northgate_exiles_thrall_bridge','0'
    UNION ALL SELECT 167598,2175,10424,10568,15379,321.7,-2175.2,106.3,4.5,1,'northgate_exiles_herbert_bridge','0'
    UNION ALL SELECT 156961,2175,10424,10530,13842,708,-1872,187,3.5,2,'northgate_exiles_jaina_terrace','0'
    UNION ALL SELECT 156941,2175,10424,10530,13842,705,-1874,187,3.8,2,'northgate_exiles_garrick_terrace','0'
    UNION ALL SELECT 156942,2175,10424,10530,13842,709,-1877,187,3.6,2,'northgate_exiles_henry_terrace','0'
    UNION ALL SELECT 156965,2175,10424,10530,13847,706.6,-1867,187,3.5,3,'northgate_exiles_kelra_terrace','0'
    UNION ALL SELECT 167633,2175,10424,10530,15380,701,-1880,187,2.3,2,'northgate_exiles_thrall_terrace','0'
    UNION ALL SELECT 167630,2175,10424,10530,15380,705,-1877,187,3.6,2,'northgate_exiles_shuja_terrace','0'
    UNION ALL SELECT 167632,2175,10424,10530,15380,710,-1877,187,3.9,2,'northgate_exiles_breka_terrace','0'
    UNION ALL SELECT 167183,2175,10424,10530,15384,706.6,-1867,187,3.5,3,'northgate_exiles_mulgrin_terrace','0'
    UNION ALL SELECT 149899,2175,10424,10530,13843,431.5,-2068.6,131.3,0.7,0,'northgate_exiles_lindie_courtyard','0'
    UNION ALL SELECT 153580,2175,10424,10530,13843,592,-2055,161,3.9,0,'northgate_exiles_gorgroth_courtyard_alliance','0'
    UNION ALL SELECT 167628,2175,10424,10530,15381,592,-2055,161,3.9,0,'northgate_exiles_gorgroth_courtyard_horde','0'
    UNION ALL SELECT 156961,2175,10424,10530,13844,708,-1861,187,3.5,2,'northgate_exiles_jaina_exit','0'
    UNION ALL SELECT 167675,2175,10424,10530,15383,711,-1860,187,3.5,2,'northgate_exiles_thrall_exit','0'
    UNION ALL SELECT 244389,2175,10424,10530,13844,713,-1867,187,3.8,1,'northgate_exiles_kalecgos_alliance_exit','0'
    UNION ALL SELECT 244389,2175,10424,10530,15383,713,-1867,187,3.8,1,'northgate_exiles_kalecgos_horde_exit','0'
    UNION ALL SELECT 156960,2175,10424,10530,13844,715,-1868,187,3.6,0,'northgate_exiles_wrathion_alliance_exit','0'
    UNION ALL SELECT 167676,2175,10424,10530,15383,715,-1868,187,3.6,0,'northgate_exiles_wrathion_horde_exit','0'
    UNION ALL SELECT 155733,2175,10424,12851,0,277,-1989,78,2.4,2,'northgate_exiles_killclaw_chest','0'
    UNION ALL SELECT 157114,2175,10424,10588,13878,301.39,-2486.31,115.18,1.608,2,'northgate_exiles_lightspawn','0'
)
SELECT @NorthgateCreature + ROW_NUMBER() OVER (ORDER BY a.role),a.id,a.map,a.zoneId,a.areaId,a.phase,a.x,a.y,a.z,a.o,
       NULLIF(a.flags,-1),a.role,a.difficulty
FROM actors a JOIN `creature_template` t ON t.entry=a.id
WHERE NOT EXISTS (
    SELECT 1 FROM `creature` c WHERE c.map=a.map AND c.id=a.id AND
        (c.StringId=a.role OR (c.PhaseId=a.phase AND ABS(c.position_x-a.x)<1 AND ABS(c.position_y-a.y)<1 AND ABS(c.position_z-a.z)<1))
);

INSERT IGNORE INTO `creature_queststarter` (`id`,`quest`) VALUES
(156807,56344),
(167212,59975),
(156941,55981),
(167596,59978),
(156961,55990),
(156942,55988),
(167633,59981),
(167630,59980),
(167632,59979),
(167183,59984),
(156961,55991),
(167675,59985),
(157114,54933);

INSERT IGNORE INTO `creature_questender` (`id`,`quest`) VALUES
(156941,56344),
(167596,59975),
(156961,55981),
(167633,59978),
(156942,55988),
(167183,59981),
(167630,59980),
(167632,59979),
(156961,55992),
(167675,59984),
(244496,59985);

INSERT IGNORE INTO `gameobject_queststarter` (`id`,`quest`) VALUES
(330627,56839);

INSERT INTO `quest_template_addon` (`ID`,`PrevQuestID`) VALUES
(56344,55639),
(59975,59949),
(55981,56344),
(59978,59975),
(55990,55981),
(55989,55981),
(55988,55981),
(59981,59978),
(59980,59978),
(59979,59978),
(55991,55992),
(59985,59984)
AS route
ON DUPLICATE KEY UPDATE `PrevQuestID`=route.`PrevQuestID`;

INSERT INTO `quest_template_addon` (ID,NextQuestID,ExclusiveGroup)
VALUES (55990,55992,-55992),(55989,55992,-55992),(55988,55992,-55992),
       (59981,59984,-59984),(59980,59984,-59984),(59979,59984,-59984) AS route
ON DUPLICATE KEY UPDATE `NextQuestID`=route.`NextQuestID`,`ExclusiveGroup`=route.`ExclusiveGroup`;
INSERT IGNORE INTO `conditions`
(SourceTypeOrReferenceId,SourceGroup,SourceEntry,ConditionTypeOrReference,ConditionValue1,ConditionValue2,Comment)
VALUES (19,0,56344,47,55882,64,'Report the Harpy Roost rescue before marching on Darkmaul'),
       (19,0,59975,47,59947,64,'Report the Harpy Roost rescue before marching on Darkmaul');
INSERT INTO `quest_template_addon` (ID,ScriptName) VALUES
(56344,'quest_northgate_darkmaul_march'),(59975,'quest_northgate_darkmaul_march'),
(59947,'quest_northgate_harpy_return_horde'),
(55981,'quest_northgate_disguise'),(59978,'quest_northgate_disguise'),
(87547,'quest_northgate_wild_coast_tutorial'),(90840,'quest_northgate_wild_coast_tutorial'),
(87555,'quest_northgate_wild_coast_tutorial'),(90842,'quest_northgate_wild_coast_tutorial') AS hook
ON DUPLICATE KEY UPDATE `ScriptName`=hook.`ScriptName`;

UPDATE `creature_template` SET `npcflag`=`npcflag`|2 WHERE `entry` IN
(155733,156941,156942,156954,156961,157114,167183,167596,167630,167632,167633,167675,244496);
UPDATE `creature_template` SET `npcflag`=`npcflag`|1,`ScriptName`='npc_northgate_disguise_mage'
WHERE `entry` IN (156943,167598);
UPDATE `creature_template` SET `faction`=35,`unit_flags`=`unit_flags`|2 WHERE `entry` IN (153580,167628);
UPDATE `creature_template` SET `ScriptName`='npc_northgate_ward_keeper'
WHERE `entry` IN (153581,153582,153583);
-- KillCredit1/2 keep the native monster objective when additional ogres die.
UPDATE `creature_template` SET `KillCredit1`=153239
WHERE `entry` IN (153238,153242,153581,153582,153583) AND `KillCredit1`=0 AND `KillCredit2`<>153239;

INSERT IGNORE INTO `phase_area` (AreaId,PhaseId,Comment)
VALUES (10424,13878,'Freeing the Light');
INSERT IGNORE INTO `conditions`
(SourceTypeOrReferenceId,SourceGroup,SourceEntry,ElseGroup,ConditionTypeOrReference,ConditionValue1,ConditionValue2,NegativeCondition,Comment)
VALUES (26,13878,10424,20,47,54933,64,1,'Show Lightspawn before Freeing the Light is rewarded');

SET @NorthgateObject := (SELECT COALESCE(MAX(`guid`),0) FROM `gameobject`);
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation2`,`rotation3`,`state`,`animprogress`,`StringId`)
WITH objects (`id`,`area`,`phase`,`x`,`y`,`z`,`o`,`role`) AS (
    SELECT 351477,10530,15380,463.7795104980469,-1997.0816650390625,143.71286010742188,2.960531711578369,'northgate_exiles_351477_0'
    UNION ALL SELECT 351477,10530,15380,489.8697814941406,-2051.572998046875,143.9427032470703,3.697927951812744,'northgate_exiles_351477_1'
    UNION ALL SELECT 351477,10530,15380,610.732666015625,-2118.416748046875,158.92596435546875,4.40871524810791,'northgate_exiles_351477_2'
    UNION ALL SELECT 351477,10530,15380,535.9757080078125,-2085.546875,158.3209686279297,4.0296630859375,'northgate_exiles_351477_3'
    UNION ALL SELECT 326651,10530,13842,463.7795104980469,-1997.0816650390625,143.71286010742188,2.960531711578369,'northgate_exiles_326651_0'
    UNION ALL SELECT 326651,10530,13842,489.8697814941406,-2051.572998046875,143.9427032470703,3.697927951812744,'northgate_exiles_326651_1'
    UNION ALL SELECT 326651,10530,13842,610.732666015625,-2118.416748046875,158.92596435546875,4.40871524810791,'northgate_exiles_326651_2'
    UNION ALL SELECT 326651,10530,13842,535.9757080078125,-2085.546875,158.3209686279297,4.0296630859375,'northgate_exiles_326651_3'
    UNION ALL SELECT 339865,10530,13842,712.0,-1873.0,186.2,3.5,'northgate_exiles_rune_339865_0'
    UNION ALL SELECT 339865,10530,13842,710.0,-1861.0,187.0,3.5,'northgate_exiles_rune_339865_1'
    UNION ALL SELECT 339865,10530,13842,701.0,-1869.0,187.0,3.5,'northgate_exiles_rune_339865_2'
    UNION ALL SELECT 351476,10530,15380,712.0,-1873.0,186.2,3.5,'northgate_exiles_rune_351476_0'
    UNION ALL SELECT 351476,10530,15380,710.0,-1861.0,187.0,3.5,'northgate_exiles_rune_351476_1'
    UNION ALL SELECT 351476,10530,15380,701.0,-1869.0,187.0,3.5,'northgate_exiles_rune_351476_2'
    UNION ALL SELECT 330627,11011,0,210.63888549804688,-2167.5,92.2349853515625,3.9275832176208496,'northgate_exiles_330627_0'
    UNION ALL SELECT 326716,10588,0,313.48785400390625,-2460.15283203125,116.83451080322266,1.7185899019241333,'northgate_exiles_326716_0'
    UNION ALL SELECT 326719,10588,0,279.5086975097656,-2473.833251953125,116.22293853759766,1.7185899019241333,'northgate_exiles_326719_1'
    UNION ALL SELECT 326717,10588,0,325.1822814941406,-2496.579833984375,116.52110290527344,1.7185899019241333,'northgate_exiles_326717_2'
    UNION ALL SELECT 326718,10588,0,290.6770935058594,-2513.736083984375,116.6146011352539,1.7185899019241333,'northgate_exiles_326718_3'
)
SELECT @NorthgateObject + ROW_NUMBER() OVER (ORDER BY a.role),a.id,2175,10424,a.area,a.phase,a.x,a.y,a.z,a.o,
       SIN(a.o/2),COS(a.o/2),1,255,a.role
FROM objects a JOIN `gameobject_template` t ON t.entry=a.id
WHERE NOT EXISTS (
    SELECT 1 FROM `gameobject` g WHERE g.map=2175 AND g.id=a.id AND
        (g.StringId=a.role OR (ABS(g.position_x-a.x)<0.7 AND ABS(g.position_y-a.y)<0.7 AND ABS(g.position_z-a.z)<0.7))
);

UPDATE `gameobject_template` SET `ScriptName`='go_northgate_island_object'
WHERE `entry` IN (326651,351477,339865,351476,326716,326717,326718,326719);

DROP TEMPORARY TABLE IF EXISTS `northgate_exiles_tracking`;
CREATE TEMPORARY TABLE `northgate_exiles_tracking` (`Entry` INT UNSIGNED PRIMARY KEY, `Objective` INT UNSIGNED NOT NULL);
INSERT INTO `northgate_exiles_tracking` VALUES
(326651,389991),
(351477,397369),
(339865,394292),
(351476,397379),
(326716,390022),
(326717,390023),
(326718,390024),
(326719,390025);
-- Preserve physical spawn tracking already installed by TDB.
SET @NorthgateTracking := (SELECT COALESCE(MAX(`SpawnTrackingId`),0) FROM `spawn_tracking_template`);
DROP TEMPORARY TABLE IF EXISTS `northgate_exiles_new_tracking`;
CREATE TEMPORARY TABLE `northgate_exiles_new_tracking`
SELECT @NorthgateTracking + ROW_NUMBER() OVER (ORDER BY g.guid) AS `TrackingId`,
       g.guid AS `SpawnId`, g.PhaseId, t.Objective
FROM `gameobject` g JOIN `northgate_exiles_tracking` t ON t.Entry=g.id
WHERE g.map=2175 AND NOT EXISTS (SELECT 1 FROM `spawn_tracking` st WHERE st.SpawnType=1 AND st.SpawnId=g.guid);
INSERT INTO `spawn_tracking_template` (`SpawnTrackingId`,`MapId`,`PhaseId`)
SELECT TrackingId,2175,PhaseId FROM `northgate_exiles_new_tracking`;
INSERT INTO `spawn_tracking_quest_objective` (`SpawnTrackingId`,`QuestObjectiveId`)
SELECT TrackingId,Objective FROM `northgate_exiles_new_tracking`;
INSERT INTO `spawn_tracking` (`SpawnTrackingId`,`SpawnType`,`SpawnId`,`QuestObjectiveIds`)
SELECT TrackingId,1,SpawnId,CAST(Objective AS CHAR) FROM `northgate_exiles_new_tracking`;
INSERT IGNORE INTO `spawn_tracking_state` (`SpawnType`,`SpawnId`,`State`,`Visible`,`StateSpellVisualId`)
SELECT 1,g.guid,s.state,IF(s.state=2,0,1),IF(s.state=2,0,0)
FROM `gameobject` g JOIN `northgate_exiles_tracking` t ON t.Entry=g.id
CROSS JOIN (SELECT 0 AS state UNION ALL SELECT 1 UNION ALL SELECT 2) s WHERE g.map=2175;
DROP TEMPORARY TABLE `northgate_exiles_new_tracking`,`northgate_exiles_tracking`;

-- Archived Tunk area trigger, spell bindings, and hints. Preserve newer geometry if already installed.

INSERT IGNORE INTO `areatrigger_template` (`Id`, `IsCustom`, `Flags`, `VerifiedBuild`) VALUES
(22171, 0, 0, 49570);

INSERT IGNORE INTO `areatrigger_create_properties` (`Id`, `IsCustom`, `AreaTriggerId`, `IsAreatriggerCustom`, `Flags`, `MoveCurveId`, `ScaleCurveId`, `MorphCurveId`, `FacingCurveId`, `AnimId`, `AnimKitId`, `DecalPropertiesId`, `SpellForVisuals`, `TimeToTargetScale`, `Speed`, `SpeedIsTime`, `Shape`, `ShapeData0`, `ShapeData1`, `ShapeData2`, `ShapeData3`, `ShapeData4`, `ShapeData5`, `ShapeData6`, `ShapeData7`, `ScriptName`, `VerifiedBuild`) VALUES
(18034, 0, 22171, 0, 0, 0, 0, 13613, 0, -1, 0, 0, NULL, 6000, 6, 1, 4, 3, 3, 6, 6, 0.300000011920928955, 0.300000011920928955, 0, 0, 'at_tunk_seismic_slam', 49570);

INSERT IGNORE INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `Text`, `Type`, `Language`, `Probability`, `Emote`, `Duration`, `Sound`, `BroadcastTextId`, `TextRange`, `comment`) VALUES
(157300, 0, 0, '|TINTERFACE\\ICONS\\Ability_Earthen_Pillar.blp:20|t Avoid Tunk\'s |cFFFF0404|Hspell:308463|h[Seismic Slam]|h|r by moving to the left or right!', 42, 0, 100, 0, 0, 0, 0, 0, 'Tunk to Player'), -- Missing BroadcastTextId
(157300, 1, 0, '|TINTERFACE\\ICONS\\WARRIOR_DISRUPTINGSHOUT.BLP:20|t Some spells can interrupt your casting. Stop casting to avoid being interrupted by |cFFFF0404|Hspell:321240|h[Interrupting Shout]|h|r!', 42, 0, 100, 0, 0, 0, 0, 0, 'Tunk to Player');

UPDATE `areatrigger_create_properties` SET `ScriptName`='at_tunk_seismic_slam'
WHERE `Id`=18034 AND `IsCustom`=0 AND `AreaTriggerId`=22171;
INSERT IGNORE INTO `spell_script_names` (spell_id,ScriptName)
VALUES (321240,'spell_tunk_interrupting_shout');

-- Instances and the current 12.1.5 exit quest.
INSERT INTO `instance_template` (`map`,`parent`,`script`) VALUES (2236,0,'instance_darkmaul_citadel') AS dc
ON DUPLICATE KEY UPDATE `script`=dc.`script`;
INSERT IGNORE INTO `lfg_dungeon_template`
(dungeonId,name,position_x,position_y,position_z,orientation,requiredItemLevel)
VALUES (2043,'Darkmaul Citadel',791.0,-1822.5,181.5,5.9,0);
UPDATE `creature_template` SET `ScriptName`='npc_northgate_citadel_entrance',`npcflag`=`npcflag`|1
WHERE `entry` IN (156965,167183);
UPDATE `creature` SET `npcflag`=`npcflag`|1 WHERE `map`=2175 AND `id` IN (156965,167183) AND `npcflag` IS NOT NULL;
UPDATE `creature_template` SET `ScriptName`='boss_tunk' WHERE `entry`=157300;
UPDATE `creature_template` SET `ScriptName`='boss_northgate_gorgroth' WHERE `entry`=156814;
UPDATE `creature_template` SET `ScriptName`='npc_northgate_ritual_kalecgos' WHERE `entry`=156501;
INSERT IGNORE INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES (308454,'spell_tunk_seismic_slam_selector');
INSERT IGNORE INTO `creature_text`
(CreatureID,GroupID,ID,Text,Type,Probability,BroadcastTextId,`comment`)
VALUES
(156814,0,0,'Puny vermin! You will not stop the ritual! Not after all we have done!',14,100,185555,'Darkmaul Citadel - Gor''groth engages'),
(156814,1,0,'We... will be... the final sacrifice!',14,100,185559,'Darkmaul Citadel - Gor''groth sacrifices himself'),
(156501,0,0,'I can''t... control my actions! Survive while I... dispel this foul magic!',14,100,291073,'Darkmaul Citadel - Kalecgos under the ritual'),
(156501,1,0,'Free at last! Let us leave this place at once!',12,100,291074,'Darkmaul Citadel - Kalecgos freed');

UPDATE `creature_template` SET `faction`=35 WHERE `faction`=0 AND `entry` IN
(156954,156961,156960,167183,167596,167598,167630,167632,167633,167675,167676,244389,244496,184841,187403);

UPDATE `creature_template` SET `ScriptName`='npc_northgate_kalecgos_travel',`npcflag`=`npcflag`|1 WHERE `entry` IN (244389,244496);

-- The former capital-outro reward spells are absent from 70077.
UPDATE `quest_template` SET `RewardSpell`=0
WHERE (`ID`,`RewardSpell`) IN ((55991,344474),(59985,344475));
UPDATE `quest_template` SET `AllowableRaces`=6130900294268439629
WHERE `ID` IN (85678,56344,55981,55990,55989,55988,55992,55991,87547,87555,87562);
UPDATE `quest_template` SET `AllowableRaces`=12261800583900083122
WHERE `ID` IN (85679,59975,59978,59981,59980,59979,59984,59985,90840,90842,90843);

SET @NorthgateCreature := (SELECT COALESCE(MAX(`guid`),0) FROM `creature`);
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`npcflag`,`StringId`,`spawnDifficulties`)
WITH actors (`id`,`map`,`zoneId`,`areaId`,`phase`,`x`,`y`,`z`,`o`,`flags`,`role`,`difficulty`) AS (
    SELECT 238913,2444,13644,13722,0,3699,-1886,4.2,2.0,3,'northgate_exiles_kalecgos_alliance_wild_coast','0'
    UNION ALL SELECT 244496,2444,13644,13722,0,3880,-1826,3.2,3.9,3,'northgate_exiles_kalecgos_horde_wild_coast','0'
    UNION ALL SELECT 189022,2444,13644,13722,0,3704,-1885,4.5,2.1,2,'northgate_exiles_toddy_wild_coast','0'
    UNION ALL SELECT 184841,2444,13644,13722,0,3875,-1825,3.2,4.2,2,'northgate_exiles_naleidea_wild_coast','0'
    UNION ALL SELECT 187403,2444,13644,13722,0,3893,-1761,5.0,4.2,65537,'northgate_exiles_wild_coast_horde_inn','0'
)
SELECT @NorthgateCreature + ROW_NUMBER() OVER (ORDER BY a.role),a.id,a.map,a.zoneId,a.areaId,a.phase,a.x,a.y,a.z,a.o,
       NULLIF(a.flags,-1),a.role,a.difficulty
FROM actors a JOIN `creature_template` t ON t.entry=a.id
WHERE NOT EXISTS (
    SELECT 1 FROM `creature` c WHERE c.map=a.map AND c.id=a.id AND
        (c.StringId=a.role OR (c.PhaseId=a.phase AND ABS(c.position_x-a.x)<1 AND ABS(c.position_y-a.y)<1 AND ABS(c.position_z-a.z)<1))
);

INSERT IGNORE INTO `creature_queststarter` (`id`,`quest`) VALUES
(244496,90840),
(244496,90842),
(244496,90843);

INSERT IGNORE INTO `creature_questender` (`id`,`quest`) VALUES
(244496,90840),
(244496,90842),
(184841,90843);

INSERT INTO `quest_template_addon` (`ID`,`PrevQuestID`) VALUES
(87547,55991),
(87555,87547),
(87562,87555),
(90840,59985),
(90842,90840),
(90843,90842)
AS route
ON DUPLICATE KEY UPDATE `PrevQuestID`=route.`PrevQuestID`;

UPDATE `creature` SET `ScriptName`='npc_northgate_wild_coast_innkeeper'
WHERE `id`=187403 AND `map`=2444 AND `StringId`='northgate_exiles_wild_coast_horde_inn';
UPDATE `creature_template` SET `npcflag`=`npcflag`|2 WHERE `entry` IN (189077,184841);
INSERT INTO `game_tele` (`position_x`,`position_y`,`position_z`,`orientation`,`map`,`name`)
SELECT loc.x,loc.y,loc.z,loc.o,loc.map,loc.name
FROM (
    SELECT 186 AS x,-2289 AS y,82 AS z,0 AS o,2175 AS map,'NorthgateExilesCamp' AS name
    UNION ALL SELECT 392,-2440,126,0,2175,'NorthgateExilesHarpy'
    UNION ALL SELECT 92,-2247,95,0,2175,'NorthgateExilesPit'
    UNION ALL SELECT 70,-2128,-30,0,2175,'NorthgateExilesHrun'
    UNION ALL SELECT 320,-2174,107,0,2175,'NorthgateExilesBridge'
    UNION ALL SELECT 716,-1865,188,3.6,2175,'NorthgateExilesTerrace'
    UNION ALL SELECT 914,-1966,211,0,2236,'NorthgateExilesTunk'
    UNION ALL SELECT 830,-1811,249,0,2236,'NorthgateExilesRitual'
    UNION ALL SELECT 3697,-1883,4.2,0,2444,'NorthgateExilesWildCoastA'
    UNION ALL SELECT 3878,-1829,3.2,0,2444,'NorthgateExilesWildCoastH'
) loc WHERE NOT EXISTS (SELECT 1 FROM `game_tele` t WHERE t.name=loc.name);

-- Class lessons. Phase gates use the existing island phase IDs, with the class masks from the starter patch.

INSERT IGNORE INTO `phase_area` (`AreaId`,`PhaseId`,`Comment`) VALUES
(10424,13848,'Alliance class lesson targets'),
(10424,15385,'Horde class lesson targets'),
(10424,13850,'Alliance druids at the stone'),
(10424,15386,'Horde druids at the stone'),
(10424,13851,'Alliance cloth and plate lesson sites'),
(10424,15387,'Horde cloth and plate lesson sites');

INSERT IGNORE INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,`NegativeCondition`,`Comment`) VALUES
(26,13848,10424,20,6,469,0,0,'Alliance class lesson targets'),
(26,13848,10424,20,47,55194,64,0,'Alliance class lesson targets'),
(26,13848,10424,20,47,55992,64,1,'Alliance class lesson targets'),
(26,15385,10424,20,6,67,0,0,'Horde class lesson targets'),
(26,15385,10424,20,47,59950,64,0,'Horde class lesson targets'),
(26,15385,10424,20,47,59984,64,1,'Horde class lesson targets'),
(26,13850,10424,20,6,469,0,0,'Alliance druids at the stone'),
(26,13850,10424,20,47,59350,10,0,'Alliance druids at the stone'),
(26,15386,10424,20,6,67,0,0,'Horde druids at the stone'),
(26,15386,10424,20,47,59951,10,0,'Horde druids at the stone'),
(26,13851,10424,20,6,469,0,0,'Alliance cloth and plate lesson sites'),
(26,13851,10424,20,47,55194,64,0,'Alliance cloth and plate lesson sites'),
(26,13851,10424,20,47,55992,64,1,'Alliance cloth and plate lesson sites'),
(26,15387,10424,20,6,67,0,0,'Horde cloth and plate lesson sites'),
(26,15387,10424,20,47,59950,64,0,'Horde cloth and plate lesson sites'),
(26,15387,10424,20,47,59984,64,1,'Horde cloth and plate lesson sites');

SET @NorthgateCreature := (SELECT COALESCE(MAX(`guid`),0) FROM `creature`);
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`npcflag`,`StringId`,`spawnDifficulties`)
WITH actors (`id`,`map`,`zoneId`,`areaId`,`phase`,`x`,`y`,`z`,`o`,`flags`,`role`,`difficulty`) AS (
    SELECT 167309,2175,10424,10529,15388,182,-2282,81.95,0.53,3,'northgate_exiles_herbert_camp','0'
    UNION ALL SELECT 166575,2175,10424,10529,15389,184,-2288,81.9,1.5,2,'northgate_exiles_crenna_camp','0'
    UNION ALL SELECT 167473,2175,10424,10530,15386,322.6,-2057.3,112.4,3.0,3,'northgate_exiles_crenna_stone','0'
    UNION ALL SELECT 167308,2175,10424,10529,15385,188,-2278,81.93,5.0,3,'northgate_exiles_bo_camp','0'
    UNION ALL SELECT 164835,2175,10424,10529,13848,317,-2298,84.2,2.6,3,'northgate_exiles_keela_lesson','0'
    UNION ALL SELECT 167537,2175,10424,10529,15385,316,-2299,84.2,2.6,3,'northgate_exiles_bo_lesson','0'
    UNION ALL SELECT 162998,2175,10424,10588,13851,249,-2453,120,1.94,3,'northgate_exiles_yorah','0'
    UNION ALL SELECT 167179,2175,10424,10588,15387,256,-2465,120,1.94,3,'northgate_exiles_daelya','0'
    UNION ALL SELECT 163108,2175,10424,10529,13851,223,-2416,90,2.4,3,'northgate_exiles_branven','0'
    UNION ALL SELECT 167188,2175,10424,10529,15387,222,-2416,90,2.4,3,'northgate_exiles_shazul','0'
    UNION ALL SELECT 163024,2175,10424,12851,13851,167,-2062,77,0.8,3,'northgate_exiles_coulston','0'
    UNION ALL SELECT 167586,2175,10424,12851,15387,167,-2062,77,0.8,3,'northgate_exiles_drizza','0'
    UNION ALL SELECT 163209,2175,10424,10588,13851,399,-2295,108,4,1,'northgate_exiles_hubert','0'
    UNION ALL SELECT 167478,2175,10424,10588,15387,399,-2295,108,4,1,'northgate_exiles_sprag','0'
    UNION ALL SELECT 162943,2175,10424,10568,0,355,-2264,103,2.5,3,'northgate_exiles_hjalmar','0'
    UNION ALL SELECT 163031,2175,10424,12851,0,278,-2164,101.6,0.8,0,'northgate_exiles_gutgruk','0'
    UNION ALL SELECT 163329,2175,10424,10529,0,180,-2286,82,0.8,2,'northgate_exiles_wolf_tutor','0'
    UNION ALL SELECT 163137,2175,10424,10529,13851,224,-2428,92,0.0,0,'northgate_exiles_recruit_163137_0','0'
    UNION ALL SELECT 163137,2175,10424,10529,13851,239,-2418,90,0.0,0,'northgate_exiles_recruit_163137_1','0'
    UNION ALL SELECT 163137,2175,10424,10529,13851,229,-2421,91,0.0,0,'northgate_exiles_recruit_163137_2','0'
    UNION ALL SELECT 167592,2175,10424,10529,15387,224,-2428,92,0.0,0,'northgate_exiles_recruit_167592_0','0'
    UNION ALL SELECT 167592,2175,10424,10529,15387,239,-2418,90,0.0,0,'northgate_exiles_recruit_167592_1','0'
    UNION ALL SELECT 167592,2175,10424,10529,15387,229,-2421,91,0.0,0,'northgate_exiles_recruit_167592_2','0'
    UNION ALL SELECT 163338,2175,10424,10529,0,213,-2359,82.5,0.0,1,'northgate_exiles_bound_wolf_0','0'
    UNION ALL SELECT 163338,2175,10424,10529,0,221,-2372,83.0,0.0,1,'northgate_exiles_bound_wolf_1','0'
    UNION ALL SELECT 163338,2175,10424,10529,0,205,-2384,83.0,0.0,1,'northgate_exiles_bound_wolf_2','0'
)
SELECT @NorthgateCreature + ROW_NUMBER() OVER (ORDER BY a.role),a.id,a.map,a.zoneId,a.areaId,a.phase,a.x,a.y,a.z,a.o,
       NULLIF(a.flags,-1),a.role,a.difficulty
FROM actors a JOIN `creature_template` t ON t.entry=a.id
WHERE NOT EXISTS (
    SELECT 1 FROM `creature` c WHERE c.map=a.map AND c.id=a.id AND
        (c.StringId=a.role OR (c.PhaseId=a.phase AND ABS(c.position_x-a.x)<1 AND ABS(c.position_y-a.y)<1 AND ABS(c.position_z-a.z)<1))
);

INSERT IGNORE INTO `creature_queststarter` (`id`,`quest`) VALUES
(161666,59355),
(161666,59356),
(161666,60168),
(167215,59952),
(167215,59953),
(167215,60162),
(156886,59352),
(156886,59354),
(167309,59954),
(167309,59955),
(156885,59347),
(164835,59349),
(156801,58923),
(156801,58953),
(156801,58917),
(156801,58962),
(156801,58914),
(167216,59958),
(167216,59961),
(167216,59967),
(167216,59970),
(167216,59971),
(162998,58946),
(167179,60174),
(163108,58960),
(167188,59965),
(162943,58915),
(162943,59972),
(163329,59002);

INSERT IGNORE INTO `creature_questender` (`id`,`quest`) VALUES
(161666,59355),
(161666,59356),
(161666,60168),
(167215,59952),
(167215,59953),
(167215,60162),
(156886,59352),
(156886,59354),
(167309,59954),
(167309,59955),
(164835,59347),
(162998,58923),
(162998,58946),
(167179,59958),
(167179,60174),
(163108,58953),
(163108,58960),
(167188,59961),
(167188,59965),
(156801,58933),
(167216,59968),
(163246,58962),
(167481,59970),
(162943,58914),
(162943,59971),
(156801,58915),
(167216,59972),
(163329,59002),
(167473,59951);

INSERT INTO `quest_template_addon` (`ID`,`PrevQuestID`) VALUES
(59355,55194),
(59347,55194),
(58923,55194),
(58953,55194),
(58917,55194),
(59002,0),
(58962,55194),
(58914,55194),
(59952,59950),
(59956,59950),
(59958,59950),
(59961,59950),
(59967,59950),
(59970,59950),
(59971,59950),
(59352,55882),
(59954,59947)
AS route
ON DUPLICATE KEY UPDATE `PrevQuestID`=route.`PrevQuestID`;

INSERT IGNORE INTO `conditions`
(SourceTypeOrReferenceId,SourceGroup,SourceEntry,ElseGroup,ConditionTypeOrReference,ConditionValue1,ConditionValue2,Comment)
VALUES
(26,13836,10529,20,47,55882,74,'Meredy stays at camp after the return'),
(26,13318,10424,20,47,55882,74,'Kee-La at the camp after the roost');
INSERT IGNORE INTO `phase_area` (AreaId,PhaseId,Comment) VALUES
(10424,15011,'Private Cole at the Ogre Ruins'),(10424,15447,'Grunt Throg at the Ogre Ruins'),
(10424,13318,'Alliance crew at the camp after the rescue');

UPDATE `creature_template` SET `npcflag`=`npcflag`|3,`faction`=IF(`faction`=0,35,`faction`),
 `ScriptName`='npc_northgate_class_lesson'
WHERE `entry` IN (156801,167216,156886,167309,164835,164907,167473,162998,167179,163108,167188,
                    163209,167478,162943,161666,167215);
UPDATE `creature_template` SET `npcflag`=`npcflag`|2,`faction`=IF(`faction`=0,35,`faction`)
WHERE `entry` IN (156885,156932,167262,163246,167481,163329);
UPDATE `creature_template` SET `faction`=IF(`faction`=0,35,`faction`),`ScriptName`='npc_northgate_class_recruit'
WHERE `entry` IN (163137,167592);
UPDATE `creature_template` SET `npcflag`=`npcflag`|1,`faction`=35,`ScriptName`='npc_northgate_ghost_wolf'
WHERE `entry`=163338;
UPDATE `creature_template` SET `ScriptName`='npc_northgate_class_duel' WHERE `entry` IN (164865,162947);
UPDATE `creature_template` SET `KillCredit1`=175015,`faction`=IF(`faction`=0,14,`faction`)
WHERE `entry`=163031 AND `KillCredit1`=0;
UPDATE `creature_template` SET `ScriptName`='npc_northgate_freezing_trap' WHERE `entry`=164986;
UPDATE `creature_template` SET `ScriptName`='npc_northgate_stalking_prowler' WHERE `entry`=164990;
UPDATE `quest_template_addon` SET `SourceSpellID`=321163,`ScriptName`='quest_northgate_hunting_stalker'
WHERE `ID` IN (59356,59953);
UPDATE `creature` SET `npcflag`=`npcflag`|3
WHERE `map`=2175 AND `npcflag` IS NOT NULL AND `id` IN (156801,167216,156886,161666,167215,164907);

-- Build 70077 has the Horde altar objective ID. Restore its matching
-- template using the Alliance altar's native display if the template is absent.
INSERT IGNORE INTO `gameobject_template` (`entry`,`type`,`displayId`,`name`,`IconName`,`castBarCaption`,`size`)
SELECT 351423,10,`displayId`,`name`,`IconName`,`castBarCaption`,`size`
FROM `gameobject_template` WHERE `entry`=342068;

SET @NorthgateObject := (SELECT COALESCE(MAX(`guid`),0) FROM `gameobject`);
INSERT INTO `gameobject` (`guid`,`id`,`map`,`zoneId`,`areaId`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`rotation2`,`rotation3`,`state`,`animprogress`,`StringId`)
WITH objects (`id`,`area`,`phase`,`x`,`y`,`z`,`o`,`role`) AS (
    SELECT 346113,10530,0,323.3,-2052.5,113,0,'northgate_exiles_druid_stone'
    UNION ALL SELECT 325908,10529,0,309.0,-2275.0,77.0,0,'northgate_exiles_lake_tome'
    UNION ALL SELECT 351427,10529,0,237.0,-2285.0,81.0,0,'northgate_exiles_trap_silk'
    UNION ALL SELECT 346277,10529,0,269.0,-2271.0,81.0,0,'northgate_exiles_trap_spring'
    UNION ALL SELECT 342365,10529,0,179.0,-2284.0,82.0,0,'northgate_exiles_ritual_campfire'
    UNION ALL SELECT 342068,10588,13851,243.0,-2449.0,118.0,0,'northgate_exiles_alliance_altar'
    UNION ALL SELECT 351423,10588,15387,243.0,-2449.0,118.0,0,'northgate_exiles_horde_altar'
    UNION ALL SELECT 350998,10588,0,399.0,-2297.0,108.0,0,'northgate_exiles_old_grimoire'
    UNION ALL SELECT 325914,12851,0,176,-2046,75,0,'northgate_exiles_poison_0'
    UNION ALL SELECT 325914,12851,0,201,-2044,75,0,'northgate_exiles_poison_1'
    UNION ALL SELECT 325914,12851,0,159,-2032,77,0,'northgate_exiles_poison_2'
    UNION ALL SELECT 342366,10529,0,264,-2287,80,0,'northgate_exiles_veil_blossom_0'
    UNION ALL SELECT 342366,10529,0,274,-2294,81,0,'northgate_exiles_veil_blossom_1'
    UNION ALL SELECT 342366,10529,0,283,-2298,80,0,'northgate_exiles_veil_blossom_2'
    UNION ALL SELECT 342366,10529,0,288,-2289,82,0,'northgate_exiles_veil_blossom_3'
)
SELECT @NorthgateObject + ROW_NUMBER() OVER (ORDER BY a.role),a.id,2175,10424,a.area,a.phase,a.x,a.y,a.z,a.o,
       SIN(a.o/2),COS(a.o/2),1,255,a.role
FROM objects a JOIN `gameobject_template` t ON t.entry=a.id
WHERE NOT EXISTS (
    SELECT 1 FROM `gameobject` g WHERE g.map=2175 AND g.id=a.id AND
        (g.StringId=a.role OR (ABS(g.position_x-a.x)<0.7 AND ABS(g.position_y-a.y)<0.7 AND ABS(g.position_z-a.z)<0.7))
);

UPDATE `gameobject_template` SET `ScriptName`='go_northgate_class_lesson' WHERE `entry` IN
(325908,346113,351427,346277,342365,342068,351423,350998,325914,342366);

-- Each successful Resurrection or wolf rescue uses the target's physical
-- spawn GUID. Persist that progress in the native quest tracking data.
SET @NorthgateTracking := (SELECT COALESCE(MAX(SpawnTrackingId),0) FROM `spawn_tracking_template`);
DROP TEMPORARY TABLE IF EXISTS `northgate_exiles_class_tracking`;
CREATE TEMPORARY TABLE `northgate_exiles_class_tracking`
SELECT @NorthgateTracking + ROW_NUMBER() OVER (ORDER BY c.guid) AS TrackingId,c.guid AS SpawnId,c.PhaseId,
       CASE c.id WHEN 163137 THEN '395224' WHEN 167592 THEN '397323' ELSE '395318' END AS Objectives
FROM `creature` c
WHERE c.map=2175 AND c.id IN (163137,167592,163338)
  AND NOT EXISTS (SELECT 1 FROM `spawn_tracking` st WHERE st.SpawnType=0 AND st.SpawnId=c.guid);
INSERT INTO `spawn_tracking_template` (SpawnTrackingId,MapId,PhaseId)
SELECT TrackingId,2175,PhaseId FROM `northgate_exiles_class_tracking`;
INSERT INTO `spawn_tracking_quest_objective` (SpawnTrackingId,QuestObjectiveId)
SELECT t.TrackingId,o.Objective FROM `northgate_exiles_class_tracking` t
JOIN (SELECT 395224 AS Objective UNION ALL SELECT 397323 UNION ALL SELECT 395318) o
ON FIND_IN_SET(o.Objective,REPLACE(t.Objectives,' ',','))>0;
INSERT INTO `spawn_tracking` (SpawnTrackingId,SpawnType,SpawnId,QuestObjectiveIds)
SELECT TrackingId,0,SpawnId,Objectives FROM `northgate_exiles_class_tracking`;
INSERT IGNORE INTO `spawn_tracking_state` (SpawnType,SpawnId,State,Visible)
SELECT 0,c.guid,s.State,IF(s.State=2,0,1) FROM `creature` c
CROSS JOIN (SELECT 0 AS State UNION ALL SELECT 1 UNION ALL SELECT 2) s
WHERE c.map=2175 AND c.id IN (163137,167592,163338);
DROP TEMPORARY TABLE `northgate_exiles_class_tracking`;

-- What's Your Specialty? gives the faction mount. The quest script teaches Apprentice Riding.
UPDATE `quest_template` SET `RewardItem1`=CASE `ID` WHEN 87547 THEN 25470 ELSE 25474 END,
    `RewardAmount1`=1
WHERE `ID` IN (87547,90840);

UPDATE `quest_template` SET `AllowableRaces`=6130900294268439629 | 12261800583900083122 WHERE `ID`=59002;
UPDATE `quest_template_addon` SET `PrevQuestID`=0 WHERE `ID`=59969 AND `PrevQuestID`=59949;
INSERT IGNORE INTO `conditions`
(`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionValue1`,`NegativeCondition`,`Comment`) VALUES
(19,0,59002,0,6,469,0,'A Shaman''s Duty - Alliance'),
(19,0,59002,0,8,55194,0,'A Shaman''s Duty - After Alliance Stocking Up on Supplies'),
(19,0,59002,1,6,67,0,'A Shaman''s Duty - Horde'),
(19,0,59002,1,8,59950,0,'A Shaman''s Duty - After Horde Stocking Up on Supplies'),
(19,0,59002,1,8,59969,1,'A Shaman''s Duty - Already rewarded on the old Horde quest');
SET @NorthgateCreature := (SELECT COALESCE(MAX(`guid`),0) FROM `creature`);
INSERT INTO `creature` (`guid`,`id`,`map`,`zoneId`,`areaId`,`PhaseId`,`position_x`,`position_y`,`position_z`,`orientation`,`npcflag`,`StringId`,`spawnDifficulties`)
SELECT @NorthgateCreature+1,156960,2175,10424,10530,13842,712,-1873,187,3.6,2,'northgate_exiles_wrathion_terrace','0'
WHERE NOT EXISTS (SELECT 1 FROM `creature` WHERE `map`=2175 AND `id`=156960 AND `PhaseId`=13842);

INSERT IGNORE INTO `creature_queststarter` (`id`,`quest`) VALUES
(156960,55989),(156965,55992),(238913,87547),(238913,87555),(238913,87562),
(167308,59956),(167537,59957),(166575,59951),(163024,58933),(167586,59968);
INSERT IGNORE INTO `creature_questender` (`id`,`quest`) VALUES
(156960,55989),(156965,55990),(238913,55991),(238913,87547),(238913,87555),(189022,87562),
(156807,59349),(167308,59956),(167212,59957),(163024,58917),(167586,59967);

UPDATE `creature_template` SET `npcflag`=`npcflag`|3,`faction`=IF(`faction`=0,35,`faction`) WHERE `entry` IN (162972,167184);
UPDATE `creature_template` SET `npcflag`=`npcflag`|2,`faction`=IF(`faction`=0,35,`faction`)
WHERE `entry` IN (156960,166575,189022,238913,156965,167308,167537,163024,167586);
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
INSERT IGNORE INTO `conditions`
(`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionValue1`,`ConditionValue2`,
 `ConditionValue3`,`NegativeCondition`,`Comment`) VALUES
(26,13852,10424,0,6,469,0,0,0,'Alliance captain at the Harpy Roost report'),
(26,13852,10424,0,47,55882,10,0,0,'Camp report from the Harpy Roost'),
(26,13840,10424,20,48,390131,0,1,1,'Alliance at Darkmaul Bridge before taking the disguise');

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
