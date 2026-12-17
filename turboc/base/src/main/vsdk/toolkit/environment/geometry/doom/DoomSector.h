#ifndef __DOOM_SECTOR__
#define __DOOM_SECTOR__

#include "java/lang/String.h"

/**
A record of the SECTORS lump: a region of the map with a floor and a
ceiling. Heights are in map units and
the flats are named as in the WAD. The special and the tag are kept as
numbers; each game gives them a meaning.
*/
class DoomSector
{
  private:
    long floorHeight;
    long ceilingHeight;
    String floorFlat;
    String ceilingFlat;
    long lightLevel;
    long special;
    long tag;

  public:
    // Only used by ArrayList
    DoomSector();

    DoomSector(long inFloorHeight, long inCeilingHeight, const String &inFloorFlat,
               const String &inCeilingFlat, long inLightLevel, long inSpecial, long inTag);

    long getFloorHeight() const;
    long getCeilingHeight() const;
    const String &getFloorFlat() const;
    const String &getCeilingFlat() const;
    long getLightLevel() const;
    long getSpecial() const;
    long getTag() const;
};

inline DoomSector::DoomSector()
    : floorHeight(), ceilingHeight(), floorFlat(), ceilingFlat(), lightLevel(), special(), tag()
{
}

inline DoomSector::DoomSector(long inFloorHeight, long inCeilingHeight, const String &inFloorFlat,
                              const String &inCeilingFlat, long inLightLevel, long inSpecial, long inTag)
    : floorHeight(inFloorHeight), ceilingHeight(inCeilingHeight), floorFlat(inFloorFlat), ceilingFlat(inCeilingFlat),
      lightLevel(inLightLevel), special(inSpecial), tag(inTag)
{
}

inline long DoomSector::getFloorHeight() const
{
    return floorHeight;
}

inline long DoomSector::getCeilingHeight() const
{
    return ceilingHeight;
}

inline const String &DoomSector::getFloorFlat() const
{
    return floorFlat;
}

inline const String &DoomSector::getCeilingFlat() const
{
    return ceilingFlat;
}

inline long DoomSector::getLightLevel() const
{
    return lightLevel;
}

inline long DoomSector::getSpecial() const
{
    return special;
}

inline long DoomSector::getTag() const
{
    return tag;
}

#endif
