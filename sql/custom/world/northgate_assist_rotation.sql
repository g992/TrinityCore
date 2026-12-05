-- NorthgateAssist companion rotations. See northgate_assist_stage1.md for audit evidence.
-- Strategies handle targeting and utility phases. Within each phase, lower Priority acts first.
-- Conditions are joined by &. HP checks accept < and <=.
-- Other checks: enemies>=N, target_missing_aura=ID, self_missing_aura=ID, stealthed, in_melee, tanking.
-- LearnLevel=0 marks an unannotated custom row. Existing tuned rows retain their current MinLevel.

CREATE TABLE IF NOT EXISTS `northgate_assist_rotation` (
  `Spec` varchar(16) NOT NULL,
  `Priority` smallint unsigned NOT NULL,
  `SpellID` int unsigned NOT NULL,
  `Kind` varchar(16) NOT NULL,
  `MinLevel` tinyint unsigned NOT NULL,
  `LearnLevel` tinyint unsigned NOT NULL DEFAULT 0,
  `Conditions` varchar(255) NOT NULL DEFAULT '',
  `Comment` varchar(120) NOT NULL DEFAULT '',
  PRIMARY KEY (`Spec`, `Priority`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

SET @ng_assist_ddl = IF(
  EXISTS (SELECT 1 FROM information_schema.columns
          WHERE table_schema = DATABASE() AND table_name = 'northgate_assist_rotation'
            AND column_name = 'Spec' AND character_maximum_length < 16),
  'ALTER TABLE `northgate_assist_rotation` MODIFY COLUMN `Spec` varchar(16) NOT NULL',
  'DO 0'
);
PREPARE ng_assist_stmt FROM @ng_assist_ddl;
EXECUTE ng_assist_stmt;
DEALLOCATE PREPARE ng_assist_stmt;

SET @ng_assist_ddl = IF(
  EXISTS (SELECT 1 FROM information_schema.columns
          WHERE table_schema = DATABASE() AND table_name = 'northgate_assist_rotation' AND column_name = 'LearnLevel'),
  'DO 0',
  'ALTER TABLE `northgate_assist_rotation` ADD COLUMN `LearnLevel` tinyint unsigned NOT NULL DEFAULT 0 AFTER `MinLevel`'
);
PREPARE ng_assist_stmt FROM @ng_assist_ddl;
EXECUTE ng_assist_stmt;
DEALLOCATE PREPARE ng_assist_stmt;

-- Match the exact prior seed before upgrading or retiring it. Edited rows are left intact.
DROP TEMPORARY TABLE IF EXISTS `tmp_ng_assist_rotation_seed`;
CREATE TEMPORARY TABLE `tmp_ng_assist_rotation_seed` (
  `Spec` varchar(16) NOT NULL,
  `Priority` smallint unsigned NOT NULL,
  `OldSpellID` int unsigned NOT NULL,
  `Kind` varchar(16) NOT NULL,
  `OldMinLevel` tinyint unsigned NOT NULL,
  `OldConditions` varchar(255) NOT NULL,
  `Comment` varchar(120) NOT NULL,
  `SpellID` int unsigned NOT NULL,
  `LearnLevel` tinyint unsigned NOT NULL,
  `MinLevel` tinyint unsigned NOT NULL,
  `Conditions` varchar(255) NOT NULL,
  PRIMARY KEY (`Spec`, `Priority`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

INSERT INTO `tmp_ng_assist_rotation_seed` VALUES
('prot',  10,  12975, 'Defensive'     , 45, 'self_hp<=30', 'Last Stand',  12975,  0,  0, 'self_hp<=30'),
('prot',  20,    871, 'Defensive'     , 55, 'self_hp<=40', 'Shield Wall',    871, 27, 30, 'self_hp<=40'),
('prot',  30, 190456, 'Defensive'     , 25, 'tanking&self_hp<=80&self_missing_aura=190456', 'Ignore Pain', 190456, 11, 15, 'tanking&self_hp<=80&self_missing_aura=190456'),
('prot',  40,   2565, 'Defensive'     ,  6, 'tanking&self_hp<=95&self_missing_aura=132404', 'Shield Block',   2565,  6, 10, 'tanking&self_hp<=95&self_missing_aura=132404'),
('prot',  50,    355, 'Taunt'         ,  8, '', 'Taunt',    355,  8, 10, ''),
('prot',  60,   6552, 'Interrupt'     ,  7, '', 'Pummel',   6552,  7, 10, ''),
('prot',  70,    100, 'GapCloser'     ,  2, '', 'Charge',    100,  2,  5, ''),
('prot',  80,  57755, 'GapCloser'     , 10, '', 'Heroic Throw',  57755, 10, 10, ''),
('prot',  90, 107574, 'Cooldown'      , 65, 'in_melee', 'Avatar', 107574, 51, 55, 'in_melee'),
('prot', 100,   1160, 'Cooldown'      , 35, 'enemies>=2', 'Demoralizing Shout',   1160, 13, 15, 'enemies>=2'),
('prot', 110,   6343, 'DamageAoe'     , 15, 'enemies>=2', 'Thunder Clap on packs',   6343, 10, 10, 'enemies>=2'),
('prot', 120,   6572, 'DamageAoe'     , 20, 'enemies>=2', 'Revenge on packs',   6572, 13, 15, 'enemies>=2'),
('prot', 130,  23922, 'DamageSingle'  ,  3, '', 'Shield Slam',  23922,  3,  5, ''),
('prot', 140,   6343, 'DamageSingle'  , 15, '', 'Thunder Clap on one target',   6343, 10, 10, ''),
('prot', 150, 163201, 'DamageSingle'  , 10, 'target_hp<20', 'Execute', 163201, 10, 10, 'target_hp<20'),
('prot', 160,   1464, 'DamageSingle'  ,  1, '', 'Slam',   1464,  1,  5, ''),
('holy',  10,  19236, 'Defensive'     , 20, 'self_hp<=35', 'Desperate Prayer',  19236, 26, 30, 'self_hp<=35'),
('holy',  20,   2050, 'HealEmergency' , 35, 'target_hp<40', 'Holy Word: Serenity',   2050, 11, 15, 'target_hp<40'),
('holy',  30,    527, 'Dispel'        , 10, '', 'Purify',    527, 10, 10, ''),
('holy',  40,  34861, 'HealAoe'       , 55, 'target_hp<=75', 'Holy Word: Sanctify',  34861, 13, 15, 'target_hp<=75'),
('holy',  50,    596, 'HealAoe'       , 25, 'target_hp<=80', 'Prayer of Healing',    596, 15, 15, 'target_hp<=80'),
('holy',  60,   2061, 'HealDirect'    ,  3, 'target_hp<=70', 'Flash Heal',   2061,  3,  5, 'target_hp<85'),
('holy',  70,   2060, 'HealDirect'    ,  1, 'target_hp<85', 'Heal',   2060,  0,  0, 'target_hp<85'),
('holy',  80,    139, 'HealHot'       , 15, 'target_hp<95&target_missing_aura=139', 'Renew',    139,  0,  0, 'target_hp<95&target_missing_aura=139'),
('holy',  90,   2006, 'Resurrect'     , 10, '', 'Resurrection',   2006, 10, 10, ''),
('holy', 100,  21562, 'Buff'          ,  6, '', 'Power Word: Fortitude',  21562,  6, 10, ''),
('holy', 110,  14914, 'DamageSingle'  , 30, 'target_missing_aura=14914', 'Holy Fire',  14914, 10, 10, 'target_missing_aura=14914'),
('holy', 120,    589, 'DamageSingle'  ,  2, 'target_missing_aura=589', 'Shadow Word: Pain',    589,  2,  5, 'target_missing_aura=589'),
('holy', 130,  88625, 'DamageSingle'  , 65, '', 'Holy Word: Chastise',  88625, 13, 15, ''),
('holy', 140,  32379, 'DamageSingle'  , 14, 'target_hp<20', 'Shadow Word: Death',  32379, 26, 30, 'target_hp<20'),
('holy', 150,    585, 'DamageSingle'  ,  1, '', 'Smite',    585,  1,  5, ''),
('fury',  10, 184364, 'Defensive'     , 20, 'self_hp<=40', 'Enraged Regeneration', 184364, 17, 20, 'self_hp<=40'),
('fury',  20,   6552, 'Interrupt'     ,  7, '', 'Pummel',   6552,  7, 10, ''),
('fury',  30,    100, 'GapCloser'     ,  2, '', 'Charge',    100,  2,  5, ''),
('fury',  40,   1719, 'Cooldown'      , 35, 'in_melee', 'Recklessness',   1719, 31, 35, 'in_melee'),
('fury',  50, 107574, 'Cooldown'      , 55, 'in_melee', 'Avatar', 107574, 53, 55, 'in_melee'),
('fury',  60, 184367, 'DamageSingle'  , 25, '', 'Rampage', 184367, 27, 30, ''),
('fury',  70, 385059, 'DamageAoe'     , 65, 'enemies>=2', 'Odyn''s Fury', 385059, 51, 55, 'enemies>=2'),
('fury',  80, 190411, 'DamageAoe'     , 10, 'enemies>=2', 'Whirlwind', 190411, 10, 10, 'enemies>=2'),
('fury',  90, 280735, 'DamageSingle'  ,  9, 'target_hp<20', 'Execute (Fury)',   5308, 10, 10, 'target_hp<20'),
('fury', 100,  23881, 'DamageSingle'  ,  1, '', 'Bloodthirst',  23881, 11, 15, ''),
('fury', 110,  85288, 'DamageSingle'  , 15, '', 'Raging Blow',  85288, 13, 15, ''),
('fury', 120,   1464, 'DamageSingle'  ,  1, '', 'Slam while Bloodthirst is on cooldown',   1464,  1,  5, ''),
('frost',  10,  45438, 'Defensive'     , 30, 'self_hp<=20', 'Ice Block',  45438, 11, 15, 'self_hp<=20'),
('frost',  20,  11426, 'Defensive'     , 11, 'self_hp<=70&self_missing_aura=11426', 'Ice Barrier',  11426, 11, 15, 'self_hp<=70&self_missing_aura=11426'),
('frost',  30,   2139, 'Interrupt'     ,  7, '', 'Counterspell',   2139,  7, 10, ''),
('frost',  40, 153595, 'DamageAoe'     , 55, 'enemies>=3', 'Comet Storm', 153595,  0,  0, 'enemies>=3'),
('frost',  50,  44614, 'DamageSingle'  , 19, '', 'Flurry',  44614, 19, 20, ''),
('frost',  60, 205021, 'DamageSingle'  , 65, '', 'Ray of Frost', 205021, 27, 30, ''),
('frost',  70,  84714, 'DamageAoe'     , 40, 'enemies>=2', 'Frozen Orb',  84714, 17, 20, 'enemies>=2'),
('frost',  80, 190356, 'DamageAoe'     , 12, 'enemies>=3', 'Blizzard', 190356, 13, 15, 'enemies>=3'),
('frost',  90,    120, 'DamageAoe'     , 18, 'enemies>=3', 'Cone of Cold',    120, 18, 20, 'enemies>=3'),
('frost', 100,  30455, 'DamageSingle'  , 10, '', 'Ice Lance',  30455, 11, 15, ''),
('frost', 110,    116, 'DamageSingle'  ,  1, '', 'Frostbolt',    116,  1,  5, ''),
('bm',  10, 186265, 'Defensive'     , 55, 'self_hp<=25', 'Aspect of the Turtle', 186265,  8, 10, 'self_hp<=25'),
('bm',  20, 109304, 'Defensive'     ,  9, 'self_hp<=45', 'Exhilaration', 109304,  9, 10, 'self_hp<=45'),
('bm',  30, 147362, 'Interrupt'     , 18, '', 'Counter Shot', 147362, 18, 20, ''),
('bm',  40,  19574, 'Cooldown'      , 20, '', 'Bestial Wrath',  19574, 20, 20, ''),
('bm',  50, 217200, 'DamageSingle'  , 12, 'target_missing_aura=217200', 'Barbed Shot', 217200, 13, 15, 'target_missing_aura=217200'),
('bm',  60,   2643, 'DamageAoe'     , 23, 'enemies>=3', 'Multi-Shot',   2643,  0,  0, 'enemies>=3'),
('bm',  70,  53351, 'DamageSingle'  , 42, 'target_hp<20', 'Kill Shot',  53351,  0,  0, 'target_hp<20'),
('bm',  80, 193455, 'DamageSingle'  , 14, '', 'Cobra Shot', 193455, 17, 20, ''),
('bm',  90,  56641, 'DamageSingle'  ,  1, '', 'Steady Shot',  56641,  1,  5, ''),
('disc',  10,  19236, 'Defensive'     , 20, 'self_hp<=35', 'Desperate Prayer',  19236, 26, 30, 'self_hp<=35'),
('disc',  20,     17, 'HealEmergency' ,  4, 'target_hp<40&target_missing_aura=17', 'Power Word: Shield',     17,  4,  5, 'target_hp<40&target_missing_aura=17'),
('disc',  30,    527, 'Dispel'        , 10, '', 'Purify',    527, 10, 10, ''),
('disc',  40, 194509, 'HealAoe'       , 55, 'target_hp<=75', 'Power Word: Radiance', 194509, 13, 15, 'target_hp<=75'),
('disc',  50,   2061, 'HealDirect'    ,  1, 'target_hp<=60', 'Flash Heal',   2061,  3,  5, 'target_hp<=60'),
('disc',  60,   2006, 'Resurrect'     , 10, '', 'Resurrection',   2006, 10, 10, ''),
('disc',  70,  21562, 'Buff'          ,  6, '', 'Power Word: Fortitude',  21562,  6, 10, ''),
('disc',  80,    589, 'DamageSingle'  ,  2, 'target_missing_aura=589', 'Shadow Word: Pain',    589,  2,  5, 'target_missing_aura=589'),
('disc',  90,   8092, 'DamageSingle'  , 25, '', 'Mind Blast',   8092, 10, 10, ''),
('disc', 100,  47540, 'DamageSingle'  , 11, '', 'Penance',  47540, 11, 15, ''),
('disc', 110,  32379, 'DamageSingle'  , 14, 'target_hp<20', 'Shadow Word: Death',  32379, 26, 30, 'target_hp<20'),
('disc', 120,    585, 'DamageSingle'  ,  1, '', 'Smite',    585,  1,  5, ''),
('rogue',  10, 185311, 'Defensive'     ,  8, 'self_hp<=50', 'Crimson Vial', 185311,  8, 10, 'self_hp<=50'),
('rogue',  20,   1766, 'Interrupt'     ,  6, '', 'Kick',   1766,  6, 10, ''),
('rogue',  30,  36554, 'GapCloser'     , 11, '', 'Shadowstep',  36554,  0,  0, ''),
('rogue',  40, 121471, 'Cooldown'      , 42, 'in_melee', 'Shadow Blades', 121471, 42, 45, 'in_melee'),
('rogue',  50, 185438, 'DamageSingle'  , 10, 'stealthed&in_melee', 'Shadowstrike opener', 185438, 10, 10, 'stealthed&in_melee'),
('rogue',  60, 280719, 'DamageAoe'     , 60, 'enemies>=2', 'Secret Technique', 280719, 25, 25, 'enemies>=2'),
('rogue',  70, 197835, 'DamageAoe'     , 11, 'enemies>=3', 'Shuriken Storm', 197835, 11, 15, 'enemies>=3'),
('rogue',  80, 196819, 'DamageSingle'  ,  2, '', 'Eviscerate', 196819,  2,  5, ''),
('rogue',  90,     53, 'DamageSingle'  , 12, '', 'Backstab',     53, 12, 15, ''),
('rogue', 100,   1752, 'DamageSingle'  ,  1, '', 'Sinister Strike',   1752,  1,  5, ''),
('feral',  10,  61336, 'Defensive'     , 32, 'self_hp<=40', 'Survival Instincts',  61336, 32, 35, 'self_hp<=40'),
('feral',  20, 106839, 'Interrupt'     , 26, '', 'Skull Bash', 106839, 26, 30, ''),
('feral',  30,  49376, 'GapCloser'     , 15, '', 'Wild Charge (Cat Form)',  49376, 26, 30, ''),
('feral',  40, 106951, 'Cooldown'      , 65, 'in_melee', 'Berserk', 343223, 33, 35, 'in_melee'),
('feral',  50,   5217, 'Cooldown'      , 20, 'in_melee', 'Tiger''s Fury',   5217, 11, 15, 'in_melee'),
('feral',  60,   1822, 'DamageSingle'  , 10, 'stealthed&in_melee', 'Rake from Prowl',   1822, 10, 10, 'stealthed&in_melee'),
('feral',  70,   1822, 'DamageSingle'  , 10, 'target_missing_aura=155722', 'Rake bleed upkeep',   1822, 10, 10, 'target_missing_aura=155722'),
('feral',  80,   1079, 'DamageSingle'  , 21, 'target_missing_aura=1079', 'Rip bleed upkeep',   1079, 21, 25, 'target_missing_aura=1079'),
('feral',  90,  22568, 'DamageSingle'  ,  7, '', 'Ferocious Bite',  22568,  7, 10, ''),
('feral', 100, 106785, 'DamageAoe'     , 25, 'enemies>=3', 'Swipe', 106785, 10, 10, 'enemies>=3'),
('feral', 110,   5221, 'DamageSingle'  ,  1, '', 'Shred',   5221,  5,  5, '');

START TRANSACTION;

UPDATE `northgate_assist_rotation` AS r
JOIN `tmp_ng_assist_rotation_seed` AS s USING (`Spec`, `Priority`)
SET r.`SpellID` = s.`SpellID`, r.`LearnLevel` = s.`LearnLevel`, r.`MinLevel` = s.`MinLevel`, r.`Conditions` = s.`Conditions`
WHERE s.`LearnLevel` > 0 AND r.`LearnLevel` = 0 AND r.`SpellID` = s.`OldSpellID` AND r.`Kind` = s.`Kind`
  AND r.`MinLevel` = s.`OldMinLevel` AND r.`Conditions` = s.`OldConditions` AND r.`Comment` = s.`Comment`;

DELETE r FROM `northgate_assist_rotation` AS r
JOIN `tmp_ng_assist_rotation_seed` AS s USING (`Spec`, `Priority`)
WHERE s.`LearnLevel` = 0 AND r.`LearnLevel` = 0 AND r.`SpellID` = s.`OldSpellID` AND r.`Kind` = s.`Kind`
  AND r.`MinLevel` = s.`OldMinLevel` AND r.`Conditions` = s.`OldConditions` AND r.`Comment` = s.`Comment`;

INSERT INTO `northgate_assist_rotation` (`Spec`, `Priority`, `SpellID`, `Kind`, `MinLevel`, `LearnLevel`, `Conditions`, `Comment`)
SELECT s.`Spec`, s.`Priority`, s.`SpellID`, s.`Kind`, s.`MinLevel`, s.`LearnLevel`, s.`Conditions`, s.`Comment`
FROM `tmp_ng_assist_rotation_seed` AS s
WHERE s.`LearnLevel` > 0
ON DUPLICATE KEY UPDATE `Priority` = `northgate_assist_rotation`.`Priority`;

COMMIT;
DROP TEMPORARY TABLE `tmp_ng_assist_rotation_seed`;
