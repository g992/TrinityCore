# NorthgateAssist outfit audit

The nine milestones are 1, 10, 20, 30, 40, 50, 60, 70 and 80. The last look covers levels 80–90 and any higher configured cap. These are companion appearance unlocks. Retail equip levels, class restrictions on source items, stats and set bonuses are independent of this catalog.

Apply [northgate_assist_outfit.sql](northgate_assist_outfit.sql) to the world schema after the companion stage and spawn-equipment migrations. Restart worldserver or use `.assist reload` on a server with this code. Reloaded rows take effect at the next summon or owner level change. A seed rerun preserves existing keys and local edits.

The primary key is `(Class, Spec, MinLevel, Slot)`. Class and spec IDs come from `ChrClasses` and `ChrSpecialization`. Spec 0 applies to the whole class. For each slot, the highest eligible minimum level wins. At the same level an exact spec row wins. Item 0 clears a slot. The startup loader checks the item, exact appearance modifier and resolved display, then logs and skips invalid rows. The slot numbers follow TrinityCore equipment slots.

| Slots | Equipment |
|---|---|
| 0, 2, 3, 4 | Head, shoulders, shirt, chest or robe |
| 5, 6, 7, 8, 9 | Waist, legs, feet, wrists, hands |
| 14, 18 | Back and tabard |
| 15, 16, 17 | Main hand, off hand, ranged |

Armor uses the componented character display packet already used by player mirror images. The legacy starter NPC supplies the race and body type for the character model where available. Creature virtual items carry the weapon appearances and modifiers before the summon enters player visibility. Cat, bear, Moonkin and Metamorphosis use their form displays and restore the active outfit on exit. Evokers display armor in Visage and keep their existing Dracthyr combat display.

## Armor sources

Classic classes use Dungeon Set 1 and Tier 2, then Burning Crusade Tier 4 and Wrath Tier 7. Death knights use Acherus, Naxxramas, Ulduar and Icecrown. Monks and demon hunters follow their early dungeon, starter or class hall looks into their first raid tiers. Evokers use mail dungeon ensembles before Dragonflight. Every class then uses the Normal tint from Vault of the Incarnates, Manaforge Omega and The Venomous Abyss. The SQL clears slots that a look does not use.

- Classic [dungeon sets](https://www.wowhead.com/guide/transmogrification-guide-dungeon-sets-1720) and [raid appearances](https://www.wowhead.com/guide/transmogrification-guide-pve-and-pvp-tier-armor)
- [Burning Crusade Tier 4](https://www.wowhead.com/tbc/guide/tier-4-set-overview-burning-crusade-classic), [Wrath Tier 7](https://www.wowhead.com/wotlk/guide/raids/tier-7-raid-sets) and [Legion Tier 19](https://www.wowhead.com/guide/legion/tier-19-armor)
- [Vault of the Incarnates](https://www.wowhead.com/guide/raids/vault-of-the-incarnates/tier-sets), [Manaforge Omega](https://www.wowhead.com/guide/raids/manaforge-omega/tier-set-overview) and [Midnight Season 2](https://www.wowhead.com/guide/midnight/season-2-tier-set-bonus-appearance-overview)

| Class | Armor | Sets | Armor rows | Specs | Weapon rows | Total rows |
|---|---|---:|---:|---:|---:|---:|
| Warrior | Plate | 9 | 99 | 3 | 81 | 180 |
| Paladin | Plate | 9 | 99 | 3 | 81 | 180 |
| Hunter | Mail | 9 | 99 | 3 | 81 | 180 |
| Rogue | Leather | 9 | 99 | 3 | 81 | 180 |
| Priest | Cloth | 9 | 99 | 3 | 81 | 180 |
| Death Knight | Plate | 9 | 99 | 3 | 81 | 180 |
| Shaman | Mail | 9 | 99 | 3 | 81 | 180 |
| Mage | Cloth | 9 | 99 | 3 | 81 | 180 |
| Warlock | Cloth | 9 | 99 | 3 | 81 | 180 |
| Monk | Leather | 9 | 99 | 3 | 81 | 180 |
| Druid | Leather | 9 | 99 | 4 | 108 | 207 |
| Demon Hunter | Leather | 9 | 99 | 3 | 81 | 180 |
| Evoker | Mail | 9 | 99 | 3 | 81 | 180 |
| **Total** | | **117** | **1287** | **40** | **1080** | **2367** |

### Warrior

| Level | Set and Wowhead source | Visible pieces |
|---:|---|---:|
| 1 | [Rough Copper](https://www.wowhead.com/item=10421) | 5 |
| 10 | [Battlegear of Valor](https://www.wowhead.com/item-set=189) | 8 |
| 20 | [Battlegear of Wrath](https://www.wowhead.com/item-set=218) | 8 |
| 30 | [Warbringer Battlegear](https://www.wowhead.com/item-set=654) | 8 |
| 40 | [Heroes’ Dreadnaught Battlegear](https://www.wowhead.com/item=39605) | 8 |
| 50 | [Obsidian Aspect Battleplate](https://www.wowhead.com/item-set=1292) | 9 |
| 60 | [Stones of the Walking Mountain](https://www.wowhead.com/item-set=1538) | 9 |
| 70 | [Chains of the Living Weapon](https://www.wowhead.com/guide/raids/manaforge-omega/tier-set-overview#warrior) | 9 |
| 80 | [Jade Warlord’s Dominion](https://www.wowhead.com/item-set=2067) | 9 |

### Paladin

| Level | Set and Wowhead source | Visible pieces |
|---:|---|---:|
| 1 | [Rough Copper](https://www.wowhead.com/item=10421) | 5 |
| 10 | [Lightforge Armor](https://www.wowhead.com/item-set=188) | 8 |
| 20 | [Judgement Armor](https://www.wowhead.com/item-set=217) | 8 |
| 30 | [Justicar Armor](https://www.wowhead.com/item-set=626) | 8 |
| 40 | [Heroes’ Redemption Battlegear](https://www.wowhead.com/item=39633) | 8 |
| 50 | [Battleplate of the Highlord](https://www.wowhead.com/item-set=1287) | 9 |
| 60 | [Virtuous Silver Cataphract](https://www.wowhead.com/item-set=1533) | 9 |
| 70 | [Vows of the Lucent Battalion](https://www.wowhead.com/guide/raids/manaforge-omega/tier-set-overview#paladin) | 9 |
| 80 | [Radiance of the Consecrated Flame](https://www.wowhead.com/item-set=2062) | 9 |

### Hunter

| Level | Set and Wowhead source | Visible pieces |
|---:|---|---:|
| 1 | [Rusted Chain](https://www.wowhead.com/item=2386) | 5 |
| 10 | [Beaststalker Armor](https://www.wowhead.com/item-set=186) | 8 |
| 20 | [Dragonstalker Armor](https://www.wowhead.com/item-set=215) | 8 |
| 30 | [Demon Stalker Armor](https://www.wowhead.com/item-set=651) | 8 |
| 40 | [Heroes’ Cryptstalker Battlegear](https://www.wowhead.com/item=39578) | 8 |
| 50 | [Eagletalon Battlegear](https://www.wowhead.com/item-set=1284) | 9 |
| 60 | [Stormwing Harrier’s Camouflage](https://www.wowhead.com/item-set=1529) | 9 |
| 70 | [Midnight Herald’s Pledge](https://www.wowhead.com/guide/raids/manaforge-omega/tier-set-overview#hunter) | 9 |
| 80 | [Skulking Viper’s Ambush](https://www.wowhead.com/item-set=2059) | 9 |

### Rogue

| Level | Set and Wowhead source | Visible pieces |
|---:|---|---:|
| 1 | [Embossed Leather](https://www.wowhead.com/item=2300) | 4 |
| 10 | [Shadowcraft Armor](https://www.wowhead.com/item-set=184) | 8 |
| 20 | [Bloodfang Armor](https://www.wowhead.com/item-set=213) | 8 |
| 30 | [Netherblade](https://www.wowhead.com/item-set=621) | 8 |
| 40 | [Heroes’ Bonescythe Battlegear](https://www.wowhead.com/item=39558) | 8 |
| 50 | [Doomblade Battlegear](https://www.wowhead.com/item-set=1289) | 9 |
| 60 | [Vault Delver’s Toolkit](https://www.wowhead.com/item-set=1535) | 9 |
| 70 | [Deathstalker’s Guise](https://www.wowhead.com/guide/raids/manaforge-omega/tier-set-overview#rogue) | 9 |
| 80 | [Chosen Bloodslayer’s Hexweave](https://www.wowhead.com/item-set=2064) | 9 |

### Priest

| Level | Set and Wowhead source | Visible pieces |
|---:|---|---:|
| 1 | [Brown Linen](https://www.wowhead.com/item=2568) | 5 |
| 10 | [Vestments of the Devout](https://www.wowhead.com/item-set=182) | 8 |
| 20 | [Vestments of Transcendence](https://www.wowhead.com/item-set=211) | 8 |
| 30 | [Incarnate Raiment](https://www.wowhead.com/item-set=663) | 8 |
| 40 | [Heroes’ Garb of Faith](https://www.wowhead.com/item=39514) | 8 |
| 50 | [Vestments of the Purifier](https://www.wowhead.com/item-set=1288) | 9 |
| 60 | [Draconic Hierophant’s Finery](https://www.wowhead.com/item-set=1534) | 9 |
| 70 | [Eulogy to a Dying Star](https://www.wowhead.com/guide/raids/manaforge-omega/tier-set-overview#priest) | 9 |
| 80 | [Cosmic Penitent’s Raiment](https://www.wowhead.com/item-set=2063) | 9 |

### Death Knight

| Level | Set and Wowhead source | Visible pieces |
|---:|---|---:|
| 1 | [Rough Copper](https://www.wowhead.com/item=10421) | 5 |
| 10 | [Acherus Knight’s Battleplate](https://www.wowhead.com/transmog-set=1262/acherus-knights-battleplate) | 9 |
| 20 | [Heroes’ Scourgeborne Battlegear](https://www.wowhead.com/item=39617) | 5 |
| 30 | [Valorous Darkruned Battlegear](https://www.wowhead.com/item=45335) | 5 |
| 40 | [Scourgelord’s Battlegear](https://www.wowhead.com/item=50094) | 8 |
| 50 | [Dreadwyrm Battleplate](https://www.wowhead.com/item-set=1281) | 9 |
| 60 | [Haunted Frostbrood Remains](https://www.wowhead.com/item-set=1526) | 9 |
| 70 | [Hollow Sentinel’s Wake](https://www.wowhead.com/guide/raids/manaforge-omega/tier-set-overview#death-knight) | 9 |
| 80 | [Baleful Grave-Knight’s Crucible](https://www.wowhead.com/item-set=2055) | 9 |

### Shaman

| Level | Set and Wowhead source | Visible pieces |
|---:|---|---:|
| 1 | [Rusted Chain](https://www.wowhead.com/item=2386) | 5 |
| 10 | [The Elements](https://www.wowhead.com/item-set=187) | 8 |
| 20 | [The Ten Storms](https://www.wowhead.com/item-set=216) | 8 |
| 30 | [Cyclone Regalia](https://www.wowhead.com/item-set=632) | 8 |
| 40 | [Heroes’ Earthshatter Regalia](https://www.wowhead.com/item=39592) | 8 |
| 50 | [Regalia of Shackled Elements](https://www.wowhead.com/item-set=1290) | 9 |
| 60 | [Elements of Infused Earth](https://www.wowhead.com/item-set=1536) | 9 |
| 70 | [Howls of Channeled Fury](https://www.wowhead.com/guide/raids/manaforge-omega/tier-set-overview#shaman) | 9 |
| 80 | [Ophidian Oracle’s Prophecy](https://www.wowhead.com/item-set=2065) | 9 |

### Mage

| Level | Set and Wowhead source | Visible pieces |
|---:|---|---:|
| 1 | [Brown Linen](https://www.wowhead.com/item=2568) | 5 |
| 10 | [Magister’s Regalia](https://www.wowhead.com/item-set=181) | 8 |
| 20 | [Netherwind Regalia](https://www.wowhead.com/item-set=210) | 8 |
| 30 | [Aldor Regalia](https://www.wowhead.com/item-set=648) | 8 |
| 40 | [Heroes’ Frostfire Garb](https://www.wowhead.com/item=39491) | 8 |
| 50 | [Regalia of Everburning Knowledge](https://www.wowhead.com/item-set=1285) | 9 |
| 60 | [Bindings of the Crystal Scholar](https://www.wowhead.com/item-set=1531) | 9 |
| 70 | [Augur’s Ephemeral Plumage](https://www.wowhead.com/guide/raids/manaforge-omega/tier-set-overview#mage) | 9 |
| 80 | [Primal Leywarden’s Attire](https://www.wowhead.com/item-set=2060) | 9 |

### Warlock

| Level | Set and Wowhead source | Visible pieces |
|---:|---|---:|
| 1 | [Brown Linen](https://www.wowhead.com/item=2568) | 5 |
| 10 | [Dreadmist Raiment](https://www.wowhead.com/item-set=183) | 8 |
| 20 | [Nemesis Raiment](https://www.wowhead.com/item-set=212) | 8 |
| 30 | [Voidheart Raiment](https://www.wowhead.com/item-set=645) | 8 |
| 40 | [Heroes’ Plagueheart Garb](https://www.wowhead.com/item=39496) | 5 |
| 50 | [Legacy of Az’Aqir](https://www.wowhead.com/item-set=1291) | 9 |
| 60 | [Scalesworn Cultist’s Habit](https://www.wowhead.com/item-set=1537) | 9 |
| 70 | [Inquisitor’s Feast of Madness](https://www.wowhead.com/guide/raids/manaforge-omega/tier-set-overview#warlock) | 9 |
| 80 | [Damned Necrolyte’s Shattered Restraints](https://www.wowhead.com/item-set=2066) | 9 |

### Monk

| Level | Set and Wowhead source | Visible pieces |
|---:|---|---:|
| 1 | [Embossed Leather](https://www.wowhead.com/item=2300) | 4 |
| 10 | [Embrace of the Viper](https://www.wowhead.com/item-set=162) | 5 |
| 20 | [Nimbletoe Armor](https://www.wowhead.com/transmog-set=1511/nimbletoe-armor) | 8 |
| 30 | [Armor of the Red Crane](https://www.wowhead.com/item-set=1132) | 8 |
| 40 | [Fire-Charm Vestments](https://www.wowhead.com/item-set=1160) | 8 |
| 50 | [Vestments of Enveloped Dissonance](https://www.wowhead.com/item-set=1286) | 9 |
| 60 | [Wrappings of the Waking Fist](https://www.wowhead.com/item-set=1532) | 9 |
| 70 | [Crash of Fallen Storms](https://www.wowhead.com/guide/raids/manaforge-omega/tier-set-overview#monk) | 9 |
| 80 | [Guile of the Monkey King](https://www.wowhead.com/item-set=2061) | 9 |

### Druid

| Level | Set and Wowhead source | Visible pieces |
|---:|---|---:|
| 1 | [Embossed Leather](https://www.wowhead.com/item=2300) | 4 |
| 10 | [Wildheart Raiment](https://www.wowhead.com/item-set=185) | 8 |
| 20 | [Stormrage Raiment](https://www.wowhead.com/item-set=214) | 8 |
| 30 | [Malorne Regalia](https://www.wowhead.com/item-set=639) | 8 |
| 40 | [Heroes’ Dreamwalker Garb](https://www.wowhead.com/item=39544) | 8 |
| 50 | [Garb of the Astral Warden](https://www.wowhead.com/item-set=1283) | 9 |
| 60 | [Lost Landcaller’s Vesture](https://www.wowhead.com/item-set=1528) | 9 |
| 70 | [Ornaments of the Mother Eagle](https://www.wowhead.com/guide/raids/manaforge-omega/tier-set-overview#druid) | 9 |
| 80 | [Bark of the Enigmatic Dreamwatcher](https://www.wowhead.com/item-set=2057) | 9 |

### Demon Hunter

| Level | Set and Wowhead source | Visible pieces |
|---:|---|---:|
| 1 | [Embossed Leather](https://www.wowhead.com/item=2300) | 4 |
| 10 | [Illidari armor](https://www.wowhead.com/item=112454) | 7 |
| 20 | [Battlegear of the Shattered Abyss](https://www.wowhead.com/item-set=1270) | 8 |
| 30 | [Vestment of Second Sight](https://www.wowhead.com/item-set=1282) | 9 |
| 40 | [Demonbane Armor](https://www.wowhead.com/item-set=1302) | 8 |
| 50 | [Felreaper Vestments](https://www.wowhead.com/item-set=1329) | 9 |
| 60 | [Skybound Avenger’s Flightwear](https://www.wowhead.com/item-set=1527) | 9 |
| 70 | [Charhound’s Vicious Hunt](https://www.wowhead.com/guide/raids/manaforge-omega/tier-set-overview#demon-hunter) | 9 |
| 80 | [Abyssal Doomhound’s Pursuit](https://www.wowhead.com/item-set=2056) | 9 |

### Evoker

| Level | Set and Wowhead source | Visible pieces |
|---:|---|---:|
| 1 | [Rusted Chain](https://www.wowhead.com/item=2386) | 5 |
| 10 | [Chain of the Scarlet Crusade](https://www.wowhead.com/item-set=163) | 6 |
| 20 | [Desolation Battlegear](https://www.wowhead.com/transmog-set=909/desolation-battlegear) | 5 |
| 30 | [Tidefury Raiment](https://www.wowhead.com/item-set=630) | 8 |
| 40 | [Frostsworn Bone Mail](https://www.wowhead.com/transmog-set=967/frostsworn-bone-mail) | 8 |
| 50 | [Legion Dungeon Mail](https://www.wowhead.com/transmog-set=2303/legion-dungeon-mail) | 7 |
| 60 | [Scales of the Awakened](https://www.wowhead.com/item-set=1530) | 9 |
| 70 | [Spellweaver’s Immaculate Design](https://www.wowhead.com/guide/raids/manaforge-omega/tier-set-overview#evoker) | 9 |
| 80 | [Echo of Calamity](https://www.wowhead.com/item-set=2058) | 9 |

## Weapon sources

Weapons use a full main-hand, off-hand and ranged selection at each of the nine milestones for all 40 specs. Beast Mastery uses bows. Marksmanship uses guns and crossbows. Survival uses a polearm. Fury starts with one-handed weapons and gains a two-handed pair at 20. Frost uses two-handed weapons at 1 and 20 and dual-wields at the other milestones. Both shield paladins use a one-handed weapon and shield. Demon hunters use paired warglaives, with the Legion artifact modifiers included where applicable.

Each entry below links to its Wowhead item page. A parenthesized number is the nonzero appearance modifier in the SQL.

| Weapon selection | 1 | 10 | 20 | 30 | 40 | 50 | 60 | 70 | 80 |
|---|---|---|---|---|---|---|---|---|---|
| Sword | [851](https://www.wowhead.com/item=851) | [5191](https://www.wowhead.com/item=5191) | [17075](https://www.wowhead.com/item=17075) | [28425](https://www.wowhead.com/item=28425) | [40491](https://www.wowhead.com/item=40491) | [128867](https://www.wowhead.com/item=128867) (9) | [195505](https://www.wowhead.com/item=195505) | [237735](https://www.wowhead.com/item=237735) | [268202](https://www.wowhead.com/item=268202) |
| Offhand sword | [851](https://www.wowhead.com/item=851) | [5191](https://www.wowhead.com/item=5191) | [13035](https://www.wowhead.com/item=13035) | [28189](https://www.wowhead.com/item=28189) | [40491](https://www.wowhead.com/item=40491) | [134552](https://www.wowhead.com/item=134552) (9) | [195505](https://www.wowhead.com/item=195505) | [237735](https://www.wowhead.com/item=237735) | [268211](https://www.wowhead.com/item=268211) |
| Axe | [37](https://www.wowhead.com/item=37) | [2073](https://www.wowhead.com/item=2073) | [13014](https://www.wowhead.com/item=13014) | [28767](https://www.wowhead.com/item=28767) | [40402](https://www.wowhead.com/item=40402) | [133179](https://www.wowhead.com/item=133179) | [190512](https://www.wowhead.com/item=190512) | [237734](https://www.wowhead.com/item=237734) | [268208](https://www.wowhead.com/item=268208) |
| Offhand axe | [37](https://www.wowhead.com/item=37) | [2073](https://www.wowhead.com/item=2073) | [13014](https://www.wowhead.com/item=13014) | [28767](https://www.wowhead.com/item=28767) | [40402](https://www.wowhead.com/item=40402) | [133179](https://www.wowhead.com/item=133179) | [190518](https://www.wowhead.com/item=190518) | [237734](https://www.wowhead.com/item=237734) | [268208](https://www.wowhead.com/item=268208) |
| Mace | [36](https://www.wowhead.com/item=36) | [4569](https://www.wowhead.com/item=4569) | [17105](https://www.wowhead.com/item=17105) | [28771](https://www.wowhead.com/item=28771) | [40488](https://www.wowhead.com/item=40488) | [128911](https://www.wowhead.com/item=128911) (9) | [195481](https://www.wowhead.com/item=195481) | [237736](https://www.wowhead.com/item=237736) | [268206](https://www.wowhead.com/item=268206) |
| Shield | [2362](https://www.wowhead.com/item=2362) | [5443](https://www.wowhead.com/item=5443) | [17066](https://www.wowhead.com/item=17066) | [28606](https://www.wowhead.com/item=28606) | [40400](https://www.wowhead.com/item=40400) | [128289](https://www.wowhead.com/item=128289) (9) | [195475](https://www.wowhead.com/item=195475) | [237723](https://www.wowhead.com/item=237723) | [268262](https://www.wowhead.com/item=268262) |
| Heavy shield | [2362](https://www.wowhead.com/item=2362) | [6320](https://www.wowhead.com/item=6320) | [19349](https://www.wowhead.com/item=19349) | [32375](https://www.wowhead.com/item=32375) | [40475](https://www.wowhead.com/item=40475) | [128289](https://www.wowhead.com/item=128289) (9) | [195520](https://www.wowhead.com/item=195520) | [237741](https://www.wowhead.com/item=237741) | [268196](https://www.wowhead.com/item=268196) |
| Greatsword | [2489](https://www.wowhead.com/item=2489) | [5182](https://www.wowhead.com/item=5182) | [2801](https://www.wowhead.com/item=2801) | [28429](https://www.wowhead.com/item=28429) | [40343](https://www.wowhead.com/item=40343) | [128910](https://www.wowhead.com/item=128910) (9) | [195528](https://www.wowhead.com/item=195528) | [237737](https://www.wowhead.com/item=237737) | [268214](https://www.wowhead.com/item=268214) |
| Runeblade | [1194](https://www.wowhead.com/item=1194) | [3197](https://www.wowhead.com/item=3197) | [19334](https://www.wowhead.com/item=19334) | [29356](https://www.wowhead.com/item=29356) | [40384](https://www.wowhead.com/item=40384) | [128910](https://www.wowhead.com/item=128910) (9) | [195528](https://www.wowhead.com/item=195528) | [237737](https://www.wowhead.com/item=237737) | [268214](https://www.wowhead.com/item=268214) |
| Great axe | [2491](https://www.wowhead.com/item=2491) | [6206](https://www.wowhead.com/item=6206) | [18831](https://www.wowhead.com/item=18831) | [28773](https://www.wowhead.com/item=28773) | [40384](https://www.wowhead.com/item=40384) | [128402](https://www.wowhead.com/item=128402) (9) | [195528](https://www.wowhead.com/item=195528) | [237737](https://www.wowhead.com/item=237737) | [268213](https://www.wowhead.com/item=268213) |
| Great mace | [2493](https://www.wowhead.com/item=2493) | [7230](https://www.wowhead.com/item=7230) | [18803](https://www.wowhead.com/item=18803) | [28800](https://www.wowhead.com/item=28800) | [40406](https://www.wowhead.com/item=40406) | [128823](https://www.wowhead.com/item=128823) (9) | [195518](https://www.wowhead.com/item=195518) | [237725](https://www.wowhead.com/item=237725) | [268198](https://www.wowhead.com/item=268198) |
| Polearm | [1485](https://www.wowhead.com/item=1485) | [5200](https://www.wowhead.com/item=5200) | [19106](https://www.wowhead.com/item=19106) | [24044](https://www.wowhead.com/item=24044) | [40388](https://www.wowhead.com/item=40388) | [128808](https://www.wowhead.com/item=128808) (9) | [195483](https://www.wowhead.com/item=195483) | [237739](https://www.wowhead.com/item=237739) | [268215](https://www.wowhead.com/item=268215) |
| Battle staff | [35](https://www.wowhead.com/item=35) | [1484](https://www.wowhead.com/item=1484) | [943](https://www.wowhead.com/item=943) | [28658](https://www.wowhead.com/item=28658) | [40388](https://www.wowhead.com/item=40388) | [128938](https://www.wowhead.com/item=128938) (9) | [195504](https://www.wowhead.com/item=195504) | [237739](https://www.wowhead.com/item=237739) | [268215](https://www.wowhead.com/item=268215) |
| Staff | [35](https://www.wowhead.com/item=35) | [1300](https://www.wowhead.com/item=1300) | [873](https://www.wowhead.com/item=873) | [28633](https://www.wowhead.com/item=28633) | [40348](https://www.wowhead.com/item=40348) | [128862](https://www.wowhead.com/item=128862) (9) | [195497](https://www.wowhead.com/item=195497) | [237730](https://www.wowhead.com/item=237730) | [268205](https://www.wowhead.com/item=268205) |
| Healing staff | [35](https://www.wowhead.com/item=35) | [5201](https://www.wowhead.com/item=5201) | [19355](https://www.wowhead.com/item=19355) | [28782](https://www.wowhead.com/item=28782) | [40348](https://www.wowhead.com/item=40348) | [128825](https://www.wowhead.com/item=128825) (9) | [195497](https://www.wowhead.com/item=195497) | [237726](https://www.wowhead.com/item=237726) | [268205](https://www.wowhead.com/item=268205) |
| Evoker staff | [35](https://www.wowhead.com/item=35) | [1484](https://www.wowhead.com/item=1484) | [873](https://www.wowhead.com/item=873) | [34182](https://www.wowhead.com/item=34182) | [40455](https://www.wowhead.com/item=40455) | [128858](https://www.wowhead.com/item=128858) (9) | [195519](https://www.wowhead.com/item=195519) | [237730](https://www.wowhead.com/item=237730) | [268205](https://www.wowhead.com/item=268205) |
| Dagger | [2092](https://www.wowhead.com/item=2092) | [2169](https://www.wowhead.com/item=2169) | [18816](https://www.wowhead.com/item=18816) | [28768](https://www.wowhead.com/item=28768) | [40386](https://www.wowhead.com/item=40386) | [133213](https://www.wowhead.com/item=133213) | [195503](https://www.wowhead.com/item=195503) | [237729](https://www.wowhead.com/item=237729) | [268203](https://www.wowhead.com/item=268203) |
| Offhand dagger | [2092](https://www.wowhead.com/item=2092) | [2089](https://www.wowhead.com/item=2089) | [19346](https://www.wowhead.com/item=19346) | [28768](https://www.wowhead.com/item=28768) | [40386](https://www.wowhead.com/item=40386) | [133213](https://www.wowhead.com/item=133213) | [195521](https://www.wowhead.com/item=195521) | [237728](https://www.wowhead.com/item=237728) | [268204](https://www.wowhead.com/item=268204) |
| Caster dagger | [2092](https://www.wowhead.com/item=2092) | [2140](https://www.wowhead.com/item=2140) | [18878](https://www.wowhead.com/item=18878) | [28770](https://www.wowhead.com/item=28770) | [39714](https://www.wowhead.com/item=39714) | [133467](https://www.wowhead.com/item=133467) | [195529](https://www.wowhead.com/item=195529) | [237728](https://www.wowhead.com/item=237728) | [268203](https://www.wowhead.com/item=268203) |
| Focus | [15912](https://www.wowhead.com/item=15912) | [15925](https://www.wowhead.com/item=15925) | [16887](https://www.wowhead.com/item=16887) | [29272](https://www.wowhead.com/item=29272) | [45617](https://www.wowhead.com/item=45617) | [133200](https://www.wowhead.com/item=133200) | [195484](https://www.wowhead.com/item=195484) | [237724](https://www.wowhead.com/item=237724) | [268263](https://www.wowhead.com/item=268263) |
| Wand or staff | [11287](https://www.wowhead.com/item=11287) | [5198](https://www.wowhead.com/item=5198) | [19108](https://www.wowhead.com/item=19108) | [28673](https://www.wowhead.com/item=28673) | [39473](https://www.wowhead.com/item=39473) | [119404](https://www.wowhead.com/item=119404) | [195497](https://www.wowhead.com/item=195497) | [237726](https://www.wowhead.com/item=237726) | [268205](https://www.wowhead.com/item=268205) |
| Bow | [2504](https://www.wowhead.com/item=2504) | [3021](https://www.wowhead.com/item=3021) | [18713](https://www.wowhead.com/item=18713) | [28772](https://www.wowhead.com/item=28772) | [40265](https://www.wowhead.com/item=40265) | [128826](https://www.wowhead.com/item=128826) (9) | [195527](https://www.wowhead.com/item=195527) | [237732](https://www.wowhead.com/item=237732) | [268207](https://www.wowhead.com/item=268207) |
| Gun or crossbow | [2508](https://www.wowhead.com/item=2508) | [3040](https://www.wowhead.com/item=3040) | [18282](https://www.wowhead.com/item=18282) | [28581](https://www.wowhead.com/item=28581) | [40385](https://www.wowhead.com/item=40385) | [128861](https://www.wowhead.com/item=128861) (9) | [195490](https://www.wowhead.com/item=195490) | [237733](https://www.wowhead.com/item=237733) | [268200](https://www.wowhead.com/item=268200) |
| Fist weapon | [2942](https://www.wowhead.com/item=2942) | [7683](https://www.wowhead.com/item=7683) | [18844](https://www.wowhead.com/item=18844) | [28584](https://www.wowhead.com/item=28584) | [39763](https://www.wowhead.com/item=39763) | [128940](https://www.wowhead.com/item=128940) (9) | [195512](https://www.wowhead.com/item=195512) | [237738](https://www.wowhead.com/item=237738) | [270930](https://www.wowhead.com/item=270930) |
| Offhand fist | [2942](https://www.wowhead.com/item=2942) | [7683](https://www.wowhead.com/item=7683) | [18844](https://www.wowhead.com/item=18844) | [28584](https://www.wowhead.com/item=28584) | [39763](https://www.wowhead.com/item=39763) | [133948](https://www.wowhead.com/item=133948) (9) | [195512](https://www.wowhead.com/item=195512) | [237738](https://www.wowhead.com/item=237738) | [270930](https://www.wowhead.com/item=270930) |
| Havoc glaive | [112458](https://www.wowhead.com/item=112458) | [133967](https://www.wowhead.com/item=133967) (21) | [128956](https://www.wowhead.com/item=128956) | [127829](https://www.wowhead.com/item=127829) (9) | [127829](https://www.wowhead.com/item=127829) (13) | [127829](https://www.wowhead.com/item=127829) (17) | [195491](https://www.wowhead.com/item=195491) | [237727](https://www.wowhead.com/item=237727) | [268201](https://www.wowhead.com/item=268201) |
| Havoc offhand | [112458](https://www.wowhead.com/item=112458) | [133967](https://www.wowhead.com/item=133967) (21) | [132243](https://www.wowhead.com/item=132243) | [127830](https://www.wowhead.com/item=127830) (9) | [127830](https://www.wowhead.com/item=127830) (13) | [127830](https://www.wowhead.com/item=127830) (17) | [195491](https://www.wowhead.com/item=195491) | [237727](https://www.wowhead.com/item=237727) | [268201](https://www.wowhead.com/item=268201) |
| Vengeance glaive | [112458](https://www.wowhead.com/item=112458) | [133963](https://www.wowhead.com/item=133963) (21) | [128956](https://www.wowhead.com/item=128956) | [128832](https://www.wowhead.com/item=128832) (9) | [128832](https://www.wowhead.com/item=128832) (13) | [128832](https://www.wowhead.com/item=128832) (17) | [195491](https://www.wowhead.com/item=195491) | [237727](https://www.wowhead.com/item=237727) | [268201](https://www.wowhead.com/item=268201) |
| Vengeance offhand | [112458](https://www.wowhead.com/item=112458) | [133963](https://www.wowhead.com/item=133963) (21) | [132243](https://www.wowhead.com/item=132243) | [128831](https://www.wowhead.com/item=128831) (9) | [128831](https://www.wowhead.com/item=128831) (13) | [128831](https://www.wowhead.com/item=128831) (17) | [195491](https://www.wowhead.com/item=195491) | [237727](https://www.wowhead.com/item=237727) | [268201](https://www.wowhead.com/item=268201) |
| Devourer glaive | [112458](https://www.wowhead.com/item=112458) | [133966](https://www.wowhead.com/item=133966) (21) | [128956](https://www.wowhead.com/item=128956) | [131718](https://www.wowhead.com/item=131718) | [127829](https://www.wowhead.com/item=127829) (21) | [127829](https://www.wowhead.com/item=127829) (25) | [195491](https://www.wowhead.com/item=195491) | [237727](https://www.wowhead.com/item=237727) | [268201](https://www.wowhead.com/item=268201) |
| Devourer offhand | [112458](https://www.wowhead.com/item=112458) | [133966](https://www.wowhead.com/item=133966) (21) | [132243](https://www.wowhead.com/item=132243) | [140560](https://www.wowhead.com/item=140560) | [127830](https://www.wowhead.com/item=127830) (21) | [127830](https://www.wowhead.com/item=127830) (25) | [195491](https://www.wowhead.com/item=195491) | [237727](https://www.wowhead.com/item=237727) | [268201](https://www.wowhead.com/item=268201) |

At 50, Retribution uses Ashbringer, Unholy uses Apocalypse, Frost uses the Blades of the Fallen Prince and Outlaw uses the Dreadblades. [Legion artifact appearances](https://www.wowhead.com/guide/legion-artifact-weapons)

Modern raid weapon sources include the [Vault of the Incarnates loot table](https://www.wowhead.com/guide/raids/vault-of-the-incarnates/loot), the [Manaforge Omega loot table](https://www.wowhead.com/guide/raids/manaforge-omega/rewards-loot-item-levels-mounts) and [The Venomous Abyss loot table](https://www.wowhead.com/guide/midnight/raids/the-venomous-abyss-rewards-gear-loot).

## Verification

The local 12.1.5.70961 extraction resolved all 1,088 distinct nonzero item and modifier pairs through `Item`, `ItemModifiedAppearance`, `ItemAppearance` and `ItemDisplayInfo`. The local hotfix rows retained compatible item types and display IDs. All 40 spec IDs belong to the classes used in the seed.

MySQL 8.4 ran the complete companion migration chain in an isolated schema and resolved all 40 creature templates. Two runs of the outfit migration produced the same checksum and 2,367 rows. A separate rerun preserved edited and additional rows. The live development world had eight Stage 1 templates, so it needs Stage 2–5 for the full roster.

MSVC syntax checks covered the NorthgateAssist module and the packet handler. In-client rendering remains to be verified with the rebuilt server.
