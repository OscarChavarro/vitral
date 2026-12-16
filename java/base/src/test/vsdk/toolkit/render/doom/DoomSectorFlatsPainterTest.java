package vsdk.toolkit.render.doom;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.environment.geometry.doom.DoomSector;
import vsdk.toolkit.environment.geometry.doom.DoomSkyBackground;
import vsdk.toolkit.render.gizmo.Gizmo2DDrawList;
import vsdk.toolkit.render.gizmo.InputGizmo2DPainter;

import static vsdk.toolkit.GTestAssertions.expectDoubleEq;
import static vsdk.toolkit.GTestAssertions.expectEq;

/**
The tests of DoomSectorFlatsPainter.
*/
class DoomSectorFlatsPainterTest
{
    @Test
    void theCeilingIsOverTheFloorInTheUpperLeftCorner()
    {
        // Action
        final double[] ceiling = DoomSectorFlatsPainter.calculateRectangle(DoomSectorFlatsPainter.CEILING, 1000, 500);
        final double[] floor = DoomSectorFlatsPainter.calculateRectangle(DoomSectorFlatsPainter.FLOOR, 1000, 500);

        // Assert: squares of 0.22 of the height, each one under its name
        expectDoubleEq(24.0, ceiling[0]);
        expectDoubleEq(24.0 + 32.0, ceiling[1]);
        expectDoubleEq(24.0 + 110.0, ceiling[2]);
        expectDoubleEq(24.0 + 32.0 + 110.0, ceiling[3]);
        expectDoubleEq(ceiling[3] + 32.0, floor[1]);
        expectDoubleEq(floor[1] + 110.0, floor[3]);
    }

    @Test
    void theNamesSayWhichFlatTheyAre()
    {
        // Arrange
        final DoomSector sector = new DoomSector(0, 128, "FLOOR4_8", "", 160, 0, 0);
        final DoomSkyBackground sky = new DoomSkyBackground("F_SKY1", "SKY1");

        // Action and assert
        expectEq("Ceiling: -", DoomSectorFlatsPainter.getLabel(sector, DoomSectorFlatsPainter.CEILING, sky));
        expectEq("Floor: FLOOR4_8", DoomSectorFlatsPainter.getLabel(sector, DoomSectorFlatsPainter.FLOOR, sky));
    }

    @Test
    void theFlatOfTheSkyShowsTheTextureOfTheSky()
    {
        // Arrange
        final DoomSector sector = new DoomSector(0, 128, "FLOOR4_8", "f_sky1", 160, 0, 0);
        final DoomSkyBackground sky = new DoomSkyBackground("F_SKY1", "SKY1");

        // Action and assert
        expectEq("Ceiling: f_sky1 (sky SKY1)",
            DoomSectorFlatsPainter.getLabel(sector, DoomSectorFlatsPainter.CEILING, sky));
        expectEq("SKY1", DoomSectorFlatsPainter.getImageName(sector, DoomSectorFlatsPainter.CEILING, sky));
        expectEq("FLOOR4_8", DoomSectorFlatsPainter.getImageName(sector, DoomSectorFlatsPainter.FLOOR, sky));
    }

    @Test
    void aWideImageShowsTheSquareOfItsLeft()
    {
        // Action
        final double[] flat = DoomSectorFlatsPainter.calculateTextureCoordinates(64, 64);
        final double[] sky = DoomSectorFlatsPainter.calculateTextureCoordinates(256, 128);

        // Assert
        expectDoubleEq(1.0, flat[2]);
        expectDoubleEq(0.0, flat[3]);
        expectDoubleEq(0.5, sky[2]);
        expectDoubleEq(0.0, sky[3]);
    }

    @Test
    void eachFlatHasItsFrameAndItsName()
    {
        // Arrange
        final Gizmo2DDrawList list = new Gizmo2DDrawList();

        // Action
        DoomSectorFlatsPainter.paintFrame(list, new DoomSector(0, 128, "FLOOR4_8", "CEIL3_5", 160, 0, 0),
            new DoomSkyBackground("F_SKY1", "SKY1"), 1000, 500, new InputGizmo2DPainter.TextMeasurer() {
                @Override
                public int getTextWidth(String text, int fontSize)
                {
                    return 10 * text.length();
                }

                @Override
                public int getTextHeight(int fontSize)
                {
                    return fontSize;
                }
            });

        // Assert: four lines, a black box and a label for each flat
        int lines = 0;
        int labels = 0;
        for ( Gizmo2DDrawList.Primitive primitive : list.getPrimitivesInDrawingOrder() ) {
            if ( primitive.getKind() == Gizmo2DDrawList.Kind.LINE ) {
                lines++;
            }
            if ( primitive.getKind() == Gizmo2DDrawList.Kind.LABEL ) {
                labels++;
            }
        }
        expectEq(8, lines);
        expectEq(2, labels);
    }
}
