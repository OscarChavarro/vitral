#ifndef __VSDK_DOOM_COLOR_MAPS__
#define __VSDK_DOOM_COLOR_MAPS__

#include "java/util/ArrayList.txx"

/**
The light maps of the Doom engine (the COLORMAP lump): each one maps the 256 indexes of the palette to the indexes
of the same colors under less light, or tinted. Doom has 34: from full light (0) to darkness (31), the one of the
invulnerability (32) and a black one (33).
*/
class DoomColorMaps
{
  public:
    /// The colors that each map maps
    static constexpr int COLORS = 256;

  private:
    java::ArrayList<unsigned char> indexes;

  public:
    /**
    indexes has whole maps of COLORS indexes, one after the other
    */
    explicit DoomColorMaps(const java::ArrayList<unsigned char> &inIndexes);

    int getCount() const;
    int getIndex(int map, int color) const;
};

inline DoomColorMaps::DoomColorMaps(const java::ArrayList<unsigned char> &inIndexes)
    : indexes(inIndexes)
{
}

/**
The number of maps
*/
inline int DoomColorMaps::getCount() const
{
    return static_cast<int>(indexes.size()) / COLORS;
}

/**
The index of the palette that the map gives to the index color
*/
inline int DoomColorMaps::getIndex(int map, int color) const
{
    return indexes.get(map * COLORS + color);
}

#endif
