-- NorthgateAssist Stage 4. Apply after the Stage 3 world SQL, then restart worldserver.
-- Client evidence, deployment checks and rollback are in northgate_assist_stage4.md.
SET NAMES utf8mb4;

START TRANSACTION;

INSERT INTO `creature_template` (entry, name, subname, faction, npcflag, speed_walk, speed_run, scale, Classification, dmgschool, BaseAttackTime, RangeAttackTime, unit_class, type, RegenHealth, ScriptName) VALUES
(950026, 'Elemental Shaman', 'Шаман Стихии (РДД)', 35, 0, 1, 1.14286, 1, 0, 0, 2000, 2000, 8, 7, 1, 'npc_northgate_assist'),
(950027, 'Enhancement Shaman', 'Шаман Совершенствование (Мили-ДД)', 35, 0, 1, 1.14286, 1, 0, 0, 2000, 2000, 1, 7, 1, 'npc_northgate_assist'),
(950028, 'Restoration Shaman', 'Шаман Исцеление (Хил)', 35, 0, 1, 1.14286, 1, 0, 0, 2000, 2000, 8, 7, 1, 'npc_northgate_assist'),
(950029, 'Brewmaster Monk', 'Монах Хмелевар (Танк)', 35, 0, 1, 1.14286, 1, 0, 0, 2000, 2000, 1, 7, 1, 'npc_northgate_assist'),
(950030, 'Mistweaver Monk', 'Монах Ткач туманов (Хил)', 35, 0, 1, 1.14286, 1, 0, 0, 2000, 2000, 8, 7, 1, 'npc_northgate_assist'),
(950031, 'Windwalker Monk', 'Монах Танцующий с ветром (Мили-ДД)', 35, 0, 1, 1.14286, 1, 0, 0, 2000, 2000, 1, 7, 1, 'npc_northgate_assist'),
(950032, 'Havoc Demon Hunter', 'Охотник на демонов Истребление (Мили-ДД)', 35, 0, 1, 1.14286, 1, 0, 0, 2000, 2000, 1, 7, 1, 'npc_northgate_assist'),
(950033, 'Vengeance Demon Hunter', 'Охотник на демонов Месть (Танк)', 35, 0, 1, 1.14286, 1, 0, 0, 2000, 2000, 1, 7, 1, 'npc_northgate_assist'),
(950034, 'Devourer Demon Hunter', 'Охотник на демонов Пожиратель (РДД)', 35, 0, 1, 1.14286, 1, 0, 0, 2000, 2000, 1, 7, 1, 'npc_northgate_assist'),
(950035, 'Balance Druid', 'Друид Баланс (РДД)', 35, 0, 1, 1.14286, 1, 0, 0, 2000, 2000, 8, 7, 1, 'npc_northgate_assist'),
(950036, 'Guardian Druid', 'Друид Страж (Танк)', 35, 0, 1, 1.14286, 1, 0, 0, 2000, 2000, 1, 7, 1, 'npc_northgate_assist'),
(950037, 'Restoration Druid', 'Друид Исцеление (Хил)', 35, 0, 1, 1.14286, 1, 0, 0, 2000, 2000, 8, 7, 1, 'npc_northgate_assist')
ON DUPLICATE KEY UPDATE `entry` = `creature_template`.`entry`;

INSERT INTO `creature_template_difficulty` (Entry, DifficultyID, HealthScalingExpansion, HealthModifier, ManaModifier, ArmorModifier, DamageModifier, VerifiedBuild)
SELECT seed.* FROM (VALUES
  ROW(950026, 0, -1, 1, 1, 1, 1, 0),
  ROW(950027, 0, -1, 1, 1, 1, 1, 0),
  ROW(950028, 0, -1, 1, 1, 1, 1, 0),
  ROW(950029, 0, -1, 1, 1, 1.3, 1, 0),
  ROW(950030, 0, -1, 1, 1, 1, 1, 0),
  ROW(950031, 0, -1, 1, 1, 1, 1, 0),
  ROW(950032, 0, -1, 1, 1, 1, 1, 0),
  ROW(950033, 0, -1, 1, 1, 1.3, 1, 0),
  ROW(950034, 0, -1, 1, 1, 1, 1, 0),
  ROW(950035, 0, -1, 1, 1, 1, 1, 0),
  ROW(950036, 0, -1, 1, 1, 1.3, 1, 0),
  ROW(950037, 0, -1, 1, 1, 1, 1, 0)
) AS seed (Entry, DifficultyID, HealthScalingExpansion, HealthModifier, ManaModifier, ArmorModifier, DamageModifier, VerifiedBuild)
JOIN `creature_template` AS ct ON ct.entry = seed.Entry AND ct.ScriptName = 'npc_northgate_assist'
ON DUPLICATE KEY UPDATE `Entry` = `creature_template_difficulty`.`Entry`;

INSERT INTO `creature_template_model` (CreatureID, Idx, CreatureDisplayID, DisplayScale, Probability, VerifiedBuild)
SELECT seed.* FROM (VALUES
  ROW(950026, 0, 73057, 1, 1, 0),
  ROW(950027, 0, 69151, 1, 1, 0),
  ROW(950028, 0, 73059, 1, 1, 0),
  ROW(950029, 0, 42401, 1, 1, 0),
  ROW(950030, 0, 46027, 1, 1, 0),
  ROW(950031, 0, 42401, 1, 1, 0),
  ROW(950032, 0, 61910, 1, 1, 0),
  ROW(950033, 0, 61909, 1, 1, 0),
  ROW(950034, 0, 61912, 1, 1, 0),
  ROW(950035, 0, 65593, 1, 1, 0),
  ROW(950036, 0, 68515, 1, 1, 0),
  ROW(950037, 0, 65603, 1, 1, 0)
) AS seed (CreatureID, Idx, CreatureDisplayID, DisplayScale, Probability, VerifiedBuild)
JOIN `creature_template` AS ct ON ct.entry = seed.CreatureID AND ct.ScriptName = 'npc_northgate_assist'
ON DUPLICATE KEY UPDATE `CreatureID` = `creature_template_model`.`CreatureID`;

INSERT INTO `creature_equip_template` (CreatureID, ID, ItemID1, AppearanceModID1, ItemVisual1, ItemID2, AppearanceModID2, ItemVisual2, ItemID3, AppearanceModID3, ItemVisual3, VerifiedBuild)
SELECT seed.* FROM (VALUES
  ROW(950026, 1, 40348, 0, 0, 0, 0, 0, 0, 0, 0, 0),
  ROW(950027, 1, 25211, 0, 0, 25211, 0, 0, 0, 0, 0, 0),
  ROW(950028, 1, 34611, 0, 0, 42508, 0, 0, 0, 0, 0, 0),
  ROW(950029, 1, 34182, 0, 0, 0, 0, 0, 0, 0, 0, 0),
  ROW(950030, 1, 40348, 0, 0, 0, 0, 0, 0, 0, 0, 0),
  ROW(950031, 1, 45494, 0, 0, 45494, 0, 0, 0, 0, 0, 0),
  ROW(950032, 1, 32837, 0, 0, 32838, 0, 0, 0, 0, 0, 0),
  ROW(950033, 1, 32837, 0, 0, 32838, 0, 0, 0, 0, 0, 0),
  ROW(950034, 1, 40348, 0, 0, 0, 0, 0, 0, 0, 0, 0),
  ROW(950035, 1, 34182, 0, 0, 0, 0, 0, 0, 0, 0, 0),
  ROW(950036, 1, 34182, 0, 0, 0, 0, 0, 0, 0, 0, 0),
  ROW(950037, 1, 40348, 0, 0, 0, 0, 0, 0, 0, 0, 0)
) AS seed (CreatureID, ID, ItemID1, AppearanceModID1, ItemVisual1, ItemID2, AppearanceModID2, ItemVisual2, ItemID3, AppearanceModID3, ItemVisual3, VerifiedBuild)
JOIN `creature_template` AS ct ON ct.entry = seed.CreatureID AND ct.ScriptName = 'npc_northgate_assist'
ON DUPLICATE KEY UPDATE `CreatureID` = `creature_equip_template`.`CreatureID`;

-- Only replace the shipped all-level Cat Form seed. Keep any custom outfit.
DELETE FROM northgate_assist_appearance
WHERE CompanionSpec = 'feral' AND MinLevel = 1 AND MaxLevel = 255
  AND DisplayID = 892 AND ItemID1 = 0 AND ItemID2 = 0 AND ItemID3 = 0 AND Comment = 'Cat Form';

INSERT INTO `northgate_assist_appearance` (CompanionSpec, MinLevel, MaxLevel, DisplayID, ItemID1, ItemID2, ItemID3, Comment)
SELECT seed.CompanionSpec, seed.MinLevel, seed.MaxLevel, seed.DisplayID, seed.ItemID1, seed.ItemID2, seed.ItemID3, seed.Comment FROM (VALUES
  ROW('feral', 1, 30, 62394, 2176, 0, 0, 'Druid of the Claw 91306', 950007),
  ROW('feral', 31, 60, 65553, 2527, 0, 0, 'Druid of the Claw 103293', 950007),
  ROW('feral', 61, 255, 68516, 34182, 0, 0, 'Druid of the Claw 104207', 950007),
  ROW('ele', 1, 30, 31608, 2176, 0, 0, 'NPC outfit from entry 39411', 950026),
  ROW('ele', 31, 60, 23131, 30310, 0, 0, 'NPC outfit from entry 25754', 950026),
  ROW('ele', 61, 255, 73057, 40348, 0, 0, 'NPC outfit from entry 90712', 950026),
  ROW('enh', 1, 30, 31608, 12260, 12260, 0, 'NPC outfit from entry 39411', 950027),
  ROW('enh', 31, 60, 33193, 19921, 19921, 0, 'NPC outfit from entry 44088', 950027),
  ROW('enh', 61, 255, 69151, 25211, 25211, 0, 'NPC outfit from entry 105472', 950027),
  ROW('sha_resto', 1, 30, 31608, 2176, 0, 0, 'NPC outfit from entry 40482', 950028),
  ROW('sha_resto', 31, 60, 33191, 19808, 18696, 0, 'NPC outfit from entry 44046', 950028),
  ROW('sha_resto', 61, 255, 73059, 34611, 42508, 0, 'NPC outfit from entry 97521', 950028),
  ROW('brew', 1, 30, 41897, 2176, 0, 0, 'NPC outfit from entry 58198', 950029),
  ROW('brew', 31, 60, 42078, 2527, 0, 0, 'NPC outfit from entry 59741', 950029),
  ROW('brew', 61, 255, 42401, 34182, 0, 0, 'NPC outfit from entry 65288', 950029),
  ROW('mist', 1, 30, 41897, 2176, 0, 0, 'NPC outfit from entry 58198', 950030),
  ROW('mist', 31, 60, 41124, 2527, 0, 0, 'NPC outfit from entry 59895', 950030),
  ROW('mist', 61, 255, 46027, 40348, 0, 0, 'NPC outfit from entry 58744', 950030),
  ROW('ww', 1, 30, 41897, 2176, 0, 0, 'NPC outfit from entry 58198', 950031),
  ROW('ww', 31, 60, 41124, 32944, 32944, 0, 'NPC outfit from entry 59895', 950031),
  ROW('ww', 61, 255, 42401, 45494, 45494, 0, 'NPC outfit from entry 65288', 950031),
  ROW('havoc', 1, 30, 20131, 18832, 18832, 0, 'NPC outfit from entry 21179', 950032),
  ROW('havoc', 31, 60, 61909, 32837, 32838, 0, 'NPC outfit from entry 109976', 950032),
  ROW('havoc', 61, 255, 61910, 32837, 32838, 0, 'NPC outfit from entry 110478', 950032),
  ROW('venge', 1, 30, 20756, 18832, 18832, 0, 'NPC outfit from entry 21180', 950033),
  ROW('venge', 31, 60, 61912, 32837, 32838, 0, 'NPC outfit from entry 111962', 950033),
  ROW('venge', 61, 255, 61909, 32837, 32838, 0, 'NPC outfit from entry 114015', 950033),
  ROW('devourer', 1, 30, 20756, 2176, 0, 0, 'NPC outfit from entry 21180', 950034),
  ROW('devourer', 31, 60, 61911, 2527, 0, 0, 'NPC outfit from entry 106392', 950034),
  ROW('devourer', 61, 255, 61912, 40348, 0, 0, 'NPC outfit from entry 111962', 950034),
  ROW('balance', 1, 30, 21243, 2176, 0, 0, 'NPC outfit from entry 41243', 950035),
  ROW('balance', 31, 60, 32222, 30310, 0, 0, 'NPC outfit from entry 40969', 950035),
  ROW('balance', 61, 255, 65593, 34182, 0, 0, 'NPC outfit from entry 103302', 950035),
  ROW('guardian', 1, 30, 62394, 2176, 0, 0, 'NPC outfit from entry 91306', 950036),
  ROW('guardian', 31, 60, 65563, 2527, 0, 0, 'NPC outfit from entry 103291', 950036),
  ROW('guardian', 61, 255, 68515, 34182, 0, 0, 'NPC outfit from entry 104206', 950036),
  ROW('dru_resto', 1, 30, 21243, 2176, 0, 0, 'NPC outfit from entry 41243', 950037),
  ROW('dru_resto', 31, 60, 32255, 30310, 0, 0, 'NPC outfit from entry 41008', 950037),
  ROW('dru_resto', 61, 255, 65603, 40348, 0, 0, 'NPC outfit from entry 115616', 950037)
) AS seed (CompanionSpec, MinLevel, MaxLevel, DisplayID, ItemID1, ItemID2, ItemID3, Comment, CreatureEntry)
JOIN creature_template AS ct ON ct.entry = seed.CreatureEntry AND ct.ScriptName = 'npc_northgate_assist'
WHERE NOT EXISTS (
  SELECT 1 FROM `northgate_assist_appearance` AS existing
  WHERE existing.CompanionSpec = seed.CompanionSpec
    AND existing.MinLevel <= seed.MaxLevel AND existing.MaxLevel >= seed.MinLevel
);

INSERT INTO `northgate_assist_rotation` (Spec, Priority, SpellID, Kind, MinLevel, LearnLevel, Conditions, Comment) VALUES
('ele', 10, 108271, 'Defensive', 45, 42, 'self_hp<=40', 'Astral Shift'),
('ele', 20, 57994, 'Interrupt', 15, 12, '', 'Wind Shear'),
('ele', 30, 1219480, 'Cooldown', 50, 50, '', 'Ascendance'),
('ele', 40, 192058, 'Cooldown', 30, 27, 'enemies>=3', 'Capacitor Totem'),
('ele', 50, 188389, 'DamageSingle', 5, 3, 'target_refresh_aura=188389', 'Flame Shock'),
('ele', 60, 61882, 'DamageAoe', 20, 13, 'enemies>=3', 'Earthquake'),
('ele', 70, 8042, 'DamageSingle', 10, 10, '', 'Earth Shock'),
('ele', 80, 51505, 'DamageSingle', 25, 11, '', 'Lava Burst'),
('ele', 90, 188443, 'DamageAoe', 35, 24, 'enemies>=3', 'Chain Lightning'),
('ele', 100, 188196, 'DamageSingle', 1, 1, '', 'Lightning Bolt'),
('enh', 10, 108271, 'Defensive', 45, 42, 'self_hp<=40', 'Astral Shift'),
('enh', 20, 57994, 'Interrupt', 15, 12, '', 'Wind Shear'),
('enh', 30, 444995, 'Cooldown', 75, 71, '', 'Surging Totem'),
('enh', 40, 51533, 'Cooldown', 55, 50, '', 'Feral Spirit'),
('enh', 50, 188443, 'DamageAoe', 30, 24, 'enemies>=3', 'Maelstrom Chain Lightning'),
('enh', 60, 188196, 'DamageSingle', 10, 10, '', 'Maelstrom Lightning Bolt'),
('enh', 70, 187874, 'DamageAoe', 35, 27, 'enemies>=2', 'Crash Lightning'),
('enh', 80, 60103, 'DamageSingle', 20, 11, '', 'Lava Lash'),
('enh', 90, 17364, 'DamageSingle', 10, 10, '', 'Stormstrike'),
('enh', 110, 73899, 'DamageSingle', 5, 2, '', 'Primal Strike before Stormstrike'),
('enh', 100, 188389, 'DamageSingle', 5, 3, 'target_refresh_aura=188389', 'Flame Shock'),
('sha_resto', 130, 11642, 'HealDirect', 1, 1, '', 'Companion starter heal through level 4'),
('sha_resto', 10, 108271, 'Defensive', 45, 42, 'self_hp<=35', 'Astral Shift'),
('sha_resto', 20, 8004, 'HealEmergency', 5, 4, 'target_hp<=42', 'Healing Surge emergency'),
('sha_resto', 30, 77130, 'Dispel', 10, 10, '', 'Purify Spirit'),
('sha_resto', 40, 108280, 'HealAoe', 35, 27, '', 'Healing Tide Totem'),
('sha_resto', 50, 1064, 'HealAoe', 25, 21, '', 'Chain Heal'),
('sha_resto', 60, 5394, 'HealHot', 20, 10, 'target_hp<=85', 'Healing Stream Totem'),
('sha_resto', 70, 61295, 'HealHot', 10, 10, 'target_refresh_aura=61295', 'Riptide'),
('sha_resto', 80, 77472, 'HealDirect', 10, 10, '', 'Healing Wave'),
('sha_resto', 90, 8004, 'HealDirect', 5, 4, '', 'Healing Surge'),
('sha_resto', 100, 2008, 'Resurrect', 15, 13, '', 'Ancestral Spirit'),
('sha_resto', 110, 188389, 'DamageSingle', 5, 3, 'target_refresh_aura=188389', 'Flame Shock'),
('sha_resto', 120, 188196, 'DamageSingle', 1, 1, '', 'Lightning Bolt'),
('brew', 10, 243435, 'Defensive', 30, 28, 'self_hp<=36', 'Fortifying Brew'),
('brew', 20, 119582, 'Defensive', 25, 23, '', 'Purifying Brew'),
('brew', 25, 322507, 'Defensive', 45, 41, 'self_hp<=68', 'Celestial Brew'),
('brew', 30, 116189, 'Taunt', 10, 9, '', 'Provoke'),
('brew', 40, 116705, 'Interrupt', 20, 18, '', 'Spear Hand Strike'),
('brew', 50, 132578, 'Cooldown', 40, 31, '', 'Invoke Niuzao'),
('brew', 60, 121253, 'DamageAoe', 10, 10, 'enemies>=2', 'Keg Smash on packs'),
('brew', 70, 121253, 'DamageSingle', 10, 10, '', 'Keg Smash'),
('brew', 80, 115181, 'DamageAoe', 35, 29, 'enemies>=2', 'Breath of Fire'),
('brew', 90, 205523, 'DamageSingle', 10, 10, '', 'Blackout Kick'),
('brew', 100, 100780, 'DamageSingle', 1, 1, '', 'Tiger Palm'),
('mist', 120, 11642, 'HealDirect', 1, 1, '', 'Companion starter heal through level 4'),
('mist', 10, 243435, 'Defensive', 30, 28, 'self_hp<=35', 'Fortifying Brew'),
('mist', 20, 116670, 'HealEmergency', 5, 4, 'target_hp<=40', 'Vivify emergency'),
('mist', 30, 115450, 'Dispel', 10, 10, '', 'Detox'),
('mist', 40, 115310, 'HealAoe', 20, 14, '', 'Revival'),
('mist', 50, 322118, 'HealAoe', 35, 31, '', 'Invoke Yulon'),
('mist', 60, 124682, 'HealHot', 15, 11, 'target_hp<=76', 'Enveloping Mist'),
('mist', 70, 119611, 'HealHot', 15, 12, 'target_refresh_aura=119611', 'Renewing Mist aura'),
('mist', 80, 116670, 'HealDirect', 5, 4, '', 'Vivify'),
('mist', 90, 115178, 'Resurrect', 25, 13, '', 'Resuscitate'),
('mist', 100, 107428, 'DamageSingle', 10, 10, '', 'Rising Sun Kick'),
('mist', 110, 100780, 'DamageSingle', 1, 1, '', 'Tiger Palm'),
('ww', 10, 243435, 'Defensive', 30, 28, 'self_hp<=40', 'Fortifying Brew'),
('ww', 20, 116705, 'Interrupt', 20, 18, '', 'Spear Hand Strike'),
('ww', 30, 123904, 'Cooldown', 55, 50, '', 'Invoke Xuen'),
('ww', 35, 1249625, 'Cooldown', 60, 55, '', 'Zenith'),
('ww', 40, 113656, 'DamageAoe', 15, 12, 'enemies>=2', 'Fists of Fury on packs'),
('ww', 50, 113656, 'DamageSingle', 15, 12, '', 'Fists of Fury'),
('ww', 60, 101546, 'DamageAoe', 10, 7, 'enemies>=3', 'Spinning Crane Kick'),
('ww', 70, 107428, 'DamageSingle', 10, 10, '', 'Rising Sun Kick'),
('ww', 80, 100784, 'DamageSingle', 5, 3, '', 'Blackout Kick'),
('ww', 90, 100780, 'DamageSingle', 1, 1, '', 'Tiger Palm'),
('havoc', 10, 198589, 'Defensive', 20, 18, 'self_hp<=45', 'Blur'),
('havoc', 20, 183752, 'Interrupt', 20, 19, '', 'Disrupt'),
('havoc', 30, 191427, 'Cooldown', 25, 20, '', 'Metamorphosis'),
('havoc', 40, 198013, 'DamageAoe', 15, 11, 'enemies>=2', 'Eye Beam on packs'),
('havoc', 50, 198013, 'DamageSingle', 15, 11, '', 'Eye Beam'),
('havoc', 60, 188499, 'DamageAoe', 30, 14, 'enemies>=2', 'Blade Dance'),
('havoc', 65, 188499, 'DamageSingle', 30, 14, '', 'Blade Dance'),
('havoc', 70, 162794, 'DamageSingle', 10, 10, '', 'Chaos Strike'),
('havoc', 80, 162243, 'DamageSingle', 10, 10, '', 'Demons Bite'),
('havoc', 90, 185123, 'DamageSingle', 35, 12, '', 'Throw Glaive'),
('venge', 10, 187827, 'Defensive', 25, 20, 'self_hp<=38', 'Metamorphosis'),
('venge', 20, 203720, 'Defensive', 10, 10, 'tanking&self_missing_aura=203819', 'Demon Spikes'),
('venge', 30, 185245, 'Taunt', 10, 9, '', 'Torment'),
('venge', 40, 183752, 'Interrupt', 20, 19, '', 'Disrupt'),
('venge', 50, 204021, 'DamageSingle', 15, 14, 'self_hp<=68', 'Fiery Brand'),
('venge', 60, 212084, 'DamageAoe', 15, 11, 'enemies>=2', 'Fel Devastation on packs'),
('venge', 70, 212084, 'DamageSingle', 15, 11, 'self_hp<=85', 'Fel Devastation'),
('venge', 80, 204596, 'DamageAoe', 10, 10, 'enemies>=2', 'Sigil of Flame'),
('venge', 90, 228477, 'DamageSingle', 10, 10, '', 'Soul Cleave'),
('venge', 115, 189110, 'GapCloser', 35, 10, '', 'Infernal Strike'),
('venge', 100, 263642, 'DamageSingle', 30, 27, '', 'Fracture'),
('venge', 110, 203782, 'DamageSingle', 10, 10, '', 'Shear'),
('devourer', 10, 198589, 'Defensive', 20, 18, 'self_hp<=42', 'Blur'),
('devourer', 20, 183752, 'Interrupt', 20, 19, '', 'Disrupt'),
('devourer', 30, 1217605, 'Cooldown', 10, 10, '', 'Void Metamorphosis'),
('devourer', 40, 1221162, 'DamageAoe', 30, 26, 'enemies>=2', 'Collapsing Star impact'),
('devourer', 50, 1221162, 'DamageSingle', 30, 26, '', 'Collapsing Star impact'),
('devourer', 60, 473728, 'DamageAoe', 15, 11, 'enemies>=2', 'Void Ray on packs'),
('devourer', 70, 473728, 'DamageSingle', 15, 11, '', 'Void Ray'),
('devourer', 80, 1239127, 'DamageAoe', 35, 27, 'enemies>=2&in_melee', 'Hungering Slash impact'),
('devourer', 90, 1226019, 'DamageSingle', 10, 10, '', 'Reap'),
('devourer', 100, 473662, 'DamageSingle', 10, 10, '', 'Consume'),
('balance', 10, 22812, 'Defensive', 10, 10, 'self_hp<=43', 'Barkskin'),
('balance', 20, 194223, 'Cooldown', 30, 27, '', 'Celestial Alignment'),
('balance', 30, 8921, 'DamageSingle', 5, 2, 'target_refresh_aura=164812', 'Moonfire'),
('balance', 40, 93402, 'DamageSingle', 25, 23, 'target_refresh_aura=164815', 'Sunfire'),
('balance', 50, 191034, 'DamageAoe', 20, 15, 'enemies>=3', 'Starfall'),
('balance', 60, 78674, 'DamageSingle', 15, 12, '', 'Starsurge'),
('balance', 70, 194153, 'DamageAoe', 10, 10, 'enemies>=2', 'Starfire cleave'),
('balance', 80, 194153, 'DamageSingle', 10, 10, '', 'Starfire'),
('balance', 90, 190984, 'DamageSingle', 10, 10, '', 'Wrath Balance'),
('balance', 100, 5176, 'DamageSingle', 1, 1, '', 'Wrath'),
('guardian', 10, 22812, 'Defensive', 10, 10, 'self_hp<=45', 'Barkskin'),
('guardian', 20, 22842, 'Defensive', 25, 21, 'self_hp<=61', 'Frenzied Regeneration'),
('guardian', 30, 192081, 'Defensive', 20, 18, 'tanking&self_missing_aura=192081', 'Ironfur'),
('guardian', 40, 6795, 'Taunt', 10, 9, '', 'Growl'),
('guardian', 50, 106839, 'Interrupt', 30, 26, '', 'Skull Bash'),
('guardian', 60, 204066, 'DamageAoe', 35, 27, 'enemies>=2', 'Lunar Beam'),
('guardian', 70, 77758, 'DamageAoe', 15, 11, 'enemies>=2', 'Thrash on packs'),
('guardian', 80, 33917, 'DamageSingle', 10, 8, '', 'Mangle'),
('guardian', 90, 6807, 'DamageSingle', 10, 10, '', 'Maul'),
('guardian', 100, 77758, 'DamageSingle', 15, 11, '', 'Thrash'),
('guardian', 120, 5176, 'DamageSingle', 1, 1, '', 'Wrath before Bear Form'),
('guardian', 110, 8921, 'DamageSingle', 5, 2, 'target_refresh_aura=164812', 'Moonfire'),
('dru_resto', 130, 11642, 'HealDirect', 1, 1, '', 'Companion starter heal through level 4'),
('dru_resto', 10, 22812, 'Defensive', 10, 10, 'self_hp<=40', 'Barkskin'),
('dru_resto', 20, 102342, 'Buff', 15, 12, 'target_hp<=47', 'Ironbark'),
('dru_resto', 30, 18562, 'HealEmergency', 15, 11, 'target_hp<=42', 'Swiftmend'),
('dru_resto', 40, 8936, 'HealEmergency', 5, 3, 'target_hp<=40', 'Regrowth emergency'),
('dru_resto', 50, 88423, 'Dispel', 10, 10, '', 'Natures Cure'),
('dru_resto', 60, 48438, 'HealAoe', 35, 34, '', 'Wild Growth'),
('dru_resto', 70, 33763, 'HealHot', 25, 21, 'target_refresh_aura=33763', 'Lifebloom'),
('dru_resto', 80, 774, 'HealHot', 10, 10, 'target_refresh_aura=774', 'Rejuvenation'),
('dru_resto', 90, 8936, 'HealDirect', 5, 3, '', 'Regrowth'),
('dru_resto', 100, 50769, 'Resurrect', 20, 13, '', 'Revive'),
('dru_resto', 110, 8921, 'DamageSingle', 5, 2, 'target_refresh_aura=164812', 'Moonfire'),
('dru_resto', 120, 5176, 'DamageSingle', 1, 1, '', 'Wrath')
ON DUPLICATE KEY UPDATE `Spec` = `northgate_assist_rotation`.`Spec`;

INSERT INTO `northgate_assist_passive` (Spec, DamageDone, HealingDone, DamageTaken, ActionSpeed, RampStart, RampEnd, BuildSource) VALUES
('ele', 1.07, 1, 0.98, 1.02, 10, 0, 'MID1_Shaman_Elemental.simc'),
('enh', 1.06, 1, 0.97, 1.02, 10, 0, 'MID1_Shaman_Enhancement.simc'),
('sha_resto', 1.02, 1.07, 0.98, 1.02, 10, 0, 'Curated_Restoration_Shaman 12.1.5'),
('brew', 1.03, 1, 0.95, 1.02, 10, 0, 'MID1_Monk_Brewmaster.simc'),
('mist', 1.02, 1.06, 0.98, 1.03, 10, 0, 'Curated_Mistweaver_Monk 12.1.5'),
('ww', 1.06, 1, 0.98, 1.03, 10, 0, 'MID1_Monk_Windwalker.simc'),
('havoc', 1.07, 1, 0.98, 1.02, 10, 0, 'MID1_Demon_Hunter_Havoc.simc'),
('venge', 1.04, 1, 0.94, 1.02, 10, 0, 'MID1_Demon_Hunter_Vengeance.simc'),
('devourer', 1.07, 1, 0.98, 1.02, 10, 0, 'MID1_Demon_Hunter_Devourer.simc'),
('balance', 1.06, 1, 0.98, 1.03, 10, 0, 'MID1_Druid_Balance.simc'),
('guardian', 1.04, 1, 0.94, 1.02, 10, 0, 'MID1_Druid_Guardian.simc'),
('dru_resto', 1.02, 1.07, 0.98, 1.02, 10, 0, 'Curated_Restoration_Druid 12.1.5')
ON DUPLICATE KEY UPDATE `Spec` = `northgate_assist_passive`.`Spec`;

-- Align the stock Feral opener with Prowl. Ordinary Rake keeps its level-10 slot.
UPDATE northgate_assist_rotation
SET LearnLevel = 13, MinLevel = 15
WHERE Spec = 'feral' AND Priority = 60 AND SpellID = 1822 AND Kind = 'DamageSingle'
  AND LearnLevel = 10 AND MinLevel = 10 AND Conditions = 'stealthed&in_melee' AND Comment = 'Rake from Prowl';

COMMIT;
