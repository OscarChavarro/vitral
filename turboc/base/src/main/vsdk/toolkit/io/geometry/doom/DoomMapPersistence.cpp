#include <string.h>

#include "java/lang/String.h"
#include "vsdk/toolkit/common/linealAlgebra/Bounds2Di.h"
#include "vsdk/toolkit/io/PersistenceElement.h"
#include "vsdk/toolkit/io/geometry/doom/DoomMapPersistence.h"

const char *const DoomMapPersistence::THINGS_TYPE = "vsdk.toolkit.environment.geometry.doom.DoomMapThing[]";
const char *const DoomMapPersistence::THING_TYPE = "vsdk.toolkit.environment.geometry.doom.DoomMapThing";
const char *const DoomMapPersistence::VERTICES_TYPE = "vsdk.toolkit.common.linealAlgebra.Vector2Di[]";
const char *const DoomMapPersistence::VERTEX_TYPE = "vsdk.toolkit.common.linealAlgebra.Vector2Di";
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
const char *const DoomMapPersistence::POINT_TYPE = "vsdk.toolkit.common.linealAlgebra.Vector2Di";
const char *const DoomMapPersistence::BOUNDS_TYPE = "vsdk.toolkit.common.linealAlgebra.Bounds2Di";
const char *const DoomMapPersistence::BLOCK_MAP_TYPE = "vsdk.toolkit.environment.geometry.doom.DoomLineBlockGrid";
const char *const DoomMapPersistence::BLOCK_MAP_HEADER_TYPE = "blockMapHeader";
const char *const DoomMapPersistence::BLOCK_MAP_OFFSETS_TYPE = "blockMapOffsets";
const char *const DoomMapPersistence::BLOCK_MAP_LISTS_TYPE = "blockMapLists";
const char *const DoomMapPersistence::BLOCK_MAP_LIST_TYPE = "blockMapList";
const char *const DoomMapPersistence::REJECT_TYPE = "vsdk.toolkit.environment.geometry.doom.DoomSectorReachRejectionTable";

// C++ port note: the most bytes of one call to PersistenceElement::readBytes,
// whose count is an int (of 16 bits on Turbo C++ 3.0)
static const int READ_PIECE = 0x4000;

BOOLEAN DoomMapPersistence::check(int status, const char *what, String *outProblem)
{
    if (status != PERSISTENCE_OK)
    {
        // C++ port note: one String temporary per statement (gcc 2.7.2)
        *outProblem = "DoomMapPersistence: can not ";
        *outProblem += what;
        *outProblem += " (status ";
        *outProblem += String::valueOf((long)status);
        *outProblem += ")";
        return FALSE;
    }
    return TRUE;
}

BOOLEAN DoomMapPersistence::readShort(PersistenceElement &in, long *outValue, String *outProblem)
{
    int value = 0;

    if (!check(in.readInt16LE(&value), "read a map lump", outProblem))
    {
        return FALSE;
    }
    *outValue = value;
    return TRUE;
}

BOOLEAN DoomMapPersistence::readUnsignedShort(PersistenceElement &in, long *outValue, String *outProblem)
{
    long value = 0;

    if (!check(in.readUInt16LE(&value), "read a map lump", outProblem))
    {
        return FALSE;
    }
    *outValue = value;
    return TRUE;
}

BOOLEAN DoomMapPersistence::readName(PersistenceElement &in, String *outName, String *outProblem)
{
    String name;

    if (!check(in.readFixedSizeAsciiString(DoomMapPersistence::NAME_SIZE, &name), "read a map lump", outProblem))
    {
        return FALSE;
    }
    *outName = name;
    return TRUE;
}

BOOLEAN DoomMapPersistence::writeShort(PersistenceElement &out, long value, String *outProblem)
{
    return check(out.writeInt16LE((int)value), "write a map lump", outProblem);
}

BOOLEAN DoomMapPersistence::writeName(PersistenceElement &out, const String &name, String *outProblem)
{
    unsigned char bytes[DoomMapPersistence::NAME_SIZE];
    const long length = name.length() < DoomMapPersistence::NAME_SIZE ? name.length() : DoomMapPersistence::NAME_SIZE;

    memset(bytes, 0, sizeof(bytes));
    memcpy(bytes, name.c_str(), (size_t)length);
    return check(out.writeBytes(bytes, 0, DoomMapPersistence::NAME_SIZE), "write a map lump", outProblem);
}

BOOLEAN DoomMapPersistence::readBox(PersistenceElement &in, const char *name, Bounds2Di *outBox, String *outProblem)
{
    PersistenceLabel *label = in.startLabel(BOUNDS_TYPE, name);
    long top;
    long bottom;
    long left;
    long right;

    if (!readShort(in, &top, outProblem) || !readShort(in, &bottom, outProblem) ||
        !readShort(in, &left, outProblem) || !readShort(in, &right, outProblem))
    {
        return FALSE;
    }
    in.endLabel(label);
    *outBox = Bounds2Di(Vector2Di(left, bottom), Vector2Di(right, top));
    return TRUE;
}

BOOLEAN DoomMapPersistence::readPoint(PersistenceElement &in, const char *name, Vector2Di *outPoint,
                                      String *outProblem)
{
    PersistenceLabel *label = in.startLabel(POINT_TYPE, name);
    long x;
    long y;

    if (!readShort(in, &x, outProblem) || !readShort(in, &y, outProblem))
    {
        return FALSE;
    }
    in.endLabel(label);
    *outPoint = Vector2Di(x, y);
    return TRUE;
}

BOOLEAN DoomMapPersistence::writeBox(PersistenceElement &out, const Bounds2Di &box, String *outProblem)
{
    return writeShort(out, box.getMaximum().y(), outProblem) && writeShort(out, box.getMinimum().y(), outProblem) &&
           writeShort(out, box.getMinimum().x(), outProblem) && writeShort(out, box.getMaximum().x(), outProblem);
}

BOOLEAN DoomMapPersistence::seekLump(PersistenceElement &wad, const WadLump &lump, String *outProblem)
{
    return check(wad.seek(lump.getPosition()), "seek a map lump", outProblem);
}

BOOLEAN DoomMapPersistence::checkIndex(long index, long size, const char *what, long element, String *outProblem)
{
    if (index < 0 || index >= size)
    {
        // C++ port note: one String temporary per statement (gcc 2.7.2)
        *outProblem = "DoomMapPersistence: ";
        *outProblem += what;
        *outProblem += " ";
        *outProblem += String::valueOf(element);
        *outProblem += " refers to ";
        *outProblem += String::valueOf(index);
        *outProblem += " of ";
        *outProblem += String::valueOf(size);
        return FALSE;
    }
    return TRUE;
}

BOOLEAN DoomMapPersistence::checkReferences(const DoomMap &map, String *outProblem)
{
    const long vertices = map.getVertices().size();
    long i;
    long side;

    for (i = 0; i < map.getLines().size(); i++)
    {
        const DoomLine &line = map.getLines().get(i);

        if (!checkIndex(line.getStartVertex(), vertices, "line", i, outProblem) ||
            !checkIndex(line.getEndVertex(), vertices, "line", i, outProblem))
        {
            return FALSE;
        }
        for (side = 0; side < 2; side++)
        {
            if (line.hasSide(side) &&
                !checkIndex(line.getSide(side), map.getLineSides().size(), "line", i, outProblem))
            {
                return FALSE;
            }
        }
    }
    for (i = 0; i < map.getLineSides().size(); i++)
    {
        if (!checkIndex(map.getLineSides().get(i).getSector(), map.getSectors().size(), "side", i, outProblem))
        {
            return FALSE;
        }
    }
    for (i = 0; i < map.getLineSegments().size(); i++)
    {
        const DoomBspLineSegment &seg = map.getLineSegments().get(i);

        if (!checkIndex(seg.getStartVertex(), vertices, "seg", i, outProblem) ||
            !checkIndex(seg.getEndVertex(), vertices, "seg", i, outProblem) ||
            !checkIndex(seg.getLine(), map.getLines().size(), "seg", i, outProblem) ||
            !checkIndex(seg.getSide(), 2, "seg", i, outProblem) ||
            // The side of the line that the seg runs along
            !checkIndex(map.getLines().get(seg.getLine()).getSide(seg.getSide()), map.getLineSides().size(), "seg",
                        i, outProblem))
        {
            return FALSE;
        }
    }
    for (i = 0; i < map.getLeaves().size(); i++)
    {
        const DoomBspLeaf &subSector = map.getLeaves().get(i);

        if (!checkIndex(subSector.getLineSegmentCount() - 1, map.getLineSegments().size(), "sub sector", i,
                        outProblem) ||
            !checkIndex(subSector.getFirstLineSegment() + subSector.getLineSegmentCount() - 1,
                        map.getLineSegments().size(), "sub sector", i, outProblem))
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
                if (!checkIndex(DoomBspNode::indexOf(child), map.getLeaves().size(), "node", i, outProblem))
                {
                    return FALSE;
                }
            }
            else if (!checkIndex(child, i, "node", i, outProblem))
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

BOOLEAN DoomMapPersistence::checkMap(const WadDirectory &directory, long marker, String *outProblem)
{
    if (!DoomMapPersistence::isMapMarker(directory, marker))
    {
        // C++ port note: one String temporary per statement (gcc 2.7.2)
        *outProblem = "DoomMapPersistence: no map at lump ";
        *outProblem += String::valueOf((long)marker);
        return FALSE;
    }
    if (marker + DoomMapPersistence::BEHAVIOR_LUMP < directory.getLumpCount() &&
        directory.getLump(marker + DoomMapPersistence::BEHAVIOR_LUMP).getName().equalsIgnoreCase("BEHAVIOR"))
    {
        // C++ port note: one String temporary per statement (gcc 2.7.2)
        *outProblem = "DoomMapPersistence: ";
        *outProblem += directory.getLump(marker).getName();
        *outProblem += " is a map of Hexen, whose lines are not read yet";
        return FALSE;
    }
    return TRUE;
}

BOOLEAN DoomMapPersistence::importMap(PersistenceElement &wad, const WadDirectory &directory, long marker,
                                      const DoomSkyBackground &sky, DoomMap *outMap, String *outProblem)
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

    if (!checkMap(directory, marker, outProblem))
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

    if (!seekLump(wad, lineDefsLump, outProblem) ||
        !importLineDefs(wad, lineDefsLump.getSize(), &lines, outProblem) ||
        !seekLump(wad, sideDefsLump, outProblem) ||
        !importSideDefs(wad, sideDefsLump.getSize(), &sides, outProblem) ||
        !seekLump(wad, vertexesLump, outProblem) ||
        !importVertices(wad, vertexesLump.getSize(), &vertices, outProblem) ||
        !seekLump(wad, segsLump, outProblem) || !importSegs(wad, segsLump.getSize(), &segs, outProblem) ||
        !seekLump(wad, subSectorsLump, outProblem) ||
        !importSubSectors(wad, subSectorsLump.getSize(), &subSectors, outProblem) ||
        !seekLump(wad, nodesLump, outProblem) || !importNodes(wad, nodesLump.getSize(), &nodes, outProblem) ||
        !seekLump(wad, sectorsLump, outProblem) ||
        !importSectors(wad, sectorsLump.getSize(), &sectors, outProblem))
    {
        return FALSE;
    }
    if (!check(wad.seek(rejectLump.getPosition()), "seek a map lump", outProblem) ||
        !importReject(wad, rejectLump.getSize(), (long)sectors.size(), &reject, outProblem) ||
        !seekLump(wad, blockMapLump, outProblem) ||
        !importBlockMap(wad, blockMapLump.getSize(), &blockMap, outProblem))
    {
        return FALSE;
    }

    const DoomMap map(directory.getLump(marker).getName(), sky, vertices, sectors, sides, lines, segs, subSectors,
                      nodes, blockMap, reject);
    if (!checkReferences(map, outProblem))
    {
        return FALSE;
    }
    *outMap = map;
    return TRUE;
}

BOOLEAN DoomMapPersistence::importMapThings(PersistenceElement &wad, const WadDirectory &directory, long marker,
                                            ArrayList<DoomMapThing> *outThings, String *outProblem)
{
    if (!checkMap(directory, marker, outProblem))
    {
        return FALSE;
    }
    const WadLump &thingsLump = directory.getLump(marker + THINGS_LUMP);
    return seekLump(wad, thingsLump, outProblem) && importThings(wad, thingsLump.getSize(), outThings, outProblem);
}

BOOLEAN DoomMapPersistence::importThings(PersistenceElement &in, long length, ArrayList<DoomMapThing> *outThings,
                                         String *outProblem)
{
    const long count = length / THING_SIZE;
    ArrayList<DoomMapThing> things(count);
    PersistenceLabel *lumpLabel = in.startLabel(THINGS_TYPE, "things");
    long i;

    for (i = 0; i < count; i++)
    {
        PersistenceLabel *label = in.startLabel(THING_TYPE, "thing");
        long x;
        long y;
        long angle;
        long type;
        long flags;

        if (!readShort(in, &x, outProblem) || !readShort(in, &y, outProblem) || !readShort(in, &angle, outProblem) ||
            !readShort(in, &type, outProblem) || !readShort(in, &flags, outProblem))
        {
            return FALSE;
        }
        things.add(DoomMapThing(Vector2Di(x, y), angle, type, flags));
        in.endLabel(label);
    }
    in.endLabel(lumpLabel);
    *outThings = things;
    return TRUE;
}

BOOLEAN DoomMapPersistence::importVertices(PersistenceElement &in, long length, ArrayList<Vector2Di> *outVertices,
                                           String *outProblem)
{
    const long count = length / VERTEX_SIZE;
    ArrayList<Vector2Di> vertices(count);
    PersistenceLabel *lumpLabel = in.startLabel(VERTICES_TYPE, "vertices");
    long i;

    for (i = 0; i < count; i++)
    {
        PersistenceLabel *label = in.startLabel(VERTEX_TYPE, "vertex");
        long x;
        long y;

        if (!readShort(in, &x, outProblem) || !readShort(in, &y, outProblem))
        {
            return FALSE;
        }
        vertices.add(Vector2Di(x, y));
        in.endLabel(label);
    }
    in.endLabel(lumpLabel);
    *outVertices = vertices;
    return TRUE;
}

BOOLEAN DoomMapPersistence::importSectors(PersistenceElement &in, long length, ArrayList<DoomSector> *outSectors,
                                          String *outProblem)
{
    const long count = length / SECTOR_SIZE;
    ArrayList<DoomSector> sectors(count);
    PersistenceLabel *lumpLabel = in.startLabel(SECTORS_TYPE, "sectors");
    long i;

    for (i = 0; i < count; i++)
    {
        PersistenceLabel *label = in.startLabel(SECTOR_TYPE, "sector");
        long floorHeight;
        long ceilingHeight;
        String floorFlat;
        String ceilingFlat;
        long lightLevel;
        long special;
        long tag;

        if (!readShort(in, &floorHeight, outProblem) || !readShort(in, &ceilingHeight, outProblem) ||
            !readName(in, &floorFlat, outProblem) || !readName(in, &ceilingFlat, outProblem) ||
            !readShort(in, &lightLevel, outProblem) || !readShort(in, &special, outProblem) ||
            !readShort(in, &tag, outProblem))
        {
            return FALSE;
        }
        sectors.add(DoomSector(floorHeight, ceilingHeight, floorFlat, ceilingFlat, lightLevel, special, tag));
        in.endLabel(label);
    }
    in.endLabel(lumpLabel);
    *outSectors = sectors;
    return TRUE;
}

BOOLEAN DoomMapPersistence::importSideDefs(PersistenceElement &in, long length, ArrayList<DoomLineSide> *outSides,
                                           String *outProblem)
{
    const long count = length / SIDE_DEF_SIZE;
    ArrayList<DoomLineSide> sides(count);
    PersistenceLabel *lumpLabel = in.startLabel(SIDE_DEFS_TYPE, "sideDefs");
    long i;

    for (i = 0; i < count; i++)
    {
        PersistenceLabel *label = in.startLabel(SIDE_DEF_TYPE, "sideDef");
        long x;
        long y;
        String upper;
        String lower;
        String middle;
        long sector;

        if (!readShort(in, &x, outProblem) || !readShort(in, &y, outProblem) || !readName(in, &upper, outProblem) ||
            !readName(in, &lower, outProblem) || !readName(in, &middle, outProblem) ||
            !readShort(in, &sector, outProblem))
        {
            return FALSE;
        }
        sides.add(DoomLineSide(Vector2Di(x, y), upper, lower, middle, sector));
        in.endLabel(label);
    }
    in.endLabel(lumpLabel);
    *outSides = sides;
    return TRUE;
}

BOOLEAN DoomMapPersistence::importLineDefs(PersistenceElement &in, long length, ArrayList<DoomLine> *outLines,
                                           String *outProblem)
{
    const long count = length / LINE_DEF_SIZE;
    ArrayList<DoomLine> lines(count);
    PersistenceLabel *lumpLabel = in.startLabel(LINE_DEFS_TYPE, "lineDefs");
    long i;

    for (i = 0; i < count; i++)
    {
        PersistenceLabel *label = in.startLabel(LINE_DEF_TYPE, "lineDef");
        long startVertex;
        long endVertex;
        long flags;
        long special;
        long tag;
        long frontSide;
        long backSide;

        if (!readShort(in, &startVertex, outProblem) || !readShort(in, &endVertex, outProblem) ||
            !readShort(in, &flags, outProblem) || !readShort(in, &special, outProblem) ||
            !readShort(in, &tag, outProblem) || !readShort(in, &frontSide, outProblem) ||
            !readShort(in, &backSide, outProblem))
        {
            return FALSE;
        }
        lines.add(DoomLine(startVertex, endVertex, flags, special, tag, frontSide, backSide));
        in.endLabel(label);
    }
    in.endLabel(lumpLabel);
    *outLines = lines;
    return TRUE;
}

BOOLEAN DoomMapPersistence::importSegs(PersistenceElement &in, long length, ArrayList<DoomBspLineSegment> *outSegs,
                                       String *outProblem)
{
    const long count = length / SEG_SIZE;
    ArrayList<DoomBspLineSegment> segs(count);
    PersistenceLabel *lumpLabel = in.startLabel(SEGS_TYPE, "segs");
    long i;

    for (i = 0; i < count; i++)
    {
        PersistenceLabel *label = in.startLabel(SEG_TYPE, "seg");
        long startVertex;
        long endVertex;
        long angle;
        long lineDef;
        long side;
        long offset;

        if (!readShort(in, &startVertex, outProblem) || !readShort(in, &endVertex, outProblem) ||
            !readShort(in, &angle, outProblem) || !readShort(in, &lineDef, outProblem) ||
            !readShort(in, &side, outProblem) || !readShort(in, &offset, outProblem))
        {
            return FALSE;
        }
        segs.add(DoomBspLineSegment(startVertex, endVertex, angle, lineDef, side, offset));
        in.endLabel(label);
    }
    in.endLabel(lumpLabel);
    *outSegs = segs;
    return TRUE;
}

BOOLEAN DoomMapPersistence::importSubSectors(PersistenceElement &in, long length,
                                             ArrayList<DoomBspLeaf> *outSubSectors, String *outProblem)
{
    const long count = length / SUB_SECTOR_SIZE;
    ArrayList<DoomBspLeaf> subSectors(count);
    PersistenceLabel *lumpLabel = in.startLabel(SUB_SECTORS_TYPE, "subSectors");
    long i;

    for (i = 0; i < count; i++)
    {
        PersistenceLabel *label = in.startLabel(SUB_SECTOR_TYPE, "subSector");
        long segCount;
        long firstSeg;

        if (!readShort(in, &segCount, outProblem) || !readShort(in, &firstSeg, outProblem))
        {
            return FALSE;
        }
        subSectors.add(DoomBspLeaf(segCount, firstSeg));
        in.endLabel(label);
    }
    in.endLabel(lumpLabel);
    *outSubSectors = subSectors;
    return TRUE;
}

BOOLEAN DoomMapPersistence::importNodes(PersistenceElement &in, long length, ArrayList<DoomBspNode> *outNodes,
                                        String *outProblem)
{
    const long count = length / NODE_SIZE;
    ArrayList<DoomBspNode> nodes(count);
    PersistenceLabel *lumpLabel = in.startLabel(NODES_TYPE, "nodes");
    long i;

    for (i = 0; i < count; i++)
    {
        PersistenceLabel *label = in.startLabel(NODE_TYPE, "node");
        Vector2Di partitionOrigin;
        Vector2Di partitionDirection;
        Bounds2Di rightBounds;
        Bounds2Di leftBounds;
        long rightChild;
        long leftChild;

        if (!readPoint(in, "partitionOrigin", &partitionOrigin, outProblem) ||
            !readPoint(in, "partitionDirection", &partitionDirection, outProblem) ||
            !readBox(in, "rightBounds", &rightBounds, outProblem) ||
            !readBox(in, "leftBounds", &leftBounds, outProblem) ||
            !readUnsignedShort(in, &rightChild, outProblem) || !readUnsignedShort(in, &leftChild, outProblem))
        {
            return FALSE;
        }
        nodes.add(DoomBspNode(partitionOrigin, partitionDirection, rightBounds, leftBounds, rightChild, leftChild));
        in.endLabel(label);
    }
    in.endLabel(lumpLabel);
    *outNodes = nodes;
    return TRUE;
}

BOOLEAN DoomMapPersistence::importBlockMap(PersistenceElement &in, long length, DoomLineBlockGrid *outBlockMap,
                                           String *outProblem)
{
    const long count = length / 2;
    ArrayList<short> words(count);
    PersistenceLabel *label = in.startLabel(BLOCK_MAP_TYPE, "blockMap");
    PersistenceLabel *partLabel;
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
            if (!readShort(in, &word, outProblem))
            {
                return FALSE;
            }
            words.add((short)word);
        }
        in.endLabel(label);
        *outBlockMap = DoomLineBlockGrid(words);
        return TRUE;
    }

    partLabel = in.startLabel(BLOCK_MAP_HEADER_TYPE, "header");
    if (!readPoint(in, "origin", &origin, outProblem) || !readShort(in, &columns, outProblem) ||
        !readShort(in, &rows, outProblem))
    {
        return FALSE;
    }
    in.endLabel(partLabel);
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
    partLabel = in.startLabel(BLOCK_MAP_OFFSETS_TYPE, "offsets");
    for (i = 0; i < blockCount; i++)
    {
        if (!readShort(in, &word, outProblem))
        {
            return FALSE;
        }
        words.add((short)word);
    }
    in.endLabel(partLabel);

    partLabel = in.startLabel(BLOCK_MAP_LISTS_TYPE, "lists");
    while (words.size() < count)
    {
        PersistenceLabel *listLabel = in.startLabel(BLOCK_MAP_LIST_TYPE, "list");
        BOOLEAN ended = FALSE;
        while (!ended && words.size() < count)
        {
            if (!readShort(in, &word, outProblem))
            {
                return FALSE;
            }
            words.add((short)word);
            ended = word == DoomLineBlockGrid::LIST_END;
        }
        in.endLabel(listLabel);
    }
    in.endLabel(partLabel);
    in.endLabel(label);
    *outBlockMap = DoomLineBlockGrid(words);
    return TRUE;
}

BOOLEAN DoomMapPersistence::importReject(PersistenceElement &in, long length, long sectorCount,
                                         DoomSectorReachRejectionTable *outReject, String *outProblem)
{
    const long count = length < 0 ? 0 : length;
    ArrayList<unsigned char> bytes(count);
    PersistenceLabel *label;
    long i;
    long done;
    int status;

    for (i = 0; i < count; i++)
    {
        bytes.add(0);
    }
    // The bits are one matrix, not records: one read of the whole lump (C++ port note: in pieces of READ_PIECE)
    label = in.startLabel(REJECT_TYPE, "reject");
    status = PERSISTENCE_OK;
    for (done = 0; status == PERSISTENCE_OK && done < count; done += READ_PIECE)
    {
        const long piece = count - done < READ_PIECE ? count - done : READ_PIECE;

        status = in.readBytes(&bytes.get(done), 0, (int)piece);
    }
    in.endLabel(label);
    if (!check(status, "read a map lump", outProblem))
    {
        return FALSE;
    }
    *outReject = DoomSectorReachRejectionTable(sectorCount, bytes);
    return TRUE;
}

BOOLEAN DoomMapPersistence::exportThings(PersistenceElement &out, const ArrayList<DoomMapThing> &things,
                                         String *outProblem)
{
    long i;

    for (i = 0; i < things.size(); i++)
    {
        const DoomMapThing &thing = things.get(i);

        if (!writeShort(out, thing.getPosition().x(), outProblem) ||
            !writeShort(out, thing.getPosition().y(), outProblem) ||
            !writeShort(out, thing.getAngle(), outProblem) || !writeShort(out, thing.getType(), outProblem) ||
            !writeShort(out, thing.getFlags(), outProblem))
        {
            return FALSE;
        }
    }
    return TRUE;
}

BOOLEAN DoomMapPersistence::exportVertices(PersistenceElement &out, const ArrayList<Vector2Di> &vertices,
                                           String *outProblem)
{
    long i;

    for (i = 0; i < vertices.size(); i++)
    {
        if (!writeShort(out, vertices.get(i).x(), outProblem) || !writeShort(out, vertices.get(i).y(), outProblem))
        {
            return FALSE;
        }
    }
    return TRUE;
}

BOOLEAN DoomMapPersistence::exportSectors(PersistenceElement &out, const ArrayList<DoomSector> &sectors,
                                          String *outProblem)
{
    long i;

    for (i = 0; i < sectors.size(); i++)
    {
        const DoomSector &sector = sectors.get(i);

        if (!writeShort(out, sector.getFloorHeight(), outProblem) ||
            !writeShort(out, sector.getCeilingHeight(), outProblem) ||
            !writeName(out, sector.getFloorFlat(), outProblem) ||
            !writeName(out, sector.getCeilingFlat(), outProblem) ||
            !writeShort(out, sector.getLightLevel(), outProblem) ||
            !writeShort(out, sector.getSpecial(), outProblem) || !writeShort(out, sector.getTag(), outProblem))
        {
            return FALSE;
        }
    }
    return TRUE;
}

BOOLEAN DoomMapPersistence::exportSideDefs(PersistenceElement &out, const ArrayList<DoomLineSide> &sides,
                                           String *outProblem)
{
    long i;

    for (i = 0; i < sides.size(); i++)
    {
        const DoomLineSide &side = sides.get(i);

        if (!writeShort(out, side.getTextureOffset().x(), outProblem) ||
            !writeShort(out, side.getTextureOffset().y(), outProblem) ||
            !writeName(out, side.getUpperTexture(), outProblem) ||
            !writeName(out, side.getLowerTexture(), outProblem) ||
            !writeName(out, side.getMiddleTexture(), outProblem) || !writeShort(out, side.getSector(), outProblem))
        {
            return FALSE;
        }
    }
    return TRUE;
}

BOOLEAN DoomMapPersistence::exportLineDefs(PersistenceElement &out, const ArrayList<DoomLine> &lines,
                                           String *outProblem)
{
    long i;

    for (i = 0; i < lines.size(); i++)
    {
        const DoomLine &line = lines.get(i);

        if (!writeShort(out, line.getStartVertex(), outProblem) || !writeShort(out, line.getEndVertex(), outProblem) ||
            !writeShort(out, line.getFlags(), outProblem) || !writeShort(out, line.getSpecial(), outProblem) ||
            !writeShort(out, line.getTag(), outProblem) || !writeShort(out, line.getFrontSide(), outProblem) ||
            !writeShort(out, line.getBackSide(), outProblem))
        {
            return FALSE;
        }
    }
    return TRUE;
}

BOOLEAN DoomMapPersistence::exportSegs(PersistenceElement &out, const ArrayList<DoomBspLineSegment> &segs,
                                       String *outProblem)
{
    long i;

    for (i = 0; i < segs.size(); i++)
    {
        const DoomBspLineSegment &seg = segs.get(i);

        if (!writeShort(out, seg.getStartVertex(), outProblem) || !writeShort(out, seg.getEndVertex(), outProblem) ||
            !writeShort(out, seg.getAngle(), outProblem) || !writeShort(out, seg.getLine(), outProblem) ||
            !writeShort(out, seg.getSide(), outProblem) || !writeShort(out, seg.getOffset(), outProblem))
        {
            return FALSE;
        }
    }
    return TRUE;
}

BOOLEAN DoomMapPersistence::exportSubSectors(PersistenceElement &out, const ArrayList<DoomBspLeaf> &subSectors,
                                             String *outProblem)
{
    long i;

    for (i = 0; i < subSectors.size(); i++)
    {
        if (!writeShort(out, subSectors.get(i).getLineSegmentCount(), outProblem) ||
            !writeShort(out, subSectors.get(i).getFirstLineSegment(), outProblem))
        {
            return FALSE;
        }
    }
    return TRUE;
}

BOOLEAN DoomMapPersistence::exportNodes(PersistenceElement &out, const ArrayList<DoomBspNode> &nodes,
                                        String *outProblem)
{
    long i;

    for (i = 0; i < nodes.size(); i++)
    {
        const DoomBspNode &node = nodes.get(i);

        if (!writeShort(out, node.getPartitionOrigin().x(), outProblem) ||
            !writeShort(out, node.getPartitionOrigin().y(), outProblem) ||
            !writeShort(out, node.getPartitionDirection().x(), outProblem) ||
            !writeShort(out, node.getPartitionDirection().y(), outProblem) ||
            !writeBox(out, node.getRightBounds(), outProblem) || !writeBox(out, node.getLeftBounds(), outProblem) ||
            !writeShort(out, node.getRightChild(), outProblem) || !writeShort(out, node.getLeftChild(), outProblem))
        {
            return FALSE;
        }
    }
    return TRUE;
}

BOOLEAN DoomMapPersistence::exportBlockMap(PersistenceElement &out, const DoomLineBlockGrid &blockMap,
                                           String *outProblem)
{
    long i;

    for (i = 0; i < blockMap.getWords().size(); i++)
    {
        if (!writeShort(out, blockMap.getWords().get(i), outProblem))
        {
            return FALSE;
        }
    }
    return TRUE;
}

BOOLEAN DoomMapPersistence::exportReject(PersistenceElement &out, const DoomSectorReachRejectionTable &reject,
                                         String *outProblem)
{
    long i;

    for (i = 0; i < reject.getBytes().size(); i++)
    {
        if (!check(out.writeInt8(reject.getBytes().get(i)), "write a map lump", outProblem))
        {
            return FALSE;
        }
    }
    return TRUE;
}
