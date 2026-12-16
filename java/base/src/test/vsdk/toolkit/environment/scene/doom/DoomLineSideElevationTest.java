package vsdk.toolkit.environment.scene.doom;

import java.io.File;
import java.io.IOException;

import org.junit.jupiter.api.Assumptions;
import org.junit.jupiter.api.Test;

import vsdk.toolkit.environment.geometry.doom.DoomLineFlag;
import vsdk.toolkit.environment.geometry.doom.DoomMap;
import vsdk.toolkit.environment.geometry.doom.DoomMapDynamicState;
import vsdk.toolkit.environment.geometry.doom.DoomSkyBackground;
import vsdk.toolkit.io.FilePersistenceElement;
import vsdk.toolkit.io.geometry.doom.DoomMapPersistence;
import vsdk.toolkit.io.geometry.doom.wad.DoomTestWads;
import vsdk.toolkit.io.geometry.doom.wad.WadArchivePersistence;
import vsdk.toolkit.io.geometry.doom.wad.WadDirectory;
import vsdk.toolkit.io.image.doom.DoomMapMediaPersistence;
import vsdk.toolkit.media.doom.DoomMapMedia;
import vsdk.toolkit.render.doom.DoomLineSideElevationPainter;

import static vsdk.toolkit.GTestAssertions.expectDoubleEq;
import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectFalse;
import static vsdk.toolkit.GTestAssertions.expectNear;
import static vsdk.toolkit.GTestAssertions.expectTrue;

/**
The tests of DoomLineSideElevation, with the rooms of DoomMapSurfacesTest.
*/
class DoomLineSideElevationTest
{
    private static void expectPlace(DoomLineSideElevationPart part, double start, double end, double bottom, double top)
    {
        expectDoubleEq(start, part.getStart());
        expectDoubleEq(end, part.getEnd());
        expectDoubleEq(bottom, part.getBottom());
        expectDoubleEq(top, part.getTop());
    }

    @Test
    void aSideOfALineOfTwoSidesHasItsUpperAndItsLowerParts()
    {
        // Action
        final DoomLineSideElevation elevation = DoomLineSideElevation.ofLineSide(
            DoomMapSurfacesTest.rooms(0, "-", 4, false), DoomMapSurfacesTest.media(), 0);

        // Assert: as long as the line and as high as the room in front, with the opening from 16 to 96
        expectDoubleEq(128.0, elevation.getLength());
        expectDoubleEq(0.0, elevation.getFloor());
        expectDoubleEq(128.0, elevation.getHeight());
        expectEq(2, elevation.getParts().size());
        final DoomLineSideElevationPart upper = elevation.getParts().get(0);
        expectEq("UP", upper.getImage());
        expectPlace(upper, 0.0, 128.0, 96.0, 128.0);
        expectDoubleEq(8.0, upper.getFirstColumn());
        expectDoubleEq(136.0, upper.getLastColumn());
        expectDoubleEq(68.0, upper.getBottomRow());
        expectDoubleEq(36.0, upper.getTopRow());
        expectFalse(upper.isScrolling());
        expectEq("LOW", elevation.getParts().get(1).getImage());
        expectPlace(elevation.getParts().get(1), 0.0, 128.0, 0.0, 16.0);
    }

    @Test
    void theNamesOfTheTexturesAreAtTheMiddleOfTheirParts()
    {
        // Arrange: the upper part goes from 96 to 128 and the lower one from 0 to 16; the middle has no texture
        final DoomLineSideElevation elevation = DoomLineSideElevation.ofLineSide(
            DoomMapSurfacesTest.rooms(0, "-", 4, false), DoomMapSurfacesTest.media(), 0);
        final int top = DoomLineSideElevationPainter.MARGIN + DoomLineSideElevationPainter.NAME_HEIGHT;

        // Action: with 2 pixels for each map unit, and so small that both names would overlap
        final double[] large = DoomLineSideElevationPainter.calculateTextureNameHeights(elevation, 2.0);
        final double[] small = DoomLineSideElevationPainter.calculateTextureNameHeights(elevation, 0.125);

        // Assert
        expectEq("UP", elevation.getTextureName(DoomMapDynamicState.UPPER));
        expectEq("-", elevation.getTextureName(DoomMapDynamicState.MIDDLE));
        expectEq("LOW", elevation.getTextureName(DoomMapDynamicState.LOWER));
        expectDoubleEq(top + 32.0, large[DoomMapDynamicState.UPPER]);
        expectTrue(Double.isNaN(large[DoomMapDynamicState.MIDDLE]));
        expectDoubleEq(top + 240.0, large[DoomMapDynamicState.LOWER]);
        expectDoubleEq(small[DoomMapDynamicState.UPPER] + DoomLineSideElevationPainter.NAME_STEP,
            small[DoomMapDynamicState.LOWER]);
    }

    @Test
    void theBackSideOfTheStepHasNoParts()
    {
        // Action: the room behind is higher and deeper, so nothing hides it
        final DoomLineSideElevation elevation = DoomLineSideElevation.ofLineSide(
            DoomMapSurfacesTest.rooms(0, "-", 4, false), DoomMapSurfacesTest.media(), 1);

        // Assert
        expectDoubleEq(80.0, elevation.getHeight());
        expectEq(0, elevation.getParts().size());
    }

    @Test
    void aMaskedPartIsInItsPlace()
    {
        // Action: MASK (4 x 8) stands on the higher floor (16)
        final DoomLineSideElevation elevation = DoomLineSideElevation.ofLineSide(
            DoomMapSurfacesTest.rooms(DoomLineFlag.LOWER_TEXTURE_UNPEGGED.getMask(), "MASK", 0, false),
            DoomMapSurfacesTest.media(), 0);

        // Assert: after the upper and the lower parts, its first column from 16 to 24
        final DoomLineSideElevationPart first = elevation.getParts().get(2);
        expectEq("MASK", first.getImage());
        expectPlace(first, 0.0, 1.0, 16.0, 24.0);
        expectDoubleEq(0.0, first.getTopRow());
        expectDoubleEq(8.0, first.getBottomRow());
    }

    @Test
    void theSideThatNoLineHasGivesNone()
    {
        // Action and assert
        expectTrue(DoomLineSideElevation.ofLineSide(DoomMapSurfacesTest.rooms(0, "-", 4, false),
            DoomMapSurfacesTest.media(), 7) == null);
    }

    private static FilePersistenceElement openDoomWad() throws IOException
    {
        final String path = DoomTestWads.pathOf("doom.wad");
        if ( !new File(path).isFile() ) {
            Assumptions.abort(DoomTestWads.notFound("doom.wad"));
        }
        return new FilePersistenceElement(new File(path));
    }

    /**
    E1M1 of doom.wad; the test is aborted without the file
    */
    private static DoomMap firstMap() throws IOException
    {
        FilePersistenceElement in = openDoomWad();
        final WadDirectory directory = WadArchivePersistence.importDirectory(in);
        final DoomMap map = DoomMapPersistence.importMap(in, directory, directory.findLump("E1M1"),
            new DoomSkyBackground("F_SKY1", "SKY1"));
        in.close();
        return map;
    }

    private static DoomMapMedia mediaOf(DoomMap map) throws IOException
    {
        FilePersistenceElement in = openDoomWad();
        final DoomMapMedia media = DoomMapMediaPersistence.importMedia(in, WadArchivePersistence.importDirectory(in),
            map);
        in.close();
        return media;
    }

    @Test
    void theComputersOfE1M1ScrollInTheirFrontSide() throws IOException
    {
        // Arrange
        final DoomMap map = firstMap();
        final DoomMapMedia media = mediaOf(map);

        // Action: the line 348 has the special 48 and the sides 483 and 484
        final DoomLineSideElevation front = DoomLineSideElevation.ofLineSide(map, media, 483);
        final DoomMapSurfaces surfaces = new DoomMapSurfaces(map, media);
        boolean scrollingSurfaces = false;
        for ( int i = 0; i < surfaces.getSurfaceCount(); i++ ) {
            scrollingSurfaces = scrollingSurfaces || surfaces.getSurface(i).isScrolling();
        }

        // Assert
        expectEq("TEKWALL1", front.getParts().get(0).getImage());
        expectTrue(front.getParts().get(0).isScrolling());
        expectTrue(scrollingSurfaces);
        final DoomLineSideElevation still = DoomLineSideElevation.ofLineSide(map, media, 0);
        expectFalse(still.getParts().get(0).isScrolling());
    }

    @Test
    void theNamesOfTheTexturesOfE1M1AreAtTheMiddleOfTheirParts() throws IOException
    {
        // Arrange: the side 161 has STARTAN3 over and under its opening
        final DoomMap map = firstMap();
        final DoomLineSideElevation elevation = DoomLineSideElevation.ofLineSide(map, mediaOf(map), 161);
        final DoomLineSideElevationPart upperPart = elevation.getParts().get(0);
        final DoomLineSideElevationPart lowerPart = elevation.getParts().get(1);
        final int top = DoomLineSideElevationPainter.MARGIN + DoomLineSideElevationPainter.NAME_HEIGHT;

        // Action
        final double[] heights = DoomLineSideElevationPainter.calculateTextureNameHeights(elevation, 2.0);

        // Assert
        expectEq("STARTAN3", elevation.getTextureName(DoomMapDynamicState.UPPER));
        expectEq("-", elevation.getTextureName(DoomMapDynamicState.MIDDLE));
        expectTrue(Double.isNaN(heights[DoomMapDynamicState.MIDDLE]));
        expectNear(top + 2.0 * elevation.getCeiling() - (upperPart.getBottom() + upperPart.getTop()),
            heights[DoomMapDynamicState.UPPER], 1.0e-9);
        expectNear(top + 2.0 * elevation.getCeiling() - (lowerPart.getBottom() + lowerPart.getTop()),
            heights[DoomMapDynamicState.LOWER], 1.0e-9);
    }

    @Test
    void thePartsOfEverySideOfE1M1AreInsideItsWall() throws IOException
    {
        // Arrange
        final DoomMap map = firstMap();
        final DoomMapMedia media = mediaOf(map);

        // Action and assert
        for ( int i = 0; i < map.getLineSides().size(); i++ ) {
            final DoomLineSideElevation elevation = DoomLineSideElevation.ofLineSide(map, media, i);
            for ( int p = 0; p < elevation.getParts().size(); p++ ) {
                final DoomLineSideElevationPart part = elevation.getParts().get(p);
                expectTrue(part.getStart() >= -1.0e-6 && part.getEnd() <= elevation.getLength() + 1.0e-6);
                expectTrue(part.getBottom() >= elevation.getFloor() && part.getTop() <= elevation.getCeiling());
                final double[] r = DoomLineSideElevationPainter.calculateRectangle(elevation, part, 1000, 800);
                expectTrue(r[0] >= 1000 * 0.7 - DoomLineSideElevationPainter.MARGIN - 1.0e-6);
                expectTrue(r[2] <= 1000 - DoomLineSideElevationPainter.MARGIN + 1.0e-6 && r[3] <= 800);
            }
        }
    }
}
