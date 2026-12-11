#ifndef __VSDK_DOOM_COLOR_MAP__
#define __VSDK_DOOM_COLOR_MAP__

#include "java/util/ArrayList.txx"

/**
One light map of the Doom engine: the index of the palette that each of the 256 indexes of the palette becomes
under one level of light, or tinted (one of the maps of the COLORMAP lump).
*/
class DoomColorMap
{
  private:
    java::ArrayList<unsigned char> indexes;

  public:
    /**
    C++ port note: a map without indexes, which java::ArrayList needs to hold maps
    */
    DoomColorMap();
    /**
    indexes has DoomColorMaps::COLORS indexes
    */
    explicit DoomColorMap(const java::ArrayList<unsigned char> &inIndexes);
    int getIndex(int color) const;
};

inline DoomColorMap::DoomColorMap()
    : indexes()
{
}

inline DoomColorMap::DoomColorMap(const java::ArrayList<unsigned char> &inIndexes)
    : indexes(inIndexes)
{
}

/**
The index of the palette that the map gives to the index color
*/
inline int DoomColorMap::getIndex(int color) const
{
    return indexes.get(color);
}

#endif
