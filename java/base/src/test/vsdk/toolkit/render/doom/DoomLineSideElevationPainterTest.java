package vsdk.toolkit.render.doom;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.environment.geometry.doom.DoomMapDynamicState;
import vsdk.toolkit.environment.scene.doom.DoomLineSideElevationPart;
import vsdk.toolkit.mathCore.linealAlgebra.Vector2Di;
import vsdk.toolkit.environment.geometry.doom.DoomBspLeaf;
import vsdk.toolkit.environment.geometry.doom.DoomBspLineSegment;
import vsdk.toolkit.environment.geometry.doom.DoomBspNode;
import vsdk.toolkit.environment.geometry.doom.DoomLineBlockGrid;
import vsdk.toolkit.environment.geometry.doom.DoomLineSide;
import vsdk.toolkit.environment.geometry.doom.DoomMap;
import vsdk.toolkit.environment.geometry.doom.DoomSectorReachRejectionTable;
import vsdk.toolkit.environment.geometry.doom.DoomSkyBackground;
import vsdk.toolkit.environment.scene.doom.DoomLineSideElevation;
import vsdk.toolkit.environment.scene.doom.DoomMapSurfacesTest;
import vsdk.toolkit.render.gizmo.Gizmo2DDrawList;
import vsdk.toolkit.render.gizmo.InputGizmo2DPainter;
import java.util.List;
import java.util.ArrayList;

import static vsdk.toolkit.GTestAssertions.expectDoubleEq;
import static vsdk.toolkit.GTestAssertions.expectEq;

/**
The tests of DoomLineSideElevationPainter.
*/
class DoomLineSideElevationPainterTest
{
    private static DoomLineSideElevationPart part(boolean scrolling)
    {
        return new DoomLineSideElevationPart("WALL", 0.0, 64.0, 0.0, 32.0, 8.0, 72.0, 48.0, 16.0, scrolling,
            DoomMapDynamicState.MIDDLE);
    }

    @Test
    void theRowsOfTheTextureGoUp()
    {
        // Action
        final double[] uv = DoomLineSideElevationPainter.calculateTextureCoordinates(part(false), 64, 128, 40);

        // Assert: a part that does not scroll ignores the tic
        expectDoubleEq(8.0 / 64.0, uv[0]);
        expectDoubleEq(1.0 - 16.0 / 128.0, uv[1]);
        expectDoubleEq(72.0 / 64.0, uv[2]);
        expectDoubleEq(1.0 - 48.0 / 128.0, uv[3]);
    }

    @Test
    void aScrollingPartIsOneColumnFurtherAtEachTic()
    {
        // Action and assert: it starts again with the width of the texture
        expectDoubleEq(18.0 / 64.0,
            DoomLineSideElevationPainter.calculateTextureCoordinates(part(true), 64, 128, 10)[0]);
        expectDoubleEq(18.0 / 64.0,
            DoomLineSideElevationPainter.calculateTextureCoordinates(part(true), 64, 128, 74)[0]);
    }

    /** A font whose characters have all the same width */
    private record FixedMeasurer(int width) implements InputGizmo2DPainter.TextMeasurer
    {
        @Override
        public int getTextWidth(String text, int fontSize)
        {
            return width * text.length();
        }

        @Override
        public int getTextHeight(int fontSize)
        {
            return fontSize;
        }
    }

    private static void expectRectangle(double[] r, double left, double top, double right, double bottom)
    {
        expectDoubleEq(left, r[0]);
        expectDoubleEq(top, r[1]);
        expectDoubleEq(right, r[2]);
        expectDoubleEq(bottom, r[3]);
    }

    private static void expectBox(Gizmo2DDrawList.Primitive box, double left, double top, double right,
                                  double bottom, double gray)
    {
        expectEq(4, box.getNumberOfVertices());
        expectRectangle(new double[] {box.getX(0), box.getY(0), box.getX(2), box.getY(2)}, left, top, right, bottom);
        expectDoubleEq(gray, box.getColor().getR());
        expectDoubleEq(gray, box.getColor().getG());
        expectDoubleEq(gray, box.getColor().getB());
    }

    private static void expectLabel(Gizmo2DDrawList.Primitive label, String text, double x, double y)
    {
        expectEq(text, label.getText());
        expectDoubleEq(x, label.getX(0));
        expectDoubleEq(y, label.getY(0));
    }

    /** The side of the lower room of DoomMapSurfacesTest: parts from 96 to 128 and from 0 to 16 */
    private static DoomLineSideElevation step()
    {
        return DoomLineSideElevation.ofLineSide(DoomMapSurfacesTest.rooms(0, "-", 4, false),
            DoomMapSurfacesTest.media(), 0);
    }

    private static DoomMap roomsWithoutTextures()
    {
        final DoomMap map = DoomMapSurfacesTest.rooms(0, "-", 4, false);
        final ArrayList<DoomLineSide> sides = new ArrayList<DoomLineSide>();
        for ( int i = 0; i < 2; i++ ) {
            sides.add(new DoomLineSide(new Vector2Di(0, 0), "-", "-", "-", i));
        }
        return new DoomMap("TEST", new DoomSkyBackground("F_SKY1", "SKY1"), map.getVertices(), map.getSectors(),
            sides, map.getLines(), new ArrayList<DoomBspLineSegment>(), new ArrayList<DoomBspLeaf>(),
            new ArrayList<DoomBspNode>(), new DoomLineBlockGrid(new ArrayList<Short>()),
            new DoomSectorReachRejectionTable(2, new ArrayList<Integer>()));
    }

    @Test
    void theWallIsAtTheUpperRightCornerWithTheProportionsOfTheMap()
    {
        // Arrange: 128 x 128 map units in 30 % of 800 pixels, 1.875 pixels each
        final DoomLineSideElevation elevation = step();

        // Action
        final double[] upper =
            DoomLineSideElevationPainter.calculateRectangle(elevation, elevation.getParts().get(0), 800, 600);
        final double[] lower =
            DoomLineSideElevationPainter.calculateRectangle(elevation, elevation.getParts().get(1), 800, 600);

        // Assert: the upper part from 96 to 128 and the lower one from 0 to 16
        expectRectangle(upper, 536.0, 56.0, 776.0, 116.0);
        expectRectangle(lower, 536.0, 266.0, 776.0, 296.0);
        // In a low viewport it is as high as its 60 %
        expectDoubleEq(120.0 / 128.0, DoomLineSideElevationPainter.getScale(elevation, 2000, 200));
    }

    @Test
    void theBackgroundIsBlackAndGrayWhereATextureIsMissing()
    {
        // Arrange
        final DoomLineSideElevation bare = DoomLineSideElevation.ofLineSide(roomsWithoutTextures(),
            DoomMapSurfacesTest.media(), 0);
        final Gizmo2DDrawList out = new Gizmo2DDrawList();
        final Gizmo2DDrawList bareOut = new Gizmo2DDrawList();

        // Action
        DoomLineSideElevationPainter.paintBackground(out, step(), 800, 600);
        DoomLineSideElevationPainter.paintBackground(bareOut, bare, 800, 600);

        // Assert
        expectEq(1, out.getPrimitivesInDrawingOrder().size());
        expectBox(out.getPrimitivesInDrawingOrder().get(0), 536.0, 56.0, 776.0, 296.0, 0.0);
        expectEq(3, bareOut.getPrimitivesInDrawingOrder().size());
        expectBox(bareOut.getPrimitivesInDrawingOrder().get(0), 536.0, 56.0, 776.0, 296.0, 0.0);
        expectBox(bareOut.getPrimitivesInDrawingOrder().get(1), 536.0, 56.0, 776.0, 116.0, 0.35);
        expectBox(bareOut.getPrimitivesInDrawingOrder().get(2), 536.0, 266.0, 776.0, 296.0, 0.35);
    }

    @Test
    void theFrameHasItsNameAndTheNamesOfItsTextures()
    {
        // Arrange
        final Gizmo2DDrawList out = new Gizmo2DDrawList();
        final Gizmo2DDrawList wide = new Gizmo2DDrawList();

        // Action
        DoomLineSideElevationPainter.paintFrame(out, step(), 800, 600, new FixedMeasurer(10));
        DoomLineSideElevationPainter.paintFrame(wide, step(), 800, 600, new FixedMeasurer(20));

        // Assert: four sides, the name of 21 characters over their middle, and the names of two parts on black boxes
        final List<Gizmo2DDrawList.Primitive> p = out.getPrimitivesInDrawingOrder();
        expectEq(9, p.size());
        for ( int i = 0; i < 4; i++ ) {
            expectEq(Gizmo2DDrawList.Kind.LINE, p.get(i).getKind());
            expectDoubleEq(3.0, p.get(i).getWidth());
            expectDoubleEq(p.get((i + 1) % 4).getX(0), p.get(i).getX(1));
            expectDoubleEq(p.get((i + 1) % 4).getY(0), p.get(i).getY(1));
        }
        expectLabel(p.get(4), "sideDef[0]  128 x 128", 656.0, 40.0);
        expectBox(p.get(5), 502.0, 73.0, 530.0, 99.0, 0.0);
        expectLabel(p.get(6), "UP", 516.0, 86.0);
        expectLabel(p.get(8), "LOW", 511.0, 281.0);
        // A name wider than the wall ends with it, to stay in the viewport
        expectLabel(wide.getPrimitivesInDrawingOrder().get(4), "sideDef[0]  128 x 128", 776.0 - 210.0, 40.0);
    }

    @Test
    void aSideWithoutPartsSaysItIsAnOpening()
    {
        // Arrange: the back side of the step, 80 map units high
        final DoomLineSideElevation elevation = DoomLineSideElevation.ofLineSide(
            DoomMapSurfacesTest.rooms(0, "-", 4, false), DoomMapSurfacesTest.media(), 1);
        final Gizmo2DDrawList out = new Gizmo2DDrawList();

        // Action
        DoomLineSideElevationPainter.paintFrame(out, elevation, 800, 600, new FixedMeasurer(10));

        // Assert
        final List<Gizmo2DDrawList.Primitive> p = out.getPrimitivesInDrawingOrder();
        expectEq(6, p.size());
        expectLabel(p.get(4), "sideDef[1]  128 x 80", 656.0, 40.0);
        expectLabel(p.get(5), "opening", 656.0, 56.0 + 75.0);
    }
}
