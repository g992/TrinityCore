-- Companion priorities adapted from SimulationCraft's Midnight APLs (12.1.5).
-- Role strategies handle targeting and utility phases. Within each phase, lower Priority acts first.
-- MinLevel uses client learn levels where practical and stages talent/cooldown unlocks.
-- Conditions are joined by &. HP checks accept < and <=.
-- Other checks: enemies>=N, target_missing_aura=ID (own aura), self_missing_aura=ID,
-- stealthed, in_melee, tanking.

DROP TABLE IF EXISTS `northgate_assist_rotation`;
CREATE TABLE `northgate_assist_rotation` (
  `Spec` varchar(8) NOT NULL,
  `Priority` smallint unsigned NOT NULL,
  `SpellID` int unsigned NOT NULL,
  `Kind` varchar(16) NOT NULL,
  `MinLevel` tinyint unsigned NOT NULL,
  `Conditions` varchar(255) NOT NULL DEFAULT '',
  `Comment` varchar(120) NOT NULL DEFAULT '',
  PRIMARY KEY (`Spec`, `Priority`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

INSERT INTO `northgate_assist_rotation` (`Spec`, `Priority`, `SpellID`, `Kind`, `MinLevel`, `Conditions`, `Comment`) VALUES
-- Protection: keep mitigation up, use Thunder Clap and Revenge on packs, and prioritize Shield Slam otherwise.
('prot',  10,  12975, 'Defensive',     45, 'self_hp<=30',                         'Last Stand'),
('prot',  20,    871, 'Defensive',     55, 'self_hp<=40',                         'Shield Wall'),
('prot',  30, 190456, 'Defensive',     25, 'tanking&self_hp<=80&self_missing_aura=190456', 'Ignore Pain'),
('prot',  40,   2565, 'Defensive',      6, 'tanking&self_hp<=95&self_missing_aura=132404', 'Shield Block'),
('prot',  50,    355, 'Taunt',          8, '',                                    'Taunt'),
('prot',  60,   6552, 'Interrupt',      7, '',                                    'Pummel'),
('prot',  70,    100, 'GapCloser',      2, '',                                    'Charge'),
('prot',  80,  57755, 'GapCloser',     10, '',                                    'Heroic Throw'),
('prot',  90, 107574, 'Cooldown',      65, 'in_melee',                            'Avatar'),
('prot', 100,   1160, 'Cooldown',      35, 'enemies>=2',                          'Demoralizing Shout'),
('prot', 110,   6343, 'DamageAoe',    15, 'enemies>=2',                          'Thunder Clap on packs'),
('prot', 120,   6572, 'DamageAoe',    20, 'enemies>=2',                          'Revenge on packs'),
('prot', 130,  23922, 'DamageSingle',   3, '',                                    'Shield Slam'),
('prot', 140,   6343, 'DamageSingle',  15, '',                                    'Thunder Clap on one target'),
('prot', 150, 163201, 'DamageSingle',  10, 'target_hp<20',                        'Execute'),
('prot', 160,   1464, 'DamageSingle',   1, '',                                    'Slam'),

-- Holy: companion healing triage, with the Holy Fire and Chastise damage priorities.
('holy',  10,   19236, 'Defensive',     20, 'self_hp<=35',                        'Desperate Prayer'),
('holy',  20,    2050, 'HealEmergency', 35, 'target_hp<40',                       'Holy Word: Serenity'),
('holy',  30,     527, 'Dispel',        10, '',                                   'Purify'),
('holy',  40,   34861, 'HealAoe',       55, 'target_hp<=75',                      'Holy Word: Sanctify'),
('holy',  50,     596, 'HealAoe',       25, 'target_hp<=80',                      'Prayer of Healing'),
('holy',  60,    2061, 'HealDirect',     3, 'target_hp<=70',                      'Flash Heal'),
('holy',  70,    2060, 'HealDirect',     1, 'target_hp<85',                       'Heal'),
('holy',  80,     139, 'HealHot',       15, 'target_hp<95&target_missing_aura=139', 'Renew'),
('holy',  90,    2006, 'Resurrect',     10, '',                                   'Resurrection'),
('holy', 100,   21562, 'Buff',           6, '',                                   'Power Word: Fortitude'),
('holy', 110,   14914, 'DamageSingle',  30, 'target_missing_aura=14914',          'Holy Fire'),
('holy', 120,     589, 'DamageSingle',   2, 'target_missing_aura=589',            'Shadow Word: Pain'),
('holy', 130,   88625, 'DamageSingle',  65, '',                                   'Holy Word: Chastise'),
('holy', 140,   32379, 'DamageSingle',  14, 'target_hp<20',                       'Shadow Word: Death'),
('holy', 150,     585, 'DamageSingle',   1, '',                                   'Smite'),

-- Fury: spend the large hits first, then use Bloodthirst and Raging Blow between them.
('fury',  10, 184364, 'Defensive',    20, 'self_hp<=40',                          'Enraged Regeneration'),
('fury',  20,   6552, 'Interrupt',     7, '',                                     'Pummel'),
('fury',  30,    100, 'GapCloser',     2, '',                                     'Charge'),
('fury',  40,   1719, 'Cooldown',     35, 'in_melee',                             'Recklessness'),
('fury',  50, 107574, 'Cooldown',     55, 'in_melee',                             'Avatar'),
('fury',  60, 184367, 'DamageSingle', 25, '',                                     'Rampage'),
('fury',  70, 385059, 'DamageAoe',    65, 'enemies>=2',                           'Odyn''s Fury'),
('fury',  80, 190411, 'DamageAoe',    10, 'enemies>=2',                           'Whirlwind'),
('fury',  90, 280735, 'DamageSingle',  9, 'target_hp<20',                         'Execute (Fury)'),
('fury', 100,  23881, 'DamageSingle',  1, '',                                     'Bloodthirst'),
('fury', 110,  85288, 'DamageSingle', 15, '',                                     'Raging Blow'),
('fury', 120,   1464, 'DamageSingle',  1, '',                                     'Slam while Bloodthirst is on cooldown'),

-- Frost: burst with Flurry, Ray and Orb, with separate pack spells and a Frostbolt filler.
('frost',  10,  45438, 'Defensive',    30, 'self_hp<=20',                         'Ice Block'),
('frost',  20,  11426, 'Defensive',    11, 'self_hp<=70&self_missing_aura=11426',  'Ice Barrier'),
('frost',  30,   2139, 'Interrupt',     7, '',                                    'Counterspell'),
('frost',  40, 153595, 'DamageAoe',   55, 'enemies>=3',                          'Comet Storm'),
('frost',  50,  44614, 'DamageSingle', 19, '',                                    'Flurry'),
('frost',  60, 205021, 'DamageSingle', 65, '',                                    'Ray of Frost'),
('frost',  70,  84714, 'DamageAoe',   40, 'enemies>=2',                          'Frozen Orb'),
('frost',  80, 190356, 'DamageAoe',   12, 'enemies>=3',                          'Blizzard'),
('frost',  90,    120, 'DamageAoe',   18, 'enemies>=3',                          'Cone of Cold'),
('frost', 100,  30455, 'DamageSingle', 10, '',                                    'Ice Lance'),
('frost', 110,    116, 'DamageSingle',  1, '',                                    'Frostbolt'),

-- Beast Mastery: keep Barbed Shot up, then use Cobra Shot. Multi-Shot supplies pet-independent cleave.
('bm',  10, 186265, 'Defensive',     55, 'self_hp<=25',                           'Aspect of the Turtle'),
('bm',  20, 109304, 'Defensive',      9, 'self_hp<=45',                           'Exhilaration'),
('bm',  30, 147362, 'Interrupt',     18, '',                                      'Counter Shot'),
('bm',  40,  19574, 'Cooldown',      20, '',                                      'Bestial Wrath'),
('bm',  50, 217200, 'DamageSingle',  12, 'target_missing_aura=217200',            'Barbed Shot'),
('bm',  60,   2643, 'DamageAoe',     23, 'enemies>=3',                           'Multi-Shot'),
('bm',  70,  53351, 'DamageSingle',  42, 'target_hp<20',                         'Kill Shot'),
('bm',  80, 193455, 'DamageSingle',  14, '',                                      'Cobra Shot'),
('bm',  90,  56641, 'DamageSingle',   1, '',                                      'Steady Shot'),

-- Discipline: companion healing triage, then Pain, Mind Blast, and Penance for Atonement.
('disc',  10,  19236, 'Defensive',     20, 'self_hp<=35',                         'Desperate Prayer'),
('disc',  20,     17, 'HealEmergency',  4, 'target_hp<40&target_missing_aura=17',  'Power Word: Shield'),
('disc',  30,    527, 'Dispel',        10, '',                                    'Purify'),
('disc',  40, 194509, 'HealAoe',       55, 'target_hp<=75',                       'Power Word: Radiance'),
('disc',  50,   2061, 'HealDirect',     1, 'target_hp<=60',                       'Flash Heal'),
('disc',  60,   2006, 'Resurrect',     10, '',                                    'Resurrection'),
('disc',  70,  21562, 'Buff',           6, '',                                    'Power Word: Fortitude'),
('disc',  80,    589, 'DamageSingle',   2, 'target_missing_aura=589',             'Shadow Word: Pain'),
('disc',  90,   8092, 'DamageSingle',  25, '',                                    'Mind Blast'),
('disc', 100,  47540, 'DamageSingle',  11, '',                                    'Penance'),
('disc', 110,  32379, 'DamageSingle',  14, 'target_hp<20',                        'Shadow Word: Death'),
('disc', 120,    585, 'DamageSingle',   1, '',                                    'Smite'),

-- Subtlety: open with Shadowstrike, then use finishers and the appropriate builder.
('rogue',  10, 185311, 'Defensive',     8, 'self_hp<=50',                         'Crimson Vial'),
('rogue',  20,   1766, 'Interrupt',     6, '',                                    'Kick'),
('rogue',  30,  36554, 'GapCloser',    11, '',                                    'Shadowstep'),
('rogue',  40, 121471, 'Cooldown',     42, 'in_melee',                            'Shadow Blades'),
('rogue',  50, 185438, 'DamageSingle', 10, 'stealthed&in_melee',                  'Shadowstrike opener'),
('rogue',  60, 280719, 'DamageAoe',   60, 'enemies>=2',                          'Secret Technique'),
('rogue',  70, 197835, 'DamageAoe',   11, 'enemies>=3',                          'Shuriken Storm'),
('rogue',  80, 196819, 'DamageSingle',  2, '',                                    'Eviscerate'),
('rogue',  90,     53, 'DamageSingle', 12, '',                                    'Backstab'),
('rogue', 100,   1752, 'DamageSingle',  1, '',                                    'Sinister Strike'),

-- Feral: Prowl opener, bleed upkeep, and finishers ahead of Shred or Swipe.
('feral',  10,  61336, 'Defensive',    32, 'self_hp<=40',                         'Survival Instincts'),
('feral',  20, 106839, 'Interrupt',    26, '',                                    'Skull Bash'),
('feral',  30,  49376, 'GapCloser',    15, '',                                    'Wild Charge (Cat Form)'),
('feral',  40, 106951, 'Cooldown',     65, 'in_melee',                            'Berserk'),
('feral',  50,   5217, 'Cooldown',     20, 'in_melee',                            'Tiger''s Fury'),
('feral',  60,   1822, 'DamageSingle', 10, 'stealthed&in_melee',                  'Rake from Prowl'),
('feral',  70,   1822, 'DamageSingle', 10, 'target_missing_aura=155722',           'Rake bleed upkeep'),
('feral',  80,   1079, 'DamageSingle', 21, 'target_missing_aura=1079',             'Rip bleed upkeep'),
('feral',  90,  22568, 'DamageSingle',  7, '',                                    'Ferocious Bite'),
('feral', 100, 106785, 'DamageAoe',   25, 'enemies>=3',                          'Swipe'),
('feral', 110,   5221, 'DamageSingle',  1, '',                                    'Shred');
