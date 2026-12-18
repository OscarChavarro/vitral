#ifndef __VSDK_DOOM_MAP_PERSISTENCE__
#define __VSDK_DOOM_MAP_PERSISTENCE__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/linealAlgebra/Vector2Di.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMap.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMapThing.h"
#include "vsdk/toolkit/io/geometry/doom/wad/WadDirectory.h"

class PersistenceElement;

/**
Reads and writes the lumps of the geometry of a map (VERTEXES, SECTORS,
SIDEDEFS, LINEDEFS, SEGS, SSECTORS, NODES, BLOCKMAP, REJECT) as the model
of environment/geometry/doom.

Each lump is read from, or written to, a PersistenceElement that holds only
that lump. The readers label every lump and every record, so that a
MonitoredPersistenceElement can describe the bytes. A lump whose length is
not a whole number of records ignores its last bytes, as the games do. A
read or a write that fails throws java::IOException.

C++ port note: without exceptions (Turbo C++ 3.0), each operation that can
fail returns FALSE and writes the message of the IOException of the cpp
port in `outProblem`, and its result in its `out` parameter. The template
importLump of the cpp port (Turbo C++ 3.0 has no member templates) is
seekLump, that the callers follow with the reader of the lump.
*/
class DoomMapPersistence
{
  private:
    // Type names of the labels, as the classes are named in VITRAL
    static const char *const THINGS_TYPE;
    static const char *const THING_TYPE;
    static const char *const VERTICES_TYPE;
    static const char *const VERTEX_TYPE;
    static const char *const SECTORS_TYPE;
    static const char *const SECTOR_TYPE;
    static const char *const SIDE_DEFS_TYPE;
    static const char *const SIDE_DEF_TYPE;
    static const char *const LINE_DEFS_TYPE;
    static const char *const LINE_DEF_TYPE;
    static const char *const SEGS_TYPE;
    static const char *const SEG_TYPE;
    static const char *const SUB_SECTORS_TYPE;
    static const char *const SUB_SECTOR_TYPE;
    static const char *const NODES_TYPE;
    static const char *const NODE_TYPE;
    static const char *const POINT_TYPE;
    static const char *const BOUNDS_TYPE;
    static const char *const BLOCK_MAP_TYPE;
    static const char *const BLOCK_MAP_HEADER_TYPE;
    static const char *const BLOCK_MAP_OFFSETS_TYPE;
    static const char *const BLOCK_MAP_LISTS_TYPE;
    static const char *const BLOCK_MAP_LIST_TYPE;
    static const char *const REJECT_TYPE;

    static BOOLEAN check(int status, const char *what, String *outProblem);
    static BOOLEAN readShort(PersistenceElement &in, long *outValue, String *outProblem);
    static BOOLEAN readUnsignedShort(PersistenceElement &in, long *outValue, String *outProblem);
    static BOOLEAN readName(PersistenceElement &in, String *outName, String *outProblem);
    static BOOLEAN writeShort(PersistenceElement &out, long value, String *outProblem);

    /**
    The name and null characters up to its size
    */
    static BOOLEAN writeName(PersistenceElement &out, const String &name, String *outProblem);

    /**
    A box as the NODES lump writes it: top, bottom, left and right, labeled with a name
    */
    static BOOLEAN readBox(PersistenceElement &in, const char *name, Bounds2Di *outBox, String *outProblem);

    /**
    A point or a vector of two shorts, labeled with a name
    */
    static BOOLEAN readPoint(PersistenceElement &in, const char *name, Vector2Di *outPoint, String *outProblem);
    static BOOLEAN writeBox(PersistenceElement &out, const Bounds2Di &box, String *outProblem);

    /**
    Seeks a lump of a map in the element of the whole WAD file, for its reader
    */
    static BOOLEAN seekLump(PersistenceElement &wad, const WadLump &lump, String *outProblem);

    /**
    Whether 0 <= index < size; throws java::IOException otherwise
    */
    static BOOLEAN checkIndex(long index, long size, const char *what, long element, String *outProblem);

    /**
    The indices that the elements of the map hold are in the lists they refer
    to, and the children of each node are before it (so the tree has no cycles)
    */
    static BOOLEAN checkReferences(const DoomMap &map, String *outProblem);

    /**
    Throws java::IOException when the marker is not the one of a map of Doom, Heretic or Strife
    */
    static BOOLEAN checkMap(const WadDirectory &directory, long marker, String *outProblem);

  public:
    // Sizes of the records, in bytes
    enum { VERTEX_SIZE = 4 };
    enum { SECTOR_SIZE = 26 };
    enum { SIDE_DEF_SIZE = 30 };
    enum { LINE_DEF_SIZE = 14 };
    enum { SEG_SIZE = 12 };
    enum { SUB_SECTOR_SIZE = 4 };
    enum { NODE_SIZE = 28 };
    enum { THING_SIZE = 10 };
    // Size of the names of textures and flats
    enum { NAME_SIZE = 8 };

    // Position of each lump of a map in the directory of the WAD, after the
    // marker lump that has the name of the map
    enum { THINGS_LUMP = 1 };
    enum { LINE_DEFS_LUMP = 2 };
    enum { SIDE_DEFS_LUMP = 3 };
    enum { VERTEXES_LUMP = 4 };
    enum { SEGS_LUMP = 5 };
    enum { SUB_SECTORS_LUMP = 6 };
    enum { NODES_LUMP = 7 };
    enum { SECTORS_LUMP = 8 };
    enum { REJECT_LUMP = 9 };
    enum { BLOCK_MAP_LUMP = 10 };
    // The lump after those of a map of Hexen, which has its scripts
    enum { BEHAVIOR_LUMP = 11 };

    /**
    Whether the lump is the marker of a map: the lumps of a map follow it
    */
    static BOOLEAN isMapMarker(const WadDirectory &directory, long index);

    /**
    The indices of the marker lumps of the maps, in the order of the file
    */
    static ArrayList<long> findMaps(const WadDirectory &directory);

    /**
    Reads the map whose marker is the lump `marker` of the directory, from
    the element that holds the whole WAD file (WadArchivePersistence). The
    lumps are in the format of Doom, Heretic and Strife: a map of Hexen (it
    has a BEHAVIOR lump), whose LINEDEFS have another format, throws
    java::IOException, as a map whose elements refer to elements it has not.
    */
    static BOOLEAN importMap(PersistenceElement &wad, const WadDirectory &directory, long marker,
                             const DoomSkyBackground &sky, DoomMap *outMap, String *outProblem);

    /**
    The things of the map of the marker; throws java::IOException as importMap
    */
    static BOOLEAN importMapThings(PersistenceElement &wad, const WadDirectory &directory, long marker,
                                   ArrayList<DoomMapThing> *outThings, String *outProblem);

    static BOOLEAN importThings(PersistenceElement &in, long length, ArrayList<DoomMapThing> *outThings,
                                String *outProblem);
    static BOOLEAN importVertices(PersistenceElement &in, long length, ArrayList<Vector2Di> *outVertices,
                                  String *outProblem);
    static BOOLEAN importSectors(PersistenceElement &in, long length, ArrayList<DoomSector> *outSectors,
                                 String *outProblem);
    static BOOLEAN importSideDefs(PersistenceElement &in, long length, ArrayList<DoomLineSide> *outSides,
                                  String *outProblem);
    static BOOLEAN importLineDefs(PersistenceElement &in, long length, ArrayList<DoomLine> *outLines,
                                  String *outProblem);
    static BOOLEAN importSegs(PersistenceElement &in, long length, ArrayList<DoomBspLineSegment> *outSegs,
                              String *outProblem);
    static BOOLEAN importSubSectors(PersistenceElement &in, long length, ArrayList<DoomBspLeaf> *outSubSectors,
                                    String *outProblem);
    static BOOLEAN importNodes(PersistenceElement &in, long length, ArrayList<DoomBspNode> *outNodes,
                               String *outProblem);
    /**
    The BLOCKMAP lump in its three parts (DoomLineBlockGrid): the header, with
    the origin of the grid and its size in blocks; the offsets, one per block;
    and the lists of lines, each one up to its LIST_END. A lump shorter than a
    header is only words
    */
    static BOOLEAN importBlockMap(PersistenceElement &in, long length, DoomLineBlockGrid *outBlockMap,
                                  String *outProblem);
    static BOOLEAN importReject(PersistenceElement &in, long length, long sectorCount,
                                DoomSectorReachRejectionTable *outReject, String *outProblem);

    static BOOLEAN exportThings(PersistenceElement &out, const ArrayList<DoomMapThing> &things, String *outProblem);
    static BOOLEAN exportVertices(PersistenceElement &out, const ArrayList<Vector2Di> &vertices, String *outProblem);
    static BOOLEAN exportSectors(PersistenceElement &out, const ArrayList<DoomSector> &sectors, String *outProblem);
    static BOOLEAN exportSideDefs(PersistenceElement &out, const ArrayList<DoomLineSide> &sides, String *outProblem);
    static BOOLEAN exportLineDefs(PersistenceElement &out, const ArrayList<DoomLine> &lines, String *outProblem);
    static BOOLEAN exportSegs(PersistenceElement &out, const ArrayList<DoomBspLineSegment> &segs,
                              String *outProblem);
    static BOOLEAN exportSubSectors(PersistenceElement &out, const ArrayList<DoomBspLeaf> &subSectors,
                                    String *outProblem);
    static BOOLEAN exportNodes(PersistenceElement &out, const ArrayList<DoomBspNode> &nodes, String *outProblem);
    static BOOLEAN exportBlockMap(PersistenceElement &out, const DoomLineBlockGrid &blockMap, String *outProblem);
    static BOOLEAN exportReject(PersistenceElement &out, const DoomSectorReachRejectionTable &reject,
                                String *outProblem);
};

#endif
