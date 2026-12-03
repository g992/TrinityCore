-- NorthgateAssist MVP Creature Templates (950000 - 950004)
-- Apply to `world` database before using .assist commands.

DELETE FROM `creature_template` WHERE `entry` BETWEEN 950000 AND 950004;
DELETE FROM `creature_template_difficulty` WHERE `Entry` BETWEEN 950000 AND 950004;
DELETE FROM `creature_template_model` WHERE `CreatureID` BETWEEN 950000 AND 950004;

INSERT INTO `creature_template`
(`entry`, `name`, `subname`, `faction`, `npcflag`, `speed_walk`, `speed_run`, `scale`, `Classification`, `dmgschool`, `BaseAttackTime`, `RangeAttackTime`, `unit_class`, `type`, `RegenHealth`, `ScriptName`)
VALUES
(950000, 'Страж Авангарда',  'Ассистент: Танк',      35, 0, 1.0, 1.14286, 1.0, 0, 0, 2000, 2000, 1, 7, 1, 'npc_northgate_assist'),
(950001, 'Целитель Света',   'Ассистент: Хил',       35, 0, 1.0, 1.14286, 1.0, 0, 0, 2000, 2000, 8, 7, 1, 'npc_northgate_assist'),
(950002, 'Берсерк Ярости',   'Ассистент: Мили-ДД',   35, 0, 1.0, 1.14286, 1.0, 0, 0, 1800, 2000, 1, 7, 1, 'npc_northgate_assist'),
(950003, 'Маг Мороза',       'Ассистент: РДД',       35, 0, 1.0, 1.14286, 1.0, 0, 0, 2000, 2000, 8, 7, 1, 'npc_northgate_assist'),
(950004, 'Следопыт Зверей',  'Ассистент: РДД',       35, 0, 1.0, 1.14286, 1.0, 0, 0, 2000, 2000, 2, 7, 1, 'npc_northgate_assist');

INSERT INTO `creature_template_difficulty`
(`Entry`, `DifficultyID`, `HealthModifier`, `ManaModifier`, `ArmorModifier`, `DamageModifier`, `VerifiedBuild`)
VALUES
(950000, 0, 1.65, 1.0, 1.5, 0.85, 0),
(950001, 0, 0.95, 2.0, 1.0, 0.70, 0),
(950002, 0, 1.10, 1.0, 1.1, 1.00, 0),
(950003, 0, 0.90, 2.0, 0.9, 1.00, 0),
(950004, 0, 1.00, 1.0, 1.0, 1.00, 0);

INSERT INTO `creature_template_model`
(`CreatureID`, `Idx`, `CreatureDisplayID`, `DisplayScale`, `Probability`, `VerifiedBuild`)
VALUES
(950000, 0, 49, 1.0, 1.0, 0),
(950001, 0, 50, 1.0, 1.0, 0),
(950002, 0, 51, 1.0, 1.0, 0),
(950003, 0, 55, 1.0, 1.0, 0),
(950004, 0, 57, 1.0, 1.0, 0);
