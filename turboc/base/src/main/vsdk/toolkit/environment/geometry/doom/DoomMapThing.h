#ifndef __VSDK_DOOM_THING__
#define __VSDK_DOOM_THING__

#include "vsdk/toolkit/mathCore/linealAlgebra/Vector2Di.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMapThingType.h"

/**
A thing of a map of the Doom engine (a record of the THINGS lump): where it
starts, the angle it faces (degrees counterclockwise from +x, multiple of
45), its type (DoomEdNum) and its flags (the skills and the game modes it
appears in). The type is kept as it was read, so that a type no game knows is written back as it was;
getThingType names it (DoomMapThingType)
*/
class DoomMapThing
{
  private:
    Vector2Di position;
    long angle;
    long type;
    long flags;

  public:
    // Only used by ArrayList
    DoomMapThing();
    DoomMapThing(const Vector2Di &inPosition, long inAngle, long inType, long inFlags);

    const Vector2Di &getPosition() const;
    long getAngle() const;
    long getType() const;
    /**
    The type of the thing among the types of DOOM and DOOM II, or DoomMapThingType::UNKNOWN
    */
    DoomMapThingType getThingType() const;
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

inline DoomMapThingType DoomMapThing::getThingType() const
{
    return DoomMapThingType::of(type);
}

inline long DoomMapThing::getFlags() const
{
    return flags;
}

#endif
