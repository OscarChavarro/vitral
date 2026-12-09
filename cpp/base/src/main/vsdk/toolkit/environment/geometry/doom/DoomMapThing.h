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
    static constexpr int PLAYER_1_START = 1;
    // Where the teleports of the sector of the thing take the player
    static constexpr int TELEPORT_DESTINATION = 14;

  private:
    Vector2Di position;
    int angle;
    int type;
    int flags;

  public:
    DoomMapThing();
    DoomMapThing(const Vector2Di &inPosition, int inAngle, int inType, int inFlags);

    const Vector2Di &getPosition() const;
    int getAngle() const;
    int getType() const;
    int getFlags() const;
};

inline DoomMapThing::DoomMapThing()
    : position(), angle(0), type(0), flags(0)
{
}

inline DoomMapThing::DoomMapThing(const Vector2Di &inPosition, int inAngle, int inType, int inFlags)
    : position(inPosition), angle(inAngle), type(inType), flags(inFlags)
{
}

inline const Vector2Di &DoomMapThing::getPosition() const
{
    return position;
}

inline int DoomMapThing::getAngle() const
{
    return angle;
}

inline int DoomMapThing::getType() const
{
    return type;
}

inline int DoomMapThing::getFlags() const
{
    return flags;
}

#endif
