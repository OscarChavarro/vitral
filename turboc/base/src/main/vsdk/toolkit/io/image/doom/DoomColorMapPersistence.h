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
    /// BORROW: string constant; never deleted.
    static const char *const MAPS_TYPE;
    /// BORROW: string constant; never deleted.
    static const char *const MAP_TYPE;

  public:
    /**
    The maps of the lump, owned by the caller. Throws java::IOException when the lump can not be read or has no
    whole map.
    */
    /// BORROW: `outProblemRef`: valid during the call; never deleted here.
    /// OWN (return): new object; the caller deletes it.
    static DoomColorMaps *importColorMaps(PersistenceElement &in, long length, String *outProblemRef);

  private:
    /**
    One map
    C++ port note: FALSE, with the message in `outProblemRef`, when it can not be read
    */
    /// BORROW: `outMapRef`, `outProblemRef`: valid during the call; never deleted here.
    static BOOLEAN importColorMap(PersistenceElement &in, DoomColorMap *outMapRef, String *outProblemRef);
};

#endif
