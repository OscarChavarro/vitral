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

Each lump is read inside a label named as the lump, whose type is the name of
its kind ("palette", "map", "flat"...). A map is its marker and the lumps
that follow it, read with the readers of DoomMapPersistence. PNAMES is read
before the other lumps, since the texture definitions name its patches.
Markers are not read, demos are read as bytes, and a lump that its reader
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
    static constexpr const char *DEMO_TYPE = "demo";

    DoomWadPersistence();

    /**
    C++ port note: the seek of the element, which throws java::IOException
    when it fails, as the Java element does
    */
    static void seek(PersistenceElement &wad, int position);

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
    /**
    Reads the file and returns its directory
    */
    static WadDirectory importWad(PersistenceElement &wad);
};

#endif
