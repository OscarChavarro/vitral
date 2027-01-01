import type { Matrix4x4d } from "../mathCore/linealAlgebra/Matrix4x4d.js";
import type { Vector3Dd } from "../mathCore/linealAlgebra/Vector3Dd.js";
import { Vector4Dd } from "../mathCore/linealAlgebra/Vector4Dd.js";
import type { Camera } from "../environment/camera/Camera.js";
import type { Calligraphic2DBuffer } from "../media/calligraphic/Calligraphic2DBuffer.js";
import { HomogeneousPolygonClipper } from "../environment/geometry/geometricProcessing/polygonClippers/homogeneousPolygonClipper/HomogeneousPolygonClipper.js";

/**
Port of `vsdk.toolkit.render.ClipSpaceLineProjector`.

Projects 3D segments to the 2D normalized device coordinates of a camera, as
the geometric stage of a graphics pipeline does before rasterization
[FOLE1992].6: points are transformed by the projection matrix of the camera
(view and view volume), segments are clipped in homogeneous coordinates
against the six planes `-w <= x, y, z <= w` and the perspective division gives
the 2D coordinates.

Clipping in homogeneous space (instead of the canonical perspective volume of
`WireframeRenderer`) works the same for perspective and orthogonal cameras,
and is the same scheme used by `HiddenLineRenderer` to project its lines, so
wireframes and hidden line drawings of a view match (see
`HomogeneousPolygonClipper`).

Java's two `addSegment` overloads are one method with an optional
transformation: `addSegment(out, p0, p1)` and
`addSegment(out, transform, p0, p1)`.
*/
export class ClipSpaceLineProjector {
    private readonly projection: Matrix4x4d;

    /**
    @param cameraRef camera whose view is projected; its viewport size must be
    already updated (it gives the aspect ratio)
    */
    /// BORROW: `cameraRef`: valid during the call
    public constructor(cameraRef: Camera) {
        this.projection = cameraRef.calculateProjectionMatrix();
    }

    /**
    Projects a segment given in world coordinates, or in the coordinates of
    an object when its transformation is given.
    @param outRef buffer receiving the projected segment, if any part of it is
    inside the view volume
    @return true if a segment was added
    */
    /// BORROW: `outRef`: valid during the call
    public addSegment(outRef: Calligraphic2DBuffer, p0: Vector3Dd, p1: Vector3Dd): boolean;
    /// BORROW: `outRef`: valid during the call
    public addSegment(outRef: Calligraphic2DBuffer, transform: Matrix4x4d, p0: Vector3Dd, p1: Vector3Dd): boolean;
    public addSegment(outRef: Calligraphic2DBuffer, a: Vector3Dd | Matrix4x4d, b: Vector3Dd, c?: Vector3Dd): boolean {
        if (c !== undefined) {
            const transform = a as Matrix4x4d;
            return this.addSegment(outRef, transform.multiply(b), transform.multiply(c));
        }
        const clipped = HomogeneousPolygonClipper.clipSegment(
            this.projection.multiply(new Vector4Dd(a as Vector3Dd)),
            this.projection.multiply(new Vector4Dd(b)),
        );
        if (clipped === null) {
            return false;
        }
        const ndc0 = clipped[0]!.dividedByW();
        const ndc1 = clipped[1]!.dividedByW();
        outRef.add2DLine(ndc0.x(), ndc0.y(), ndc1.x(), ndc1.y());
        return true;
    }

    /**
    Projects a point, given in world coordinates, as a degenerate segment.
    @param outRef buffer receiving the projected point, if it is inside the view
    volume
    @param p the point
    @return true if the point was added
    */
    /// BORROW: `outRef`: valid during the call
    public addPoint(outRef: Calligraphic2DBuffer, p: Vector3Dd): boolean {
        const clip = this.projection.multiply(new Vector4Dd(p));

        if (!HomogeneousPolygonClipper.contains(clip)) {
            return false;
        }
        const ndc = clip.dividedByW();
        outRef.add2DLine(ndc.x(), ndc.y(), ndc.x(), ndc.y());
        return true;
    }
}
