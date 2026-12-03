-- NorthgateAssist: per-character companion choice (.assist swap / .assist dismiss / .assist auto)

CREATE TABLE IF NOT EXISTS `northgate_assist_companion` (
  `guid`          bigint unsigned NOT NULL COMMENT 'characters.guid',
  `CompanionSpec` varchar(16)     NOT NULL DEFAULT 'auto' COMMENT 'auto or a spec code (prot, holy, disc, ...)',
  `Disabled`      tinyint unsigned NOT NULL DEFAULT 0 COMMENT '1 = player dismissed the open-world companion',
  PRIMARY KEY (`guid`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci COMMENT='NorthgateAssist companion choice';
