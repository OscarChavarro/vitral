#ifndef __VSDK_DOOM_WAD_PERSIST__
#define __VSDK_DOOM_WAD_PERSIST__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/geometry/doom/wad/WadDirectory.h"

class PersistenceElement;

/**
Reads a whole WAD file of the Doom engine: its header, the contents of every
lump with the reader of its kind (DoomLumpKinds), and its directory, so that
a MonitoredPersistenceElement describes all of its bytes.

Each lump is read inside a label named as the lump, whose type is the class
of what its reader gives (RGBColorPalette[] for PLAYPAL, DoomColorMaps), or
else the name of its kind ("map", "flat"...). A map is its marker and the lumps
that follow it, read with the readers of DoomMapPersistence; inside it,
LINEDEFS, SIDEDEFS, VERTEXES and SECTORS are grouped in a label named
GEOMETRY, and SEGS, SSECTORS and NODES, the 2D BSP of the map (DoomBspTree),
in one named BSP_2D. SECTORS is read with the geometry, before the BSP that
is before it in the file, so the range of GEOMETRY holds that of BSP_2D. PNAMES is read
before the other lumps, since the texture definitions name its patches.
Markers are not read, demos are read by DoomDemoPersistence, and a lump that its reader
refuses (a lump named as a picture that is not one, a map of Hexen) stays as
what was read of it. The header and the directory that can not be read
throw java::IOException.

C++ port note: what the readers give is released at once, as only the
reading of the bytes matters here. Without exceptions (Turbo C++ 3.0), each
operation returns FALSE and writes the message of the IOException of the cpp
port in `outProblem` when it fails, and its result in its `out` parameter.
*/
class DoomWadPersistence
{
  private:
    static const char *const CONTENTS_TYPE;
    static const char *const DEMO_TYPE;
    static const char *const PALETTES_TYPE;
    static const char *const COLOR_MAPS_TYPE;
    static const char *const TEXT_SCREEN_TYPE;
    static const char *const GEOMETRY_TYPE;
    static const char *const BSP_2D_TYPE;

    DoomWadPersistence();

    /**
    C++ port note: the seek of the element, FALSE with the problem when it fails
    */
    static BOOLEAN seek(PersistenceElement &wad, long position, String *outProblem);

    /**
    The type of the label of a lump: the class of what its reader gives, or the name of its kind
    */
    static String labelType(long kind);

    /**
    The contents of a lump, with the reader of its kind
    */
    static BOOLEAN importLump(PersistenceElement &wad, const WadDirectory &directory, long index, long kind,
                              ArrayList<String> &patchNames, String *outProblem);

    /**
    Seeks the lump that is at a distance from the marker of a map, and gives its size
    */
    static BOOLEAN seekMapLump(PersistenceElement &wad, const WadDirectory &directory, long marker, long distance,
                               long *outSize, String *outProblem);

    /**
    The lumps of the map of a marker, in the order of the file
    */
    static BOOLEAN importMapLumps(PersistenceElement &wad, const WadDirectory &directory, long marker,
                                  String *outProblem);

  public:
    static const char *const GEOMETRY;
    static const char *const BSP_2D;

    /**
    Reads the file and gives its directory
    */
    static BOOLEAN importWad(PersistenceElement &wad, WadDirectory *outDirectory, String *outProblem);
};

#endif
