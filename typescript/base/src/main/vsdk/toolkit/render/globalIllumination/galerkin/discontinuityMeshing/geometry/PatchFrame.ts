import { Vector2Dd } from "../../../../../mathCore/linealAlgebra/Vector2Dd.js";
import { Vector3Dd } from "../../../../../mathCore/linealAlgebra/Vector3Dd.js";
import type { PlanarFace } from "../../../../../environment/geometry/element/PlanarFace.js";

/**
Orthonormal 2D frame of the plane of a patch: origin at vertex 0, x axis
along edge 0, y axis = normal x x axis. Lengths and angles in the frame are
the ones in space, so the 2D computations of the discontinuity meshing
(splitting, point location, Delaunay quality) are metric, which the (u, v)
parameters of a quadrilateral are not. The vertices of a patch, counter
clockwise around its normal, are counter clockwise in the frame.
Immutable.
*/
export class PatchFrame {
    private readonly origin: Vector3Dd;
    private readonly xAxis: Vector3Dd;
    private readonly yAxis: Vector3Dd;
    private readonly normal: Vector3Dd;

    public constructor(face?: PlanarFace) {
        if (face === undefined) {
            this.origin = new Vector3Dd();
            this.xAxis = new Vector3Dd(1.0, 0.0, 0.0);
            this.yAxis = new Vector3Dd(0.0, 1.0, 0.0);
            this.normal = new Vector3Dd(0.0, 0.0, 1.0);
            return;
        }
        this.origin = face.getPosition(0);
        this.normal = face.getNormal();
        const edge = face.getPosition(1).subtract(this.origin);
        // Remove the normal component, so that the frame is orthonormal even when
        // the stored normal and the edge are not exactly perpendicular
        this.xAxis = edge.subtract(this.normal.multiply(edge.dotProduct(this.normal))).normalizedFast();
        this.yAxis = this.normal.crossProduct(this.xAxis);
    }

    /** Coordinates in the frame of the orthogonal projection of a point on the plane */
    public toPlane(point: Vector3Dd): Vector2Dd {
        const d = point.subtract(this.origin);
        return new Vector2Dd(d.dotProduct(this.xAxis), d.dotProduct(this.yAxis));
    }

    /** Point in space of the frame coordinates */
    public toSpace(point: Vector2Dd): Vector3Dd {
        return this.origin.add(this.xAxis.multiply(point.x())).add(this.yAxis.multiply(point.y()));
    }

    public getOrigin(): Vector3Dd {
        return this.origin;
    }

    public getXAxis(): Vector3Dd {
        return this.xAxis;
    }

    public getYAxis(): Vector3Dd {
        return this.yAxis;
    }

    public getNormal(): Vector3Dd {
        return this.normal;
    }
}
