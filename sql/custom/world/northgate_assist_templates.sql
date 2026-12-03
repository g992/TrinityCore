-- NorthgateAssist companion creature templates (950000 - 950007)
-- Textured NPC models (Argent Crusade / Kirin Tor / Silver Covenant / Ravenholdt) + weapons.
-- Real health/damage are set at runtime by AssistBotAI (scaled to the owner), template values are placeholders.

DELETE FROM `creature_template` WHERE `entry` BETWEEN 950000 AND 950007;
DELETE FROM `creature_template_difficulty` WHERE `Entry` BETWEEN 950000 AND 950007;
DELETE FROM `creature_template_model` WHERE `CreatureID` BETWEEN 950000 AND 950007;
DELETE FROM `creature_equip_template` WHERE `CreatureID` BETWEEN 950000 AND 950007;

INSERT INTO `creature_template`
(`entry`, `name`, `subname`, `faction`, `npcflag`, `speed_walk`, `speed_run`, `scale`, `Classification`, `dmgschool`, `BaseAttackTime`, `RangeAttackTime`, `unit_class`, `type`, `RegenHealth`, `ScriptName`)
VALUES
(950000, 'Страж Авангарда',      'Спутник: Танк',      35, 0, 1.0, 1.14286, 1.0, 0, 0, 2000, 2000, 1, 7, 1, 'npc_northgate_assist'),
(950001, 'Целитель Света',       'Спутник: Хил',       35, 0, 1.0, 1.14286, 1.0, 0, 0, 2000, 2000, 8, 7, 1, 'npc_northgate_assist'),
(950002, 'Берсерк Ярости',       'Спутник: Мили-ДД',   35, 0, 1.0, 1.14286, 1.0, 0, 0, 2000, 2000, 1, 7, 1, 'npc_northgate_assist'),
(950003, 'Маг Мороза',           'Спутник: РДД',       35, 0, 1.0, 1.14286, 1.0, 0, 0, 2000, 2000, 8, 7, 1, 'npc_northgate_assist'),
(950004, 'Следопыт Зверей',      'Спутник: РДД',       35, 0, 1.0, 1.14286, 1.0, 0, 0, 2000, 2000, 1, 7, 1, 'npc_northgate_assist'),
(950005, 'Наставница Покаяния',  'Спутник: Хил-ДД',    35, 0, 1.0, 1.14286, 1.0, 0, 0, 2000, 2000, 8, 7, 1, 'npc_northgate_assist'),
(950006, 'Клинок Тени',          'Спутник: Разбойник', 35, 0, 1.0, 1.14286, 1.0, 0, 0, 1800, 2000, 4, 7, 1, 'npc_northgate_assist'),
(950007, 'Друид Когтя',          'Спутник: Друид',     35, 0, 1.0, 1.14286, 1.0, 0, 0, 1800, 2000, 4, 7, 1, 'npc_northgate_assist');

INSERT INTO `creature_template_difficulty`
(`Entry`, `DifficultyID`, `HealthScalingExpansion`, `HealthModifier`, `ManaModifier`, `ArmorModifier`, `DamageModifier`, `VerifiedBuild`)
VALUES
(950000, 0, -1, 1.0, 1.0, 1.5, 1.0, 0),
(950001, 0, -1, 1.0, 2.0, 1.0, 1.0, 0),
(950002, 0, -1, 1.0, 1.0, 1.1, 1.0, 0),
(950003, 0, -1, 1.0, 2.0, 0.9, 1.0, 0),
(950004, 0, -1, 1.0, 1.0, 1.0, 1.0, 0),
(950005, 0, -1, 1.0, 2.0, 1.0, 1.0, 0),
(950006, 0, -1, 1.0, 1.0, 1.0, 1.0, 0),
(950007, 0, -1, 1.0, 1.0, 1.1, 1.0, 0);

INSERT INTO `creature_template_model`
(`CreatureID`, `Idx`, `CreatureDisplayID`, `DisplayScale`, `Probability`, `VerifiedBuild`)
VALUES
-- Tank: Argent Champion
(950000, 0, 26838, 1.0, 1.0, 0), (950000, 1, 26839, 1.0, 1.0, 0), (950000, 2, 26840, 1.0, 1.0, 0), (950000, 3, 26841, 1.0, 1.0, 0),
-- Holy Priest: Argent Battle-Priest
(950001, 0, 26842, 1.0, 1.0, 0), (950001, 1, 26843, 1.0, 1.0, 0), (950001, 2, 26844, 1.0, 1.0, 0), (950001, 3, 26845, 1.0, 1.0, 0),
-- Fury Warrior: Argent Crusader
(950002, 0, 26228, 1.0, 1.0, 0), (950002, 1, 26229, 1.0, 1.0, 0), (950002, 2, 26230, 1.0, 1.0, 0), (950002, 3, 26231, 1.0, 1.0, 0),
-- Frost Mage: Kirin Tor Battle-Mage
(950003, 0, 28780, 1.0, 1.0, 0), (950003, 1, 28884, 1.0, 1.0, 0), (950003, 2, 28885, 1.0, 1.0, 0), (950003, 3, 28886, 1.0, 1.0, 0),
-- BM Hunter: Silver Covenant Ranger
(950004, 0, 28754, 1.0, 1.0, 0), (950004, 1, 28755, 1.0, 1.0, 0), (950004, 2, 28756, 1.0, 1.0, 0),
-- Discipline Priest: Argent Priestess
(950005, 0, 29760, 1.0, 1.0, 0), (950005, 1, 29761, 1.0, 1.0, 0),
-- Subtlety Rogue: Ravenholdt Assassin
(950006, 0, 5907, 1.0, 1.0, 0), (950006, 1, 5908, 1.0, 1.0, 0), (950006, 2, 5909, 1.0, 1.0, 0), (950006, 3, 5910, 1.0, 1.0, 0),
-- Feral Druid: Cat Form
(950007, 0, 892, 1.0, 1.0, 0);

INSERT INTO `creature_equip_template`
(`CreatureID`, `ID`, `ItemID1`, `AppearanceModID1`, `ItemVisual1`, `ItemID2`, `AppearanceModID2`, `ItemVisual2`, `ItemID3`, `AppearanceModID3`, `ItemVisual3`, `VerifiedBuild`)
VALUES
(950000, 1, 37917, 0, 0, 0,     0, 0, 0,     0, 0, 0),
(950001, 1, 42544, 0, 0, 42543, 0, 0, 0,     0, 0, 0),
(950002, 1, 39658, 0, 0, 0,     0, 0, 0,     0, 0, 0),
(950003, 1, 45726, 0, 0, 45727, 0, 0, 0,     0, 0, 0),
(950004, 1, 34877, 0, 0, 0,     0, 0, 34281, 0, 0, 0),
(950005, 1, 28738, 0, 0, 0,     0, 0, 0,     0, 0, 0),
(950006, 1, 2179,  0, 0, 2711,  0, 0, 0,     0, 0, 0);
