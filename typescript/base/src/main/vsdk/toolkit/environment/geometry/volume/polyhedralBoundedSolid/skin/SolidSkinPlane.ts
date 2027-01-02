import { Math as JavaMath } from "../../../../../../../java/lang/Math.js";
import type { ArrayList } from "../../../../../../../java/util/ArrayList.js";
import { Vector2Dd } from "../../../../../mathCore/linealAlgebra/Vector2Dd.js";
import { Vector3Dd } from "../../../../../mathCore/linealAlgebra/Vector3Dd.js";

/**
The plane of a face with its own coordinates: seen from the side of the
normal they are counterclockwise. In a vertical plane, the first one is
horizontal.
*/
export class SolidSkinPlane {
    /// Two normals are the same one when the sine of their angle is less than this
    private static readonly ANGLE_TOLERANCE = 1.0e-6;

    private readonly normal: Vector3Dd;
    private readonly axisU: Vector3Dd;
    private readonly axisV: Vector3Dd;
    private readonly origin: Vector3Dd;

    /**
    @param normal of length 1
    */
    public constructor(normal: Vector3Dd, point: Vector3Dd) {
        this.normal = normal;
        const horizontal = new Vector3Dd(-normal.y(), normal.x(), 0.0);
        this.axisU =
            horizontal.length() > SolidSkinPlane.ANGLE_TOLERANCE
                ? horizontal.normalized()
                : new Vector3Dd(1.0, 0.0, 0.0);
        this.axisV = normal.crossProduct(this.axisU);
        this.origin = normal.multiply(normal.dotProduct(point));
    }

    /**
    @return the unit normal of a polygon that is counterclockwise from its side
    */
    /// BORROW: `polygon`: valid during the call.
    public static normalOf(polygon: ArrayList<Vector3Dd>): Vector3Dd {
        return SolidSkinPlane.doubleAreaOf(polygon).normalized();
    }

    /**
    @param loops the contour of a face and the ones of its holes, which turn to
    the other side, in any order
    @return the unit normal of the face
    */
    /// BORROW: `loops`: valid during the call.
    public static normalOfLoops(loops: ArrayList<ArrayList<Vector3Dd>>): Vector3Dd {
        let sum = new Vector3Dd();
        for (let i = 0; i < loops.size(); i++) {
            sum = sum.add(SolidSkinPlane.doubleAreaOf(loops.get(i)));
        }
        return sum.normalized();
    }

    /// BORROW: `polygon`: valid during the call.
    private static doubleAreaOf(polygon: ArrayList<Vector3Dd>): Vector3Dd {
        let sum = new Vector3Dd();
        for (let i = 2; i < polygon.size(); i++) {
            const first = polygon.get(i - 1).subtract(polygon.get(0));
            const second = polygon.get(i).subtract(polygon.get(0));
            sum = sum.add(first.crossProduct(second));
        }
        return sum;
    }

    public project(point: Vector3Dd): Vector2Dd {
        const offset = point.subtract(this.origin);
        return new Vector2Dd(offset.dotProduct(this.axisU), offset.dotProduct(this.axisV));
    }

    public unproject(point: Vector2Dd): Vector3Dd {
        return this.origin.add(this.axisU.multiply(point.x())).add(this.axisV.multiply(point.y()));
    }

    /**
    @return how far the point is from the plane, positive at the side of the normal
    */
    public signedDistance(point: Vector3Dd): number {
        return point.subtract(this.origin).dotProduct(this.normal);
    }

    /**
    @return whether a polygon is in this plane and looks to the same side
    */
    /// BORROW: `polygon`: valid during the call.
    public hasPolygon(polygon: ArrayList<Vector3Dd>, polygonNormal: Vector3Dd, tolerance: number): boolean {
        if (
            this.normal.dotProduct(polygonNormal) < 0.0 ||
            this.normal.crossProduct(polygonNormal).length() > SolidSkinPlane.ANGLE_TOLERANCE
        ) {
            return false;
        }
        for (let i = 0; i < polygon.size(); i++) {
            if (JavaMath.abs(this.signedDistance(polygon.get(i))) > tolerance) {
                return false;
            }
        }
        return true;
    }

    public getNormal(): Vector3Dd {
        return this.normal;
    }
}
