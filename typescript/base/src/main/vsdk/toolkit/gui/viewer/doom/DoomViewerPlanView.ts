import { Vector3Dd } from "../../../mathCore/linealAlgebra/Vector3Dd.js";
import { Camera } from "../../../environment/camera/Camera.js";

/**
Port of `vsdk.toolkit.gui.viewer.doom.DoomViewerPlanView`.

The plan view of a map of the Doom engine: an orthogonal camera that looks straight down, with the north (+Y) up, as
the automap of the game shows the map.
*/
export class DoomViewerPlanView {
    /** The part of the view that the box takes, in the direction in which it fits tighter */
    public static readonly FILL = 0.9;
    /** The distance from the camera to the top of the box and beyond its bottom, in map units */
    public static readonly CLEARANCE = 1000.0;

    private constructor() {}

    /**
    Puts a camera over the center of a box, looking down, with the orthogonal zoom that frames the box in the
    viewport of the camera.
    @param cameraRef the camera to move
    @param minimum the lower corner of the box, in map units
    @param maximum the upper corner of the box, in map units
    */
    /// BORROW: `cameraRef`: valid during the call
    public static frame(cameraRef: Camera, minimum: Vector3Dd, maximum: Vector3Dd): void {
        const center = minimum.add(maximum).multiply(0.5);
        const size = maximum.subtract(minimum);
        const aspect = Math.max(1.0, cameraRef.getViewportXSize()) / Math.max(1.0, cameraRef.getViewportYSize());
        const halfHeight = Math.max(1.0, Math.max(size.y() / 2.0, size.x() / 2.0 / aspect));

        cameraRef.setProjectionMode(Camera.PROJECTION_MODE_ORTHOGONAL);
        cameraRef.setOrthogonalZoom(DoomViewerPlanView.FILL / halfHeight);
        cameraRef.setPosition(new Vector3Dd(center.x(), center.y(), maximum.z() + DoomViewerPlanView.CLEARANCE));
        cameraRef.setUpDirect(new Vector3Dd(0, 1, 0));
        cameraRef.setFocusedPositionMaintainingOrthogonality(center);
        cameraRef.setNearPlaneDistance(1.0);
        cameraRef.setFarPlaneDistance(2.0 * DoomViewerPlanView.CLEARANCE + size.z());
    }
}
