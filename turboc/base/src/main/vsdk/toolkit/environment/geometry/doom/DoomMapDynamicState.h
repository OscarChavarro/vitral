#ifndef __VSDK_DOOM_MAP_STATE__
#define __VSDK_DOOM_MAP_STATE__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/fixedPointArithmetic/FixedPointDefs.h"

class DoomMap;

/**
The parts of a map of the Doom engine that change while it is played: the
heights of the floors and the ceilings of its sectors (in the fixed point
of the engine), their floor flats and their specials, the specials of its
lines and the textures of its sides.  It starts as the map is.  Each change
of a sector, or of the textures of one of its sides, counts in the version
of the sector, so that what is drawn of it can follow
*/
class DoomMapDynamicState
{
  public:
    // The parts of a side
    enum { UPPER = 0 };
    enum { MIDDLE = 1 };
    enum { LOWER = 2 };

  private:
    ArrayList<fixed_t> floors;
    ArrayList<fixed_t> ceilings;
    ArrayList<String> floorFlats;
    ArrayList<long> sectorSpecials;
    ArrayList<long> versions;
    ArrayList<long> lineSpecials;
    // Three per side: upper, middle and lower
    ArrayList<String> textures;
    ArrayList<long> sideSectors;
    void markChanged(long sector);

  public:
    explicit DoomMapDynamicState(const DoomMap &map);
    long getSectorCount() const;
    fixed_t getFloorZ(long sector) const;
    fixed_t getCeilingZ(long sector) const;
    const String &getFloorFlat(long sector) const;
    long getSectorSpecial(long sector) const;
    long getVersion(long sector) const;
    long getLineSpecial(long line) const;
    const String &getTexture(long side, long part) const;
    void setFloorZ(long sector, fixed_t z);
    void setCeilingZ(long sector, fixed_t z);
    void setFloorFlat(long sector, const String &flat);
    void setSectorSpecial(long sector, long special);
    void setLineSpecial(long line, long special);
    void setTexture(long side, long part, const String &texture);
};

inline long DoomMapDynamicState::getSectorCount() const
{
    return ((long)(floors.size()));
}

inline fixed_t DoomMapDynamicState::getFloorZ(long sector) const
{
    return floors.get(sector);
}

inline fixed_t DoomMapDynamicState::getCeilingZ(long sector) const
{
    return ceilings.get(sector);
}

inline const String &DoomMapDynamicState::getFloorFlat(long sector) const
{
    return floorFlats.get(sector);
}

inline long DoomMapDynamicState::getSectorSpecial(long sector) const
{
    return sectorSpecials.get(sector);
}

/**
How many times the sector changed
*/
inline long DoomMapDynamicState::getVersion(long sector) const
{
    return versions.get(sector);
}

inline long DoomMapDynamicState::getLineSpecial(long line) const
{
    return lineSpecials.get(line);
}

inline const String &DoomMapDynamicState::getTexture(long side, long part) const
{
    return textures.get(side * 3 + part);
}

inline void DoomMapDynamicState::setSectorSpecial(long sector, long special)
{
    sectorSpecials.set(sector, special);
}

inline void DoomMapDynamicState::setLineSpecial(long line, long special)
{
    lineSpecials.set(line, special);
}

#endif
