-- Apply after the NorthgateAssist templates, appearance and stage scripts.
START TRANSACTION;

-- BM and Marksmanship use the ranged slot. Survival uses a two-handed melee weapon.
UPDATE `creature_equip_template`
SET `ItemID1` = 0, `AppearanceModID1` = 0, `ItemVisual1` = 0,
    `ItemID2` = 0, `AppearanceModID2` = 0, `ItemVisual2` = 0,
    `ItemID3` = IF(`ItemID3` = 0, 34281, `ItemID3`)
WHERE `CreatureID` IN (950004, 950018);

UPDATE `creature_equip_template`
SET `ItemID3` = 0, `AppearanceModID3` = 0, `ItemVisual3` = 0
WHERE `CreatureID` = 950017;

UPDATE `northgate_assist_appearance`
SET `ItemID1` = 0, `ItemID2` = 0, `ItemID3` = IF(`ItemID3` = 0, 34281, `ItemID3`)
WHERE `CompanionSpec` IN ('bm', 'mm');

UPDATE `northgate_assist_appearance`
SET `ItemID3` = 0
WHERE `CompanionSpec` = 'surv';

-- Fix the legacy templates and their tier outfits where the offhand was missing or unsuitable.
UPDATE `creature_equip_template`
SET `ItemID1` = 12944, `ItemID2` = 143
WHERE `CreatureID` = 950000 AND `ID` = 1;

UPDATE `creature_equip_template` SET `ItemID2` = 45617
WHERE `CreatureID` IN (950001, 950003, 950039) AND `ID` = 1;

UPDATE `creature_equip_template` SET `ItemID2` = 39658
WHERE `CreatureID` = 950002 AND `ID` = 1;

UPDATE `creature_equip_template` SET `ItemID1` = 2140, `ItemID2` = 2140
WHERE `CreatureID` = 950006 AND `ID` = 1;

UPDATE `creature_equip_template` SET `ItemID1` = 32837
WHERE `CreatureID` = 950034 AND `ID` = 1;

UPDATE `northgate_assist_appearance`
SET `ItemID1` = IF(`MinLevel` >= 61, 12944, `ItemID1`), `ItemID2` = 143
WHERE `CompanionSpec` = 'prot' AND `MinLevel` >= 31;

UPDATE `northgate_assist_appearance`
SET `ItemID1` = IF(`MinLevel` < 31, 5305, `ItemID1`),
    `ItemID2` = IF(`MinLevel` < 31, 12944, `ItemID1`)
WHERE `CompanionSpec` = 'fury';

UPDATE `northgate_assist_appearance`
SET `ItemID1` = IF(`MinLevel` < 31, 2195, IF(`MinLevel` < 61, 2140, 40386)),
    `ItemID2` = `ItemID1`
WHERE `CompanionSpec` = 'rogue';

UPDATE `northgate_assist_appearance`
SET `ItemID1` = IF(`MinLevel` < 31, 1907, 30310)
WHERE `CompanionSpec` IN ('holy', 'disc', 'frost') AND `ItemID1` = 0 AND `ItemID2` = 0;

UPDATE `northgate_assist_appearance` SET `ItemID2` = 45617
WHERE (`CompanionSpec` IN ('holy', 'frost') AND `MinLevel` >= 61)
   OR (`CompanionSpec` = 'pres' AND `MinLevel` >= 31);

UPDATE `northgate_assist_appearance` SET `ItemID1` = IF(`MinLevel` < 31, 18832, 32837)
WHERE `CompanionSpec` = 'devourer';

COMMIT;
