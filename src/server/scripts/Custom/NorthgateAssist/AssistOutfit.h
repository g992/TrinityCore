#ifndef NORTHGATE_ASSIST_OUTFIT_H
#define NORTHGATE_ASSIST_OUTFIT_H

#include "Define.h"
#include <array>
#include <optional>

namespace NorthgateAssist
{
    struct AssistSpecProfile;

    struct AssistWeaponAppearance
    {
        uint32 itemId = 0;
        uint16 appearanceModId = 0;
    };

    struct AssistOutfit
    {
        // Client component order used by MirrorImageComponentedData.
        std::array<int32, 11> armor{};
        std::array<std::optional<AssistWeaponAppearance>, 3> weapons{};
        bool hasArmor = false;
    };

    void LoadAssistOutfits();
    AssistOutfit GetAssistOutfit(AssistSpecProfile const& profile, uint8 level);
}

#endif
