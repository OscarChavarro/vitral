package vsdk.toolkit.gui.viewer.doom;

// VSDK classes
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.camera.Camera;

/**
The plan view of a map of the Doom engine: an orthogonal camera that looks straight down, with the north (+Y) up, as
the automap of the game shows the map.
*/
public final class DoomViewerPlanView
{
    /// The part of the view that the box takes, in the direction in which it fits tighter
    public static final double FILL = 0.9;
    /// The distance from the camera to the top of the box and beyond its bottom, in map units
    public static final double CLEARANCE = 1000.0;

    private DoomViewerPlanView()
    {
    }

    /**
    Puts a camera over the center of a box, looking down, with the orthogonal zoom that frames the box in the
    viewport of the camera.
    @param cameraRef the camera to move
    @param minimum the lower corner of the box, in map units
    @param maximum the upper corner of the box, in map units
    */
    /// BORROW: `cameraRef`: valid during the call.
    public static void frame(Camera cameraRef, Vector3Dd minimum, Vector3Dd maximum)
    {
        final Vector3Dd center = minimum.add(maximum).multiply(0.5);
        final Vector3Dd size = maximum.subtract(minimum);
        final double aspect = Math.max(1.0, cameraRef.getViewportXSize()) / Math.max(1.0, cameraRef.getViewportYSize());
        final double halfHeight = Math.max(1.0, Math.max(size.y() / 2.0, size.x() / 2.0 / aspect));

        cameraRef.setProjectionMode(Camera.PROJECTION_MODE_ORTHOGONAL);
        cameraRef.setOrthogonalZoom(FILL / halfHeight);
        cameraRef.setPosition(new Vector3Dd(center.x(), center.y(), maximum.z() + CLEARANCE));
        cameraRef.setUpDirect(new Vector3Dd(0, 1, 0));
        cameraRef.setFocusedPositionMaintainingOrthogonality(center);
        cameraRef.setNearPlaneDistance(1.0);
        cameraRef.setFarPlaneDistance(2.0 * CLEARANCE + size.z());
    }
}
