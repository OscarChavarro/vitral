import { Math as JavaMath } from "../../../../../java/lang/Math.js";
import type { Camera } from "../../../environment/camera/Camera.js";
import { Matrix4x4d } from "../../../mathCore/linealAlgebra/Matrix4x4d.js";
import { Vector3Dd } from "../../../mathCore/linealAlgebra/Vector3Dd.js";
import { WrlTransformDecomposition } from "./WrlTransformDecomposition.js";

/**
Conversion between a VRML `Viewpoint` (6.53) and a VITRAL `Camera`. It
depends on `Camera` only, not on the VRML document classes, so that
applications that write viewpoints by themselves can use it.

A Viewpoint looks along -Z with +Y up, rotated by its `orientation` (axis
and angle) and placed at its `position`, in the coordinates of its parent
nodes. Its `fieldOfView` (radians) is the angle of the smaller side of the
view, while the `fov` of a `Camera` (degrees) is always the vertical one:
both meet through the aspect of the camera's viewport.
*/
export class WrlCameraMapping {
    private static readonly DEFAULT_FIELD_OF_VIEW: number = 0.785398;

    /**
    Aims the camera as the Viewpoint: its position, orientation and field
    of view. Projection mode, near and far distances and viewport stay.
    @param placement from the coordinates of the Viewpoint to the ones of
    the camera; it may scale and shear, but must not be singular
    */
    /// BORROW: `cameraRef`: valid during the call
    public static applyViewpoint(
        position: Vector3Dd,
        axis: Vector3Dd,
        angle: number,
        fieldOfView: number,
        placement: Matrix4x4d,
        cameraRef: Camera,
    ): void {
        let rotation: Matrix4x4d = new Matrix4x4d().axisRotation(angle, axis);
        let front: Vector3Dd = WrlCameraMapping.direction(
            placement,
            WrlCameraMapping.direction(rotation, new Vector3Dd(0, 0, -1)),
        ).normalized();
        let up: Vector3Dd = WrlCameraMapping.orthogonalTo(
            WrlCameraMapping.direction(placement, WrlCameraMapping.direction(rotation, new Vector3Dd(0, 1, 0))),
            front,
        );
        let where: Vector3Dd = placement.multiply(position);

        cameraRef.setPosition(where);
        cameraRef.setFocusedPositionDirect(where.add(front));
        cameraRef.setUpDirect(up);
        cameraRef.setLeftDirect(up.crossProduct(front));
        cameraRef.setFov(WrlCameraMapping.verticalDegrees(fieldOfView, WrlCameraMapping.aspectOf(cameraRef)));
        cameraRef.updateVectors();
    }

    /**
    The Viewpoint that shows what the camera shows.
    @param toViewpoint from the coordinates of the camera to the ones the
    Viewpoint is written in
    @param axisRef a unit axis; (0, 0, 1) for no rotation
    @param angleRef in [0, pi]
    */
    /// BORROW: `positionRef`, `axisRef`, `angleRef`, `fieldOfViewRef`: valid during the call
    public static computeViewpoint(
        camera: Camera,
        toViewpoint: Matrix4x4d,
        positionRef: Vector3Dd[],
        axisRef: Vector3Dd[],
        angleRef: Float64Array,
        fieldOfViewRef: Float64Array,
    ): void {
        let front: Vector3Dd = WrlCameraMapping.direction(toViewpoint, camera.getFront()).normalized();
        let up: Vector3Dd = WrlCameraMapping.orthogonalTo(
            WrlCameraMapping.direction(toViewpoint, camera.getUp()),
            front,
        );
        let right: Vector3Dd = front.crossProduct(up);

        // The rotation that takes +X, +Y and -Z of the Viewpoint to right, up and front
        let rotation: Matrix4x4d = new Matrix4x4d()
            .withVal(0, 0, right.x())
            .withVal(0, 1, up.x())
            .withVal(0, 2, -front.x())
            .withVal(1, 0, right.y())
            .withVal(1, 1, up.y())
            .withVal(1, 2, -front.y())
            .withVal(2, 0, right.z())
            .withVal(2, 1, up.z())
            .withVal(2, 2, -front.z());
        WrlTransformDecomposition.axisAngleOf(rotation, axisRef, angleRef);
        positionRef[0] = toViewpoint.multiply(camera.getPosition());
        fieldOfViewRef[0] = WrlCameraMapping.fieldOfViewOf(camera.getFov(), WrlCameraMapping.aspectOf(camera));
    }

    /**
    Vertical field of view in degrees, of a VRML fieldOfView seen through a viewport of that aspect (width / height)
    */
    public static verticalDegrees(fieldOfView: number, aspect: number): number {
        let vertical: number = fieldOfView;
        if (aspect < 1.0) {
            // The width is the smaller side
            vertical = 2.0 * JavaMath.atan(JavaMath.tan(fieldOfView / 2.0) / aspect);
        }
        return (vertical * 180.0) / Math.PI;
    }

    /**
    The VRML fieldOfView of a vertical field of view in degrees and a viewport aspect
    */
    public static fieldOfViewOf(verticalDegrees: number, aspect: number): number {
        let vertical: number = (verticalDegrees * Math.PI) / 180.0;
        if (aspect < 1.0) {
            return 2.0 * JavaMath.atan(JavaMath.tan(vertical / 2.0) * aspect);
        }
        return vertical;
    }

    /**
    45 degrees, the default of Viewpoint
    */
    public static getDefaultFieldOfView(): number {
        return WrlCameraMapping.DEFAULT_FIELD_OF_VIEW;
    }

    private static aspectOf(camera: Camera): number {
        let width: number = camera.getViewportXSize();
        let height: number = camera.getViewportYSize();
        return (width < 1.0 ? 1.0 : width) / (height < 1.0 ? 1.0 : height);
    }

    /**
    A direction through the linear part of an affine map (column vectors, as `multiply`)
    */
    private static direction(map: Matrix4x4d, v: Vector3Dd): Vector3Dd {
        return map.withoutTranslation().multiply(v);
    }

    /**
    a without its component along the unit vector b, normalized
    */
    private static orthogonalTo(a: Vector3Dd, b: Vector3Dd): Vector3Dd {
        return a.subtract(b.multiply(a.dotProduct(b))).normalized();
    }
}
