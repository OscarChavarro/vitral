package vsdk.toolkit.render.gizmo;

import java.util.ArrayList;

import vsdk.toolkit.common.VSDK;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.common.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.geometry.Geometry;
import vsdk.toolkit.environment.geometry.volume.Arrow;
import vsdk.toolkit.environment.scene.SimpleBody;
import vsdk.toolkit.gui.gizmo.ReferenceFrameGizmo;
import vsdk.toolkit.gui.gizmo.TranslateGizmo;
import vsdk.toolkit.gui.viewport.ViewportElementScaler;

/**
Presents a {@link TranslateGizmo} as 2D primitives (see `Gizmo2DDrawList`):
the primitives of `TranslateGizmo3DPainter`, the same the OpenGL renderers
draw, projected to the pixels of the viewport (see `Gizmo2DProjector`), plus
the labels of the axes next to their tips, which the OpenGL presentations
draw too (see `paintLabels`).
*/
public class TranslateGizmo2DPainter
{
    private static final ColorRgb HIGHLIGHT_COLOR = new ColorRgb(1, 1, 0);
    // Sizes, in pixels, designed for legacy resolutions
    private static final int BASE_LABEL_FONT_SIZE = 14;
    private static final int BASE_LABEL_OFFSET_X = -3;
    private static final int BASE_LABEL_OFFSET_Y = 12;

    private static final ReferenceFrameGizmo AXES = new ReferenceFrameGizmo();

    private TranslateGizmo2DPainter()
    {
    }

    /**
    @param out list receiving the primitives
    @param gizmo gizmo, with its camera and transformation matrix set
    @param camera camera of the viewport, with its viewport size updated
    @param scaler sizes of the elements for the resolution of the screen
    */
    public static void paint(Gizmo2DDrawList out, TranslateGizmo gizmo,
                             Camera camera, ViewportElementScaler scaler)
    {
        if ( out == null || gizmo == null || camera == null ) {
            return;
        }
        Gizmo2DProjector projector = new Gizmo2DProjector(camera, out);
        TranslateGizmo3DPainter.paint(projector, gizmo);
        paintLabels(projector, gizmo, scaler);
    }

    /**
    Adds only the labels of the axes, a little beyond the tip of each one
    (yellow when the axis is highlighted), for the presentations that draw
    the gizmo in 3D (see `TranslateGizmo3DPainter`).
    @param out list receiving the labels
    @param gizmo gizmo, with its camera and transformation matrix set
    @param camera camera of the viewport, with its viewport size updated
    @param scaler sizes of the elements for the resolution of the screen
    */
    public static void paintLabels(Gizmo2DDrawList out, TranslateGizmo gizmo,
                                   Camera camera, ViewportElementScaler scaler)
    {
        if ( out == null || gizmo == null || camera == null ) {
            return;
        }
        paintLabels(new Gizmo2DProjector(camera, out), gizmo, scaler);
    }

    private static void paintLabels(Gizmo2DProjector projector,
                                    TranslateGizmo gizmo,
                                    ViewportElementScaler scaler)
    {
        int fontSize = scaler.scaleSize(BASE_LABEL_FONT_SIZE);
        double offsetX = Math.round(scaler.scaleLength(BASE_LABEL_OFFSET_X));
        double offsetY = Math.round(scaler.scaleLength(BASE_LABEL_OFFSET_Y));
        ArrayList<SimpleBody> things = gizmo.getElements();

        for ( int i = 0; i < things.size() && i < ReferenceFrameGizmo.NUMBER_OF_AXES; i++ ) {
            SimpleBody r = things.get(i);
            Geometry g = r.getGeometry();

            if ( g == null ) {
                continue;
            }
            double tip = 1;
            if ( g instanceof Arrow ) {
                Arrow a = (Arrow)g;
                tip = (a.getHeadLength() + a.getBaseLength()) * 1.1;
            }
            Matrix4x4d R = new Matrix4x4d().translation(r.getPosition())
                .multiply(r.getRotation());
            double[] p = projector.projectPoint(R.multiply(new Vector3Dd(0, 0, tip)));

            if ( p != null ) {
                boolean highlighted = ColorRgb.distance(HIGHLIGHT_COLOR,
                    r.getMaterial().getDiffuse()) < VSDK.EPSILON;

                projector.getGizmo2DDrawList().addOverlayLabel(
                    (int)p[0] + offsetX, (int)p[1] + offsetY, AXES.getAxisLabel(i),
                    highlighted ? HIGHLIGHT_COLOR : AXES.getAxisColor(i),
                    fontSize, Gizmo2DDrawList.Alignment.LOWER_LEFT);
            }
        }
    }
}
