import { Vector3Dd } from "../../../common/linealAlgebra/Vector3Dd.js";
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
    @param camera the camera to move
    @param minimum the lower corner of the box, in map units
    @param maximum the upper corner of the box, in map units
    */
    public static frame(camera: Camera, minimum: Vector3Dd, maximum: Vector3Dd): void {
        const center = minimum.add(maximum).multiply(0.5);
        const size = maximum.subtract(minimum);
        const aspect = Math.max(1.0, camera.getViewportXSize()) / Math.max(1.0, camera.getViewportYSize());
        const halfHeight = Math.max(1.0, Math.max(size.y() / 2.0, size.x() / 2.0 / aspect));

        camera.setProjectionMode(Camera.PROJECTION_MODE_ORTHOGONAL);
        camera.setOrthogonalZoom(DoomViewerPlanView.FILL / halfHeight);
        camera.setPosition(new Vector3Dd(center.x(), center.y(), maximum.z() + DoomViewerPlanView.CLEARANCE));
        camera.setUpDirect(new Vector3Dd(0, 1, 0));
        camera.setFocusedPositionMaintainingOrthogonality(center);
        camera.setNearPlaneDistance(1.0);
        camera.setFarPlaneDistance(2.0 * DoomViewerPlanView.CLEARANCE + size.z());
    }
}
