#ifndef __VSDK_DOOM_COLOR_MAP_PERSIST__
#define __VSDK_DOOM_COLOR_MAP_PERSIST__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"

class DoomColorMap;
class DoomColorMaps;
class PersistenceElement;

/**
Reads the light maps of the Doom engine (the COLORMAP lump): whole maps of 256 indexes, one after the other. The
bytes after the last whole map (the COLORMAP of Doom has none) are not read into the maps.
*/
class DoomColorMapPersistence
{
  private:
    static const char *const MAPS_TYPE;
    static const char *const MAP_TYPE;

  public:
    /**
    The maps of the lump, owned by the caller. Throws java::IOException when the lump can not be read or has no
    whole map.
    */
    static DoomColorMaps *importColorMaps(PersistenceElement &in, long length, String *outProblem);

  private:
    /**
    One map
    C++ port note: FALSE, with the message in `outProblem`, when it can not be read
    */
    static BOOLEAN importColorMap(PersistenceElement &in, DoomColorMap *outMap, String *outProblem);
};

#endif
