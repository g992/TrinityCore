#ifndef TRINITY_CREATURE_COMPONENTED_APPEARANCE_H
#define TRINITY_CREATURE_COMPONENTED_APPEARANCE_H

#include "Define.h"

class Creature;
namespace WorldPackets::Spells { class MirrorImageComponentedData; }

// Optional interface for creature AIs that supply a character model and armor
// through the same componented display packet used by player mirror images.
class TC_GAME_API CreatureComponentedAppearance
{
public:
    virtual ~CreatureComponentedAppearance();
    virtual bool BuildComponentedAppearance(WorldPackets::Spells::MirrorImageComponentedData& data) const = 0;

    bool BroadcastComponentedAppearance(Creature const& creature) const;
};

#endif
