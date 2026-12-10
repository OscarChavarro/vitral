#ifndef __VSDK_DOOM_THING__
#define __VSDK_DOOM_THING__

#include "vsdk/toolkit/common/linealAlgebra/Vector2Di.h"

/**
A thing of a map of the Doom engine (a record of the THINGS lump): where it
starts, the angle it faces (degrees counterclockwise from +x, multiple of
45), its type (DoomEdNum) and its flags (the skills and the game modes it
appears in)
*/
class DoomMapThing
{
  public:
    // The type of the start of the first player
    enum { PLAYER_1_START = 1 };
    // Where the teleports of the sector of the thing take the player
    enum { TELEPORT_DESTINATION = 14 };

  private:
    Vector2Di position;
    long angle;
    long type;
    long flags;

  public:
    DoomMapThing();
    DoomMapThing(const Vector2Di &inPosition, long inAngle, long inType, long inFlags);

    const Vector2Di &getPosition() const;
    long getAngle() const;
    long getType() const;
    long getFlags() const;
};

inline DoomMapThing::DoomMapThing()
    : position(), angle(0), type(0), flags(0)
{
}

inline DoomMapThing::DoomMapThing(const Vector2Di &inPosition, long inAngle, long inType, long inFlags)
    : position(inPosition), angle(inAngle), type(inType), flags(inFlags)
{
}

inline const Vector2Di &DoomMapThing::getPosition() const
{
    return position;
}

inline long DoomMapThing::getAngle() const
{
    return angle;
}

inline long DoomMapThing::getType() const
{
    return type;
}

inline long DoomMapThing::getFlags() const
{
    return flags;
}

#endif
