#ifndef __VSDK_DOOM_WAD_PERSISTENCE__
#define __VSDK_DOOM_WAD_PERSISTENCE__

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
reading of the bytes matters here.
*/
class DoomWadPersistence
{
  private:
    static constexpr const char *CONTENTS_TYPE = "vsdk.toolkit.io.geometry.doom.wad.WadLump[]";
    static constexpr const char *DEMO_TYPE = "vsdk.toolkit.physics.doom.DoomDemo";
    static constexpr const char *PALETTES_TYPE = "vsdk.toolkit.media.RGBColorPalette[]";
    static constexpr const char *COLOR_MAPS_TYPE = "vsdk.toolkit.media.doom.DoomColorMaps";
    static constexpr const char *TEXT_SCREEN_TYPE = "vsdk.toolkit.media.doom.DoomTextScreen";
    static constexpr const char *GEOMETRY_TYPE = "mapGeometry";
    static constexpr const char *BSP_2D_TYPE = "vsdk.toolkit.environment.geometry.doom.DoomBspTree";

    DoomWadPersistence();

    /**
    C++ port note: the seek of the element, which throws java::IOException
    when it fails, as the Java element does
    */
    static void seek(PersistenceElement &wad, int position);
    /**
    The type of the label of a lump: the class of what its reader gives, or the name of its kind
    */
    static java::String labelType(int kind);

    /**
    The contents of a lump, with the reader of its kind
    */
    static void importLump(PersistenceElement &wad, const WadDirectory &directory, int index, int kind,
                           java::ArrayList<java::String> &patchNames);

    /**
    Seeks the lump that is at a distance from the marker of a map, and gives its size
    */
    static int seekMapLump(PersistenceElement &wad, const WadDirectory &directory, int marker, int distance);

    /**
    The lumps of the map of a marker, in the order of the file
    */
    static void importMapLumps(PersistenceElement &wad, const WadDirectory &directory, int marker);

  public:
    static constexpr const char *GEOMETRY = "Geometry";
    static constexpr const char *BSP_2D = "Bsp2D";

    /**
    Reads the file and returns its directory
    */
    static WadDirectory importWad(PersistenceElement &wad);
};

#endif
