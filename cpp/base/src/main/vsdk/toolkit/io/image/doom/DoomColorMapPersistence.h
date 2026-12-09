#ifndef __VSDK_DOOM_COLOR_MAP_PERSISTENCE__
#define __VSDK_DOOM_COLOR_MAP_PERSISTENCE__

class DoomColorMaps;
class PersistenceElement;

/**
Reads the light maps of the Doom engine (the COLORMAP lump): whole maps of 256 indexes, one after the other. The
bytes after the last whole map (the COLORMAP of Doom has none) are not read into the maps.
*/
class DoomColorMapPersistence
{
  public:
    /**
    The maps of the lump, owned by the caller. Throws java::IOException when the lump can not be read or has no
    whole map.
    */
    static DoomColorMaps *importColorMaps(PersistenceElement &in, int length);
};

#endif
