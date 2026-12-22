#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/scene/doom/DoomMapTestScene.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/media/palette/RGBColorPalette.h"

DoomPicture DoomMapTestScene::picture(long width, long height, long hidden, long hideFrom, long hideTo)
{
    ArrayList<unsigned char> indexes;
    ArrayList<unsigned char> opaque;
    for (long y = 0; y < height; y++)
    {
        for (long x = 0; x < width; x++)
        {
            indexes.add(1);
            opaque.add(x == hidden && y >= hideFrom && y < hideTo ? 0 : 1);
        }
    }
    return DoomPicture(width, height, 0, 0, indexes, opaque);
}

DoomMapMedia *DoomMapTestScene::media()
{
    ArrayList<String> textureNames;
    ArrayList<DoomPicture> textures;
    textureNames.add("UP");
    textures.add(picture(16, 64));
    textureNames.add("LOW");
    textures.add(picture(16, 32));
    textureNames.add("MASK");
    const DoomPicture hidden = picture(4, 8, 1, 0, 8);
    ArrayList<unsigned char> indexes;
    ArrayList<unsigned char> opaque;
    for (long y = 0; y < 8; y++)
    {
        for (long x = 0; x < 4; x++)
        {
            indexes.add(1);
            opaque.add(hidden.isOpaque(x, y) && !(x == 2 && (y == 2 || y == 3)) ? 1 : 0);
        }
    }
    textures.add(DoomPicture(4, 8, 0, 0, indexes, opaque));
    ArrayList<String> flatNames;
    ArrayList<DoomPicture> flats;
    flatNames.add("FLOOR");
    flats.add(picture(64, 64));
    flatNames.add("CEIL");
    flats.add(picture(64, 64));
    return new DoomMapMedia(new RGBColorPalette(), textureNames, textures, flatNames, flats, picture(256, 128));
}

DoomMap DoomMapTestScene::rooms(long flags, const char *middle, long rowOffset, BOOLEAN skyAbove)
{
    ArrayList<Vector2Di> vertices;
    vertices.add(Vector2Di(0, 0));
    vertices.add(Vector2Di(64, 0));
    vertices.add(Vector2Di(128, 0));
    vertices.add(Vector2Di(128, 128));
    vertices.add(Vector2Di(64, 128));
    vertices.add(Vector2Di(0, 128));
    ArrayList<DoomSector> sectors;
    sectors.add(DoomSector(0, 128, String("FLOOR"), String(skyAbove ? "F_SKY1" : "CEIL"), 160, 0, 0));
    sectors.add(DoomSector(16, 96, String("FLOOR"), String(skyAbove ? "F_SKY1" : "CEIL"), 160, 0, 0));
    ArrayList<DoomLineSide> sides;
    sides.add(DoomLineSide(Vector2Di(8, rowOffset), String("UP"), String("LOW"), String(middle), 0));
    sides.add(DoomLineSide(Vector2Di(0, 0), String("-"), String("-"), String("-"), 1));
    ArrayList<DoomLine> lines;
    lines.add(DoomLine(1, 4, DoomLineFlag::TWO_SIDED | flags, 0, 0, 0, 1));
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
    ArrayList<unsigned char> rejectBytes;
    return DoomMap(String("TEST"), DoomSkyBackground(String("F_SKY1"), String("SKY1")), vertices,
                   sectors, sides, lines, segs, subSectors, nodes, DoomLineBlockGrid(blockWords),
                   DoomSectorReachRejectionTable(2, rejectBytes));
}
