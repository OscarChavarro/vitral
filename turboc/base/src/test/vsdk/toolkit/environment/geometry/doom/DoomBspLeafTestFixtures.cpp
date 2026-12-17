#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomBspLeafTestFixtures.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/doom/DoomLineSideIndex.h"

DoomMap DoomBspLeafTestFixtures::splitRoom()
{
    static const long walls[6][2] = {{4, 3}, {3, 2}, {2, 1}, {1, 0}, {0, 5}, {5, 4}};
    static const long angles[6] = {0, -0x4000, -0x8000L, -0x8000L, 0x4000, 0};
    long i;

    ArrayList<Vector2Di> vertices;
    vertices.add(Vector2Di(0, 0));
    vertices.add(Vector2Di(64, 0));
    vertices.add(Vector2Di(128, 0));
    vertices.add(Vector2Di(128, 128));
    vertices.add(Vector2Di(64, 128));
    vertices.add(Vector2Di(0, 128));
    ArrayList<DoomSector> sectors;
    sectors.add(DoomSector(0, 128, String("FLOOR4_8"), String("CEIL3_5"), 160, 0, 0));
    ArrayList<DoomLineSide> sides;
    sides.add(DoomLineSide(Vector2Di(0, 0), String("-"), String("-"), String("-"), 0));
    ArrayList<DoomLine> lines;
    ArrayList<DoomBspLineSegment> segs;
    for (i = 0; i < 6; i++)
    {
        lines.add(DoomLine(walls[i][0], walls[i][1], 1, 0, 0, 0, DoomLineSideIndex::NO_SIDE));
        segs.add(DoomBspLineSegment(walls[i][0], walls[i][1], angles[i], i, 0, 0));
    }
    ArrayList<DoomBspLeaf> subSectors;
    subSectors.add(DoomBspLeaf(3, 0));
    subSectors.add(DoomBspLeaf(3, 3));
    ArrayList<DoomBspNode> nodes;
    nodes.add(DoomBspNode(Vector2Di(64, 0), Vector2Di(0, 128), Bounds2Di(Vector2Di(64, 0), Vector2Di(128, 128)),
                          Bounds2Di(Vector2Di(0, 0), Vector2Di(64, 128)), 0 | DoomBspNode::LEAF_FLAG,
                          1 | DoomBspNode::LEAF_FLAG));
    ArrayList<short> blockWords;
    ArrayList<unsigned char> rejectBytes;
    return DoomMap(String("TEST"), DoomSkyBackground(String("F_SKY1"), String("SKY1")), vertices,
                   sectors, sides, lines, segs, subSectors, nodes, DoomLineBlockGrid(blockWords),
                   DoomSectorSightTable(1, rejectBytes));
}
