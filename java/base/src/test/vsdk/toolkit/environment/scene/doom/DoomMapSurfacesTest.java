package vsdk.toolkit.environment.scene.doom;

import java.io.File;
import java.io.IOException;
import java.util.ArrayList;

import org.junit.jupiter.api.Assumptions;
import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Bounds2Di;
import vsdk.toolkit.mathCore.linealAlgebra.Vector2Di;
import vsdk.toolkit.environment.geometry.doom.DoomBspLeaf;
import vsdk.toolkit.environment.geometry.doom.DoomBspLineSegment;
import vsdk.toolkit.environment.geometry.doom.DoomBspNode;
import vsdk.toolkit.environment.geometry.doom.DoomLine;
import vsdk.toolkit.environment.geometry.doom.DoomLineFlag;
import vsdk.toolkit.environment.geometry.doom.DoomLineBlockGrid;
import vsdk.toolkit.environment.geometry.doom.DoomLineSide;
import vsdk.toolkit.environment.geometry.doom.DoomMap;
import vsdk.toolkit.environment.geometry.doom.DoomSector;
import vsdk.toolkit.environment.geometry.doom.DoomSectorReachRejectionTable;
import vsdk.toolkit.environment.geometry.doom.DoomSkyBackground;
import vsdk.toolkit.io.FilePersistenceElement;
import vsdk.toolkit.io.geometry.doom.DoomMapPersistence;
import vsdk.toolkit.io.geometry.doom.wad.DoomTestWads;
import vsdk.toolkit.io.geometry.doom.wad.WadArchivePersistence;
import vsdk.toolkit.io.geometry.doom.wad.WadDirectory;
import vsdk.toolkit.io.image.doom.DoomMapMediaPersistence;
import vsdk.toolkit.media.palette.RGBColorPalette;
import vsdk.toolkit.media.doom.DoomMapMedia;
import vsdk.toolkit.media.doom.DoomPicture;

import static vsdk.toolkit.GTestAssertions.expectDoubleEq;
import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectFalse;
import static vsdk.toolkit.GTestAssertions.expectGe;
import static vsdk.toolkit.GTestAssertions.expectGt;
import static vsdk.toolkit.GTestAssertions.expectTrue;

/**
The tests of DoomMapSurfaces, with their helpers.
*/
public class DoomMapSurfacesTest
{
    /**
    A picture of width x height texels, all opaque but the rows from hideFrom
    up to hideTo of the column hidden (every row when hideFrom is 0 and hideTo
    the height)
    */
    static DoomPicture picture(int width, int height, int hidden, int hideFrom, int hideTo)
    {
        ArrayList<Integer> indexes = new ArrayList<Integer>();
        ArrayList<Integer> opaque = new ArrayList<Integer>();
        for ( int y = 0; y < height; y++ ) {
            for ( int x = 0; x < width; x++ ) {
                indexes.add(1);
                opaque.add(x == hidden && y >= hideFrom && y < hideTo ? 0 : 1);
            }
        }
        return new DoomPicture(width, height, 0, 0, indexes, opaque);
    }

    static DoomPicture picture(int width, int height)
    {
        return picture(width, height, -1, 0, 0);
    }

    /**
    The textures UP (16 x 64), LOW (16 x 32) and MASK (4 x 8: its column 1 is
    transparent, and its column 2 has a hole in the rows 2 and 3), and the
    flats FLOOR and CEIL
    */
    public static DoomMapMedia media()
    {
        ArrayList<String> textureNames = new ArrayList<String>();
        ArrayList<DoomPicture> textures = new ArrayList<DoomPicture>();
        textureNames.add("UP");
        textures.add(picture(16, 64));
        textureNames.add("LOW");
        textures.add(picture(16, 32));
        textureNames.add("MASK");
        final DoomPicture hidden = picture(4, 8, 1, 0, 8);
        ArrayList<Integer> indexes = new ArrayList<Integer>();
        ArrayList<Integer> opaque = new ArrayList<Integer>();
        for ( int y = 0; y < 8; y++ ) {
            for ( int x = 0; x < 4; x++ ) {
                indexes.add(1);
                opaque.add(hidden.isOpaque(x, y) && !(x == 2 && (y == 2 || y == 3)) ? 1 : 0);
            }
        }
        textures.add(new DoomPicture(4, 8, 0, 0, indexes, opaque));
        ArrayList<String> flatNames = new ArrayList<String>();
        ArrayList<DoomPicture> flats = new ArrayList<DoomPicture>();
        flatNames.add("FLOOR");
        flats.add(picture(64, 64));
        flatNames.add("CEIL");
        flats.add(picture(64, 64));
        return new DoomMapMedia(new RGBColorPalette(), textureNames, textures, flatNames, flats, picture(256, 128));
    }

    /**
    Two rooms split by the line x = 64 from (64, 0) to (64, 128): the room of
    the right (sector 0) has its floor at 0 and its ceiling at 128, the room of
    the left (sector 1) at 16 and 96. The side of sector 0 faces the left room:
    its textures are UP, LOW and the middle texture given, with an offset
    (8, rowOffset). The ceiling of sector 1 may be the sky.
    */
    public static DoomMap rooms(int flags, String middle, int rowOffset, boolean skyAbove)
    {
        ArrayList<Vector2Di> vertices = new ArrayList<Vector2Di>();
        vertices.add(new Vector2Di(0, 0));
        vertices.add(new Vector2Di(64, 0));
        vertices.add(new Vector2Di(128, 0));
        vertices.add(new Vector2Di(128, 128));
        vertices.add(new Vector2Di(64, 128));
        vertices.add(new Vector2Di(0, 128));
        ArrayList<DoomSector> sectors = new ArrayList<DoomSector>();
        sectors.add(new DoomSector(0, 128, "FLOOR", skyAbove ? "F_SKY1" : "CEIL", 160, 0, 0));
        sectors.add(new DoomSector(16, 96, "FLOOR", skyAbove ? "F_SKY1" : "CEIL", 160, 0, 0));
        ArrayList<DoomLineSide> sides = new ArrayList<DoomLineSide>();
        sides.add(new DoomLineSide(new Vector2Di(8, rowOffset), "UP", "LOW", middle, 0));
        sides.add(new DoomLineSide(new Vector2Di(0, 0), "-", "-", "-", 1));
        ArrayList<DoomLine> lines = new ArrayList<DoomLine>();
        lines.add(new DoomLine(1, 4, DoomLineFlag.TWO_SIDED.getMask() | flags, 0, 0, 0, 1));
        ArrayList<DoomBspLineSegment> segs = new ArrayList<DoomBspLineSegment>();
        segs.add(new DoomBspLineSegment(1, 4, 0x4000, 0, 0, 0));
        segs.add(new DoomBspLineSegment(4, 1, -0x4000, 0, 1, 0));
        ArrayList<DoomBspLeaf> subSectors = new ArrayList<DoomBspLeaf>();
        subSectors.add(new DoomBspLeaf(1, 0));
        subSectors.add(new DoomBspLeaf(1, 1));
        ArrayList<DoomBspNode> nodes = new ArrayList<DoomBspNode>();
        nodes.add(new DoomBspNode(new Vector2Di(64, 0), new Vector2Di(0, 128),
            new Bounds2Di(new Vector2Di(64, 0), new Vector2Di(128, 128)),
            new Bounds2Di(new Vector2Di(0, 0), new Vector2Di(64, 128)), 0 | DoomBspNode.LEAF_FLAG,
            1 | DoomBspNode.LEAF_FLAG));
        ArrayList<Short> blockWords = new ArrayList<Short>();
        ArrayList<Integer> rejectBytes = new ArrayList<Integer>();
        return new DoomMap("TEST", new DoomSkyBackground("F_SKY1", "SKY1"), vertices, sectors, sides, lines, segs,
            subSectors, nodes, new DoomLineBlockGrid(blockWords), new DoomSectorReachRejectionTable(2, rejectBytes));
    }

    /**
    The surfaces of the image, in order
    */
    static ArrayList<DoomSurface> surfacesOf(DoomMapSurfaces surfaces, String image)
    {
        ArrayList<DoomSurface> found = new ArrayList<DoomSurface>();
        for ( int i = 0; i < surfaces.getSurfaceCount(); i++ ) {
            if ( surfaces.getSurface(i).getImage().equals(image) ) {
                found.add(surfaces.getSurface(i));
            }
        }
        return found;
    }

    /**
    The vertex and the texel of a quad of a wall: 0 and 1 at its bottom, from its start, 2 and 3 at its top
    */
    static void expectCorner(DoomSurface wall, int corner, double z, double column, double row)
    {
        expectDoubleEq(z, wall.getVertices().get(corner).z(), "corner " + corner);
        expectDoubleEq(column, wall.getTexels().get(corner).x(), "corner " + corner);
        expectDoubleEq(row, wall.getTexels().get(corner).y(), "corner " + corner);
    }

    @Test
    void theSurfacesOfASectorAreItsFlatsAndTheWallsThatFaceIt()
    {
        // Arrange
        final DoomMap map = rooms(0, "-", 0, false);
        final DoomMapMedia images = media();

        // Action
        final DoomMapSurfaces right = DoomMapSurfaces.ofSector(map, images, 0);
        final DoomMapSurfaces left = DoomMapSurfaces.ofSector(map, images, 1);

        // Assert: the right room has its floor, its ceiling and the upper and lower parts of the wall that faces it;
        // the left room only its floor and its ceiling, as nothing of the wall faces it
        expectEq(4, right.getSurfaceCount());
        expectEq(1, surfacesOf(right, "FLOOR").size());
        expectEq(1, surfacesOf(right, "CEIL").size());
        expectEq(1, surfacesOf(right, "UP").size());
        expectEq(1, surfacesOf(right, "LOW").size());
        expectDoubleEq(0.0, surfacesOf(right, "FLOOR").get(0).getVertices().get(0).z(), "floor");
        expectEq(2, left.getSurfaceCount());
        expectDoubleEq(16.0, surfacesOf(left, "FLOOR").get(0).getVertices().get(0).z(), "floor");
        expectDoubleEq(96.0, surfacesOf(left, "CEIL").get(0).getVertices().get(0).z(), "ceiling");
    }

    @Test
    void theMapWithoutASectorHasAllTheOtherSurfaces()
    {
        // Arrange
        final DoomMap map = rooms(0, "-", 0, false);
        final DoomMapMedia images = media();

        // Action
        final DoomMapSurfaces whole = new DoomMapSurfaces(map, images);
        final DoomMapSurfaces withoutRight = DoomMapSurfaces.withoutSector(map, images, 0);
        final DoomMapSurfaces withoutLeft = DoomMapSurfaces.withoutSector(map, images, 1);

        // Assert: each one is the whole map less the surfaces of its sector
        expectEq(6, whole.getSurfaceCount());
        expectEq(2, withoutRight.getSurfaceCount());
        expectEq(0, surfacesOf(withoutRight, "UP").size());
        expectDoubleEq(16.0, surfacesOf(withoutRight, "FLOOR").get(0).getVertices().get(0).z(), "floor");
        expectEq(4, withoutLeft.getSurfaceCount());
        expectEq(1, surfacesOf(withoutLeft, "LOW").size());
    }

    @Test
    void given_twoRooms_when_surfacesOfSomeSectors_then_theyAreThoseOfEachSectorAndTheRestIsWithout()
    {
        // Arrange
        final DoomMap map = rooms(0, "-", 0, false);
        final DoomMapMedia images = media();
        ArrayList<Integer> right = new ArrayList<Integer>();
        right.add(0);
        ArrayList<Integer> both = new ArrayList<Integer>();
        both.add(1);
        both.add(0);
        both.add(7);

        // Action
        final DoomMapSurfaces ofRight = DoomMapSurfaces.ofSectors(map, images, right);
        final DoomMapSurfaces ofBoth = DoomMapSurfaces.ofSectors(map, images, both);
        final DoomMapSurfaces withoutRight = DoomMapSurfaces.withoutSectors(map, images, right);
        final DoomMapSurfaces withoutBoth = DoomMapSurfaces.withoutSectors(map, images, both);

        // Assert: as ofSector and withoutSector for one sector; a sector out of the map is ignored
        expectEq(4, ofRight.getSurfaceCount());
        expectEq(6, ofBoth.getSurfaceCount());
        expectEq(2, withoutRight.getSurfaceCount());
        expectEq(0, withoutBoth.getSurfaceCount());
    }

    @Test
    void pegsTheUpperAndTheLowerPartsAsTheEngine()
    {
        // Arrange
        DoomMapMedia images = media();

        // Action
        final DoomMapSurfaces surfaces = new DoomMapSurfaces(rooms(0, "-", 4, false), images);

        // Assert: the upper part stands on the ceiling behind (96 + 64), the lower
        // part starts at the floor behind (16), both 4 rows down; the line is 128
        // long and starts at the column 8
        final ArrayList<DoomSurface> upper = surfacesOf(surfaces, "UP");
        final ArrayList<DoomSurface> lower = surfacesOf(surfaces, "LOW");
        expectEq(1, upper.size());
        expectEq(1, lower.size());
        expectCorner(upper.get(0), 0, 96.0, 8.0, 68.0);
        expectCorner(upper.get(0), 2, 128.0, 136.0, 36.0);
        expectCorner(lower.get(0), 0, 0.0, 8.0, 20.0);
        expectCorner(lower.get(0), 2, 16.0, 136.0, 4.0);
        expectEq(DoomSurface.WALL, upper.get(0).getKind());
        // Along the y axis, a bit brighter than the sector
        expectEq(160 + DoomMapSurfaces.WALL_CONTRAST, upper.get(0).getLightLevel());
    }

    @Test
    void unpeggedPartsStartAtTheCeilingInFront()
    {
        // Arrange
        DoomMapMedia images = media();

        // Action
        final DoomMapSurfaces surfaces = new DoomMapSurfaces(
            rooms(DoomLineFlag.UPPER_TEXTURE_UNPEGGED.getMask() | DoomLineFlag.LOWER_TEXTURE_UNPEGGED.getMask(), "-", 0,
                false), images);

        // Assert
        final ArrayList<DoomSurface> upper = surfacesOf(surfaces, "UP");
        final ArrayList<DoomSurface> lower = surfacesOf(surfaces, "LOW");
        expectEq(1, upper.size());
        expectEq(1, lower.size());
        expectCorner(upper.get(0), 3, 128.0, 8.0, 0.0);
        expectCorner(upper.get(0), 0, 96.0, 8.0, 32.0);
        expectCorner(lower.get(0), 3, 16.0, 8.0, 112.0);
        expectCorner(lower.get(0), 0, 0.0, 8.0, 128.0);
    }

    @Test
    void aMaskedTextureIsShownOnceWithItsOpaqueRuns()
    {
        // Arrange
        DoomMapMedia images = media();

        // Action: the texture hangs from the lower ceiling (96)
        final DoomMapSurfaces surfaces = new DoomMapSurfaces(rooms(0, "MASK", 0, false), images);

        // Assert: columns 8 to 136 of a texture 4 wide: the column 0 of the
        // texture at 8, its column 1 hidden, two runs of its column 2, and its
        // column 3 joined with the column 0 that follows; 8 rows down to 88
        final ArrayList<DoomSurface> masked = surfacesOf(surfaces, "MASK");
        expectEq(97, masked.size());
        expectCorner(masked.get(0), 0, 88.0, 8.0, 8.0);
        expectCorner(masked.get(0), 2, 96.0, 9.0, 0.0);
        expectCorner(masked.get(1), 0, 94.0, 10.0, 2.0);
        expectCorner(masked.get(1), 2, 96.0, 11.0, 0.0);
        expectCorner(masked.get(2), 0, 88.0, 10.0, 8.0);
        expectCorner(masked.get(2), 2, 92.0, 11.0, 4.0);
        expectCorner(masked.get(3), 0, 88.0, 11.0, 8.0);
        expectCorner(masked.get(3), 2, 96.0, 13.0, 0.0);
        // The column 13 is 5 map units from the start of the seg, at (64, 0)
        expectDoubleEq(5.0, masked.get(3).getVertices().get(1).y());
    }

    @Test
    void anUnpeggedMaskedTextureStandsOnTheHigherFloorCutToTheOpening()
    {
        // Arrange
        DoomMapMedia images = media();

        // Action: from 16 + 8 + 4 down to 16 + 4, the rows 0 to 3 under 24
        final DoomMapSurfaces surfaces =
            new DoomMapSurfaces(rooms(DoomLineFlag.LOWER_TEXTURE_UNPEGGED.getMask(), "MASK", 4, false), images);

        // Assert
        final ArrayList<DoomSurface> masked = surfacesOf(surfaces, "MASK");
        expectGt(masked.size(), 0);
        expectCorner(masked.get(0), 0, 20.0, 8.0, 8.0);
        expectCorner(masked.get(0), 2, 28.0, 9.0, 0.0);
    }

    @Test
    void flatsAreAlignedToTheGridAndTheSkyIsNotDrawn()
    {
        // Arrange
        DoomMapMedia images = media();

        // Action
        final DoomMapSurfaces plain = new DoomMapSurfaces(rooms(0, "-", 0, false), images);
        final DoomMapSurfaces sky = new DoomMapSurfaces(rooms(0, "-", 0, true), images);

        // Assert: a floor and a ceiling for each room; under the sky, no ceilings
        // and no upper part between them
        expectEq(2, surfacesOf(plain, "FLOOR").size());
        expectEq(2, surfacesOf(plain, "CEIL").size());
        expectEq(2, surfacesOf(sky, "FLOOR").size());
        expectEq(0, surfacesOf(sky, "F_SKY1").size());
        expectEq(0, surfacesOf(sky, "UP").size());
        final ArrayList<DoomSurface> floors = surfacesOf(plain, "FLOOR");
        final DoomSurface floor = floors.get(0);
        for ( int i = 0; i < floor.getVertices().size(); i++ ) {
            expectDoubleEq(floor.getVertices().get(i).x(), floor.getTexels().get(i).x());
            expectDoubleEq(-floor.getVertices().get(i).y(), floor.getTexels().get(i).y());
        }
        expectTrue(floor.isFlat());
    }

    /**
    The surfaces of every map of a WAD file of the tests have their images
    */
    static void expectTheSurfacesHaveTheirImages(String fileName) throws IOException
    {
        // Arrange
        final String path = DoomTestWads.pathOf(fileName);
        if ( !new File(path).isFile() ) {
            Assumptions.abort(DoomTestWads.notFound(fileName));
        }
        FilePersistenceElement in = new FilePersistenceElement(new File(path));
        final WadDirectory directory = WadArchivePersistence.importDirectory(in);
        final ArrayList<Integer> maps = DoomMapPersistence.findMaps(directory);

        for ( int m = 0; m < maps.size(); m++ ) {
            // Action
            final DoomMap map = DoomMapPersistence.importMap(in, directory, maps.get(m),
                new DoomSkyBackground("F_SKY1", "SKY1"));
            DoomMapMedia images = DoomMapMediaPersistence.importMedia(in, directory, map);
            final DoomMapSurfaces surfaces = new DoomMapSurfaces(map, images);

            // Assert: every image named is in the media
            expectGt(surfaces.getSurfaceCount(), 0, map.getName());
            for ( int i = 0; i < surfaces.getSurfaceCount(); i++ ) {
                final DoomSurface surface = surfaces.getSurface(i);
                expectEq(surface.getVertices().size(), surface.getTexels().size());
                expectGe(surface.getVertices().size(), 3);
                if ( !surface.getImage().isEmpty() ) {
                    final DoomPicture image = surface.isFlat() ? images.getFlat(surface.getImage()) :
                        images.getTexture(surface.getImage());
                    expectFalse(image.isEmpty(), map.getName() + " " + surface.getImage());
                }
            }
        }
        in.close();
    }

    @Test
    void theSurfacesOfTheMapsOfTheDoomWadHaveTheirImages() throws IOException
    {
        expectTheSurfacesHaveTheirImages("doom.wad");
    }

    @Test
    void theSurfacesOfTheMapsOfTheSharewareWadHaveTheirImages() throws IOException
    {
        expectTheSurfacesHaveTheirImages("doomShareware.wad");
    }

    @Test
    void theSurfacesOfSomeLeavesAreTheirFlatsAndTheWallsOfTheirSegs()
    {
        // Arrange: the leaf 0 is the right room, with the seg that faces it
        final DoomMap map = rooms(0, "-", 0, false);
        final DoomMapMedia images = media();
        ArrayList<Integer> right = new ArrayList<Integer>();
        right.add(0);
        ArrayList<Integer> both = new ArrayList<Integer>();
        both.add(0);
        both.add(1);

        // Action
        final DoomMapSurfaces ofRight = DoomMapSurfaces.ofLeaves(map, images, right);
        final DoomMapSurfaces withoutRight = DoomMapSurfaces.withoutLeaves(map, images, right);
        final DoomMapSurfaces withoutBoth = DoomMapSurfaces.withoutLeaves(map, images, both);

        // Assert: as the sector of the right room, and the rest of the map
        expectEq(4, ofRight.getSurfaceCount());
        expectEq(1, surfacesOf(ofRight, "UP").size());
        expectEq(1, surfacesOf(ofRight, "LOW").size());
        expectEq(2, withoutRight.getSurfaceCount());
        expectDoubleEq(16.0, surfacesOf(withoutRight, "FLOOR").get(0).getVertices().get(0).z(), "floor");
        expectEq(0, withoutBoth.getSurfaceCount());
    }
}
