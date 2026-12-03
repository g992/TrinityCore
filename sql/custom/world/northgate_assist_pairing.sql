-- NorthgateAssist: default open-world companion for each player class/spec.
-- Lookup order: (OwnerClass, OwnerSpecID) -> (OwnerClass, 0 = whole class) -> built-in role fallback.
-- CompanionSpec codes: prot, holy, disc, fury, frost, bm, rogue, feral  (see .assist specs)
-- Edit freely and apply with `.assist reload` (no restart needed).

CREATE TABLE IF NOT EXISTS `northgate_assist_pairing` (
  `OwnerClass`    tinyint unsigned NOT NULL,
  `OwnerSpecID`   int unsigned     NOT NULL DEFAULT 0 COMMENT 'ChrSpecialization.ID, 0 = any spec of the class',
  `CompanionSpec` varchar(16)      NOT NULL,
  `Comment`       varchar(128)     NOT NULL DEFAULT '',
  PRIMARY KEY (`OwnerClass`, `OwnerSpecID`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci COMMENT='NorthgateAssist companion pairing';

DELETE FROM `northgate_assist_pairing`;

INSERT INTO `northgate_assist_pairing` (`OwnerClass`, `OwnerSpecID`, `CompanionSpec`, `Comment`) VALUES
-- Warrior (1)
(1,   71, 'holy',  'Arms -> healer'),
(1,   72, 'holy',  'Fury -> healer'),
(1,   73, 'disc',  'Protection -> heal-dps'),
-- Paladin (2)
(2,   65, 'prot',  'Holy -> tank'),
(2,   66, 'disc',  'Protection -> heal-dps'),
(2,   70, 'holy',  'Retribution -> healer'),
-- Hunter (3): pet tanks, give a healer
(3,    0, 'holy',  'Hunter (pet) -> healer'),
-- Rogue (4): stealth companion
(4,    0, 'rogue', 'Rogue -> second rogue (stealth)'),
-- Priest (5)
(5,  256, 'prot',  'Discipline -> tank'),
(5,  257, 'prot',  'Holy -> tank'),
(5,  258, 'disc',  'Shadow -> heal-dps'),
-- Death Knight (6)
(6,  250, 'disc',  'Blood -> heal-dps'),
(6,  251, 'holy',  'Frost -> healer'),
(6,  252, 'holy',  'Unholy (pet) -> healer'),
-- Shaman (7)
(7,  262, 'disc',  'Elemental -> heal-dps'),
(7,  263, 'holy',  'Enhancement -> healer'),
(7,  264, 'prot',  'Restoration -> tank'),
-- Mage (8)
(8,    0, 'disc',  'Mage -> heal-dps'),
-- Warlock (9): pet tanks, give a healer
(9,    0, 'holy',  'Warlock (pet) -> healer'),
-- Monk (10)
(10, 268, 'disc',  'Brewmaster -> heal-dps'),
(10, 269, 'holy',  'Windwalker -> healer'),
(10, 270, 'prot',  'Mistweaver -> tank'),
-- Druid (11)
(11, 102, 'disc',  'Balance -> heal-dps'),
(11, 103, 'feral', 'Feral -> second feral (stealth)'),
(11, 104, 'disc',  'Guardian -> heal-dps'),
(11, 105, 'prot',  'Restoration -> tank'),
-- Demon Hunter (12) - other/new specs fall back by role
(12, 577, 'holy',  'Havoc -> healer'),
(12, 581, 'disc',  'Vengeance -> heal-dps'),
-- Evoker (13)
(13, 1467, 'disc', 'Devastation -> heal-dps'),
(13, 1468, 'prot', 'Preservation -> tank'),
(13, 1473, 'disc', 'Augmentation -> heal-dps');
