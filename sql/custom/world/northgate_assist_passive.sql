-- Full-ramp companion throughput estimates, with no simulation or gear contribution.
-- See northgate_assist_stage1.md for build provenance and reasoning.
-- RampEnd=0 means the configured MaxPlayerLevel.
CREATE TABLE IF NOT EXISTS `northgate_assist_passive` (
  `Spec` varchar(16) NOT NULL,
  `DamageDone` float NOT NULL DEFAULT 1,
  `HealingDone` float NOT NULL DEFAULT 1,
  `DamageTaken` float NOT NULL DEFAULT 1,
  `ActionSpeed` float NOT NULL DEFAULT 1,
  `RampStart` tinyint unsigned NOT NULL DEFAULT 10,
  `RampEnd` tinyint unsigned NOT NULL DEFAULT 0,
  `BuildSource` varchar(128) NOT NULL,
  PRIMARY KEY (`Spec`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

INSERT INTO `northgate_assist_passive`
  (`Spec`, `DamageDone`, `HealingDone`, `DamageTaken`, `ActionSpeed`, `RampStart`, `RampEnd`, `BuildSource`) VALUES
('prot' , 1.04, 1.00, 0.94, 1.02, 10, 0, 'MID1_Warrior_Protection.simc'),
('holy' , 1.00, 1.07, 0.98, 1.00, 10, 0, 'Curated Holy 257 / 12.1.5.70961'),
('fury' , 1.06, 1.00, 0.98, 1.03, 10, 0, 'MID1_Warrior_Fury.simc'),
('frost', 1.06, 1.00, 0.98, 1.02, 10, 0, 'MID1_Mage_Frost.simc'),
('bm'   , 1.06, 1.00, 0.98, 1.03, 10, 0, 'MID1_Hunter_Beast_Mastery.simc'),
('disc' , 1.03, 1.06, 0.98, 1.00, 10, 0, 'Curated Discipline 256 / 12.1.5.70961'),
('rogue', 1.06, 1.00, 0.97, 1.03, 10, 0, 'MID1_Rogue_Subtlety.simc'),
('feral', 1.06, 1.00, 0.98, 1.02, 10, 0, 'MID1_Druid_Feral.simc')
ON DUPLICATE KEY UPDATE `Spec` = `northgate_assist_passive`.`Spec`;
