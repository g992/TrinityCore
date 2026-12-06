-- Exile's Reach, quests 59940 (Horde) and 55193 (Alliance).
-- The linked summons (326624 and 305523) use summon properties 4693.
-- Their effect value is the boarding spell 173426 (RideSpell = 4).
INSERT INTO `summon_properties_addon` (`SummonPropertiesId`, `EffectValueType`)
VALUES (4693, 4)
ON DUPLICATE KEY UPDATE `EffectValueType` = 4;
