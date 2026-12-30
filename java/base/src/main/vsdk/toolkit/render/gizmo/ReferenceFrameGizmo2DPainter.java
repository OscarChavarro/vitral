package vsdk.toolkit.render.gizmo;

import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.gui.gizmo.ReferenceFrameGizmo;
import vsdk.toolkit.gui.viewport.ViewportElementScaler;

/**
Presents a {@link ReferenceFrameGizmo} as 2D primitives (see
`Gizmo2DDrawList`) at the lower left corner of a viewport: the axes of
`ReferenceFrameGizmo3DPainter`, the same the OpenGL renderers draw, and the
label of each axis, with its color, at its end (which the OpenGL
presentations draw too, see `paintLabels`).
*/
public class ReferenceFrameGizmo2DPainter
{
    // Size, in pixels, designed for legacy resolutions; a bit smaller than
    // the titles of the viewports
    private static final int BASE_LABEL_FONT_SIZE = 12;

    private ReferenceFrameGizmo2DPainter()
    {
    }

    /**
    @param gizmoRef gizmo to present
    @param viewportWidth width of the viewport, in pixels
    @param viewportHeight height of the viewport, in pixels
    @return the matrix that takes the canonical space of the gizmo to the
    clip space of the viewport, so the square `[-1, 1]` in X and Y covers the
    area of the gizmo, at the lower left corner of the viewport
    */
    /// BORROW: `gizmoRef`: valid during the call.
    public static Matrix4x4d calculateAreaProjection(ReferenceFrameGizmo gizmoRef,
                                                     int viewportWidth,
                                                     int viewportHeight)
    {
        double sx = (double)gizmoRef.getSizeInPixels() / viewportWidth;
        double sy = (double)gizmoRef.getSizeInPixels() / viewportHeight;

        return Matrix4x4d.identityMatrix()
            .withVal(0, 0, sx).withVal(0, 3, sx - 1.0)
            .withVal(1, 1, sy).withVal(1, 3, sy - 1.0);
    }

    /**
    @param outRef list receiving the primitives
    @param gizmoRef gizmo to present
    @param cameraRotation rotation of the camera that views the gizmo, as
    given by `Camera.getRotation()`
    @param viewportWidth width of the viewport, in pixels
    @param viewportHeight height of the viewport, in pixels
    @param scalerRef sizes of the elements for the resolution of the screen
    */
    /// BORROW: `outRef`: kept in attribute `gizmo2DDrawListRef` (see its owner).
    /// BORROW: `gizmoRef`, `scalerRef`: valid during the call.
    public static void paint(Gizmo2DDrawList outRef, ReferenceFrameGizmo gizmoRef,
                             Matrix4x4d cameraRotation, int viewportWidth,
                             int viewportHeight, ViewportElementScaler scalerRef)
    {
        if ( outRef == null || gizmoRef == null || cameraRotation == null ) {
            return;
        }
        ReferenceFrameGizmo3DPainter.paint(new Gizmo2DProjector(
            calculateAreaProjection(gizmoRef, viewportWidth, viewportHeight),
            viewportWidth, viewportHeight, outRef), gizmoRef, cameraRotation);
        paintLabels(outRef, gizmoRef, cameraRotation, viewportHeight, scalerRef);
    }

    /**
    Adds only the labels of the axes, with their lower left corner at the
    end of each axis.
    @param outRef list receiving the labels
    @param gizmoRef gizmo to present
    @param cameraRotation rotation of the camera that views the gizmo, as
    given by `Camera.getRotation()`
    @param viewportHeight height of the viewport, in pixels
    @param scalerRef sizes of the elements for the resolution of the screen
    */
    /// BORROW: `outRef`, `gizmoRef`, `scalerRef`: valid during the call.
    public static void paintLabels(Gizmo2DDrawList outRef, ReferenceFrameGizmo gizmoRef,
                                   Matrix4x4d cameraRotation, int viewportHeight,
                                   ViewportElementScaler scalerRef)
    {
        if ( outRef == null || gizmoRef == null || cameraRotation == null ||
             !gizmoRef.isVisible() ) {
            return;
        }
        Matrix4x4d orientation = gizmoRef.estimateOrientation(cameraRotation);
        int size = gizmoRef.getSizeInPixels();
        int fontSize = scalerRef.scaleSize(BASE_LABEL_FONT_SIZE);

        for ( int axis = 0; axis < ReferenceFrameGizmo.NUMBER_OF_AXES; axis++ ) {
            Vector3Dd p = orientation.multiply(gizmoRef.getLabelPosition(axis));
            // Canonical space [-1, 1] covers the area of the gizmo
            outRef.addOverlayLabel((p.x() + 1) * size / 2,
                viewportHeight - (p.y() + 1) * size / 2,
                gizmoRef.getAxisLabel(axis), gizmoRef.getAxisColor(axis), fontSize,
                Gizmo2DDrawList.Alignment.LOWER_LEFT);
        }
    }
}
