/*
 * NorthgateAssist - Open-world companion pairing (owner spec -> companion spec)
 *
 * Defaults live in world.northgate_assist_pairing (editable, reload with .assist reload).
 * A player's manual choice (.assist swap) and on/off state live in characters.northgate_assist_companion.
 */

#ifndef NORTHGATE_ASSIST_PAIRING_H
#define NORTHGATE_ASSIST_PAIRING_H

#include "AssistTypes.h"
#include "ObjectGuid.h"
#include <optional>
#include <unordered_map>

class Player;

namespace NorthgateAssist
{
    struct CompanionChoice
    {
        std::optional<AssistSpec> spec; // nullopt = automatic (pairing table)
        bool disabled = false;          // player dismissed the open-world companion
    };

    class AssistPairing
    {
    public:
        static AssistPairing& Instance();

        void LoadPairings();

        // Default companion for the player's current class/spec (spec row -> class row -> role fallback)
        AssistSpec ResolveDefault(Player const* player) const;

        // Manual choice if set, otherwise the default
        AssistSpec ResolveCompanion(Player const* player) const;

        void LoadPlayer(Player const* player);
        void ForgetPlayer(ObjectGuid guid);

        CompanionChoice GetChoice(ObjectGuid guid) const;
        void SetChoice(Player const* player, std::optional<AssistSpec> spec);
        void SetDisabled(Player const* player, bool disabled);

    private:
        AssistPairing() = default;
        void SavePlayer(ObjectGuid guid) const;

        static uint64 MakeKey(uint8 ownerClass, uint32 ownerSpecId) { return (uint64(ownerClass) << 32) | ownerSpecId; }

        std::unordered_map<uint64, AssistSpec> _pairings;
        std::unordered_map<ObjectGuid, CompanionChoice> _choices;
    };
}

#endif // NORTHGATE_ASSIST_PAIRING_H
