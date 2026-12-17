#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMapTestRooms.h"

#include "java/util/ArrayList.txx"

DoomMap DoomMapTestRooms::twoRooms()
{
    ArrayList<Vector2Di> vertices;
    vertices.add(Vector2Di(0, 0));
    vertices.add(Vector2Di(64, 0));
    vertices.add(Vector2Di(128, 0));
    vertices.add(Vector2Di(128, 128));
    vertices.add(Vector2Di(64, 128));
    vertices.add(Vector2Di(0, 128));
    ArrayList<DoomSector> sectors;
    sectors.add(DoomSector(0, 128, String("FLOOR4_8"), String("F_SKY1"), 160, 0, 0));
    sectors.add(DoomSector(-16, 96, String("NUKAGE1"), String("CEIL3_5"), 255, 7, 3));
    ArrayList<DoomLineSide> sides;
    sides.add(DoomLineSide(Vector2Di(0, 0), String("-"), String("STEP1"), String("-"), 1));
    sides.add(DoomLineSide(Vector2Di(8, -4), String("-"), String("-"), String("-"), 0));
    ArrayList<DoomLine> lines;
    lines.add(DoomLine(1, 4, 4, 0, 0, 0, 1));
    ArrayList<DoomBspLineSegment> segs;
    segs.add(DoomBspLineSegment(1, 4, 0x4000, 0, 0, 0));
    segs.add(DoomBspLineSegment(4, 1, -0x4000, 0, 1, 0));
    ArrayList<DoomBspLeaf> subSectors;
    subSectors.add(DoomBspLeaf(1, 0));
    subSectors.add(DoomBspLeaf(1, 1));
    ArrayList<DoomBspNode> nodes;
    nodes.add(DoomBspNode(Vector2Di(64, 0), Vector2Di(0, 128), Bounds2Di(Vector2Di(64, 0), Vector2Di(128, 128)),
                          Bounds2Di(Vector2Di(0, 0), Vector2Di(64, 128)), 0 | DoomBspNode::LEAF_FLAG,
                          1 | DoomBspNode::LEAF_FLAG));
    ArrayList<short> blockWords;
    const short words[] = { 0, 0, 1, 1, 5, 0, 0, -1 };
    for (long i = 0; i < 8; i++)
    {
        blockWords.add(words[i]);
    }
    ArrayList<unsigned char> rejectBytes;
    rejectBytes.add(0x06);
    return DoomMap(String("E1M1"), DoomSkyBackground(String("F_SKY1"), String("SKY1")), vertices,
                   sectors, sides, lines, segs, subSectors, nodes, DoomLineBlockGrid(blockWords),
                   DoomSectorReachRejectionTable(2, rejectBytes));
}
