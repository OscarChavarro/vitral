package vsdk.toolkit.gui.gizmo;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.media.calligraphic.Calligraphic2DBuffer;

public final class LightGizmoOmniBillboard {
    private static final int NUMBER_OF_SIDES = 32;
    private static final int NUMBER_OF_RAYS = 8;
    private static final double CIRCLE_RADIUS = 0.2;
    private static final double RAY_INNER_RADIUS = 0.3;
    private static final double RAY_OUTER_RADIUS = 0.5;

    /// Apparent size of the gizmo (its full width), as a fraction of the
    /// smaller dimension of the viewport
    private static final double VIEWPORT_FRACTION = 0.05;

    private LightGizmoOmniBillboard() {
    }

    /**
    Calculates half the size of the gizmo in world units, which is also the
    world radius of its outermost rays. The gizmo keeps a constant apparent
    size in the viewport, so this depends on the distance to the camera.
    This value is shared by the gizmo drawing and by the picking of lights.
    @param cameraRef camera that views the gizmo, or null
    @param position position of the light, in world coordinates
    @param viewportWidth width of the viewport in pixels
    @param viewportHeight height of the viewport in pixels
    @return half the size of the gizmo, in world units
    */
    /// BORROW: `cameraRef`: valid during the call.
    public static double calculateWorldHalfSize(Camera cameraRef,
                                                Vector3Dd position,
                                                int viewportWidth,
                                                int viewportHeight)
    {
        double targetPixels = VIEWPORT_FRACTION
            * Math.min(viewportWidth, viewportHeight);

        if ( cameraRef == null ) {
            return Math.max(0.05, targetPixels / Math.max(viewportHeight, 1));
        }

        if ( cameraRef.getProjectionMode() == Camera.PROJECTION_MODE_ORTHOGONAL ) {
            double worldViewHeight = 2.0 / cameraRef.getOrthogonalZoom();
            double worldPerPixel = worldViewHeight / Math.max(viewportHeight, 1);
            return Math.max(1e-5, 0.5 * targetPixels * worldPerPixel);
        }

        Vector3Dd toLight = position.subtract(cameraRef.getPosition());
        double depth = Math.abs(toLight.dotProduct(cameraRef.getFront()));
        depth = Math.max(depth, cameraRef.getNearPlaneDistance());

        double fovRadians = Math.toRadians(cameraRef.getFov());
        double worldViewHeightAtDepth = 2.0 * depth * Math.tan(fovRadians / 2.0);
        double worldPerPixel = worldViewHeightAtDepth / Math.max(viewportHeight, 1);
        return Math.max(1e-5, 0.5 * targetPixels * worldPerPixel);
    }

    public static Calligraphic2DBuffer createLinePattern()
    {
        Calligraphic2DBuffer lines = new Calligraphic2DBuffer();

        final double cx = 0.5;
        final double cy = 0.5;

        for ( int i = 0; i < NUMBER_OF_SIDES; i++ ) {
            double a0 = 2.0 * Math.PI * i / NUMBER_OF_SIDES;
            double a1 = 2.0 * Math.PI * (i + 1) / NUMBER_OF_SIDES;

            double x0 = cx + CIRCLE_RADIUS * Math.cos(a0);
            double y0 = cy + CIRCLE_RADIUS * Math.sin(a0);
            double x1 = cx + CIRCLE_RADIUS * Math.cos(a1);
            double y1 = cy + CIRCLE_RADIUS * Math.sin(a1);

            lines.add2DLine(x0, y0, x1, y1);
        }

        for ( int i = 0; i < NUMBER_OF_RAYS; i++ ) {
            double a = 2.0 * Math.PI * i / NUMBER_OF_RAYS;

            double x0 = cx + RAY_INNER_RADIUS * Math.cos(a);
            double y0 = cy + RAY_INNER_RADIUS * Math.sin(a);
            double x1 = cx + RAY_OUTER_RADIUS * Math.cos(a);
            double y1 = cy + RAY_OUTER_RADIUS * Math.sin(a);

            lines.add2DLine(new Vector3Dd(x0, y0, 0.0), new Vector3Dd(x1, y1, 0.0));
        }

        return lines;
    }
}
