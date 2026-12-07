#include "AssistOutfit.h"
#include "AssistBotAI.h"
#include "AssistPairing.h"
#include "Creature.h"
#include "AssistTypes.h"
#include "DatabaseEnv.h"
#include "DB2Stores.h"
#include "ItemTemplate.h"
#include "Log.h"
#include "Player.h"
#include "SpellPackets.h"
#include <algorithm>
#include <atomic>
#include <memory>
#include <unordered_map>

namespace NorthgateAssist
{
    namespace
    {
        struct ArmorSlot
        {
            EquipmentSlots equipment;
            InventoryType inventory;
        };

        constexpr std::array<ArmorSlot, 11> ArmorSlots = {{
            { EQUIPMENT_SLOT_HEAD, INVTYPE_HEAD },
            { EQUIPMENT_SLOT_SHOULDERS, INVTYPE_SHOULDERS },
            { EQUIPMENT_SLOT_BODY, INVTYPE_BODY },
            { EQUIPMENT_SLOT_CHEST, INVTYPE_CHEST },
            { EQUIPMENT_SLOT_WAIST, INVTYPE_WAIST },
            { EQUIPMENT_SLOT_LEGS, INVTYPE_LEGS },
            { EQUIPMENT_SLOT_FEET, INVTYPE_FEET },
            { EQUIPMENT_SLOT_WRISTS, INVTYPE_WRISTS },
            { EQUIPMENT_SLOT_HANDS, INVTYPE_HANDS },
            { EQUIPMENT_SLOT_TABARD, INVTYPE_TABARD },
            { EQUIPMENT_SLOT_BACK, INVTYPE_CLOAK }
        }};

        constexpr std::array<uint8, MAX_CLASSES> ArmorSubclass = {
            0, ITEM_SUBCLASS_ARMOR_PLATE, ITEM_SUBCLASS_ARMOR_PLATE, ITEM_SUBCLASS_ARMOR_MAIL,
            ITEM_SUBCLASS_ARMOR_LEATHER, ITEM_SUBCLASS_ARMOR_CLOTH, ITEM_SUBCLASS_ARMOR_PLATE,
            ITEM_SUBCLASS_ARMOR_MAIL, ITEM_SUBCLASS_ARMOR_CLOTH, ITEM_SUBCLASS_ARMOR_CLOTH,
            ITEM_SUBCLASS_ARMOR_LEATHER, ITEM_SUBCLASS_ARMOR_LEATHER, ITEM_SUBCLASS_ARMOR_LEATHER,
            ITEM_SUBCLASS_ARMOR_MAIL
        };

        struct OutfitRow
        {
            uint32 specId;
            uint8 minLevel;
            uint8 index;
            bool weapon;
            AssistWeaponAppearance item;
            int32 displayId;
        };

        using OutfitCatalog = std::array<std::vector<OutfitRow>, MAX_CLASSES>;
        std::atomic<std::shared_ptr<OutfitCatalog const>> Catalog;

        uint64 AppearanceKey(uint32 itemId, uint16 modifier)
        {
            return (uint64(itemId) << 16) | modifier;
        }

        struct OutfitBody
        {
            uint8 race;
            uint8 gender;
            ChrModelEntry const* model;
        };

        OutfitBody GetOutfitBody(uint32 displayId, uint8 classId)
        {
            CreatureDisplayInfoEntry const* display = sCreatureDisplayInfoStore.LookupEntry(displayId);
            CreatureDisplayInfoExtraEntry const* extra = display ? sCreatureDisplayInfoExtraStore.LookupEntry(display->ExtendedDisplayInfoID) : nullptr;
            if (extra && extra->DisplayRaceID > 0)
                if (ChrModelEntry const* model = sDB2Manager.GetChrModel(extra->DisplayRaceID, extra->DisplaySexID))
                    return { uint8(extra->DisplayRaceID), uint8(extra->DisplaySexID), model };

            uint8 race = RACE_HUMAN;
            if (classId == CLASS_DRUID)
                race = RACE_NIGHTELF;
            else if (classId == CLASS_DEMON_HUNTER)
                race = RACE_BLOODELF;
            uint8 gender = display && display->Gender == GENDER_FEMALE ? GENDER_FEMALE : GENDER_MALE;
            return { race, gender, sDB2Manager.GetChrModel(race, gender) };
        }

        bool IsAssistRangedWeapon(ItemEntry const* item)
        {
            return item && item->ClassID == ITEM_CLASS_WEAPON &&
                (item->SubclassID == ITEM_SUBCLASS_WEAPON_BOW || item->SubclassID == ITEM_SUBCLASS_WEAPON_GUN ||
                 item->SubclassID == ITEM_SUBCLASS_WEAPON_CROSSBOW);
        }

        bool FitsWeaponSlot(ItemEntry const& item, uint8 slot, uint8 classId)
        {
            if (slot == EQUIPMENT_SLOT_RANGED)
                return classId == CLASS_HUNTER && IsAssistRangedWeapon(&item);
            if (slot == EQUIPMENT_SLOT_OFFHAND)
                return item.InventoryType == INVTYPE_SHIELD || item.InventoryType == INVTYPE_HOLDABLE ||
                    item.InventoryType == INVTYPE_WEAPON || item.InventoryType == INVTYPE_WEAPONOFFHAND ||
                    (classId == CLASS_WARRIOR && item.InventoryType == INVTYPE_2HWEAPON);

            return item.ClassID == ITEM_CLASS_WEAPON &&
                (item.InventoryType == INVTYPE_WEAPON || item.InventoryType == INVTYPE_WEAPONMAINHAND ||
                 item.InventoryType == INVTYPE_2HWEAPON || item.SubclassID == ITEM_SUBCLASS_WEAPON_WAND);
        }
    }

    void LoadAssistOutfits()
    {
        auto catalog = std::make_shared<OutfitCatalog>();
        QueryResult result = WorldDatabase.Query(
            "SELECT `Class`, `Spec`, `MinLevel`, `Slot`, `ItemID`, `AppearanceModID` "
            "FROM `northgate_assist_outfit` ORDER BY `MinLevel`, `Spec`");
        uint32 count = 0;
        if (result)
        {
            // Index exact pairs from the effective store, including server hotfixes.
            std::unordered_map<uint64, int32> appearanceIds;
            appearanceIds.reserve(sItemModifiedAppearanceStore.GetNumRows());
            for (ItemModifiedAppearanceEntry const* modified : sItemModifiedAppearanceStore)
                if (modified->ItemAppearanceModifierID >= 0 && modified->ItemAppearanceModifierID <= UINT16_MAX)
                    appearanceIds.insert_or_assign(AppearanceKey(modified->ItemID, uint16(modified->ItemAppearanceModifierID)), modified->ItemAppearanceID);

            do
            {
                Field* fields = result->Fetch();
                uint8 classId = fields[0].GetUInt8();
                uint32 specId = fields[1].GetUInt32();
                uint8 minLevel = fields[2].GetUInt8();
                uint8 slot = fields[3].GetUInt8();
                uint32 itemId = fields[4].GetUInt32();
                uint16 modId = fields[5].GetUInt16();
                bool weapon = slot >= EQUIPMENT_SLOT_MAINHAND && slot <= EQUIPMENT_SLOT_RANGED;
                auto armor = std::ranges::find(ArmorSlots, EquipmentSlots(slot), &ArmorSlot::equipment);
                ChrSpecializationEntry const* spec = specId ? sChrSpecializationStore.LookupEntry(specId) : nullptr;

                auto logInvalid = [&](char const* reason)
                {
                    TC_LOG_ERROR("sql.sql", "northgate_assist_outfit: skipped class {} spec {} level {} slot {} item {} modifier {} ({})",
                        classId, specId, minLevel, slot, itemId, modId, reason);
                };
                if (classId >= ArmorSubclass.size() || !ArmorSubclass[classId] || !minLevel || (!weapon && armor == ArmorSlots.end()) ||
                    (specId && (!spec || spec->ClassID != classId)) || (!itemId && modId))
                {
                    logInvalid("invalid class, spec, level, slot or empty item");
                    continue;
                }

                int32 displayId = 0;
                if (itemId)
                {
                    ItemEntry const* item = sItemStore.LookupEntry(itemId);
                    auto modified = appearanceIds.find(AppearanceKey(itemId, modId));
                    ItemAppearanceEntry const* appearance = modified != appearanceIds.end()
                        ? sItemAppearanceStore.LookupEntry(modified->second) : nullptr;
                    if (!item || !appearance || appearance->ItemDisplayInfoID <= 0)
                    {
                        logInvalid("missing Item, exact ItemModifiedAppearance or ItemAppearance display");
                        continue;
                    }

                    bool fits = weapon ? FitsWeaponSlot(*item, slot, classId) :
                        item->ClassID == ITEM_CLASS_ARMOR &&
                        (item->InventoryType == armor->inventory ||
                         (slot == EQUIPMENT_SLOT_CHEST && item->InventoryType == INVTYPE_ROBE)) &&
                        (slot == EQUIPMENT_SLOT_BACK || slot == EQUIPMENT_SLOT_TABARD || slot == EQUIPMENT_SLOT_BODY ||
                         item->SubclassID == ArmorSubclass[classId]);
                    if (!fits)
                    {
                        logInvalid("item does not fit the slot or class armor type");
                        continue;
                    }
                    displayId = appearance->ItemDisplayInfoID;
                }

                uint8 index = weapon ? slot - EQUIPMENT_SLOT_MAINHAND : uint8(armor - ArmorSlots.begin());
                (*catalog)[classId].push_back({ specId, minLevel, index, weapon, { itemId, modId }, displayId });
                ++count;
            } while (result->NextRow());
        }

        Catalog.store(std::move(catalog));
        TC_LOG_INFO("server.loading", ">> NorthgateAssist: loaded {} companion outfit rows", count);
    }

    AssistOutfit GetAssistOutfit(AssistSpecProfile const& profile, uint8 level)
    {
        AssistOutfit outfit;
        if (auto catalog = Catalog.load())
            for (OutfitRow const& row : (*catalog)[profile.unitClass])
            {
                if (row.minLevel > level)
                    break;
                if (row.specId && row.specId != uint32(profile.specialization))
                    continue;
                if (row.weapon)
                    outfit.weapons[row.index] = row.item;
                else
                {
                    outfit.hasArmor = true;
                    outfit.armor[row.index] = row.displayId;
                }
            }
        return outfit;
    }

    void AssistBotAI::ApplyLevelAppearance(uint8 level)
    {
        if (_appearanceLevel == level)
            return;
        _appearanceLevel = level;

        _outfit = GetAssistOutfit(GetProfile(), level);
        uint64 seed = me->GetGUID().GetCounter();
        std::optional<AssistAppearance> look = AssistPairing::Instance().PickAppearance(_spec, level, seed);
        uint32 displayId = look ? look->displayId : _templateDisplayId;
        if (_outfit.hasArmor && !IsEvoker(_spec))
        {
            // Borrow race and body type from the starter NPC, then use its character
            // model without a baked outfit as the base for the componented display.
            auto starterLook = AssistPairing::Instance().PickAppearance(_spec, 1, seed);
            _outfitBodyDisplayId = starterLook ? starterLook->displayId : _templateDisplayId;
            if (OutfitBody body = GetOutfitBody(_outfitBodyDisplayId, GetProfile().unitClass); body.model && body.model->DisplayID)
                displayId = body.model->DisplayID;
        }
        if (sCreatureDisplayInfoStore.LookupEntry(displayId) && me->GetNativeDisplayId() != displayId)
        {
            uint32 previousDisplay = me->GetDisplayId();
            bool wasVisage = IsEvoker(_spec) && _inVisage && previousDisplay != me->GetNativeDisplayId() && !me->GetTransformSpell();
            me->SetDisplayId(displayId, true);
            me->RestoreDisplayId();
            if (wasVisage)
                me->SetDisplayId(previousDisplay);
        }

        _outfitItems = _templateItems;
        if (look && (_spec == AssistSpec::DruidFeral || std::ranges::any_of(look->items, [](uint32 id) { return id != 0; })))
            for (size_t slot = 0; slot < _outfitItems.size(); ++slot)
                _outfitItems[slot] = { look->items[slot], 0 };
        for (size_t slot = 0; slot < _outfitItems.size(); ++slot)
            if (_outfit.weapons[slot])
                _outfitItems[slot] = *_outfit.weapons[slot];

        bool rangedHunter = _spec == AssistSpec::HunterBeastMastery || _spec == AssistSpec::HunterMarksmanship;
        if (rangedHunter)
        {
            AssistWeaponAppearance ranged = _outfitItems[2];
            if (!IsAssistRangedWeapon(sItemStore.LookupEntry(ranged.itemId)))
                ranged = IsAssistRangedWeapon(sItemStore.LookupEntry(_outfitItems[0].itemId)) ? _outfitItems[0] : AssistWeaponAppearance{ 2504, 0 };
            _outfitItems = { AssistWeaponAppearance{}, AssistWeaponAppearance{}, ranged };
        }
        else if (_spec == AssistSpec::HunterSurvival)
        {
            ItemEntry const* mainHand = sItemStore.LookupEntry(_outfitItems[0].itemId);
            if (!mainHand || (mainHand->SubclassID != ITEM_SUBCLASS_WEAPON_POLEARM && mainHand->SubclassID != ITEM_SUBCLASS_WEAPON_STAFF) ||
                mainHand->ClassID != ITEM_CLASS_WEAPON)
                _outfitItems[0] = { 1485, 0 };
            _outfitItems[1] = {};
            _outfitItems[2] = {};
        }
        else if (_spec == AssistSpec::WarriorProtection || _spec == AssistSpec::PaladinProtection || _spec == AssistSpec::PaladinHoly)
        {
            ItemEntry const* mainHand = sItemStore.LookupEntry(_outfitItems[0].itemId);
            if (!mainHand || mainHand->ClassID != ITEM_CLASS_WEAPON ||
                (mainHand->InventoryType != INVTYPE_WEAPON && mainHand->InventoryType != INVTYPE_WEAPONMAINHAND))
                _outfitItems[0] = { 12944, 0 };
            ItemEntry const* offHand = sItemStore.LookupEntry(_outfitItems[1].itemId);
            if (!offHand || offHand->InventoryType != INVTYPE_SHIELD)
                _outfitItems[1] = { 143, 0 };
        }

        me->SetSheath(rangedHunter ? SHEATH_STATE_RANGED : SHEATH_STATE_MELEE);
        RefreshOutfitVisuals(true);
    }

    bool AssistBotAI::BuildComponentedAppearance(WorldPackets::Spells::MirrorImageComponentedData& data) const
    {
        if (!_componentedDisplayId || me->GetDisplayId() != _componentedDisplayId ||
            me->GetTransformSpell() || me->HasAuraType(SPELL_AURA_CLONE_CASTER))
            return false;

        uint32 bodyDisplayId = IsEvoker(_spec) ? _componentedDisplayId : _outfitBodyDisplayId;
        OutfitBody body = GetOutfitBody(bodyDisplayId, GetProfile().unitClass);
        if (!body.model)
            return false;

        data.UnitGUID = me->GetGUID();
        data.ChrModelID = body.model->ID;
        data.DisplayScale = me->GetDisplayScale();
        data.RaceID = body.race;
        data.Gender = body.gender;
        data.ClassID = GetProfile().unitClass;
        data.ItemDisplayID.assign(_outfit.armor.begin(), _outfit.armor.end());
        if (auto const* options = sDB2Manager.GetCustomiztionOptions(body.race, body.gender))
            for (ChrCustomizationOptionEntry const* option : *options)
                if (auto const* choices = sDB2Manager.GetCustomiztionChoices(option->ID))
                {
                    // This NPC has no unlocks or player selections. Pick an unrestricted choice.
                    auto choice = std::ranges::find(*choices, 0, &ChrCustomizationChoiceEntry::ChrCustomizationReqID);
                    if (choice != choices->end())
                    {
                        auto& selected = data.Customizations.emplace_back();
                        selected.ChrCustomizationOptionID = option->ID;
                        selected.ChrCustomizationChoiceID = (*choice)->ID;
                    }
                }
        std::ranges::sort(data.Customizations, {}, &UF::ChrCustomizationChoice::ChrCustomizationOptionID);
        return true;
    }

    void AssistBotAI::RefreshOutfitVisuals(bool outfitChanged)
    {
        if (_ownerGuid.IsEmpty())
            return;

        uint32 displayId = me->GetDisplayId();
        bool nativeModel = displayId == me->GetNativeDisplayId();
        bool hidden = !nativeModel && (me->GetShapeshiftForm() != FORM_NONE ||
            (GetProfile().unitClass == CLASS_DEMON_HUNTER && _formSpell && me->HasAura(_formSpell)));
        if (outfitChanged || hidden != _formEquipmentHidden)
        {
            _formEquipmentHidden = hidden;
            for (uint32 slot = 0; slot < _outfitItems.size(); ++slot)
            {
                AssistWeaponAppearance item = hidden ? AssistWeaponAppearance{} : _outfitItems[slot];
                me->SetVirtualItem(slot, item.itemId, item.appearanceModId);
            }
        }

        // A genuine clone aura owns the mirror flag for as long as it is active.
        if (me->HasAuraType(SPELL_AURA_CLONE_CASTER))
        {
            _componentedDisplayId = 0;
            return;
        }
        uint32 componentedDisplay = _outfit.hasArmor && !me->GetTransformSpell() &&
            (IsEvoker(_spec) ? _inVisage && !nativeModel : nativeModel) ? displayId : 0;
        if (!outfitChanged && componentedDisplay == _componentedDisplayId &&
            me->HasUnitFlag2(UNIT_FLAG2_MIRROR_IMAGE) == bool(componentedDisplay))
            return;

        _componentedDisplayId = componentedDisplay;
        if (componentedDisplay && BroadcastComponentedAppearance(*me))
            me->SetUnitFlag2(UNIT_FLAG2_MIRROR_IMAGE);
        else
        {
            _componentedDisplayId = 0;
            me->RemoveUnitFlag2(UNIT_FLAG2_MIRROR_IMAGE);
        }
    }
}
