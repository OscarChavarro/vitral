#include <string.h>

#include "java/lang/String.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Bounds2Di.h"
#include "vsdk/toolkit/io/PersistenceElement.h"
#include "vsdk/toolkit/io/geometry/doom/DoomMapPersistence.h"

const char *const DoomMapPersistence::THINGS_TYPE = "vsdk.toolkit.environment.geometry.doom.DoomMapThing[]";
const char *const DoomMapPersistence::THING_TYPE = "vsdk.toolkit.environment.geometry.doom.DoomMapThing";
const char *const DoomMapPersistence::VERTICES_TYPE = "vsdk.toolkit.mathCore.linealAlgebra.Vector2Di[]";
const char *const DoomMapPersistence::VERTEX_TYPE = "vsdk.toolkit.mathCore.linealAlgebra.Vector2Di";
const char *const DoomMapPersistence::SECTORS_TYPE = "vsdk.toolkit.environment.geometry.doom.DoomSector[]";
const char *const DoomMapPersistence::SECTOR_TYPE = "vsdk.toolkit.environment.geometry.doom.DoomSector";
const char *const DoomMapPersistence::SIDE_DEFS_TYPE = "vsdk.toolkit.environment.geometry.doom.DoomLineSide[]";
const char *const DoomMapPersistence::SIDE_DEF_TYPE = "vsdk.toolkit.environment.geometry.doom.DoomLineSide";
const char *const DoomMapPersistence::LINE_DEFS_TYPE = "vsdk.toolkit.environment.geometry.doom.DoomLine[]";
const char *const DoomMapPersistence::LINE_DEF_TYPE = "vsdk.toolkit.environment.geometry.doom.DoomLine";
const char *const DoomMapPersistence::SEGS_TYPE = "vsdk.toolkit.environment.geometry.doom.DoomBspLineSegment[]";
const char *const DoomMapPersistence::SEG_TYPE = "vsdk.toolkit.environment.geometry.doom.DoomBspLineSegment";
const char *const DoomMapPersistence::SUB_SECTORS_TYPE = "vsdk.toolkit.environment.geometry.doom.DoomBspLeaf[]";
const char *const DoomMapPersistence::SUB_SECTOR_TYPE = "vsdk.toolkit.environment.geometry.doom.DoomBspLeaf";
const char *const DoomMapPersistence::NODES_TYPE = "vsdk.toolkit.environment.geometry.doom.DoomBspNode[]";
const char *const DoomMapPersistence::NODE_TYPE = "vsdk.toolkit.environment.geometry.doom.DoomBspNode";
const char *const DoomMapPersistence::POINT_TYPE = "vsdk.toolkit.mathCore.linealAlgebra.Vector2Di";
const char *const DoomMapPersistence::BOUNDS_TYPE = "vsdk.toolkit.mathCore.linealAlgebra.Bounds2Di";
const char *const DoomMapPersistence::BLOCK_MAP_TYPE = "vsdk.toolkit.environment.geometry.doom.DoomLineBlockGrid";
const char *const DoomMapPersistence::BLOCK_MAP_HEADER_TYPE = "blockMapHeader";
const char *const DoomMapPersistence::BLOCK_MAP_OFFSETS_TYPE = "blockMapOffsets";
const char *const DoomMapPersistence::BLOCK_MAP_LISTS_TYPE = "blockMapLists";
const char *const DoomMapPersistence::BLOCK_MAP_LIST_TYPE = "blockMapList";
const char *const DoomMapPersistence::REJECT_TYPE = "vsdk.toolkit.environment.geometry.doom.DoomSectorReachRejectionTable";

// C++ port note: the most bytes of one call to PersistenceElement::readBytes,
// whose count is an int (of 16 bits on Turbo C++ 3.0)
static const int READ_PIECE = 0x4000;

BOOLEAN DoomMapPersistence::check(int status, const char *whatRef, String *outProblemRef)
{
    if (status != PERSISTENCE_OK)
    {
        // C++ port note: one String temporary per statement (gcc 2.7.2)
        *outProblemRef = "DoomMapPersistence: can not ";
        *outProblemRef += whatRef;
        *outProblemRef += " (status ";
        *outProblemRef += String::valueOf((long)status);
        *outProblemRef += ")";
        return FALSE;
    }
    return TRUE;
}

BOOLEAN DoomMapPersistence::readShort(PersistenceElement &in, long *outValueRef, String *outProblemRef)
{
    int value = 0;

    if (!check(in.readInt16LE(&value), "read a map lump", outProblemRef))
    {
        return FALSE;
    }
    *outValueRef = value;
    return TRUE;
}

BOOLEAN DoomMapPersistence::readUnsignedShort(PersistenceElement &in, long *outValueRef, String *outProblemRef)
{
    long value = 0;

    if (!check(in.readUInt16LE(&value), "read a map lump", outProblemRef))
    {
        return FALSE;
    }
    *outValueRef = value;
    return TRUE;
}

BOOLEAN DoomMapPersistence::readName(PersistenceElement &in, String *outNameRef, String *outProblemRef)
{
    String name;

    if (!check(in.readFixedSizeAsciiString(DoomMapPersistence::NAME_SIZE, &name), "read a map lump", outProblemRef))
    {
        return FALSE;
    }
    *outNameRef = name;
    return TRUE;
}

BOOLEAN DoomMapPersistence::writeShort(PersistenceElement &out, long value, String *outProblemRef)
{
    return check(out.writeInt16LE((int)value), "write a map lump", outProblemRef);
}

BOOLEAN DoomMapPersistence::writeName(PersistenceElement &out, const String &name, String *outProblemRef)
{
    unsigned char bytes[DoomMapPersistence::NAME_SIZE];
    const long length = name.length() < DoomMapPersistence::NAME_SIZE ? name.length() : DoomMapPersistence::NAME_SIZE;

    memset(bytes, 0, sizeof(bytes));
    memcpy(bytes, name.c_str(), (size_t)length);
    return check(out.writeBytes(bytes, 0, DoomMapPersistence::NAME_SIZE), "write a map lump", outProblemRef);
}

BOOLEAN DoomMapPersistence::readBox(PersistenceElement &in, const char *nameRef, Bounds2Di *outBoxRef, String *outProblemRef)
{
    /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
    PersistenceLabel *labelRef = in.startLabel(BOUNDS_TYPE, nameRef);
    long top;
    long bottom;
    long left;
    long right;

    if (!readShort(in, &top, outProblemRef) || !readShort(in, &bottom, outProblemRef) ||
        !readShort(in, &left, outProblemRef) || !readShort(in, &right, outProblemRef))
    {
        return FALSE;
    }
    in.endLabel(labelRef);
    *outBoxRef = Bounds2Di(Vector2Di(left, bottom), Vector2Di(right, top));
    return TRUE;
}

BOOLEAN DoomMapPersistence::readPoint(PersistenceElement &in, const char *nameRef, Vector2Di *outPointRef,
                                      String *outProblemRef)
{
    /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
    PersistenceLabel *labelRef = in.startLabel(POINT_TYPE, nameRef);
    long x;
    long y;

    if (!readShort(in, &x, outProblemRef) || !readShort(in, &y, outProblemRef))
    {
        return FALSE;
    }
    in.endLabel(labelRef);
    *outPointRef = Vector2Di(x, y);
    return TRUE;
}

BOOLEAN DoomMapPersistence::writeBox(PersistenceElement &out, const Bounds2Di &box, String *outProblemRef)
{
    return writeShort(out, box.getMaximum().y(), outProblemRef) && writeShort(out, box.getMinimum().y(), outProblemRef) &&
           writeShort(out, box.getMinimum().x(), outProblemRef) && writeShort(out, box.getMaximum().x(), outProblemRef);
}

BOOLEAN DoomMapPersistence::seekLump(PersistenceElement &wad, const WadLump &lump, String *outProblemRef)
{
    return check(wad.seek(lump.getPosition()), "seek a map lump", outProblemRef);
}

BOOLEAN DoomMapPersistence::checkIndex(long index, long size, const char *whatRef, long element, String *outProblemRef)
{
    if (index < 0 || index >= size)
    {
        // C++ port note: one String temporary per statement (gcc 2.7.2)
        *outProblemRef = "DoomMapPersistence: ";
        *outProblemRef += whatRef;
        *outProblemRef += " ";
        *outProblemRef += String::valueOf(element);
        *outProblemRef += " refers to ";
        *outProblemRef += String::valueOf(index);
        *outProblemRef += " of ";
        *outProblemRef += String::valueOf(size);
        return FALSE;
    }
    return TRUE;
}

BOOLEAN DoomMapPersistence::checkReferences(const DoomMap &map, String *outProblemRef)
{
    const long vertices = map.getVertices().size();
    long i;
    long side;

    for (i = 0; i < map.getLines().size(); i++)
    {
        const DoomLine &line = map.getLines().get(i);

        if (!checkIndex(line.getStartVertex(), vertices, "line", i, outProblemRef) ||
            !checkIndex(line.getEndVertex(), vertices, "line", i, outProblemRef))
        {
            return FALSE;
        }
        for (side = 0; side < 2; side++)
        {
            if (line.hasSide(side) &&
                !checkIndex(line.getSide(side), map.getLineSides().size(), "line", i, outProblemRef))
            {
                return FALSE;
            }
        }
    }
    for (i = 0; i < map.getLineSides().size(); i++)
    {
        if (!checkIndex(map.getLineSides().get(i).getSector(), map.getSectors().size(), "side", i, outProblemRef))
        {
            return FALSE;
        }
    }
    for (i = 0; i < map.getLineSegments().size(); i++)
    {
        const DoomBspLineSegment &seg = map.getLineSegments().get(i);

        if (!checkIndex(seg.getStartVertex(), vertices, "seg", i, outProblemRef) ||
            !checkIndex(seg.getEndVertex(), vertices, "seg", i, outProblemRef) ||
            !checkIndex(seg.getLine(), map.getLines().size(), "seg", i, outProblemRef) ||
            !checkIndex(seg.getSide(), 2, "seg", i, outProblemRef) ||
            // The side of the line that the seg runs along
            !checkIndex(map.getLines().get(seg.getLine()).getSide(seg.getSide()), map.getLineSides().size(), "seg",
                        i, outProblemRef))
        {
            return FALSE;
        }
    }
    for (i = 0; i < map.getLeaves().size(); i++)
    {
        const DoomBspLeaf &subSector = map.getLeaves().get(i);

        if (!checkIndex(subSector.getLineSegmentCount() - 1, map.getLineSegments().size(), "sub sector", i,
                        outProblemRef) ||
            !checkIndex(subSector.getFirstLineSegment() + subSector.getLineSegmentCount() - 1,
                        map.getLineSegments().size(), "sub sector", i, outProblemRef))
        {
            return FALSE;
        }
    }
    for (i = 0; i < map.getNodes().size(); i++)
    {
        for (side = 0; side < 2; side++)
        {
            const long child = map.getNodes().get(i).getChild(side);

            if (DoomBspNode::isLeaf(child))
            {
                if (!checkIndex(DoomBspNode::indexOf(child), map.getLeaves().size(), "node", i, outProblemRef))
                {
                    return FALSE;
                }
            }
            else if (!checkIndex(child, i, "node", i, outProblemRef))
            {
                return FALSE;
            }
        }
    }
    return TRUE;
}

BOOLEAN DoomMapPersistence::isMapMarker(const WadDirectory &directory, long index)
{
    return index >= 0 && index + BLOCK_MAP_LUMP < directory.getLumpCount() &&
           directory.getLump(index + THINGS_LUMP).getName().equals("THINGS");
}

ArrayList<long> DoomMapPersistence::findMaps(const WadDirectory &directory)
{
    ArrayList<long> maps;
    long i;

    for (i = 0; i < directory.getLumpCount(); i++)
    {
        if (isMapMarker(directory, i))
        {
            maps.add(i);
        }
    }
    return maps;
}

BOOLEAN DoomMapPersistence::checkMap(const WadDirectory &directory, long marker, String *outProblemRef)
{
    if (!DoomMapPersistence::isMapMarker(directory, marker))
    {
        // C++ port note: one String temporary per statement (gcc 2.7.2)
        *outProblemRef = "DoomMapPersistence: no map at lump ";
        *outProblemRef += String::valueOf((long)marker);
        return FALSE;
    }
    if (marker + DoomMapPersistence::BEHAVIOR_LUMP < directory.getLumpCount() &&
        directory.getLump(marker + DoomMapPersistence::BEHAVIOR_LUMP).getName().equalsIgnoreCase("BEHAVIOR"))
    {
        // C++ port note: one String temporary per statement (gcc 2.7.2)
        *outProblemRef = "DoomMapPersistence: ";
        *outProblemRef += directory.getLump(marker).getName();
        *outProblemRef += " is a map of Hexen, whose lines are not read yet";
        return FALSE;
    }
    return TRUE;
}

BOOLEAN DoomMapPersistence::importMap(PersistenceElement &wad, const WadDirectory &directory, long marker,
                                      const DoomSkyBackground &sky, DoomMap *outMapRef, String *outProblemRef)
{
    ArrayList<DoomLine> lines;
    ArrayList<DoomLineSide> sides;
    ArrayList<Vector2Di> vertices;
    ArrayList<DoomBspLineSegment> segs;
    ArrayList<DoomBspLeaf> subSectors;
    ArrayList<DoomBspNode> nodes;
    ArrayList<DoomSector> sectors;
    DoomSectorReachRejectionTable reject;
    DoomLineBlockGrid blockMap;

    if (!checkMap(directory, marker, outProblemRef))
    {
        return FALSE;
    }

    const WadLump &lineDefsLump = directory.getLump(marker + LINE_DEFS_LUMP);
    const WadLump &sideDefsLump = directory.getLump(marker + SIDE_DEFS_LUMP);
    const WadLump &vertexesLump = directory.getLump(marker + VERTEXES_LUMP);
    const WadLump &segsLump = directory.getLump(marker + SEGS_LUMP);
    const WadLump &subSectorsLump = directory.getLump(marker + SUB_SECTORS_LUMP);
    const WadLump &nodesLump = directory.getLump(marker + NODES_LUMP);
    const WadLump &sectorsLump = directory.getLump(marker + SECTORS_LUMP);
    const WadLump &rejectLump = directory.getLump(marker + REJECT_LUMP);
    const WadLump &blockMapLump = directory.getLump(marker + BLOCK_MAP_LUMP);

    if (!seekLump(wad, lineDefsLump, outProblemRef) ||
        !importLineDefs(wad, lineDefsLump.getSize(), &lines, outProblemRef) ||
        !seekLump(wad, sideDefsLump, outProblemRef) ||
        !importSideDefs(wad, sideDefsLump.getSize(), &sides, outProblemRef) ||
        !seekLump(wad, vertexesLump, outProblemRef) ||
        !importVertices(wad, vertexesLump.getSize(), &vertices, outProblemRef) ||
        !seekLump(wad, segsLump, outProblemRef) || !importSegs(wad, segsLump.getSize(), &segs, outProblemRef) ||
        !seekLump(wad, subSectorsLump, outProblemRef) ||
        !importSubSectors(wad, subSectorsLump.getSize(), &subSectors, outProblemRef) ||
        !seekLump(wad, nodesLump, outProblemRef) || !importNodes(wad, nodesLump.getSize(), &nodes, outProblemRef) ||
        !seekLump(wad, sectorsLump, outProblemRef) ||
        !importSectors(wad, sectorsLump.getSize(), &sectors, outProblemRef))
    {
        return FALSE;
    }
    if (!check(wad.seek(rejectLump.getPosition()), "seek a map lump", outProblemRef) ||
        !importReject(wad, rejectLump.getSize(), (long)sectors.size(), &reject, outProblemRef) ||
        !seekLump(wad, blockMapLump, outProblemRef) ||
        !importBlockMap(wad, blockMapLump.getSize(), &blockMap, outProblemRef))
    {
        return FALSE;
    }

    const DoomMap map(directory.getLump(marker).getName(), sky, vertices, sectors, sides, lines, segs, subSectors,
                      nodes, blockMap, reject);
    if (!checkReferences(map, outProblemRef))
    {
        return FALSE;
    }
    *outMapRef = map;
    return TRUE;
}

BOOLEAN DoomMapPersistence::importMapThings(PersistenceElement &wad, const WadDirectory &directory, long marker,
                                            ArrayList<DoomMapThing> *outThingsRef, String *outProblemRef)
{
    if (!checkMap(directory, marker, outProblemRef))
    {
        return FALSE;
    }
    const WadLump &thingsLump = directory.getLump(marker + THINGS_LUMP);
    return seekLump(wad, thingsLump, outProblemRef) && importThings(wad, thingsLump.getSize(), outThingsRef, outProblemRef);
}

BOOLEAN DoomMapPersistence::importThings(PersistenceElement &in, long length, ArrayList<DoomMapThing> *outThingsRef,
                                         String *outProblemRef)
{
    const long count = length / THING_SIZE;
    ArrayList<DoomMapThing> things(count);
    /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
    PersistenceLabel *lumpLabelRef = in.startLabel(THINGS_TYPE, "things");
    long i;

    for (i = 0; i < count; i++)
    {
        /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
        PersistenceLabel *labelRef = in.startLabel(THING_TYPE, "thing");
        long x;
        long y;
        long angle;
        long type;
        long flags;

        if (!readShort(in, &x, outProblemRef) || !readShort(in, &y, outProblemRef) || !readShort(in, &angle, outProblemRef) ||
            !readShort(in, &type, outProblemRef) || !readShort(in, &flags, outProblemRef))
        {
            return FALSE;
        }
        things.add(DoomMapThing(Vector2Di(x, y), angle, type, flags));
        in.endLabel(labelRef);
    }
    in.endLabel(lumpLabelRef);
    *outThingsRef = things;
    return TRUE;
}

BOOLEAN DoomMapPersistence::importVertices(PersistenceElement &in, long length, ArrayList<Vector2Di> *outVerticesRef,
                                           String *outProblemRef)
{
    const long count = length / VERTEX_SIZE;
    ArrayList<Vector2Di> vertices(count);
    /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
    PersistenceLabel *lumpLabelRef = in.startLabel(VERTICES_TYPE, "vertices");
    long i;

    for (i = 0; i < count; i++)
    {
        /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
        PersistenceLabel *labelRef = in.startLabel(VERTEX_TYPE, "vertex");
        long x;
        long y;

        if (!readShort(in, &x, outProblemRef) || !readShort(in, &y, outProblemRef))
        {
            return FALSE;
        }
        vertices.add(Vector2Di(x, y));
        in.endLabel(labelRef);
    }
    in.endLabel(lumpLabelRef);
    *outVerticesRef = vertices;
    return TRUE;
}

BOOLEAN DoomMapPersistence::importSectors(PersistenceElement &in, long length, ArrayList<DoomSector> *outSectorsRef,
                                          String *outProblemRef)
{
    const long count = length / SECTOR_SIZE;
    ArrayList<DoomSector> sectors(count);
    /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
    PersistenceLabel *lumpLabelRef = in.startLabel(SECTORS_TYPE, "sectors");
    long i;

    for (i = 0; i < count; i++)
    {
        /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
        PersistenceLabel *labelRef = in.startLabel(SECTOR_TYPE, "sector");
        long floorHeight;
        long ceilingHeight;
        String floorFlat;
        String ceilingFlat;
        long lightLevel;
        long special;
        long tag;

        if (!readShort(in, &floorHeight, outProblemRef) || !readShort(in, &ceilingHeight, outProblemRef) ||
            !readName(in, &floorFlat, outProblemRef) || !readName(in, &ceilingFlat, outProblemRef) ||
            !readShort(in, &lightLevel, outProblemRef) || !readShort(in, &special, outProblemRef) ||
            !readShort(in, &tag, outProblemRef))
        {
            return FALSE;
        }
        sectors.add(DoomSector(floorHeight, ceilingHeight, floorFlat, ceilingFlat, lightLevel, special, tag));
        in.endLabel(labelRef);
    }
    in.endLabel(lumpLabelRef);
    *outSectorsRef = sectors;
    return TRUE;
}

BOOLEAN DoomMapPersistence::importSideDefs(PersistenceElement &in, long length, ArrayList<DoomLineSide> *outSidesRef,
                                           String *outProblemRef)
{
    const long count = length / SIDE_DEF_SIZE;
    ArrayList<DoomLineSide> sides(count);
    /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
    PersistenceLabel *lumpLabelRef = in.startLabel(SIDE_DEFS_TYPE, "sideDefs");
    long i;

    for (i = 0; i < count; i++)
    {
        /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
        PersistenceLabel *labelRef = in.startLabel(SIDE_DEF_TYPE, "sideDef");
        long x;
        long y;
        String upper;
        String lower;
        String middle;
        long sector;

        if (!readShort(in, &x, outProblemRef) || !readShort(in, &y, outProblemRef) || !readName(in, &upper, outProblemRef) ||
            !readName(in, &lower, outProblemRef) || !readName(in, &middle, outProblemRef) ||
            !readShort(in, &sector, outProblemRef))
        {
            return FALSE;
        }
        sides.add(DoomLineSide(Vector2Di(x, y), upper, lower, middle, sector));
        in.endLabel(labelRef);
    }
    in.endLabel(lumpLabelRef);
    *outSidesRef = sides;
    return TRUE;
}

BOOLEAN DoomMapPersistence::importLineDefs(PersistenceElement &in, long length, ArrayList<DoomLine> *outLinesRef,
                                           String *outProblemRef)
{
    const long count = length / LINE_DEF_SIZE;
    ArrayList<DoomLine> lines(count);
    /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
    PersistenceLabel *lumpLabelRef = in.startLabel(LINE_DEFS_TYPE, "lineDefs");
    long i;

    for (i = 0; i < count; i++)
    {
        /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
        PersistenceLabel *labelRef = in.startLabel(LINE_DEF_TYPE, "lineDef");
        long startVertex;
        long endVertex;
        long flags;
        long special;
        long tag;
        long frontSide;
        long backSide;

        if (!readShort(in, &startVertex, outProblemRef) || !readShort(in, &endVertex, outProblemRef) ||
            !readShort(in, &flags, outProblemRef) || !readShort(in, &special, outProblemRef) ||
            !readShort(in, &tag, outProblemRef) || !readShort(in, &frontSide, outProblemRef) ||
            !readShort(in, &backSide, outProblemRef))
        {
            return FALSE;
        }
        lines.add(DoomLine(startVertex, endVertex, flags, special, tag, frontSide, backSide));
        in.endLabel(labelRef);
    }
    in.endLabel(lumpLabelRef);
    *outLinesRef = lines;
    return TRUE;
}

BOOLEAN DoomMapPersistence::importSegs(PersistenceElement &in, long length, ArrayList<DoomBspLineSegment> *outSegsRef,
                                       String *outProblemRef)
{
    const long count = length / SEG_SIZE;
    ArrayList<DoomBspLineSegment> segs(count);
    /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
    PersistenceLabel *lumpLabelRef = in.startLabel(SEGS_TYPE, "segs");
    long i;

    for (i = 0; i < count; i++)
    {
        /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
        PersistenceLabel *labelRef = in.startLabel(SEG_TYPE, "seg");
        long startVertex;
        long endVertex;
        long angle;
        long lineDef;
        long side;
        long offset;

        if (!readShort(in, &startVertex, outProblemRef) || !readShort(in, &endVertex, outProblemRef) ||
            !readShort(in, &angle, outProblemRef) || !readShort(in, &lineDef, outProblemRef) ||
            !readShort(in, &side, outProblemRef) || !readShort(in, &offset, outProblemRef))
        {
            return FALSE;
        }
        segs.add(DoomBspLineSegment(startVertex, endVertex, angle, lineDef, side, offset));
        in.endLabel(labelRef);
    }
    in.endLabel(lumpLabelRef);
    *outSegsRef = segs;
    return TRUE;
}

BOOLEAN DoomMapPersistence::importSubSectors(PersistenceElement &in, long length,
                                             ArrayList<DoomBspLeaf> *outSubSectorsRef, String *outProblemRef)
{
    const long count = length / SUB_SECTOR_SIZE;
    ArrayList<DoomBspLeaf> subSectors(count);
    /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
    PersistenceLabel *lumpLabelRef = in.startLabel(SUB_SECTORS_TYPE, "subSectors");
    long i;

    for (i = 0; i < count; i++)
    {
        /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
        PersistenceLabel *labelRef = in.startLabel(SUB_SECTOR_TYPE, "subSector");
        long segCount;
        long firstSeg;

        if (!readShort(in, &segCount, outProblemRef) || !readShort(in, &firstSeg, outProblemRef))
        {
            return FALSE;
        }
        subSectors.add(DoomBspLeaf(segCount, firstSeg));
        in.endLabel(labelRef);
    }
    in.endLabel(lumpLabelRef);
    *outSubSectorsRef = subSectors;
    return TRUE;
}

BOOLEAN DoomMapPersistence::importNodes(PersistenceElement &in, long length, ArrayList<DoomBspNode> *outNodesRef,
                                        String *outProblemRef)
{
    const long count = length / NODE_SIZE;
    ArrayList<DoomBspNode> nodes(count);
    /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
    PersistenceLabel *lumpLabelRef = in.startLabel(NODES_TYPE, "nodes");
    long i;

    for (i = 0; i < count; i++)
    {
        /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
        PersistenceLabel *labelRef = in.startLabel(NODE_TYPE, "node");
        Vector2Di partitionOrigin;
        Vector2Di partitionDirection;
        Bounds2Di rightBounds;
        Bounds2Di leftBounds;
        long rightChild;
        long leftChild;

        if (!readPoint(in, "partitionOrigin", &partitionOrigin, outProblemRef) ||
            !readPoint(in, "partitionDirection", &partitionDirection, outProblemRef) ||
            !readBox(in, "rightBounds", &rightBounds, outProblemRef) ||
            !readBox(in, "leftBounds", &leftBounds, outProblemRef) ||
            !readUnsignedShort(in, &rightChild, outProblemRef) || !readUnsignedShort(in, &leftChild, outProblemRef))
        {
            return FALSE;
        }
        nodes.add(DoomBspNode(partitionOrigin, partitionDirection, rightBounds, leftBounds, rightChild, leftChild));
        in.endLabel(labelRef);
    }
    in.endLabel(lumpLabelRef);
    *outNodesRef = nodes;
    return TRUE;
}

BOOLEAN DoomMapPersistence::importBlockMap(PersistenceElement &in, long length, DoomLineBlockGrid *outBlockMapRef,
                                           String *outProblemRef)
{
    const long count = length / 2;
    ArrayList<short> words(count);
    /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
    PersistenceLabel *labelRef = in.startLabel(BLOCK_MAP_TYPE, "blockMap");
    /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
    PersistenceLabel *partLabelRef;
    Vector2Di origin;
    long columns;
    long rows;
    long blockCount;
    long word;
    long i;

    if (count < DoomLineBlockGrid::HEADER_WORDS)
    {
        for (i = 0; i < count; i++)
        {
            if (!readShort(in, &word, outProblemRef))
            {
                return FALSE;
            }
            words.add((short)word);
        }
        in.endLabel(labelRef);
        *outBlockMapRef = DoomLineBlockGrid(words);
        return TRUE;
    }

    partLabelRef = in.startLabel(BLOCK_MAP_HEADER_TYPE, "header");
    if (!readPoint(in, "origin", &origin, outProblemRef) || !readShort(in, &columns, outProblemRef) ||
        !readShort(in, &rows, outProblemRef))
    {
        return FALSE;
    }
    in.endLabel(partLabelRef);
    words.add((short)origin.x());
    words.add((short)origin.y());
    words.add((short)columns);
    words.add((short)rows);

    // C++ port note: columns x rows may not fit in the int of 16 bits of Turbo C++ 3.0
    blockCount = (columns < 0 ? 0 : columns) * (rows < 0 ? 0 : rows);
    if (blockCount > count - DoomLineBlockGrid::HEADER_WORDS)
    {
        blockCount = count - DoomLineBlockGrid::HEADER_WORDS;
    }
    partLabelRef = in.startLabel(BLOCK_MAP_OFFSETS_TYPE, "offsets");
    for (i = 0; i < blockCount; i++)
    {
        if (!readShort(in, &word, outProblemRef))
        {
            return FALSE;
        }
        words.add((short)word);
    }
    in.endLabel(partLabelRef);

    partLabelRef = in.startLabel(BLOCK_MAP_LISTS_TYPE, "lists");
    while (words.size() < count)
    {
        /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
        PersistenceLabel *listLabelRef = in.startLabel(BLOCK_MAP_LIST_TYPE, "list");
        BOOLEAN ended = FALSE;
        while (!ended && words.size() < count)
        {
            if (!readShort(in, &word, outProblemRef))
            {
                return FALSE;
            }
            words.add((short)word);
            ended = word == DoomLineBlockGrid::LIST_END;
        }
        in.endLabel(listLabelRef);
    }
    in.endLabel(partLabelRef);
    in.endLabel(labelRef);
    *outBlockMapRef = DoomLineBlockGrid(words);
    return TRUE;
}

BOOLEAN DoomMapPersistence::importReject(PersistenceElement &in, long length, long sectorCount,
                                         DoomSectorReachRejectionTable *outRejectRef, String *outProblemRef)
{
    const long count = length < 0 ? 0 : length;
    ArrayList<unsigned char> bytes(count);
    /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
    PersistenceLabel *labelRef;
    long i;
    long done;
    int status;

    for (i = 0; i < count; i++)
    {
        bytes.add(0);
    }
    // The bits are one matrix, not records: one read of the whole lump (C++ port note: in pieces of READ_PIECE)
    labelRef = in.startLabel(REJECT_TYPE, "reject");
    status = PERSISTENCE_OK;
    for (done = 0; status == PERSISTENCE_OK && done < count; done += READ_PIECE)
    {
        const long piece = count - done < READ_PIECE ? count - done : READ_PIECE;

        status = in.readBytes(&bytes.get(done), 0, (int)piece);
    }
    in.endLabel(labelRef);
    if (!check(status, "read a map lump", outProblemRef))
    {
        return FALSE;
    }
    *outRejectRef = DoomSectorReachRejectionTable(sectorCount, bytes);
    return TRUE;
}

BOOLEAN DoomMapPersistence::exportThings(PersistenceElement &out, const ArrayList<DoomMapThing> &things,
                                         String *outProblemRef)
{
    long i;

    for (i = 0; i < things.size(); i++)
    {
        const DoomMapThing &thing = things.get(i);

        if (!writeShort(out, thing.getPosition().x(), outProblemRef) ||
            !writeShort(out, thing.getPosition().y(), outProblemRef) ||
            !writeShort(out, thing.getAngle(), outProblemRef) || !writeShort(out, thing.getType(), outProblemRef) ||
            !writeShort(out, thing.getFlags(), outProblemRef))
        {
            return FALSE;
        }
    }
    return TRUE;
}

BOOLEAN DoomMapPersistence::exportVertices(PersistenceElement &out, const ArrayList<Vector2Di> &vertices,
                                           String *outProblemRef)
{
    long i;

    for (i = 0; i < vertices.size(); i++)
    {
        if (!writeShort(out, vertices.get(i).x(), outProblemRef) || !writeShort(out, vertices.get(i).y(), outProblemRef))
        {
            return FALSE;
        }
    }
    return TRUE;
}

BOOLEAN DoomMapPersistence::exportSectors(PersistenceElement &out, const ArrayList<DoomSector> &sectors,
                                          String *outProblemRef)
{
    long i;

    for (i = 0; i < sectors.size(); i++)
    {
        const DoomSector &sector = sectors.get(i);

        if (!writeShort(out, sector.getFloorHeight(), outProblemRef) ||
            !writeShort(out, sector.getCeilingHeight(), outProblemRef) ||
            !writeName(out, sector.getFloorFlat(), outProblemRef) ||
            !writeName(out, sector.getCeilingFlat(), outProblemRef) ||
            !writeShort(out, sector.getLightLevel(), outProblemRef) ||
            !writeShort(out, sector.getSpecial(), outProblemRef) || !writeShort(out, sector.getTag(), outProblemRef))
        {
            return FALSE;
        }
    }
    return TRUE;
}

BOOLEAN DoomMapPersistence::exportSideDefs(PersistenceElement &out, const ArrayList<DoomLineSide> &sides,
                                           String *outProblemRef)
{
    long i;

    for (i = 0; i < sides.size(); i++)
    {
        const DoomLineSide &side = sides.get(i);

        if (!writeShort(out, side.getTextureOffset().x(), outProblemRef) ||
            !writeShort(out, side.getTextureOffset().y(), outProblemRef) ||
            !writeName(out, side.getUpperTexture(), outProblemRef) ||
            !writeName(out, side.getLowerTexture(), outProblemRef) ||
            !writeName(out, side.getMiddleTexture(), outProblemRef) || !writeShort(out, side.getSector(), outProblemRef))
        {
            return FALSE;
        }
    }
    return TRUE;
}

BOOLEAN DoomMapPersistence::exportLineDefs(PersistenceElement &out, const ArrayList<DoomLine> &lines,
                                           String *outProblemRef)
{
    long i;

    for (i = 0; i < lines.size(); i++)
    {
        const DoomLine &line = lines.get(i);

        if (!writeShort(out, line.getStartVertex(), outProblemRef) || !writeShort(out, line.getEndVertex(), outProblemRef) ||
            !writeShort(out, line.getFlags(), outProblemRef) || !writeShort(out, line.getSpecial(), outProblemRef) ||
            !writeShort(out, line.getTag(), outProblemRef) || !writeShort(out, line.getFrontSide(), outProblemRef) ||
            !writeShort(out, line.getBackSide(), outProblemRef))
        {
            return FALSE;
        }
    }
    return TRUE;
}

BOOLEAN DoomMapPersistence::exportSegs(PersistenceElement &out, const ArrayList<DoomBspLineSegment> &segs,
                                       String *outProblemRef)
{
    long i;

    for (i = 0; i < segs.size(); i++)
    {
        const DoomBspLineSegment &seg = segs.get(i);

        if (!writeShort(out, seg.getStartVertex(), outProblemRef) || !writeShort(out, seg.getEndVertex(), outProblemRef) ||
            !writeShort(out, seg.getAngle(), outProblemRef) || !writeShort(out, seg.getLine(), outProblemRef) ||
            !writeShort(out, seg.getSide(), outProblemRef) || !writeShort(out, seg.getOffset(), outProblemRef))
        {
            return FALSE;
        }
    }
    return TRUE;
}

BOOLEAN DoomMapPersistence::exportSubSectors(PersistenceElement &out, const ArrayList<DoomBspLeaf> &subSectors,
                                             String *outProblemRef)
{
    long i;

    for (i = 0; i < subSectors.size(); i++)
    {
        if (!writeShort(out, subSectors.get(i).getLineSegmentCount(), outProblemRef) ||
            !writeShort(out, subSectors.get(i).getFirstLineSegment(), outProblemRef))
        {
            return FALSE;
        }
    }
    return TRUE;
}

BOOLEAN DoomMapPersistence::exportNodes(PersistenceElement &out, const ArrayList<DoomBspNode> &nodes,
                                        String *outProblemRef)
{
    long i;

    for (i = 0; i < nodes.size(); i++)
    {
        const DoomBspNode &node = nodes.get(i);

        if (!writeShort(out, node.getPartitionOrigin().x(), outProblemRef) ||
            !writeShort(out, node.getPartitionOrigin().y(), outProblemRef) ||
            !writeShort(out, node.getPartitionDirection().x(), outProblemRef) ||
            !writeShort(out, node.getPartitionDirection().y(), outProblemRef) ||
            !writeBox(out, node.getRightBounds(), outProblemRef) || !writeBox(out, node.getLeftBounds(), outProblemRef) ||
            !writeShort(out, node.getRightChild(), outProblemRef) || !writeShort(out, node.getLeftChild(), outProblemRef))
        {
            return FALSE;
        }
    }
    return TRUE;
}

BOOLEAN DoomMapPersistence::exportBlockMap(PersistenceElement &out, const DoomLineBlockGrid &blockMap,
                                           String *outProblemRef)
{
    long i;

    for (i = 0; i < blockMap.getWords().size(); i++)
    {
        if (!writeShort(out, blockMap.getWords().get(i), outProblemRef))
        {
            return FALSE;
        }
    }
    return TRUE;
}

BOOLEAN DoomMapPersistence::exportReject(PersistenceElement &out, const DoomSectorReachRejectionTable &reject,
                                         String *outProblemRef)
{
    long i;

    for (i = 0; i < reject.getBytes().size(); i++)
    {
        if (!check(out.writeInt8(reject.getBytes().get(i)), "write a map lump", outProblemRef))
        {
            return FALSE;
        }
    }
    return TRUE;
}
