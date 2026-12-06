-- NorthgateAssist Stage 5. Apply after the Stage 4 world SQL, then restart worldserver.
-- Client evidence, deployment checks and rollback are in northgate_assist_stage5.md.
SET NAMES utf8mb4;

START TRANSACTION;

INSERT INTO `creature_template` (entry, name, subname, faction, npcflag, speed_walk, speed_run, scale, Classification, dmgschool, BaseAttackTime, RangeAttackTime, unit_class, type, RegenHealth, ScriptName) VALUES
(950038, 'Devastation Evoker', 'Пробудитель Опустошение (РДД)', 35, 0, 1, 1.14286, 1, 0, 0, 2000, 2000, 8, 7, 1, 'npc_northgate_assist'),
(950039, 'Preservation Evoker', 'Пробудитель Хранение (Хил)', 35, 0, 1, 1.14286, 1, 0, 0, 2000, 2000, 8, 7, 1, 'npc_northgate_assist'),
(950040, 'Augmentation Evoker', 'Пробудитель Насыщение (Поддержка)', 35, 0, 1, 1.14286, 1, 0, 0, 2000, 2000, 8, 7, 1, 'npc_northgate_assist')
ON DUPLICATE KEY UPDATE `entry` = `creature_template`.`entry`;

INSERT INTO `creature_template_difficulty` (Entry, DifficultyID, HealthScalingExpansion, HealthModifier, ManaModifier, ArmorModifier, DamageModifier, VerifiedBuild)
SELECT seed.* FROM (VALUES
  ROW(950038, 0, -1, 1, 1, 1, 1, 0),
  ROW(950039, 0, -1, 1, 1, 1, 1, 0),
  ROW(950040, 0, -1, 1, 1, 1, 1, 0)
) AS seed (Entry, DifficultyID, HealthScalingExpansion, HealthModifier, ManaModifier, ArmorModifier, DamageModifier, VerifiedBuild)
JOIN `creature_template` AS ct ON ct.entry = seed.Entry AND ct.ScriptName = 'npc_northgate_assist'
ON DUPLICATE KEY UPDATE `Entry` = `creature_template_difficulty`.`Entry`;

INSERT INTO `creature_template_model` (CreatureID, Idx, CreatureDisplayID, DisplayScale, Probability, VerifiedBuild)
SELECT seed.* FROM (VALUES
  ROW(950038, 0, 102033, 1, 1, 0),
  ROW(950039, 0, 104555, 1, 1, 0),
  ROW(950040, 0, 102032, 1, 1, 0)
) AS seed (CreatureID, Idx, CreatureDisplayID, DisplayScale, Probability, VerifiedBuild)
JOIN `creature_template` AS ct ON ct.entry = seed.CreatureID AND ct.ScriptName = 'npc_northgate_assist'
ON DUPLICATE KEY UPDATE `CreatureID` = `creature_template_model`.`CreatureID`;

INSERT INTO `creature_equip_template` (CreatureID, ID, ItemID1, AppearanceModID1, ItemVisual1, ItemID2, AppearanceModID2, ItemVisual2, ItemID3, AppearanceModID3, ItemVisual3, VerifiedBuild)
SELECT seed.* FROM (VALUES
  ROW(950038, 1, 40348, 0, 0, 0, 0, 0, 0, 0, 0, 0),
  ROW(950039, 1, 34611, 0, 0, 42508, 0, 0, 0, 0, 0, 0),
  ROW(950040, 1, 34182, 0, 0, 0, 0, 0, 0, 0, 0, 0)
) AS seed (CreatureID, ID, ItemID1, AppearanceModID1, ItemVisual1, ItemID2, AppearanceModID2, ItemVisual2, ItemID3, AppearanceModID3, ItemVisual3, VerifiedBuild)
JOIN `creature_template` AS ct ON ct.entry = seed.CreatureID AND ct.ScriptName = 'npc_northgate_assist'
ON DUPLICATE KEY UPDATE `CreatureID` = `creature_equip_template`.`CreatureID`;

INSERT INTO `northgate_assist_appearance` (CompanionSpec, MinLevel, MaxLevel, DisplayID, ItemID1, ItemID2, ItemID3, Comment)
SELECT seed.CompanionSpec, seed.MinLevel, seed.MaxLevel, seed.DisplayID, seed.ItemID1, seed.ItemID2, seed.ItemID3, seed.Comment FROM (VALUES
  ROW('deva', 1, 30, 110402, 2176, 0, 0, 'Dracthyr outfit from entry 183472', 950038),
  ROW('deva', 31, 60, 110406, 2527, 0, 0, 'Dracthyr outfit from entry 183476', 950038),
  ROW('deva', 61, 255, 102033, 40348, 0, 0, 'Dracthyr outfit from entry 181055', 950038),
  ROW('pres', 1, 30, 110411, 2176, 0, 0, 'Dracthyr outfit from entry 183471', 950039),
  ROW('pres', 31, 60, 110408, 34611, 42508, 0, 'Dracthyr outfit from entry 183471', 950039),
  ROW('pres', 61, 255, 104555, 34611, 42508, 0, 'Dracthyr outfit from entry 182336', 950039),
  ROW('aug', 1, 30, 105401, 2176, 0, 0, 'Dracthyr outfit from entry 189181', 950040),
  ROW('aug', 31, 60, 105451, 30310, 0, 0, 'Dracthyr outfit from entry 189180', 950040),
  ROW('aug', 61, 255, 102032, 34182, 0, 0, 'Dracthyr outfit from entry 181056', 950040)
) AS seed (CompanionSpec, MinLevel, MaxLevel, DisplayID, ItemID1, ItemID2, ItemID3, Comment, CreatureEntry)
JOIN `creature_template` AS ct ON ct.entry = seed.CreatureEntry AND ct.ScriptName = 'npc_northgate_assist'
WHERE NOT EXISTS (
  SELECT 1 FROM `northgate_assist_appearance` AS existing
  WHERE existing.CompanionSpec = seed.CompanionSpec
    AND existing.MinLevel <= seed.MaxLevel AND existing.MaxLevel >= seed.MinLevel
);

INSERT INTO `northgate_assist_rotation` (Spec, Priority, SpellID, Kind, MinLevel, LearnLevel, Conditions, Comment) VALUES
('deva', 10, 363916, 'Defensive', 60, 60, '', 'Obsidian Scales'),
('deva', 20, 351338, 'Interrupt', 30, 15, '', 'Quell'),
('deva', 30, 375087, 'Cooldown', 35, 17, '', 'Dragonrage'),
('deva', 40, 357208, 'DamageAoe', 10, 10, '', 'Fire Breath pack empower'),
('deva', 50, 359073, 'DamageAoe', 20, 13, '', 'Eternity Surge pack empower'),
('deva', 60, 357211, 'DamageAoe', 25, 11, '', 'Pyre pack spender'),
('deva', 70, 357208, 'DamageSingle', 10, 10, '', 'Fire Breath rank-one sustain'),
('deva', 80, 359073, 'DamageSingle', 20, 13, '', 'Eternity Surge rank one'),
('deva', 90, 356995, 'DamageSingle', 15, 11, '', 'Disintegrate Essence spender'),
('deva', 100, 362969, 'DamageAoe', 5, 1, '', 'Azure Strike cleave and Essence Burst'),
('deva', 110, 361469, 'DamageSingle', 1, 1, '', 'Living Flame class starter'),
('pres', 10, 363916, 'Defensive', 65, 60, '', 'Obsidian Scales'),
('pres', 20, 361195, 'HealEmergency', 20, 14, '', 'Verdant Embrace direct heal variant'),
('pres', 30, 360823, 'Dispel', 10, 10, '', 'Naturalize magic and poison'),
('pres', 40, 374251, 'Dispel', 60, 59, '', 'Cauterizing Flame wider dispel'),
('pres', 50, 355936, 'HealAoe', 20, 13, '', 'Dream Breath cluster empower'),
('pres', 60, 366155, 'HealHot', 15, 13, 'target_refresh_aura=366155', 'Reversion owned HoT'),
('pres', 65, 364343, 'HealDirect', 30, 11, 'target_missing_aura=364343', 'Echo Essence spender and follow-up heal'),
('pres', 70, 361509, 'HealDirect', 5, 1, '', 'Living Flame friendly variant'),
('pres', 80, 11642, 'HealDirect', 1, 1, '', 'Companion starter heal through level 4'),
('pres', 90, 361227, 'Resurrect', 25, 12, '', 'Return'),
('pres', 100, 357208, 'DamageAoe', 10, 10, '', 'Fire Breath pack weave'),
('pres', 110, 362969, 'DamageAoe', 5, 1, '', 'Azure Strike pack weave'),
('pres', 120, 361469, 'DamageSingle', 1, 1, '', 'Living Flame hostile weave'),
('aug', 10, 363916, 'Defensive', 60, 60, '', 'Obsidian Scales'),
('aug', 20, 351338, 'Interrupt', 30, 15, '', 'Quell'),
('aug', 30, 395152, 'Cooldown', 15, 11, '', 'Ebon Might scoped support window'),
('aug', 40, 360827, 'Cooldown', 35, 27, '', 'Blistering Scales scoped armor'),
('aug', 50, 396286, 'DamageAoe', 25, 17, '', 'Upheaval pack empower'),
('aug', 60, 357208, 'DamageAoe', 10, 10, '', 'Fire Breath pack empower'),
('aug', 70, 395160, 'DamageAoe', 20, 13, '', 'Eruption pack spender'),
('aug', 80, 396286, 'DamageSingle', 25, 17, '', 'Upheaval rank one'),
('aug', 90, 357208, 'DamageSingle', 10, 10, '', 'Fire Breath rank-one sustain'),
('aug', 100, 395160, 'DamageSingle', 20, 13, '', 'Eruption primary target'),
('aug', 110, 362969, 'DamageAoe', 5, 1, '', 'Azure Strike cleave and Essence Burst'),
('aug', 120, 361469, 'DamageSingle', 1, 1, '', 'Living Flame class starter')
ON DUPLICATE KEY UPDATE `Spec` = `northgate_assist_rotation`.`Spec`;

INSERT INTO `northgate_assist_passive` (Spec, DamageDone, HealingDone, DamageTaken, ActionSpeed, RampStart, RampEnd, BuildSource) VALUES
('deva', 1.06, 1.00, 0.98, 1.02, 10, 0, 'MID1_Evoker_Devastation.simc'),
('pres', 1.02, 1.07, 0.98, 1.02, 10, 0, 'Curated Preservation 1468 / 12.1.5.70961'),
('aug', 1.05, 1.00, 0.98, 1.02, 10, 0, 'Curated Augmentation 1473 / 12.1.5.70961')
ON DUPLICATE KEY UPDATE `Spec` = `northgate_assist_passive`.`Spec`;

-- Creature-only bindings. The scripts decline to attach to players or other NPCs.
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(355936, 'spell_northgate_assist_evoker_empower'),
(357208, 'spell_northgate_assist_evoker_empower'),
(359073, 'spell_northgate_assist_evoker_empower'),
(396286, 'spell_northgate_assist_evoker_empower'),
(357209, 'spell_northgate_assist_evoker_impact'),
(357212, 'spell_northgate_assist_evoker_impact'),
(362969, 'spell_northgate_assist_evoker_impact'),
(395160, 'spell_northgate_assist_evoker_impact'),
(396288, 'spell_northgate_assist_evoker_impact')
ON DUPLICATE KEY UPDATE `ScriptName` = `spell_script_names`.`ScriptName`;

-- Restore absent stock defaults, including classes whose owner specs predated their companion release.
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
( 4,  259, 'assass',       0, '', 'Assassination'),
( 4,  260, 'outlaw',       0, '', 'Outlaw'),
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

COMMIT;
