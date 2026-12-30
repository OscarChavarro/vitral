package vsdk.toolkit.render.gizmo;

import java.util.List;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.gui.KeyEvent;
import vsdk.toolkit.gui.gizmo.InputGizmo;
import vsdk.toolkit.gui.gizmo.RotateGizmo;
import vsdk.toolkit.gui.gizmo.ScaleGizmo;
import vsdk.toolkit.gui.gizmo.TranslateGizmo;
import vsdk.toolkit.gui.viewport.ViewportElementScaler;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.offset;

/**
The primitives in pixels of the 2D presentation of the gizmos.
*/
class Gizmo2DPaintersTest
{
    private static final ColorRgb RED = new ColorRgb(1, 0, 0);
    private static final ColorRgb BLUE = new ColorRgb(0, 0, 1);

    /** Characters of 8 pixels, as high as the size of the font. */
    private static final InputGizmo2DPainter.TextMeasurer MEASURER = new InputGizmo2DPainter.TextMeasurer() {
        @Override
        public int getTextWidth(String text, int fontSize) { return 8 * text.length(); }

        @Override
        public int getTextHeight(int fontSize) { return fontSize; }
    };

    private static void expectVertices(Gizmo2DDrawList.Primitive p, Gizmo2DDrawList.Kind kind, double[] xy)
    {
        assertThat(p.getKind()).isEqualTo(kind);
        assertThat(p.getNumberOfVertices()).isEqualTo(xy.length / 2);
        for ( int i = 0; i < xy.length / 2; i++ ) {
            assertThat(p.getX(i)).as("%d", i).isCloseTo(xy[2 * i], offset(1e-9));
            assertThat(p.getY(i)).as("%d", i).isCloseTo(xy[2 * i + 1], offset(1e-9));
        }
    }

    private static void expectRectangle(Gizmo2DDrawList.Primitive p, double x, double y, double width,
        double height, ColorRgb color)
    {
        double[] xy = {x, y, x + width, y, x + width, y + height, x, y + height};
        expectVertices(p, Gizmo2DDrawList.Kind.POLYGON, xy);
        assertThat(p.isOverlay()).isTrue();
        assertThat(p.getColor().distance(color)).isZero();
    }

    private static Vector3Dd[] points(double[] xyz, int n)
    {
        Vector3Dd[] out = new Vector3Dd[n];
        for ( int i = 0; i < n; i++ ) {
            out[i] = new Vector3Dd(xyz[3 * i], xyz[3 * i + 1], xyz[3 * i + 2]);
        }
        return out;
    }

    @Test
    void given_mixedPrimitives_when_sorted_then_overlaysFollowTheOnesSortedByDepth()
    {
        // 1. Arrange
        Gizmo2DDrawList list = new Gizmo2DDrawList();
        double[] x = {0, 5, 0};
        double[] y = {0, 0, 5};
        list.addOverlayPolygon(x, y, BLUE);
        list.addLine(1, 2, 3, 4, 0.25, RED, 3.0);
        list.addLine(5, 6, 7, 8, 0.75, BLUE, 1.0);
        list.addLine(9, 9, 9, 9, 0.25, BLUE, 1.0);

        // Action
        List<Gizmo2DDrawList.Primitive> primitives = list.getPrimitivesInDrawingOrder();

        // Assert
        assertThat(primitives.size()).isEqualTo(4);
        assertThat(primitives.get(0).getDepth()).isEqualTo(0.75);
        double[] line = {1, 2, 3, 4};
        expectVertices(primitives.get(1), Gizmo2DDrawList.Kind.LINE, line);
        assertThat(primitives.get(1).getWidth()).isEqualTo(3.0);
        assertThat(primitives.get(1).getOpacity()).isEqualTo(1.0);
        assertThat(primitives.get(1).isOverlay()).isFalse();
        assertThat(primitives.get(2).getX(0)).isEqualTo(9.0);
        assertThat(primitives.get(3).isOverlay()).isTrue();

        // Action
        list.clear();

        // Assert
        assertThat(list.isEmpty()).isTrue();
    }

    @Test
    void given_stripsAndFans_when_projected_then_theyAreDividedInPolygons()
    {
        // 1. Arrange
        double[] zigzag = {-0.5, -0.5, 0, -0.5, 0.5, 0, 0, -0.5, 0, 0, 0.5, 0, 0.5, -0.5, 0};
        Vector3Dd[] five = points(zigzag, 5);
        Vector3Dd[] two = points(zigzag, 2);
        Gizmo2DDrawList strip = new Gizmo2DDrawList();
        Gizmo2DDrawList fan = new Gizmo2DDrawList();
        Gizmo2DDrawList fanPolygon = new Gizmo2DDrawList();
        Gizmo2DDrawList triangles = new Gizmo2DDrawList();

        // Action
        new Gizmo2DProjector(new Matrix4x4d(), 100, 200, strip).addStrip(five, RED, 0.5);
        new Gizmo2DProjector(new Matrix4x4d(), 100, 200, strip).addStrip(two, RED, 0.5);
        new Gizmo2DProjector(new Matrix4x4d(), 100, 200, fan).addFanTriangles(five, RED, 0.5);
        new Gizmo2DProjector(new Matrix4x4d(), 100, 200, fanPolygon).addFanAsPolygon(five, RED, 0.5);
        new Gizmo2DProjector(new Matrix4x4d(), 100, 200, fanPolygon).addFanAsPolygon(two, RED, 0.5);
        new Gizmo2DProjector(new Matrix4x4d(), 100, 200, triangles).addTriangles(five, RED, 0.5);

        // Assert: y grows down
        List<Gizmo2DDrawList.Primitive> stripParts = strip.getPrimitivesInDrawingOrder();
        assertThat(stripParts.size()).isEqualTo(2);
        double[] quad = {25, 150, 25, 50, 50, 50, 50, 150};
        expectVertices(stripParts.get(0), Gizmo2DDrawList.Kind.POLYGON, quad);
        assertThat(stripParts.get(0).getOpacity()).isEqualTo(0.5);
        double[] last = {50, 150, 50, 50, 75, 150};
        expectVertices(stripParts.get(1), Gizmo2DDrawList.Kind.POLYGON, last);
        // The second triangle of the fan has its three vertices, although two of its sides overlap
        assertThat(fan.getPrimitivesInDrawingOrder().size()).isEqualTo(3);
        assertThat(fanPolygon.getPrimitivesInDrawingOrder().size()).isEqualTo(1);
        assertThat(fanPolygon.getPrimitivesInDrawingOrder().get(0).getNumberOfVertices()).isEqualTo(5);
        assertThat(triangles.getPrimitivesInDrawingOrder().size()).isEqualTo(1);
        double[] first = {25, 150, 25, 50, 50, 150};
        expectVertices(triangles.getPrimitivesInDrawingOrder().get(0), Gizmo2DDrawList.Kind.POLYGON, first);
    }

    @Test
    void given_elementsThroughTheViewVolume_when_projected_then_theyAreClipped()
    {
        // 1. Arrange
        Gizmo2DDrawList list = new Gizmo2DDrawList();
        Gizmo2DProjector projector = new Gizmo2DProjector(new Matrix4x4d(), 100, 200, list);
        double[] outside = {2, 0, 0, 3, 0, 0, 2, 1, 0};
        
        // Action
        projector.addPolygon(points(outside, 3), RED, 1.0);
        projector.addSegment(new Vector3Dd(2, 0, 0), new Vector3Dd(3, 0, 0), RED, 1, 0);

        // Assert
        assertThat(list.isEmpty()).isTrue();

        // Action
        projector.addSegment(new Vector3Dd(-3, 0, 0.5), new Vector3Dd(0, 0, 0.5), RED, 2, -0.25);

        // Assert
        assertThat(list.getPrimitivesInDrawingOrder().size()).isEqualTo(1);
        Gizmo2DDrawList.Primitive segment = list.getPrimitivesInDrawingOrder().get(0);
        double[] line = {0, 100, 50, 100};
        expectVertices(segment, Gizmo2DDrawList.Kind.LINE, line);
        assertThat(segment.getDepth()).isCloseTo(0.25, offset(1e-12));

        // Action / Assert
        assertThat(projector.projectPoint(new Vector3Dd(0, 0, 1.5))).isNull();
        assertThat(projector.projectPoint(new Vector3Dd(0, 0, -1.5))).isNull();
        double[] pixel = projector.projectPoint(new Vector3Dd(2, 0.5, 0));
        assertThat(pixel[0]).isCloseTo(150, offset(1e-9));
        assertThat(pixel[1]).isCloseTo(50, offset(1e-9));
    }

    @Test
    void given_camera_when_itsTargetIsProjected_then_itIsAtTheCenterOfTheViewport()
    {
        // 1. Arrange
        Camera camera = GizmoPainterFixtures.createCamera();
        Gizmo2DDrawList list = new Gizmo2DDrawList();
        Gizmo2DProjector projector = new Gizmo2DProjector(camera, list);
        
        // Action / Assert: (10, -12, 8) is behind the camera
        double[] pixel = projector.projectPoint(new Vector3Dd(0, 0, 0));
        assertThat(pixel[0]).isCloseTo(200, offset(1e-6));
        assertThat(pixel[1]).isCloseTo(200, offset(1e-6));
        assertThat(projector.projectPoint(new Vector3Dd(10, -12, 8))).isNull();
        assertThat(projector.getGizmo2DDrawList()).isEqualTo(list);
    }

    @Test
    void given_inputGizmo_when_painted_then_itsBoxesAreAtTheLowerRightCorner()
    {
        // 1. Arrange: the reference text, -0.000, is 48 pixels wide
        InputGizmo gizmo = new InputGizmo(2);
        gizmo.setValue(0, 1.5);
        gizmo.setValue(1, -12.25);
        gizmo.setFieldColor(0, RED);
        gizmo.setFieldColor(1, BLUE);
        ViewportElementScaler scaler = GizmoPainterFixtures.createScaler();
        Gizmo2DDrawList list = new Gizmo2DDrawList();

        // Action
        InputGizmo2DPainter.paint(list, gizmo, 400, 300, scaler, MEASURER);

        // Assert: boxes of 56 and 64 x 18 pixels, 4 apart, with a margin of 10
        List<Gizmo2DDrawList.Primitive> primitives = list.getPrimitivesInDrawingOrder();
        assertThat(primitives.size()).isEqualTo(11);
        expectRectangle(primitives.get(0), 266, 272, 56, 1, RED);
        expectRectangle(primitives.get(1), 266, 289, 56, 1, RED);
        expectRectangle(primitives.get(2), 266, 273, 1, 16, RED);
        expectRectangle(primitives.get(3), 321, 273, 1, 16, RED);
        // The first box is the selected one
        expectRectangle(primitives.get(4), 266, 292, 56, 2, RED);
        double[] firstLabel = {274, 288};
        expectVertices(primitives.get(5), Gizmo2DDrawList.Kind.LABEL, firstLabel);
        assertThat(primitives.get(5).getText()).isEqualTo("1.500");
        assertThat(primitives.get(5).getFontSize()).isEqualTo(14);
        expectRectangle(primitives.get(6), 326, 272, 64, 1, BLUE);
        double[] secondLabel = {330, 288};
        expectVertices(primitives.get(10), Gizmo2DDrawList.Kind.LABEL, secondLabel);
        assertThat(primitives.get(10).getText()).isEqualTo("-12.250");
    }

    @Test
    void given_inputGizmoWithDeletedText_when_painted_then_itsBoxIsBlank()
    {
        // 1. Arrange
        InputGizmo gizmo = new InputGizmo(1);
        KeyEvent digit = new KeyEvent();
        digit.setUnicodeId('7');
        KeyEvent backspace = new KeyEvent();
        backspace.setKeycode(KeyEvent.KEY_BACKSPACE);
        gizmo.processKeyPressedEvent(digit);
        gizmo.processKeyPressedEvent(backspace);
        ViewportElementScaler scaler = GizmoPainterFixtures.createScaler();
        Gizmo2DDrawList list = new Gizmo2DDrawList();

        // Action
        InputGizmo2DPainter.paint(list, gizmo, 400, 300, scaler, MEASURER);
        InputGizmo2DPainter.paint(list, null, 400, 300, scaler, MEASURER);

        // Assert
        List<Gizmo2DDrawList.Primitive> primitives = list.getPrimitivesInDrawingOrder();
        assertThat(primitives.size()).isEqualTo(6);
        expectRectangle(primitives.get(0), 334, 272, 56, 1, gizmo.getFieldDisplayColor(0));
        assertThat(primitives.get(5).getText()).isEqualTo(" ");
    }

    @Test
    void given_rotateGizmo_when_painted_then_hasItsRingsAndTheLabelOfItsArc()
    {
        // 1. Arrange
        Camera camera = GizmoPainterFixtures.createCamera();
        ViewportElementScaler scaler = GizmoPainterFixtures.createScaler();
        RotateGizmo gizmo = new RotateGizmo(camera);
        gizmo.setTransformationMatrix(new Matrix4x4d());
        gizmo.setArc(2, new Vector3Dd(1, 0, 0), new Vector3Dd(0, 1, 0),
            Math.toRadians(10), Math.toRadians(45));
        Gizmo2DDrawList list = new Gizmo2DDrawList();
        Gizmo2DDrawList expected = new Gizmo2DDrawList();
        Gizmo2DProjector projector = new Gizmo2DProjector(camera, expected);
        RotateGizmo3DPainter.paint(projector, gizmo);

        // Action
        RotateGizmo2DPainter.paint(list, gizmo, camera, scaler);

        // Assert
        assertThat(expected.isEmpty()).isFalse();
        assertThat(list.getPrimitivesInDrawingOrder().size()).isEqualTo(expected.getPrimitivesInDrawingOrder().size() + 1);
        assertThat(GizmoPainterFixtures.countLabels(list)).isEqualTo(1);

        // Action: without a camera, or a gizmo
        Gizmo2DDrawList empty = new Gizmo2DDrawList();
        RotateGizmo2DPainter.paint(empty, gizmo, null, scaler);
        RotateGizmo2DPainter.paintArcLabel(empty, null, camera, scaler);

        // Assert
        assertThat(empty.isEmpty()).isTrue();
    }

    @Test
    void given_scaleGizmo_when_painted_then_itIsAroundItsOriginInPixels()
    {
        // 1. Arrange
        Camera camera = GizmoPainterFixtures.createCamera();
        ScaleGizmo gizmo = new ScaleGizmo(camera);
        gizmo.setTransformationMatrix(new Matrix4x4d());
        Gizmo2DDrawList list = new Gizmo2DDrawList();
        Gizmo2DDrawList empty = new Gizmo2DDrawList();

        // Action
        ScaleGizmo2DPainter.paint(list, gizmo, camera);
        ScaleGizmo2DPainter.paint(empty, gizmo, null);

        // Assert
        assertThat(empty.isEmpty()).isTrue();
        List<Gizmo2DDrawList.Primitive> primitives = list.getPrimitivesInDrawingOrder();
        assertThat(primitives.size()).isGreaterThan(0);
        double minX = 1e9;
        double maxX = -1e9;
        for ( int i = 0; i < primitives.size(); i++ ) {
            for ( int v = 0; v < primitives.get(i).getNumberOfVertices(); v++ ) {
                minX = Math.min(minX, primitives.get(i).getX(v));
                maxX = Math.max(maxX, primitives.get(i).getX(v));
            }
        }
        // The origin is at the pixel 200
        assertThat(minX).isLessThan(200);
        assertThat(maxX).isGreaterThan(200);
        assertThat(minX).isGreaterThan(0);
        assertThat(maxX).isLessThan(400);
    }

    @Test
    void given_translateGizmoWithPlane_when_painted_then_itsHandleIsATranslucentQuad()
    {
        // 1. Arrange
        Camera camera = GizmoPainterFixtures.createCamera();
        ViewportElementScaler scaler = GizmoPainterFixtures.createScaler();
        int[] planes = {
            TranslateGizmo.XY_PLANE_GROUP, TranslateGizmo.YZ_PLANE_GROUP, TranslateGizmo.XZ_PLANE_GROUP
        };

        for ( int plane = 0; plane < 3; plane++ ) {
            TranslateGizmo gizmo = new TranslateGizmo(camera);
            gizmo.setPersistentSelection(planes[plane]);
            gizmo.setTransformationMatrix(new Matrix4x4d());
            Gizmo2DDrawList list = new Gizmo2DDrawList();
            Gizmo3DDrawList solid = new Gizmo3DDrawList();

            // Action
            TranslateGizmo2DPainter.paint(list, gizmo, camera, scaler);
            TranslateGizmo3DPainter.paint(solid, gizmo);

            // Assert
            List<Gizmo2DDrawList.Primitive> primitives = list.getPrimitivesInDrawingOrder();
            int translucent = 0;
            for ( int i = 0; i < primitives.size(); i++ ) {
                if ( primitives.get(i).getOpacity() < 1 ) {
                    assertThat(primitives.get(i).getNumberOfVertices()).isEqualTo(4);
                    translucent++;
                }
            }
            assertThat(translucent).as("" + plane).isEqualTo(1);
            assertThat(GizmoPainterFixtures.countLabels(list)).as("" + plane).isEqualTo(3);
            // The plane of the handle contains the origin and two axes
            int normalAxis = plane == 0 ? 2 : plane == 1 ? 0 : 1;
            for ( int i = 0; i < solid.getPrimitives().size(); i++ ) {
                Gizmo3DDrawList.Primitive p = solid.getPrimitives().get(i);
                for ( int v = 0; p.isTranslucent() && v < p.getNumberOfVertices(); v++ ) {
                    Vector3Dd position = p.getVertex(v);
                    double[] c = {position.x(), position.y(), position.z()};
                    assertThat(c[normalAxis]).as("" + plane).isCloseTo(0, offset(1e-9));
                }
            }
        }

        // Action: without a gizmo or a camera
        Gizmo2DDrawList empty = new Gizmo2DDrawList();
        TranslateGizmo2DPainter.paint(empty, null, camera, scaler);
        TranslateGizmo2DPainter.paintLabels(empty, null, camera, scaler);
        Gizmo3DDrawList emptySolid = new Gizmo3DDrawList();
        TranslateGizmo3DPainter.paint(emptySolid, null);

        // Assert
        assertThat(empty.isEmpty()).isTrue();
        assertThat(emptySolid.getPrimitives().size()).isZero();
    }
}
