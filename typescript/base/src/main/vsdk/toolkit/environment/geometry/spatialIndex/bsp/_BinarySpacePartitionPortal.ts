import type { ArrayList } from "../../../../../../java/util/ArrayList.js";
import type { Vector3Dd } from "../../../../mathCore/linealAlgebra/Vector3Dd.js";

/**
A link, crossed in one of its two directions.
Immutable.
*/
export class _BinarySpacePartitionPortal {
    private readonly corners: ArrayList<Vector3Dd>;
    private readonly normal: Vector3Dd;
    private readonly distance: number;
    private readonly fromLeaf: number;
    private readonly toLeaf: number;

    /**
    @param normal a unit vector, to the side of the leaf where the portal goes
    @param distance from the origin to its plane, along the normal
    */
    public constructor(
        corners: ArrayList<Vector3Dd>,
        normal: Vector3Dd,
        distance: number,
        fromLeaf: number,
        toLeaf: number,
    ) {
        this.corners = corners;
        this.normal = normal;
        this.distance = distance;
        this.fromLeaf = fromLeaf;
        this.toLeaf = toLeaf;
    }

    public getCorners(): ArrayList<Vector3Dd> {
        return this.corners;
    }

    public getNormal(): Vector3Dd {
        return this.normal;
    }

    public getDistance(): number {
        return this.distance;
    }

    public getFromLeaf(): number {
        return this.fromLeaf;
    }

    public getToLeaf(): number {
        return this.toLeaf;
    }

    /** Something of a polygon is after the portal */
    public hasAfter(polygon: ArrayList<Vector3Dd>, tolerance: number): boolean {
        for (let i = 0; i < polygon.size(); i++) {
            if (polygon.get(i).dotProduct(this.normal) - this.distance > tolerance) {
                return true;
            }
        }
        return false;
    }

    /** Something of a polygon is before the portal */
    public hasBefore(polygon: ArrayList<Vector3Dd>, tolerance: number): boolean {
        for (let i = 0; i < polygon.size(); i++) {
            if (polygon.get(i).dotProduct(this.normal) - this.distance < -tolerance) {
                return true;
            }
        }
        return false;
    }
}
