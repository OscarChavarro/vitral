package vsdk.toolkit.render.gizmo;

import java.util.ArrayList;

import vsdk.toolkit.common.VSDK;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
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

    /// OWN: read-only gizmo of this class; lives as long as the program.
    private static final ReferenceFrameGizmo AXES = new ReferenceFrameGizmo();

    private TranslateGizmo2DPainter()
    {
    }

    /**
    @param outRef list receiving the primitives
    @param gizmoRef gizmo, with its camera and transformation matrix set
    @param cameraRef camera of the viewport, with its viewport size updated
    @param scalerRef sizes of the elements for the resolution of the screen
    */
    /// BORROW: `outRef`: kept in attribute `gizmo2DDrawListRef` (see its owner).
    /// BORROW: `gizmoRef`, `cameraRef`, `scalerRef`: valid during the call.
    public static void paint(Gizmo2DDrawList outRef, TranslateGizmo gizmoRef,
                             Camera cameraRef, ViewportElementScaler scalerRef)
    {
        if ( outRef == null || gizmoRef == null || cameraRef == null ) {
            return;
        }
        Gizmo2DProjector projector = new Gizmo2DProjector(cameraRef, outRef);
        TranslateGizmo3DPainter.paint(projector, gizmoRef);
        paintLabels(projector, gizmoRef, scalerRef);
    }

    /**
    Adds only the labels of the axes, a little beyond the tip of each one
    (yellow when the axis is highlighted), for the presentations that draw
    the gizmo in 3D (see `TranslateGizmo3DPainter`).
    @param outRef list receiving the labels
    @param gizmoRef gizmo, with its camera and transformation matrix set
    @param cameraRef camera of the viewport, with its viewport size updated
    @param scalerRef sizes of the elements for the resolution of the screen
    */
    /// BORROW: `outRef`: kept in attribute `gizmo2DDrawListRef` (see its owner).
    /// BORROW: `gizmoRef`, `cameraRef`, `scalerRef`: valid during the call.
    public static void paintLabels(Gizmo2DDrawList outRef, TranslateGizmo gizmoRef,
                                   Camera cameraRef, ViewportElementScaler scalerRef)
    {
        if ( outRef == null || gizmoRef == null || cameraRef == null ) {
            return;
        }
        paintLabels(new Gizmo2DProjector(cameraRef, outRef), gizmoRef, scalerRef);
    }

    /// BORROW: `gizmoRef`, `scalerRef`: valid during the call.
    private static void paintLabels(Gizmo2DProjector projector,
                                    TranslateGizmo gizmoRef,
                                    ViewportElementScaler scalerRef)
    {
        int fontSize = scalerRef.scaleSize(BASE_LABEL_FONT_SIZE);
        double offsetX = Math.round(scalerRef.scaleLength(BASE_LABEL_OFFSET_X));
        double offsetY = Math.round(scalerRef.scaleLength(BASE_LABEL_OFFSET_Y));
        ArrayList<SimpleBody> things = gizmoRef.getElements();

        for ( int i = 0; i < things.size() && i < ReferenceFrameGizmo.NUMBER_OF_AXES; i++ ) {
            /// BORROW: element of `things`; valid in this method.
            SimpleBody rRef = things.get(i);
            /// BORROW: result of `SceneSolid.getGeometry`; valid in this method.
            Geometry gRef = rRef.getGeometry();

            if ( gRef == null ) {
                continue;
            }
            double tip = 1;
            if ( gRef instanceof Arrow ) {
                /// BORROW: `gRef`; valid in this method.
                Arrow aRef = (Arrow)gRef;
                tip = (aRef.getHeadLength() + aRef.getBaseLength()) * 1.1;
            }
            Matrix4x4d R = new Matrix4x4d().translation(rRef.getPosition())
                .multiply(rRef.getRotation());
            double[] p = projector.projectPoint(R.multiply(new Vector3Dd(0, 0, tip)));

            if ( p != null ) {
                boolean highlighted = ColorRgb.distance(HIGHLIGHT_COLOR,
                    rRef.getMaterial().getDiffuse()) < VSDK.EPSILON;

                projector.getGizmo2DDrawList().addOverlayLabel(
                    (int)p[0] + offsetX, (int)p[1] + offsetY, AXES.getAxisLabel(i),
                    highlighted ? HIGHLIGHT_COLOR : AXES.getAxisColor(i),
                    fontSize, Gizmo2DDrawList.Alignment.LOWER_LEFT);
            }
        }
    }
}
