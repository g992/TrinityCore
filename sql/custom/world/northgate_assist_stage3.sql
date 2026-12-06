-- NorthgateAssist Stage 3. Apply after the Stage 2 world SQL, then restart worldserver.
-- Client evidence, deployment checks and rollback are in northgate_assist_stage3.md.
SET NAMES utf8mb4;

CREATE TABLE IF NOT EXISTS `northgate_assist_default_pet` (
  `Team` tinyint unsigned NOT NULL,
  `Race` tinyint unsigned NOT NULL DEFAULT 0 COMMENT '0 = faction fallback',
  `CreatureEntry` int unsigned NOT NULL,
  `Comment` varchar(120) NOT NULL DEFAULT '',
  PRIMARY KEY (`Team`, `Race`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

START TRANSACTION;

INSERT INTO `creature_template` (entry, name, subname, faction, npcflag, speed_walk, speed_run, scale, Classification, dmgschool, BaseAttackTime, RangeAttackTime, unit_class, type, RegenHealth, ScriptName) VALUES
(950017, 'Следопыт Пограничья', 'Спутник: Охотник Выживание (Мили-ДД)', 35, 0, 1, 1.14286, 1, 0, 0, 2000, 2000, 1, 7, 1, 'npc_northgate_assist'),
(950018, 'Стрелок Серебряного Союза', 'Спутник: Охотник Стрельба (РДД)', 35, 0, 1, 1.14286, 1, 0, 0, 2000, 2000, 1, 7, 1, 'npc_northgate_assist'),
(950019, 'Заклинатель Бездны', 'Спутник: Чернокнижник Колдовство (РДД)', 35, 0, 1, 1.14286, 1, 0, 0, 2000, 2000, 8, 7, 1, 'npc_northgate_assist'),
(950020, 'Повелитель Скверны', 'Спутник: Чернокнижник Демонология (РДД)', 35, 0, 1, 1.14286, 1, 0, 0, 2000, 2000, 8, 7, 1, 'npc_northgate_assist'),
(950021, 'Поджигатель Совета Теней', 'Спутник: Чернокнижник Разрушение (РДД)', 35, 0, 1, 1.14286, 1, 0, 0, 2000, 2000, 8, 7, 1, 'npc_northgate_assist'),
(950022, 'Страж Чёрного Клинка', 'Спутник: Рыцарь смерти Кровь (Танк)', 35, 0, 1, 1.14286, 1, 0, 0, 2000, 2000, 1, 7, 1, 'npc_northgate_assist'),
(950023, 'Ледяной Клинок Акеруса', 'Спутник: Рыцарь смерти Лёд (Мили-ДД)', 35, 0, 1, 1.14286, 1, 0, 0, 2000, 2000, 1, 7, 1, 'npc_northgate_assist'),
(950024, 'Повелитель Вурдалаков', 'Спутник: Рыцарь смерти Нечестивость (Мили-ДД)', 35, 0, 1, 1.14286, 1, 0, 0, 2000, 2000, 1, 7, 1, 'npc_northgate_assist'),
(950025, 'Призванный спутник', '', 35, 0, 1, 1.14286, 1, 0, 0, 2000, 2000, 1, 10, 0, 'npc_northgate_assist_summon')
ON DUPLICATE KEY UPDATE `entry` = `creature_template`.`entry`;

INSERT INTO `creature_template_difficulty` (Entry, DifficultyID, HealthScalingExpansion, HealthModifier, ManaModifier, ArmorModifier, DamageModifier, VerifiedBuild)
SELECT seed.* FROM (VALUES
  ROW(950017, 0, -1, 1, 1, 1, 1, 0),
  ROW(950018, 0, -1, 1, 1, 1, 1, 0),
  ROW(950019, 0, -1, 1, 1, 1, 1, 0),
  ROW(950020, 0, -1, 1, 1, 1, 1, 0),
  ROW(950021, 0, -1, 1, 1, 1, 1, 0),
  ROW(950022, 0, -1, 1, 1, 1.5, 1, 0),
  ROW(950023, 0, -1, 1, 1, 1, 1, 0),
  ROW(950024, 0, -1, 1, 1, 1, 1, 0),
  ROW(950025, 0, -1, 1, 1, 1, 1, 0)
) AS seed (Entry, DifficultyID, HealthScalingExpansion, HealthModifier, ManaModifier, ArmorModifier, DamageModifier, VerifiedBuild)
JOIN `creature_template` AS ct ON ct.entry = seed.Entry AND ct.ScriptName = IF(ct.entry = 950025, 'npc_northgate_assist_summon', 'npc_northgate_assist')
ON DUPLICATE KEY UPDATE `Entry` = `creature_template_difficulty`.`Entry`;

INSERT INTO `creature_template_model` (CreatureID, Idx, CreatureDisplayID, DisplayScale, Probability, VerifiedBuild)
SELECT seed.* FROM (VALUES
  ROW(950017, 0, 28756, 1, 1, 0),
  ROW(950018, 0, 28754, 1, 1, 0),
  ROW(950019, 0, 68281, 1, 1, 0),
  ROW(950020, 0, 68281, 1, 1, 0),
  ROW(950021, 0, 20221, 1, 1, 0),
  ROW(950022, 0, 96326, 1, 1, 0),
  ROW(950023, 0, 96328, 1, 1, 0),
  ROW(950024, 0, 96331, 1, 1, 0),
  ROW(950025, 0, 503, 1, 1, 0)
) AS seed (CreatureID, Idx, CreatureDisplayID, DisplayScale, Probability, VerifiedBuild)
JOIN `creature_template` AS ct ON ct.entry = seed.CreatureID AND ct.ScriptName = IF(ct.entry = 950025, 'npc_northgate_assist_summon', 'npc_northgate_assist')
ON DUPLICATE KEY UPDATE `CreatureID` = `creature_template_model`.`CreatureID`;

INSERT INTO `creature_equip_template` (CreatureID, ID, ItemID1, AppearanceModID1, ItemVisual1, ItemID2, AppearanceModID2, ItemVisual2, ItemID3, AppearanceModID3, ItemVisual3, VerifiedBuild)
SELECT seed.* FROM (VALUES
  ROW(950017, 1, 39658, 0, 0, 0, 0, 0, 34281, 0, 0, 0),
  ROW(950018, 1, 0, 0, 0, 0, 0, 0, 34281, 0, 0, 0),
  ROW(950019, 1, 40348, 0, 0, 0, 0, 0, 0, 0, 0, 0),
  ROW(950020, 1, 34182, 0, 0, 0, 0, 0, 0, 0, 0, 0),
  ROW(950021, 1, 34182, 0, 0, 0, 0, 0, 0, 0, 0, 0),
  ROW(950022, 1, 117049, 0, 0, 0, 0, 0, 0, 0, 0, 0),
  ROW(950023, 1, 49886, 0, 0, 0, 0, 0, 0, 0, 0, 0),
  ROW(950024, 1, 174488, 0, 0, 0, 0, 0, 0, 0, 0, 0)
) AS seed (CreatureID, ID, ItemID1, AppearanceModID1, ItemVisual1, ItemID2, AppearanceModID2, ItemVisual2, ItemID3, AppearanceModID3, ItemVisual3, VerifiedBuild)
JOIN `creature_template` AS ct ON ct.entry = seed.CreatureID AND ct.ScriptName = IF(ct.entry = 950025, 'npc_northgate_assist_summon', 'npc_northgate_assist')
ON DUPLICATE KEY UPDATE `CreatureID` = `creature_equip_template`.`CreatureID`;

INSERT INTO `northgate_assist_appearance` (CompanionSpec, MinLevel, MaxLevel, DisplayID, ItemID1, ItemID2, ItemID3, Comment)
SELECT seed.* FROM (VALUES
  ROW('surv', 1, 30, 19428, 12294, 0, 12523, 'Argent Hunter'),
  ROW('surv', 31, 60, 18788, 2527, 0, 11021, 'Wildhammer Scout'),
  ROW('surv', 61, 255, 28756, 39658, 0, 34281, 'Silver Covenant Ranger'),
  ROW('mm', 1, 30, 18740, 0, 0, 11021, 'Aldor Marksman'),
  ROW('mm', 31, 60, 19429, 0, 0, 12523, 'Argent Hunter'),
  ROW('mm', 61, 255, 28754, 0, 0, 34281, 'Silver Covenant Ranger'),
  ROW('aff', 1, 30, 3714, 2176, 0, 0, 'Dalaran Theurgist'),
  ROW('aff', 31, 60, 20220, 30310, 0, 0, 'Shadow Council Warlock'),
  ROW('aff', 61, 255, 68281, 40348, 0, 0, 'Shadow Council Warlock'),
  ROW('demo', 1, 30, 4190, 2809, 0, 0, 'Burning Blade Apprentice'),
  ROW('demo', 31, 60, 20221, 2176, 0, 0, 'Shadow Council Warlock'),
  ROW('demo', 61, 255, 68281, 34182, 0, 0, 'Shadow Council Warlock'),
  ROW('destro', 1, 30, 4191, 2809, 0, 0, 'Burning Blade Apprentice'),
  ROW('destro', 31, 60, 3715, 2176, 0, 0, 'Dalaran Theurgist'),
  ROW('destro', 61, 255, 20221, 34182, 0, 0, 'Shadow Council Warlock'),
  ROW('blood', 1, 30, 25375, 38707, 0, 0, 'Death Knight Initiate'),
  ROW('blood', 31, 60, 25496, 43692, 0, 0, 'Dread Commander Thalanor'),
  ROW('blood', 61, 255, 96326, 117049, 0, 0, 'Knight of the Ebon Blade'),
  ROW('dk_frost', 1, 30, 25356, 38707, 0, 0, 'Death Knight Initiate'),
  ROW('dk_frost', 31, 60, 96327, 75223, 0, 0, 'Knight of the Ebon Blade'),
  ROW('dk_frost', 61, 255, 96328, 49886, 0, 0, 'Knight of the Ebon Blade'),
  ROW('unholy', 1, 30, 25369, 38707, 0, 0, 'Death Knight Initiate'),
  ROW('unholy', 31, 60, 25446, 38632, 0, 0, 'Koltira Deathweaver'),
  ROW('unholy', 61, 255, 96331, 174488, 0, 0, 'Knight of the Ebon Blade')
) AS seed (CompanionSpec, MinLevel, MaxLevel, DisplayID, ItemID1, ItemID2, ItemID3, Comment)
WHERE NOT EXISTS (
  SELECT 1 FROM `northgate_assist_appearance` AS existing
  WHERE existing.CompanionSpec = seed.CompanionSpec
    AND existing.MinLevel <= seed.MaxLevel AND existing.MaxLevel >= seed.MinLevel
);

INSERT INTO `northgate_assist_rotation` (Spec, Priority, SpellID, Kind, MinLevel, LearnLevel, Conditions, Comment) VALUES
('surv', 10, 186265, 'Defensive', 10, 8, 'self_hp<=25', 'Aspect of the Turtle'),
('surv', 20, 109304, 'Defensive', 10, 9, 'self_hp<=50', 'Exhilaration'),
('surv', 30, 187707, 'Interrupt', 20, 18, '', 'Muzzle'),
('surv', 40, 190925, 'GapCloser', 15, 14, '', 'Harpoon'),
('surv', 50, 1250646, 'Cooldown', 55, 50, '', 'Takedown'),
('surv', 60, 259587, 'DamageAoe', 25, 20, 'enemies>=3', 'Wildfire Bomb on packs'),
('surv', 70, 259489, 'DamageSingle', 15, 11, '', 'Kill Command'),
('surv', 80, 186270, 'DamageSingle', 20, 11, '', 'Raptor Strike'),
('surv', 90, 259587, 'DamageSingle', 25, 20, '', 'Wildfire Bomb on one target'),
('surv', 100, 56641, 'DamageSingle', 5, 1, '', 'Steady Shot'),
('mm', 10, 186265, 'Defensive', 10, 8, 'self_hp<=25', 'Aspect of the Turtle'),
('mm', 20, 109304, 'Defensive', 10, 9, 'self_hp<=50', 'Exhilaration'),
('mm', 30, 147362, 'Interrupt', 20, 18, '', 'Counter Shot'),
('mm', 40, 288613, 'Cooldown', 30, 27, '', 'Trueshot'),
('mm', 50, 53351, 'DamageSingle', 45, 42, 'target_hp<20', 'Kill Shot'),
('mm', 60, 257620, 'DamageAoe', 25, 10, 'enemies>=3', 'Multi-Shot on packs'),
('mm', 70, 19434, 'DamageSingle', 10, 10, '', 'Aimed Shot'),
('mm', 80, 257044, 'DamageSingle', 15, 11, '', 'Rapid Fire'),
('mm', 90, 185358, 'DamageSingle', 5, 2, '', 'Arcane Shot'),
('mm', 100, 56641, 'DamageSingle', 5, 1, '', 'Steady Shot'),
('aff', 10, 104773, 'Defensive', 5, 4, 'self_hp<=40', 'Unending Resolve'),
('aff', 20, 108416, 'Defensive', 30, 27, 'self_hp<=65', 'Dark Pact'),
('aff', 30, 48181, 'DamageSingle', 20, 13, 'target_missing_aura=48181', 'Haunt'),
('aff', 40, 980, 'DamageSingle', 10, 10, 'target_refresh_aura=980', 'Agony'),
('aff', 50, 172, 'DamageSingle', 5, 2, 'target_refresh_aura=146739', 'Corruption'),
('aff', 60, 27243, 'DamageAoe', 15, 11, 'enemies>=3', 'Seed of Corruption on packs'),
('aff', 70, 1259790, 'DamageSingle', 15, 11, 'target_refresh_aura=1259790', 'Unstable Affliction'),
('aff', 80, 205180, 'Cooldown', 35, 31, '', 'Summon Darkglare'),
('aff', 90, 198590, 'DamageSingle', 25, 13, 'target_hp<20', 'Drain Soul on low-health targets'),
('aff', 100, 686, 'DamageSingle', 5, 1, '', 'Shadow Bolt'),
('demo', 10, 104773, 'Defensive', 5, 4, 'self_hp<=40', 'Unending Resolve'),
('demo', 20, 108416, 'Defensive', 30, 27, 'self_hp<=65', 'Dark Pact'),
('demo', 30, 265187, 'Cooldown', 35, 31, '', 'Summon Demonic Tyrant'),
('demo', 40, 86040, 'DamageAoe', 10, 10, 'enemies>=3', 'Hand of Guldan impact on packs'),
('demo', 50, 86040, 'DamageSingle', 10, 10, '', 'Hand of Guldan impact'),
('demo', 60, 264178, 'DamageSingle', 15, 13, '', 'Demonbolt'),
('demo', 70, 30283, 'DamageAoe', 40, 38, 'enemies>=3', 'Shadowfury on packs'),
('demo', 80, 686, 'DamageSingle', 5, 1, '', 'Shadow Bolt'),
('destro', 10, 104773, 'Defensive', 5, 4, 'self_hp<=40', 'Unending Resolve'),
('destro', 20, 108416, 'Defensive', 30, 27, 'self_hp<=65', 'Dark Pact'),
('destro', 30, 1122, 'Cooldown', 40, 35, '', 'Summon Infernal'),
('destro', 40, 348, 'DamageSingle', 10, 10, 'target_refresh_aura=157736', 'Immolate'),
('destro', 50, 17877, 'DamageSingle', 35, 27, 'target_hp<20', 'Shadowburn'),
('destro', 60, 5740, 'DamageAoe', 20, 11, 'enemies>=3', 'Rain of Fire on packs'),
('destro', 70, 116858, 'DamageSingle', 15, 10, '', 'Chaos Bolt'),
('destro', 80, 17962, 'DamageSingle', 25, 11, '', 'Conflagrate'),
('destro', 90, 6353, 'DamageSingle', 45, 30, '', 'Soul Fire'),
('destro', 100, 29722, 'DamageSingle', 10, 10, '', 'Incinerate'),
('destro', 110, 686, 'DamageSingle', 5, 1, '', 'Shadow Bolt'),
('blood', 10, 55233, 'Defensive', 20, 13, 'self_hp<=50', 'Vampiric Blood'),
('blood', 20, 48792, 'Defensive', 40, 38, 'self_hp<=35', 'Icebound Fortitude'),
('blood', 30, 48707, 'Defensive', 15, 14, 'self_hp<=55', 'Anti-Magic Shell'),
('blood', 40, 47528, 'Interrupt', 10, 7, '', 'Mind Freeze'),
('blood', 50, 56222, 'Taunt', 10, 9, '', 'Dark Command'),
('blood', 60, 49998, 'DamageSingle', 5, 4, 'self_hp<=78', 'Reactive Death Strike'),
('blood', 70, 195182, 'DamageSingle', 15, 11, 'self_aura_under_three=195181', 'Marrowrend for Bone Shield'),
('blood', 80, 43265, 'DamageAoe', 5, 3, 'enemies>=3', 'Death and Decay on packs'),
('blood', 90, 50842, 'DamageAoe', 25, 17, 'enemies>=2', 'Blood Boil on packs'),
('blood', 100, 206930, 'DamageSingle', 10, 10, '', 'Heart Strike'),
('blood', 110, 50842, 'DamageSingle', 25, 17, '', 'Blood Boil while runes recharge'),
('blood', 120, 316239, 'DamageSingle', 5, 1, '', 'Rune Strike'),
('dk_frost', 10, 48792, 'Defensive', 40, 38, 'self_hp<=35', 'Icebound Fortitude'),
('dk_frost', 20, 48707, 'Defensive', 15, 14, 'self_hp<=55', 'Anti-Magic Shell'),
('dk_frost', 30, 47528, 'Interrupt', 10, 7, '', 'Mind Freeze'),
('dk_frost', 40, 51271, 'Cooldown', 30, 27, '', 'Pillar of Frost'),
('dk_frost', 50, 196770, 'DamageAoe', 35, 29, 'enemies>=3', 'Remorseless Winter on packs'),
('dk_frost', 60, 49184, 'DamageSingle', 25, 21, 'rime', 'Howling Blast with Rime'),
('dk_frost', 70, 49184, 'DamageAoe', 20, 11, 'enemies>=3', 'Howling Blast on packs'),
('dk_frost', 80, 222026, 'DamageSingle', 15, 11, '', 'Frost Strike main-hand hit'),
('dk_frost', 90, 222024, 'DamageSingle', 20, 14, '', 'Obliterate main-hand hit'),
('dk_frost', 100, 316239, 'DamageSingle', 5, 1, '', 'Rune Strike'),
('unholy', 10, 48792, 'Defensive', 40, 38, 'self_hp<=35', 'Icebound Fortitude'),
('unholy', 20, 48707, 'Defensive', 15, 14, 'self_hp<=55', 'Anti-Magic Shell'),
('unholy', 30, 47528, 'Interrupt', 10, 7, '', 'Mind Freeze'),
('unholy', 40, 42650, 'Cooldown', 35, 31, '', 'Army of the Dead'),
('unholy', 50, 77575, 'DamageSingle', 10, 10, 'target_missing_aura=191587', 'Outbreak'),
('unholy', 60, 43265, 'DamageAoe', 5, 3, 'enemies>=3', 'Death and Decay on packs'),
('unholy', 70, 207317, 'DamageAoe', 25, 18, 'enemies>=3', 'Epidemic on diseased packs'),
('unholy', 80, 47632, 'DamageSingle', 5, 2, '', 'Death Coil damage variant'),
('unholy', 90, 85948, 'DamageSingle', 10, 10, '', 'Festering Strike'),
('unholy', 100, 55090, 'DamageSingle', 20, 11, '', 'Scourge Strike'),
('unholy', 110, 316239, 'DamageSingle', 5, 1, '', 'Rune Strike'),
('bm', 55, 34026, 'DamageSingle', 10, 10, '', 'Kill Command')
ON DUPLICATE KEY UPDATE `Spec` = `northgate_assist_rotation`.`Spec`;

INSERT INTO `northgate_assist_passive` (Spec, DamageDone, HealingDone, DamageTaken, ActionSpeed, RampStart, RampEnd, BuildSource) VALUES
('surv', 1.05, 1, 0.97, 1.02, 10, 0, 'MID1_Hunter_Survival.simc'),
('mm', 1.07, 1, 0.98, 1.02, 10, 0, 'MID1_Hunter_Marksmanship.simc'),
('aff', 1.06, 1, 0.97, 1.02, 10, 0, 'MID1_Warlock_Affliction.simc'),
('demo', 1.06, 1, 0.96, 1.02, 10, 0, 'MID1_Warlock_Demonology.simc'),
('destro', 1.07, 1, 0.98, 1.02, 10, 0, 'MID1_Warlock_Destruction.simc'),
('blood', 1.03, 1, 0.94, 1.02, 10, 0, 'MID1_Death_Knight_Blood.simc'),
('dk_frost', 1.06, 1, 0.97, 1.02, 10, 0, 'MID1_Death_Knight_Frost.simc'),
('unholy', 1.05, 1, 0.97, 1.02, 10, 0, 'MID1_Death_Knight_Unholy.simc')
ON DUPLICATE KEY UPDATE `Spec` = `northgate_assist_passive`.`Spec`;

INSERT INTO `northgate_assist_default_pet` (Team, Race, CreatureEntry, Comment) VALUES
(0, 0, 299, 'Alliance fallback: Young Wolf, Northshire'),
(1, 0, 3098, 'Horde fallback: Mottled Boar, Valley of Trials'),
(2, 0, 55946, 'Neutral fallback: Pei-Wu Tiger, Wandering Isle'),
(0, 1, 299, 'Human: Young Wolf, Northshire'),
(0, 3, 708, 'Dwarf: Small Crag Boar, Dun Morogh'),
(0, 4, 2042, 'Night Elf: Nightsaber, Teldrassil'),
(0, 7, 708, 'Gnome: Small Crag Boar, Dun Morogh'),
(0, 11, 16520, 'Draenei: Vale Moth, Azuremyst Isle'),
(0, 22, 41561, 'Worgen: Wary Mastiff, Gilneas'),
(0, 25, 55946, 'Alliance Pandaren: Pei-Wu Tiger, Wandering Isle'),
(1, 26, 55946, 'Horde Pandaren: Pei-Wu Tiger, Wandering Isle'),
(1, 2, 3098, 'Orc: Mottled Boar, Valley of Trials'),
(1, 5, 1547, 'Undead: Decrepit Darkhound, Tirisfal'),
(1, 6, 2958, 'Tauren: Prairie Wolf, Mulgore'),
(1, 8, 3098, 'Troll: Mottled Boar, Durotar'),
(1, 9, 35904, 'Goblin: Jungle Cat, Lost Isles'),
(1, 10, 15366, 'Blood Elf: Springpaw Cub, Eversong Woods')
ON DUPLICATE KEY UPDATE `Team` = `northgate_assist_default_pet`.`Team`;

COMMIT;
