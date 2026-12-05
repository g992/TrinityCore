-- NorthgateAssist: default open-world companion for each player class/spec.
-- Lookup order: (OwnerClass, OwnerSpecID) -> (OwnerClass, 0 = whole class) -> built-in role fallback.
-- KnownSpellID optionally selects KnownSpellCompanionSpec for an owner who knows the spell.
-- CompanionSpec codes: prot, holy, disc, fury, frost, bm, rogue, feral  (see .assist specs)
-- Edit freely and apply with `.assist reload` (no restart needed).

CREATE TABLE IF NOT EXISTS `northgate_assist_pairing` (
  `OwnerClass`    tinyint unsigned NOT NULL,
  `OwnerSpecID`   int unsigned     NOT NULL DEFAULT 0 COMMENT 'ChrSpecialization.ID, 0 = any spec of the class',
  `CompanionSpec` varchar(16)      NOT NULL,
  `KnownSpellID`   int unsigned     NOT NULL DEFAULT 0,
  `KnownSpellCompanionSpec` varchar(16) NOT NULL DEFAULT '',
  `Comment`       varchar(128)     NOT NULL DEFAULT '',
  PRIMARY KEY (`OwnerClass`, `OwnerSpecID`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci COMMENT='NorthgateAssist companion pairing';

SET @ng_assist_ddl = IF(
  EXISTS (SELECT 1 FROM information_schema.columns
          WHERE table_schema = DATABASE() AND table_name = 'northgate_assist_pairing' AND column_name = 'KnownSpellID'),
  'DO 0',
  'ALTER TABLE `northgate_assist_pairing` ADD COLUMN `KnownSpellID` int unsigned NOT NULL DEFAULT 0'
);
PREPARE ng_assist_stmt FROM @ng_assist_ddl;
EXECUTE ng_assist_stmt;
DEALLOCATE PREPARE ng_assist_stmt;
SET @ng_assist_ddl = IF(
  EXISTS (SELECT 1 FROM information_schema.columns
          WHERE table_schema = DATABASE() AND table_name = 'northgate_assist_pairing' AND column_name = 'KnownSpellCompanionSpec'),
  'DO 0',
  'ALTER TABLE `northgate_assist_pairing` ADD COLUMN `KnownSpellCompanionSpec` varchar(16) NOT NULL DEFAULT '''''
);
PREPARE ng_assist_stmt FROM @ng_assist_ddl;
EXECUTE ng_assist_stmt;
DEALLOCATE PREPARE ng_assist_stmt;

-- Keep administrator pairings on upgrade. Seed the 40 exact specs plus 13 class fallbacks.
INSERT INTO `northgate_assist_pairing` (`OwnerClass`, `OwnerSpecID`, `CompanionSpec`, `KnownSpellID`, `KnownSpellCompanionSpec`, `Comment`) VALUES
( 1,    0, 'holy' ,       0, '', 'Warrior class fallback'),
( 1,   71, 'holy' ,       0, '', 'Arms'),
( 1,   72, 'holy' ,       0, '', 'Fury'),
( 1,   73, 'disc' ,       0, '', 'Protection'),
( 2,    0, 'holy' ,       0, '', 'Paladin class fallback'),
( 2,   65, 'prot' ,       0, '', 'Holy'),
( 2,   66, 'disc' ,       0, '', 'Protection'),
( 2,   70, 'holy' ,       0, '', 'Retribution'),
( 3,    0, 'holy' ,       0, '', 'Hunter class fallback'),
( 3,  253, 'holy' ,       0, '', 'Beast Mastery'),
( 3,  254, 'disc' , 1223323, 'holy', 'Marksmanship; Unbreakable Bond enables a pet'),
( 3,  255, 'holy' ,       0, '', 'Survival'),
( 4,    0, 'rogue',       0, '', 'Rogue class fallback'),
( 4,  259, 'rogue',       0, '', 'Assassination'),
( 4,  260, 'rogue',       0, '', 'Outlaw'),
( 4,  261, 'rogue',       0, '', 'Subtlety'),
( 5,    0, 'prot' ,       0, '', 'Priest class fallback'),
( 5,  256, 'prot' ,       0, '', 'Discipline'),
( 5,  257, 'prot' ,       0, '', 'Holy'),
( 5,  258, 'disc' ,       0, '', 'Shadow'),
( 6,    0, 'holy' ,       0, '', 'Death Knight class fallback'),
( 6,  250, 'disc' ,       0, '', 'Blood'),
( 6,  251, 'holy' ,       0, '', 'Frost'),
( 6,  252, 'holy' ,       0, '', 'Unholy'),
( 7,    0, 'holy' ,       0, '', 'Shaman class fallback'),
( 7,  262, 'disc' ,       0, '', 'Elemental'),
( 7,  263, 'holy' ,       0, '', 'Enhancement'),
( 7,  264, 'prot' ,       0, '', 'Restoration'),
( 8,    0, 'disc' ,       0, '', 'Mage class fallback'),
( 8,   62, 'disc' ,       0, '', 'Arcane'),
( 8,   63, 'disc' ,       0, '', 'Fire'),
( 8,   64, 'disc' ,   31687, 'holy', 'Frost; optional persistent Water Elemental'),
( 9,    0, 'holy' ,       0, '', 'Warlock class fallback'),
( 9,  265, 'holy' ,       0, '', 'Affliction'),
( 9,  266, 'holy' ,       0, '', 'Demonology'),
( 9,  267, 'holy' ,       0, '', 'Destruction'),
(10,    0, 'holy' ,       0, '', 'Monk class fallback'),
(10,  268, 'disc' ,       0, '', 'Brewmaster'),
(10,  269, 'holy' ,       0, '', 'Windwalker'),
(10,  270, 'prot' ,       0, '', 'Mistweaver'),
(11,    0, 'holy' ,       0, '', 'Druid class fallback'),
(11,  102, 'disc' ,       0, '', 'Balance'),
(11,  103, 'feral',       0, '', 'Feral'),
(11,  104, 'disc' ,       0, '', 'Guardian'),
(11,  105, 'prot' ,       0, '', 'Restoration'),
(12,    0, 'holy' ,       0, '', 'Demon Hunter class fallback'),
(12,  577, 'holy' ,       0, '', 'Havoc'),
(12,  581, 'disc' ,       0, '', 'Vengeance'),
(12, 1480, 'disc' ,       0, '', 'Devourer'),
(13,    0, 'disc' ,       0, '', 'Evoker class fallback'),
(13, 1467, 'disc' ,       0, '', 'Devastation'),
(13, 1468, 'prot' ,       0, '', 'Preservation'),
(13, 1473, 'disc' ,       0, '', 'Augmentation')
ON DUPLICATE KEY UPDATE `OwnerSpecID` = `northgate_assist_pairing`.`OwnerSpecID`;
