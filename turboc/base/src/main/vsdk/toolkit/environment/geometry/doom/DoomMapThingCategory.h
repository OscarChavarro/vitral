#ifndef __DOOM_THING_CATEGORY__
#define __DOOM_THING_CATEGORY__

#include "vsdk/toolkit/common/VSDK.h"

/**
What a thing of a map of the Doom engine is for the one who looks at the map: where a player starts, where the
teleports take it, a monster, something the player picks up (a weapon, its ammunition, health, armor, a power up or a
key), something that stops the player (an obstacle: a barrel, a lamp, a pillar, a tree), something that only adorns
the map (a decoration: a corpse, a pool of blood, a candle), or a point the game itself uses (the monster spawner of
the last map of DOOM II and its targets)

C++ port note: a C++98 replacement of Java's enumeration
`vsdk.toolkit.environment.geometry.doom.DoomMapThingCategory`, which keeps the
`DoomMapThingCategory::MONSTER` syntax; `name` is the one of Java's enum.
*/
class DoomMapThingCategory {
  public:
    enum Value {
        PLAYER_START,
        DEATHMATCH_START,
        TELEPORT_DESTINATION,
        MONSTER,
        WEAPON,
        AMMUNITION,
        HEALTH,
        ARMOR,
        POWER_UP,
        KEY,
        OBSTACLE,
        DECORATION,
        GAME_CONTROL,
        UNKNOWN
    };

    DoomMapThingCategory() : value(UNKNOWN) {}
    DoomMapThingCategory(Value v) : value(v) {}
    operator Value() const { return value; }

    /**
    @return the name of the constant (i.e. "MONSTER"), as Java's `name()`
    */
    /// BORROW (return): string constant; never deleted by the caller.
    const char* name() const;

  private:
    Value value;
};

#endif
