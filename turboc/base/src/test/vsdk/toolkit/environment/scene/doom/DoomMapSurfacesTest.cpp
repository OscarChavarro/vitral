#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/scene/doom/DoomMapSurfaces.h"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/geometry/doom/wad/WadArchivePersistence.h"
#include "vsdk/toolkit/io/geometry/doom/DoomMapPersistence.h"
#include "vsdk/toolkit/io/image/doom/DoomMapMediaPersistence.h"
#include "vsdk/toolkit/media/RGBColorPalette.h"
#include "vsdk/toolkit/media/doom/DoomMapMedia.h"
#include "vsdk/toolkit/io/geometry/doom/wad/DoomTestWads.h"

/**
The tests of DoomMapSurfaces, with their helpers.
*/
class DoomMapSurfacesTest
{
  protected:
    /**
    A picture of width x height texels, all opaque but the rows from hideFrom
    up to hideTo of the column hidden (every row when hideFrom is 0 and hideTo
    the height)
    */
    static DoomPicture picture(long width, long height, long hidden = -1, long hideFrom = 0, long hideTo = 0);

    /**
    The textures UP (16 x 64), LOW (16 x 32) and MASK (4 x 8: its column 1 is
    transparent, and its column 2 has a hole in the rows 2 and 3), and the
    flats FLOOR and CEIL
    */
    static DoomMapMedia *media();

    /**
    Two rooms split by the line x = 64 from (64, 0) to (64, 128): the room of
    the right (sector 0) has its floor at 0 and its ceiling at 128, the room of
    the left (sector 1) at 16 and 96. The side of sector 0 faces the left room:
    its textures are UP, LOW and the middle texture given, with an offset
    (8, rowOffset). The ceiling of sector 1 may be the sky.
    */
    static DoomMap rooms(long flags, const char *middle, long rowOffset, BOOLEAN skyAbove);

    /**
    The surfaces of the image, in order
    */
    static ArrayList<DoomSurface> surfacesOf(const DoomMapSurfaces &surfaces, const char *image);

    /**
    The vertex and the texel of a quad of a wall: 0 and 1 at its bottom, from its start, 2 and 3 at its top
    */
    static void expectCorner(const DoomSurface &wall, long corner, double z, double column, double row);

    /**
    The surfaces of every map of a WAD file of the tests have their images
    */
    static void expectTheSurfacesHaveTheirImages(const char *fileName);
};

DoomPicture DoomMapSurfacesTest::picture(long width, long height, long hidden, long hideFrom, long hideTo)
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

DoomMapMedia *DoomMapSurfacesTest::media()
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

DoomMap DoomMapSurfacesTest::rooms(long flags, const char *middle, long rowOffset, BOOLEAN skyAbove)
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
                   DoomSectorSightTable(2, rejectBytes));
}

ArrayList<DoomSurface> DoomMapSurfacesTest::surfacesOf(const DoomMapSurfaces &surfaces, const char *image)
{
    ArrayList<DoomSurface> found;
    for (long i = 0; i < surfaces.getSurfaceCount(); i++)
    {
        if (surfaces.getSurface(i).getImage().equals(image))
        {
            found.add(surfaces.getSurface(i));
        }
    }
    return found;
}

void DoomMapSurfacesTest::expectCorner(const DoomSurface &wall, long corner, double z, double column, double row)
{
    if (!EXPECT_DOUBLE_EQ(z, wall.getVertices().get(corner).z()))
    {
        printf("corner %ld\n", (long)(corner));
    }
    if (!EXPECT_DOUBLE_EQ(column, wall.getTexels().get(corner).x))
    {
        printf("corner %ld\n", (long)(corner));
    }
    if (!EXPECT_DOUBLE_EQ(row, wall.getTexels().get(corner).y))
    {
        printf("corner %ld\n", (long)(corner));
    }
}

TEST_F(DoomMapSurfacesTest, PegsTheUpperAndTheLowerPartsAsTheEngine)
{
    // Arrange
    DoomMapMedia *images = media();

    // Action
    const DoomMapSurfaces surfaces(rooms(0, "-", 4, FALSE), *images);

    // Assert: the upper part stands on the ceiling behind (96 + 64), the lower
    // part starts at the floor behind (16), both 4 rows down; the line is 128
    // long and starts at the column 8
    const ArrayList<DoomSurface> upper = surfacesOf(surfaces, "UP");
    const ArrayList<DoomSurface> lower = surfacesOf(surfaces, "LOW");
    ASSERT_EQ(1, upper.size());
    ASSERT_EQ(1, lower.size());
    expectCorner(upper.get(0), 0, 96.0, 8.0, 68.0);
    expectCorner(upper.get(0), 2, 128.0, 136.0, 36.0);
    expectCorner(lower.get(0), 0, 0.0, 8.0, 20.0);
    expectCorner(lower.get(0), 2, 16.0, 136.0, 4.0);
    EXPECT_EQ(DoomSurface::WALL, upper.get(0).getKind());
    // Along the y axis, a bit brighter than the sector
    EXPECT_EQ(160 + DoomMapSurfaces::WALL_CONTRAST, upper.get(0).getLightLevel());
    delete images;
}

TEST_F(DoomMapSurfacesTest, UnpeggedPartsStartAtTheCeilingInFront)
{
    // Arrange
    DoomMapMedia *images = media();

    // Action
    const DoomMapSurfaces surfaces(
        rooms(DoomLineFlag::UPPER_TEXTURE_UNPEGGED | DoomLineFlag::LOWER_TEXTURE_UNPEGGED, "-", 0, FALSE), *images);

    // Assert
    const ArrayList<DoomSurface> upper = surfacesOf(surfaces, "UP");
    const ArrayList<DoomSurface> lower = surfacesOf(surfaces, "LOW");
    ASSERT_EQ(1, upper.size());
    ASSERT_EQ(1, lower.size());
    expectCorner(upper.get(0), 3, 128.0, 8.0, 0.0);
    expectCorner(upper.get(0), 0, 96.0, 8.0, 32.0);
    expectCorner(lower.get(0), 3, 16.0, 8.0, 112.0);
    expectCorner(lower.get(0), 0, 0.0, 8.0, 128.0);
    delete images;
}

TEST_F(DoomMapSurfacesTest, AMaskedTextureIsShownOnceWithItsOpaqueRuns)
{
    // Arrange
    DoomMapMedia *images = media();

    // Action: the texture hangs from the lower ceiling (96)
    const DoomMapSurfaces surfaces(rooms(0, "MASK", 0, FALSE), *images);

    // Assert: columns 8 to 136 of a texture 4 wide: the column 0 of the
    // texture at 8, its column 1 hidden, two runs of its column 2, and its
    // column 3 joined with the column 0 that follows; 8 rows down to 88
    const ArrayList<DoomSurface> masked = surfacesOf(surfaces, "MASK");
    ASSERT_EQ(97, masked.size());
    expectCorner(masked.get(0), 0, 88.0, 8.0, 8.0);
    expectCorner(masked.get(0), 2, 96.0, 9.0, 0.0);
    expectCorner(masked.get(1), 0, 94.0, 10.0, 2.0);
    expectCorner(masked.get(1), 2, 96.0, 11.0, 0.0);
    expectCorner(masked.get(2), 0, 88.0, 10.0, 8.0);
    expectCorner(masked.get(2), 2, 92.0, 11.0, 4.0);
    expectCorner(masked.get(3), 0, 88.0, 11.0, 8.0);
    expectCorner(masked.get(3), 2, 96.0, 13.0, 0.0);
    // The column 13 is 5 map units from the start of the seg, at (64, 0)
    EXPECT_DOUBLE_EQ(5.0, masked.get(3).getVertices().get(1).y());
    delete images;
}

TEST_F(DoomMapSurfacesTest, AnUnpeggedMaskedTextureStandsOnTheHigherFloorCutToTheOpening)
{
    // Arrange
    DoomMapMedia *images = media();

    // Action: from 16 + 8 + 4 down to 16 + 4, the rows 0 to 3 under 24
    const DoomMapSurfaces surfaces(rooms(DoomLineFlag::LOWER_TEXTURE_UNPEGGED, "MASK", 4, FALSE), *images);

    // Assert
    const ArrayList<DoomSurface> masked = surfacesOf(surfaces, "MASK");
    ASSERT_GT(masked.size(), 0);
    expectCorner(masked.get(0), 0, 20.0, 8.0, 8.0);
    expectCorner(masked.get(0), 2, 28.0, 9.0, 0.0);
    delete images;
}

TEST_F(DoomMapSurfacesTest, FlatsAreAlignedToTheGridAndTheSkyIsNotDrawn)
{
    // Arrange
    DoomMapMedia *images = media();

    // Action
    const DoomMapSurfaces plain(rooms(0, "-", 0, FALSE), *images);
    const DoomMapSurfaces sky(rooms(0, "-", 0, TRUE), *images);

    // Assert: a floor and a ceiling for each room; under the sky, no ceilings
    // and no upper part between them
    EXPECT_EQ(2, surfacesOf(plain, "FLOOR").size());
    EXPECT_EQ(2, surfacesOf(plain, "CEIL").size());
    EXPECT_EQ(2, surfacesOf(sky, "FLOOR").size());
    EXPECT_EQ(0, surfacesOf(sky, "F_SKY1").size());
    EXPECT_EQ(0, surfacesOf(sky, "UP").size());
    const ArrayList<DoomSurface> floors = surfacesOf(plain, "FLOOR");
    const DoomSurface &floor = floors.get(0);
    for (long i = 0; i < floor.getVertices().size(); i++)
    {
        EXPECT_DOUBLE_EQ(floor.getVertices().get(i).x(), floor.getTexels().get(i).x);
        EXPECT_DOUBLE_EQ(-floor.getVertices().get(i).y(), floor.getTexels().get(i).y);
    }
    EXPECT_TRUE(floor.isFlat());
    delete images;
}

void DoomMapSurfacesTest::expectTheSurfacesHaveTheirImages(const char *fileName)
{
    // Arrange
    const String path = DoomTestWads::pathOf(fileName);
    FilePersistenceElement *in = FilePersistenceElement::open(path.c_str(), FilePersistenceElement::OPEN_READ);
    if (in == NULL)
    {
        VITRAL_SKIP(DoomTestWads::notFound(fileName).c_str());
    }
    String problem;
    WadDirectory directory;
    ASSERT_TRUE(WadArchivePersistence::importDirectory(*in, &directory, &problem));
    const ArrayList<long> maps = DoomMapPersistence::findMaps(directory);

    for (long m = 0; m < maps.size(); m++)
    {
        // Action
        DoomMap map;
        ASSERT_TRUE(
            DoomMapPersistence::importMap(*in, directory, maps.get(m), DoomSkyBackground("F_SKY1", "SKY1"), &map, &problem));
        DoomMapMedia *images = DoomMapMediaPersistence::importMedia(*in, directory, map, &problem);
        ASSERT_NE((DoomMapMedia *)NULL, images);
        const DoomMapSurfaces surfaces(map, *images);

        // Assert: every image named is in the media
        if (!EXPECT_GT(surfaces.getSurfaceCount(), 0))
        {
            printf("%s\n", map.getName().c_str());
            return;
        }
        for (long i = 0; i < surfaces.getSurfaceCount(); i++)
        {
            const DoomSurface &surface = surfaces.getSurface(i);
            ASSERT_EQ(surface.getVertices().size(), surface.getTexels().size());
            ASSERT_GE(surface.getVertices().size(), 3);
            if (!surface.getImage().isEmpty())
            {
                const DoomPicture &image =
                    surface.isFlat() ? images->getFlat(surface.getImage()) : images->getTexture(surface.getImage());
                if (!EXPECT_FALSE(image.isEmpty()))
                {
                    printf("%s %s\n", map.getName().c_str(), surface.getImage().c_str());
                }
            }
        }
        delete images;
    }
    in->close();
    delete in;
}
TEST_F(DoomMapSurfacesTest, TheSurfacesOfTheMapsOfTheDoomWadHaveTheirImages)
{
    expectTheSurfacesHaveTheirImages("doom.wad");
}

TEST_F(DoomMapSurfacesTest, TheSurfacesOfTheMapsOfTheSharewareWadHaveTheirImages)
{
    expectTheSurfacesHaveTheirImages("doomShareware.wad");
}

VITRAL_TEST_MAIN()
