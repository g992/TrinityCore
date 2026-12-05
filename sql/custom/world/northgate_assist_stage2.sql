-- NorthgateAssist Stage 2. Apply after the Stage 1 world SQL, then restart worldserver.
-- Insert missing seeds and upgrade the two stock Rogue defaults. See northgate_assist_stage2.md.
SET NAMES utf8mb4;
START TRANSACTION;

INSERT INTO `creature_template` (entry, name, subname, faction, npcflag, speed_walk, speed_run, scale, Classification, dmgschool, BaseAttackTime, RangeAttackTime, unit_class, type, RegenHealth, ScriptName) VALUES
(950008, 'Оружейник Авангарда', 'Спутник: Воин Оружие (Мили-ДД)', 35, 0, 1, 1.14286, 1, 0, 0, 2000, 2000, 1, 7, 1, 'npc_northgate_assist'),
(950009, 'Служитель Рассвета', 'Спутник: Паладин Свет (Хил)', 35, 0, 1, 1.14286, 1, 0, 0, 2000, 2000, 2, 7, 1, 'npc_northgate_assist'),
(950010, 'Щит Серебряной Длани', 'Спутник: Паладин Защита (Танк)', 35, 0, 1, 1.14286, 1, 0, 0, 2000, 2000, 2, 7, 1, 'npc_northgate_assist'),
(950011, 'Меч Рассвета', 'Спутник: Паладин Воздаяние (Мили-ДД)', 35, 0, 1, 1.14286, 1, 0, 0, 2000, 2000, 2, 7, 1, 'npc_northgate_assist'),
(950012, 'Арканист Кирин-Тора', 'Спутник: Маг Тайная магия (РДД)', 35, 0, 1, 1.14286, 1, 0, 0, 2000, 2000, 8, 7, 1, 'npc_northgate_assist'),
(950013, 'Пиромант Солнечной Ярости', 'Спутник: Маг Огонь (РДД)', 35, 0, 1, 1.14286, 1, 0, 0, 2000, 2000, 8, 7, 1, 'npc_northgate_assist'),
(950014, 'Отравитель Чёрного Ворона', 'Спутник: Разбойник Ликвидация (Мили-ДД)', 35, 0, 1, 1.14286, 1, 0, 0, 1800, 2000, 4, 7, 1, 'npc_northgate_assist'),
(950015, 'Капер Чёрной Воды', 'Спутник: Разбойник Головорез (Мили-ДД)', 35, 0, 1, 1.14286, 1, 0, 0, 1800, 2000, 4, 7, 1, 'npc_northgate_assist'),
(950016, 'Проповедник Бездны', 'Спутник: Жрец Тьма (РДД)', 35, 0, 1, 1.14286, 1, 0, 0, 2000, 2000, 8, 7, 1, 'npc_northgate_assist')
ON DUPLICATE KEY UPDATE `entry` = `creature_template`.`entry`;

-- Scope dependent rows to the companion entries and leave existing values intact.
INSERT INTO `creature_template_difficulty` (Entry, DifficultyID, HealthScalingExpansion, HealthModifier, ManaModifier, ArmorModifier, DamageModifier, VerifiedBuild)
SELECT seed.* FROM (VALUES
  ROW(950008, 0, -1, 1, 1, 1, 1, 0),
  ROW(950009, 0, -1, 1, 1, 1, 1, 0),
  ROW(950010, 0, -1, 1, 1, 1.5, 1, 0),
  ROW(950011, 0, -1, 1, 1, 1, 1, 0),
  ROW(950012, 0, -1, 1, 2, 1, 1, 0),
  ROW(950013, 0, -1, 1, 2, 1, 1, 0),
  ROW(950014, 0, -1, 1, 1, 1, 1, 0),
  ROW(950015, 0, -1, 1, 1, 1, 1, 0),
  ROW(950016, 0, -1, 1, 2, 1, 1, 0)
) AS seed (Entry, DifficultyID, HealthScalingExpansion, HealthModifier, ManaModifier, ArmorModifier, DamageModifier, VerifiedBuild)
JOIN `creature_template` AS ct ON ct.entry = seed.Entry AND ct.ScriptName = 'npc_northgate_assist'
ON DUPLICATE KEY UPDATE `Entry` = `creature_template_difficulty`.`Entry`;

INSERT INTO `creature_template_model` (CreatureID, Idx, CreatureDisplayID, DisplayScale, Probability, VerifiedBuild)
SELECT seed.* FROM (VALUES
  ROW(950008, 0, 26228, 1, 1, 0),
  ROW(950009, 0, 26842, 1, 1, 0),
  ROW(950010, 0, 26224, 1, 1, 0),
  ROW(950011, 0, 26838, 1, 1, 0),
  ROW(950012, 0, 28780, 1, 1, 0),
  ROW(950013, 0, 73085, 1, 1, 0),
  ROW(950014, 0, 34761, 1, 1, 0),
  ROW(950015, 0, 67491, 1, 1, 0),
  ROW(950016, 0, 30967, 1, 1, 0)
) AS seed (CreatureID, Idx, CreatureDisplayID, DisplayScale, Probability, VerifiedBuild)
JOIN `creature_template` AS ct ON ct.entry = seed.CreatureID AND ct.ScriptName = 'npc_northgate_assist'
ON DUPLICATE KEY UPDATE `CreatureID` = `creature_template_model`.`CreatureID`;

INSERT INTO `creature_equip_template` (CreatureID, ID, ItemID1, AppearanceModID1, ItemVisual1, ItemID2, AppearanceModID2, ItemVisual2, ItemID3, AppearanceModID3, ItemVisual3, VerifiedBuild)
SELECT seed.* FROM (VALUES
  ROW(950008, 1, 39658, 0, 0, 0, 0, 0, 0, 0, 0, 0),
  ROW(950009, 1, 42544, 0, 0, 42543, 0, 0, 0, 0, 0, 0),
  ROW(950010, 1, 40595, 0, 0, 49933, 0, 0, 0, 0, 0, 0),
  ROW(950011, 1, 37917, 0, 0, 0, 0, 0, 0, 0, 0, 0),
  ROW(950012, 1, 34182, 0, 0, 0, 0, 0, 0, 0, 0, 0),
  ROW(950013, 1, 34336, 0, 0, 45617, 0, 0, 0, 0, 0, 0),
  ROW(950014, 1, 40386, 0, 0, 40386, 0, 0, 0, 0, 0, 0),
  ROW(950015, 1, 2179, 0, 0, 1897, 0, 0, 0, 0, 0, 0),
  ROW(950016, 1, 40348, 0, 0, 0, 0, 0, 0, 0, 0, 0)
) AS seed (CreatureID, ID, ItemID1, AppearanceModID1, ItemVisual1, ItemID2, AppearanceModID2, ItemVisual2, ItemID3, AppearanceModID3, ItemVisual3, VerifiedBuild)
JOIN `creature_template` AS ct ON ct.entry = seed.CreatureID AND ct.ScriptName = 'npc_northgate_assist'
ON DUPLICATE KEY UPDATE `CreatureID` = `creature_equip_template`.`CreatureID`;

INSERT INTO `northgate_assist_appearance`
  (CompanionSpec, MinLevel, MaxLevel, DisplayID, ItemID1, ItemID2, ItemID3, Comment)
SELECT seed.* FROM (VALUES
  ROW('arms', 1, 30, 32828, 4817, 0, 0, 'Mercenary'),
  ROW('arms', 31, 60, 20618, 14475, 0, 0, 'Expedition Warden'),
  ROW('arms', 61, 255, 26228, 39658, 0, 0, 'Argent Crusader'),
  ROW('pal_holy', 1, 30, 2476, 2813, 1984, 0, 'Scarlet Protector'),
  ROW('pal_holy', 31, 60, 10324, 12934, 12932, 0, 'Scarlet Paladin'),
  ROW('pal_holy', 61, 255, 26842, 42544, 42543, 0, 'Argent Battle-Priest'),
  ROW('pal_prot', 1, 30, 10554, 5305, 12980, 0, 'Argent Guard'),
  ROW('pal_prot', 31, 60, 16387, 12944, 143, 0, 'Honor Hold Defender'),
  ROW('pal_prot', 61, 255, 26224, 40595, 49933, 0, 'Argent Crusader'),
  ROW('ret', 1, 30, 2460, 5491, 0, 0, 'Scarlet Champion'),
  ROW('ret', 31, 60, 26228, 39658, 0, 0, 'Argent Crusader'),
  ROW('ret', 61, 255, 26838, 37917, 0, 0, 'Argent Champion'),
  ROW('arcane', 1, 30, 3767, 1907, 0, 0, 'Dalaran Apprentice'),
  ROW('arcane', 31, 60, 19284, 30310, 0, 0, 'Archmage Vargoth'),
  ROW('arcane', 61, 255, 28780, 34182, 0, 0, 'Kirin Tor Battle-Mage'),
  ROW('fire', 1, 30, 2525, 1907, 0, 0, 'Scarlet Wizard'),
  ROW('fire', 31, 60, 17278, 30310, 0, 0, 'Blood Elf Magister'),
  ROW('fire', 61, 255, 73085, 34336, 45617, 0, 'Kirin Tor Battle-Mage'),
  ROW('assass', 1, 30, 6573, 2195, 2195, 0, 'Ravenholdt Guard'),
  ROW('assass', 31, 60, 5907, 2140, 2140, 0, 'Ravenholdt Assassin'),
  ROW('assass', 61, 255, 34761, 40386, 40386, 0, 'SI:7 Agent'),
  ROW('outlaw', 1, 30, 793, 1897, 1897, 0, 'Bloodsail Raider'),
  ROW('outlaw', 31, 60, 797, 2179, 1897, 0, 'Fleet Master Firallon'),
  ROW('outlaw', 61, 255, 67491, 2179, 1897, 0, 'Bloodsail Corsair'),
  ROW('shadow', 1, 30, 1579, 2813, 0, 0, 'Dark Cleric Duesten'),
  ROW('shadow', 31, 60, 17924, 30310, 0, 0, 'Auchenai Soulpriest'),
  ROW('shadow', 61, 255, 30967, 40348, 0, 0, 'Cult Fanatic')
) AS seed (CompanionSpec, MinLevel, MaxLevel, DisplayID, ItemID1, ItemID2, ItemID3, Comment)
WHERE NOT EXISTS (
  SELECT 1 FROM `northgate_assist_appearance` AS existing
  WHERE existing.CompanionSpec = seed.CompanionSpec
    AND existing.MinLevel <= seed.MaxLevel AND existing.MaxLevel >= seed.MinLevel
);

INSERT INTO `northgate_assist_rotation` (Spec, Priority, SpellID, Kind, MinLevel, LearnLevel, Conditions, Comment) VALUES
('arms', 10, 100, 'GapCloser', 5, 2, '', 'Charge'),
('arms', 20, 6552, 'Interrupt', 10, 7, 'in_melee', 'Pummel'),
('arms', 30, 118038, 'Defensive', 40, 17, 'self_hp<=35', 'Die by the Sword'),
('arms', 40, 167105, 'DamageSingle', 45, 27, '', 'Colossus Smash'),
('arms', 50, 163201, 'DamageSingle', 20, 10, 'target_hp<=20', 'Execute'),
('arms', 60, 772, 'DamageSingle', 30, 12, 'target_missing_aura=772', 'Rend'),
('arms', 70, 1680, 'DamageAoe', 35, 9, 'enemies>=3', 'Whirlwind'),
('arms', 80, 12294, 'DamageSingle', 15, 11, '', 'Mortal Strike'),
('arms', 90, 7384, 'DamageSingle', 25, 13, '', 'Overpower'),
('arms', 100, 1464, 'DamageSingle', 5, 1, '', 'Slam'),
('pal_holy', 10, 633, 'HealEmergency', 30, 14, 'target_hp<=25', 'Lay on Hands'),
('pal_holy', 20, 498, 'Defensive', 40, 26, 'self_hp<=50', 'Divine Protection'),
('pal_holy', 30, 4987, 'Dispel', 10, 10, '', 'Cleanse'),
('pal_holy', 40, 85222, 'HealAoe', 35, 34, '', 'Light of Dawn'),
('pal_holy', 50, 85673, 'HealDirect', 10, 7, 'target_hp<=75', 'Word of Glory'),
('pal_holy', 60, 20473, 'HealDirect', 15, 11, 'target_hp<=85', 'Holy Shock'),
('pal_holy', 70, 82326, 'HealDirect', 20, 11, 'target_hp<=65', 'Holy Light'),
('pal_holy', 80, 19750, 'HealDirect', 5, 4, 'target_hp<=82', 'Flash of Light'),
('pal_holy', 90, 7328, 'Resurrect', 45, 13, '', 'Redemption'),
('pal_holy', 100, 53563, 'Buff', 25, 16, 'target_missing_aura=53563', 'Beacon of Light'),
('pal_holy', 110, 20271, 'DamageSingle', 5, 3, '', 'Judgment'),
('pal_prot', 10, 62124, 'Taunt', 10, 9, '', 'Hand of Reckoning'),
('pal_prot', 20, 96231, 'Interrupt', 30, 27, 'in_melee', 'Rebuke'),
('pal_prot', 30, 86659, 'Defensive', 40, 39, 'self_hp<=35', 'Guardian of Ancient Kings'),
('pal_prot', 40, 85673, 'HealEmergency', 10, 7, 'self_hp<=35', 'Word of Glory on self'),
('pal_prot', 50, 31884, 'Cooldown', 35, 29, 'self_missing_aura=31884', 'Avenging Wrath'),
('pal_prot', 60, 53600, 'DamageAoe', 5, 2, 'in_melee', 'Shield of the Righteous'),
('pal_prot', 70, 31935, 'DamageSingle', 15, 11, '', 'Avenger’s Shield'),
('pal_prot', 80, 26573, 'DamageAoe', 25, 6, 'in_melee & enemies>=2', 'Consecration'),
('pal_prot', 90, 20271, 'DamageSingle', 5, 3, '', 'Judgment'),
('pal_prot', 100, 53595, 'DamageSingle', 20, 13, 'in_melee', 'Hammer of the Righteous'),
('pal_prot', 110, 35395, 'DamageSingle', 5, 1, 'in_melee', 'Crusader Strike'),
('ret', 10, 96231, 'Interrupt', 30, 27, 'in_melee', 'Rebuke'),
('ret', 20, 343527, 'DamageSingle', 60, 53, '', 'Execution Sentence'),
('ret', 30, 255937, 'DamageAoe', 55, 51, 'in_melee', 'Wake of Ashes'),
('ret', 40, 53385, 'DamageAoe', 25, 21, 'enemies>=3', 'Divine Storm'),
('ret', 50, 85256, 'DamageSingle', 10, 10, 'in_melee', 'Templar’s Verdict'),
('ret', 60, 184575, 'DamageSingle', 20, 19, '', 'Blade of Justice'),
('ret', 70, 20271, 'DamageSingle', 5, 3, '', 'Judgment'),
('ret', 80, 35395, 'DamageSingle', 5, 1, 'in_melee', 'Crusader Strike'),
('arcane', 10, 2139, 'Interrupt', 10, 7, '', 'Counterspell'),
('arcane', 20, 235450, 'Defensive', 25, 11, 'self_hp<=70', 'Prismatic Barrier'),
('arcane', 30, 365350, 'DamageSingle', 35, 21, '', 'Arcane Surge'),
('arcane', 40, 321507, 'DamageSingle', 40, 27, '', 'Touch of the Magi'),
('arcane', 50, 1449, 'DamageAoe', 20, 6, 'in_melee & enemies>=3', 'Arcane Explosion'),
('arcane', 60, 44425, 'DamageAoe', 15, 11, 'enemies>=3', 'Arcane Barrage on packs'),
('arcane', 70, 44425, 'DamageSingle', 15, 11, '', 'Arcane Barrage'),
('arcane', 80, 1284547, 'DamageSingle', 30, 13, 'self_has_aura=263725', 'Arcane Missiles (native cast variant of 5143)'),
('arcane', 90, 30451, 'DamageSingle', 10, 10, '', 'Arcane Blast'),
('arcane', 100, 116, 'DamageSingle', 5, 1, '', 'Frostbolt before Arcane Blast'),
('fire', 10, 2139, 'Interrupt', 10, 7, '', 'Counterspell'),
('fire', 20, 235313, 'Defensive', 25, 11, 'self_hp<=70', 'Blazing Barrier'),
('fire', 30, 190319, 'Cooldown', 30, 29, 'self_missing_aura=190319', 'Combustion'),
('fire', 40, 2120, 'DamageAoe', 20, 15, 'self_has_aura=48108 & enemies>=3', 'Flamestrike'),
('fire', 50, 11366, 'DamageSingle', 15, 12, 'self_has_aura=48108', 'Pyroblast'),
('fire', 60, 108853, 'DamageSingle', 35, 32, '', 'Fire Blast'),
('fire', 70, 2948, 'DamageSingle', 40, 29, 'target_hp<=30', 'Scorch'),
('fire', 80, 133, 'DamageSingle', 10, 10, '', 'Fireball'),
('fire', 90, 116, 'DamageSingle', 5, 1, '', 'Frostbolt before Fireball'),
('assass', 10, 1766, 'Interrupt', 10, 6, 'in_melee', 'Kick'),
('assass', 20, 185311, 'Defensive', 10, 8, 'self_hp<=45', 'Crimson Vial'),
('assass', 30, 8676, 'DamageSingle', 10, 7, 'stealthed & in_melee', 'Ambush'),
('assass', 40, 360194, 'DamageSingle', 40, 27, 'in_melee', 'Deathmark'),
('assass', 50, 703, 'DamageSingle', 20, 11, 'target_missing_aura=703', 'Garrote'),
('assass', 60, 1943, 'DamageSingle', 30, 13, 'target_missing_aura=1943', 'Rupture'),
('assass', 70, 32645, 'DamageSingle', 35, 22, 'in_melee', 'Envenom'),
('assass', 80, 51723, 'DamageAoe', 25, 19, 'enemies>=3', 'Fan of Knives'),
('assass', 90, 1329, 'DamageSingle', 15, 12, 'in_melee', 'Mutilate'),
('assass', 100, 1752, 'DamageSingle', 5, 1, 'in_melee', 'Sinister Strike before Mutilate'),
('outlaw', 10, 1766, 'Interrupt', 10, 6, 'in_melee', 'Kick'),
('outlaw', 20, 185311, 'Defensive', 10, 8, 'self_hp<=45', 'Crimson Vial'),
('outlaw', 30, 8676, 'DamageSingle', 10, 7, 'stealthed & in_melee', 'Ambush'),
('outlaw', 40, 13750, 'Cooldown', 40, 13, 'self_missing_aura=13750', 'Adrenaline Rush'),
('outlaw', 50, 315508, 'Cooldown', 30, 19, '', 'Roll the Bones (native cast variant of 1214909)'),
('outlaw', 60, 13877, 'DamageAoe', 15, 13, 'enemies>=2 & self_missing_aura=13877', 'Blade Flurry'),
('outlaw', 70, 315341, 'DamageSingle', 25, 17, '', 'Between the Eyes'),
('outlaw', 80, 2098, 'DamageSingle', 35, 22, 'in_melee', 'Dispatch'),
('outlaw', 90, 185763, 'DamageSingle', 20, 12, '', 'Pistol Shot'),
('outlaw', 100, 193315, 'DamageSingle', 10, 10, 'in_melee', 'Sinister Strike'),
('outlaw', 110, 1752, 'DamageSingle', 5, 1, 'in_melee', 'Sinister Strike before Outlaw override'),
('shadow', 10, 15487, 'Interrupt', 30, 26, '', 'Silence'),
('shadow', 20, 19236, 'Defensive', 35, 26, 'self_hp<=35', 'Desperate Prayer'),
('shadow', 30, 10060, 'Cooldown', 60, 58, 'self_missing_aura=10060', 'Power Infusion'),
('shadow', 40, 32379, 'DamageSingle', 30, 26, 'target_hp<=20', 'Shadow Word: Death'),
('shadow', 50, 34914, 'DamageSingle', 15, 10, 'target_missing_aura=34914', 'Vampiric Touch'),
('shadow', 60, 589, 'DamageSingle', 5, 2, 'target_missing_aura=589', 'Shadow Word: Pain'),
('shadow', 70, 335467, 'DamageSingle', 20, 11, 'target_missing_aura=335467', 'Shadow Word: Madness'),
('shadow', 80, 8092, 'DamageSingle', 25, 10, '', 'Mind Blast'),
('shadow', 90, 15407, 'DamageSingle', 10, 10, '', 'Mind Flay'),
('shadow', 100, 585, 'DamageSingle', 5, 1, 'self_missing_aura=232698', 'Smite before Shadowform')
ON DUPLICATE KEY UPDATE `Spec` = `northgate_assist_rotation`.`Spec`;

INSERT INTO `northgate_assist_passive` (Spec, DamageDone, HealingDone, DamageTaken, ActionSpeed, RampStart, RampEnd, BuildSource) VALUES
('arms', 1.06, 1, 0.98, 1.02, 10, 0, 'MID1_Warrior_Arms.simc'),
('pal_holy', 1, 1.07, 0.98, 1.02, 10, 0, 'Curated Holy Paladin 65 / 12.1.5.70961'),
('pal_prot', 1.04, 1.02, 0.94, 1.02, 10, 0, 'MID1_Paladin_Protection.simc'),
('ret', 1.06, 1, 0.98, 1.02, 10, 0, 'MID1_Paladin_Retribution.simc'),
('arcane', 1.06, 1, 0.98, 1.03, 10, 0, 'MID1_Mage_Arcane.simc'),
('fire', 1.07, 1, 0.98, 1.03, 10, 0, 'MID1_Mage_Fire.simc'),
('assass', 1.07, 1, 0.97, 1.02, 10, 0, 'MID1_Rogue_Assassination.simc'),
('outlaw', 1.06, 1, 0.97, 1.03, 10, 0, 'MID1_Rogue_Outlaw.simc'),
('shadow', 1.07, 1, 0.98, 1.02, 10, 0, 'MID1_Priest_Shadow.simc')
ON DUPLICATE KEY UPDATE `Spec` = `northgate_assist_passive`.`Spec`;

-- Upgrade exact Stage 1 defaults only. Keep the Subtlety class fallback for unspecialized Rogues.
UPDATE `northgate_assist_pairing`
SET CompanionSpec = CASE OwnerSpecID WHEN 259 THEN 'assass' WHEN 260 THEN 'outlaw' END
WHERE OwnerClass = 4 AND CompanionSpec = 'rogue'
  AND KnownSpellID = 0 AND KnownSpellCompanionSpec = ''
  AND ((OwnerSpecID = 259 AND Comment = 'Assassination')
    OR (OwnerSpecID = 260 AND Comment = 'Outlaw'));

COMMIT;
