#ifndef __VSDK_DOOM_COLOR_MAP__
#define __VSDK_DOOM_COLOR_MAP__

#include "java/util/ArrayList.txx"

class RGBColorPalette;

/**
One light map of the Doom engine: the index of the palette that each of the 256 indexes of the palette becomes
under one level of light, or tinted (one of the maps of the COLORMAP lump).
*/
class DoomColorMap
{
  private:
    ArrayList<unsigned char> indexes;

  public:
    /**
    C++ port note: a map without indexes, which ArrayList needs to hold maps
    */
    DoomColorMap();
    /**
    indexes has DoomColorMaps::COLORS indexes
    */
    explicit DoomColorMap(const ArrayList<unsigned char> &inIndexes);
    long getIndex(long color) const;
    /// BORROW: `outRemappedRef`: valid during the call; never deleted here.
    void remap(const RGBColorPalette &palette, RGBColorPalette *outRemappedRef) const;
};

inline DoomColorMap::DoomColorMap()
    : indexes()
{
}

inline DoomColorMap::DoomColorMap(const ArrayList<unsigned char> &inIndexes)
    : indexes(inIndexes)
{
}

/**
The index of the palette that the map gives to the index color
*/
inline long DoomColorMap::getIndex(long color) const
{
    return indexes.get(color);
}

#endif
