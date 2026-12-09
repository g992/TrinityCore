#ifndef NORTHGATE_EXILES_REACH_LOCALE_H
#define NORTHGATE_EXILES_REACH_LOCALE_H

#include "Player.h"
#include "WorldSession.h"

// Picks the Russian string for ruRU clients, English otherwise.
inline char const* NgLoc(Player const* player, char const* en, char const* ru)
{
    return player && player->GetSession() && player->GetSession()->GetSessionDbLocaleIndex() == LOCALE_ruRU ? ru : en;
}

#endif
