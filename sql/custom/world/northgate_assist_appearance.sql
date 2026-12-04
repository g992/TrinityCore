-- NorthgateAssist: companion looks by owner level (armor that matches the level instead of end-game gear).
-- Several rows matching the same level = one of them is picked per bot (stable for that bot).
-- Edit freely, apply with `.assist reload` (the look updates on the next summon / level-up).

CREATE TABLE IF NOT EXISTS `northgate_assist_appearance` (
  `ID`            int unsigned     NOT NULL AUTO_INCREMENT,
  `CompanionSpec` varchar(16)      NOT NULL COMMENT 'prot, holy, disc, fury, frost, bm, rogue, feral',
  `MinLevel`      tinyint unsigned NOT NULL DEFAULT 1,
  `MaxLevel`      tinyint unsigned NOT NULL DEFAULT 255,
  `DisplayID`     int unsigned     NOT NULL,
  `ItemID1`       int unsigned     NOT NULL DEFAULT 0 COMMENT 'main hand',
  `ItemID2`       int unsigned     NOT NULL DEFAULT 0 COMMENT 'off hand / shield',
  `ItemID3`       int unsigned     NOT NULL DEFAULT 0 COMMENT 'ranged',
  `Comment`       varchar(128)     NOT NULL DEFAULT '',
  PRIMARY KEY (`ID`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci COMMENT='NorthgateAssist companion appearance by level';

DELETE FROM `northgate_assist_appearance`;

INSERT INTO `northgate_assist_appearance` (`CompanionSpec`, `MinLevel`, `MaxLevel`, `DisplayID`, `ItemID1`, `ItemID2`, `ItemID3`, `Comment`) VALUES
-- Protection Warrior: Argent Guard -> Honor Hold Defender -> Argent Champion
('prot',   1,  30, 10554, 5305,  12980, 0, 'Argent Guard'),
('prot',   1,  30, 10557, 5305,  12980, 0, 'Argent Guard'),
('prot',   1,  30, 10558, 5305,  12980, 0, 'Argent Guard'),
('prot',   1,  30, 10559, 5305,  12980, 0, 'Argent Guard'),
('prot',  31,  60, 16387, 12944, 5282,  0, 'Honor Hold Defender'),
('prot',  31,  60, 16388, 12944, 5282,  0, 'Honor Hold Defender'),
('prot',  31,  60, 16389, 12944, 5282,  0, 'Honor Hold Defender'),
('prot',  31,  60, 16390, 12944, 5282,  0, 'Honor Hold Defender'),
('prot',  61, 255, 26838, 37917, 0,     0, 'Argent Champion'),
('prot',  61, 255, 26839, 37917, 0,     0, 'Argent Champion'),
('prot',  61, 255, 26840, 37917, 0,     0, 'Argent Champion'),
('prot',  61, 255, 26841, 37917, 0,     0, 'Argent Champion'),
-- Fury Warrior: Mercenary -> Expedition Warden -> Argent Crusader
('fury',   1,  30, 32828, 11591, 0,     0, 'Mercenary'),
('fury',   1,  30, 32829, 11591, 0,     0, 'Mercenary'),
('fury',   1,  30, 32830, 11591, 0,     0, 'Mercenary'),
('fury',   1,  30, 32831, 11591, 0,     0, 'Mercenary'),
('fury',  31,  60, 20618, 14475, 0,     0, 'Expedition Warden'),
('fury',  31,  60, 20619, 14475, 0,     0, 'Expedition Warden'),
('fury',  31,  60, 20620, 14475, 0,     0, 'Expedition Warden'),
('fury',  31,  60, 20621, 14475, 0,     0, 'Expedition Warden'),
('fury',  61, 255, 26228, 39658, 0,     0, 'Argent Crusader'),
('fury',  61, 255, 26229, 39658, 0,     0, 'Argent Crusader'),
('fury',  61, 255, 26230, 39658, 0,     0, 'Argent Crusader'),
('fury',  61, 255, 26231, 39658, 0,     0, 'Argent Crusader'),
-- Holy Priest: Argent Medic -> Shattered Sun Cleric -> Argent Battle-Priest
('holy',   1,  30, 16107, 0,     0,     0, 'Argent Medic'),
('holy',   1,  30, 16108, 0,     0,     0, 'Argent Medic'),
('holy',  31,  60, 22953, 0,     0,     0, 'Shattered Sun Cleric'),
('holy',  31,  60, 22954, 0,     0,     0, 'Shattered Sun Cleric'),
('holy',  31,  60, 22955, 0,     0,     0, 'Shattered Sun Cleric'),
('holy',  31,  60, 22956, 0,     0,     0, 'Shattered Sun Cleric'),
('holy',  61, 255, 26842, 42544, 42543, 0, 'Argent Battle-Priest'),
('holy',  61, 255, 26843, 42544, 42543, 0, 'Argent Battle-Priest'),
('holy',  61, 255, 26844, 42544, 42543, 0, 'Argent Battle-Priest'),
('holy',  61, 255, 26845, 42544, 42543, 0, 'Argent Battle-Priest'),
-- Discipline Priest: Argent Medic -> Shattered Sun Cleric -> Argent Priestess
('disc',   1,  30, 16107, 0,     0,     0, 'Argent Medic'),
('disc',   1,  30, 16108, 0,     0,     0, 'Argent Medic'),
('disc',  31,  60, 22953, 0,     0,     0, 'Shattered Sun Cleric'),
('disc',  31,  60, 22955, 0,     0,     0, 'Shattered Sun Cleric'),
('disc',  61, 255, 29760, 28738, 0,     0, 'Argent Priestess'),
('disc',  61, 255, 29761, 28738, 0,     0, 'Argent Priestess'),
-- Frost Mage: Dalaran Apprentice -> Shattered Sun Magi -> Kirin Tor Battle-Mage
('frost',  1,  30, 3767,  2184,  0,     0, 'Dalaran Apprentice'),
('frost',  1,  30, 3768,  2184,  0,     0, 'Dalaran Apprentice'),
('frost', 31,  60, 22952, 0,     0,     0, 'Shattered Sun Magi'),
('frost', 31,  60, 22957, 0,     0,     0, 'Shattered Sun Magi'),
('frost', 31,  60, 22958, 0,     0,     0, 'Shattered Sun Magi'),
('frost', 31,  60, 22959, 0,     0,     0, 'Shattered Sun Magi'),
('frost', 61, 255, 28780, 45726, 45727, 0, 'Kirin Tor Battle-Mage'),
('frost', 61, 255, 28884, 45726, 45727, 0, 'Kirin Tor Battle-Mage'),
('frost', 61, 255, 28885, 45726, 45727, 0, 'Kirin Tor Battle-Mage'),
('frost', 61, 255, 28886, 45726, 45727, 0, 'Kirin Tor Battle-Mage'),
-- BM Hunter: Argent Scout -> Wildhammer Scout -> Silver Covenant Ranger
('bm',     1,  30, 10727, 5305,  0,     12523, 'Argent Scout'),
('bm',    31,  60, 18788, 2182,  0,     12523, 'Wildhammer Scout'),
('bm',    31,  60, 18789, 2182,  0,     12523, 'Wildhammer Scout'),
('bm',    31,  60, 18790, 2182,  0,     12523, 'Wildhammer Scout'),
('bm',    31,  60, 18791, 2182,  0,     12523, 'Wildhammer Scout'),
('bm',    61, 255, 28754, 34877, 0,     34281, 'Silver Covenant Ranger'),
('bm',    61, 255, 28755, 34877, 0,     34281, 'Silver Covenant Ranger'),
('bm',    61, 255, 28756, 34877, 0,     34281, 'Silver Covenant Ranger'),
-- Subtlety Rogue: Ravenholdt Guard -> Ravenholdt Assassin -> SI:7 Agent
('rogue',  1,  30, 6573,  3366,  3366,  0, 'Ravenholdt Guard'),
('rogue',  1,  30, 6574,  3366,  3366,  0, 'Ravenholdt Guard'),
('rogue', 31,  60, 5907,  2179,  2711,  0, 'Ravenholdt Assassin'),
('rogue', 31,  60, 5908,  2179,  2711,  0, 'Ravenholdt Assassin'),
('rogue', 31,  60, 5909,  2179,  2711,  0, 'Ravenholdt Assassin'),
('rogue', 31,  60, 5910,  2179,  2711,  0, 'Ravenholdt Assassin'),
('rogue', 61, 255, 34761, 61368, 61368, 0, 'SI:7 Agent'),
('rogue', 61, 255, 34762, 61368, 61368, 0, 'SI:7 Agent'),
('rogue', 61, 255, 34763, 61368, 61368, 0, 'SI:7 Agent'),
('rogue', 61, 255, 34764, 61368, 61368, 0, 'SI:7 Agent'),
-- Feral Druid: cat form at every level
('feral',  1, 255, 892,   0,     0,     0, 'Cat Form');
