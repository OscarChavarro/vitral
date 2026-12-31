import type { ArrayList } from "../../../../../../java/util/ArrayList.js";
import type { Vector3Dd } from "../../../../mathCore/linealAlgebra/Vector3Dd.js";

/**
A side of a `BinarySpacePartitionCell`: a convex polygon over a plane, whose
unit normal points out of the cell, `normal . p = distance`.
*/
export class _BinarySpacePartitionWall {
    private readonly normal: Vector3Dd;
    private readonly distance: number;
    private readonly planeIndex: number;
    private readonly polygon: ArrayList<Vector3Dd>;

    public constructor(normal: Vector3Dd, distance: number, planeIndex: number, polygon: ArrayList<Vector3Dd>) {
        this.normal = normal;
        this.distance = distance;
        this.planeIndex = planeIndex;
        this.polygon = polygon;
    }

    public getNormal(): Vector3Dd {
        return this.normal;
    }

    public getDistance(): number {
        return this.distance;
    }

    public getPlaneIndex(): number {
        return this.planeIndex;
    }

    public getPolygon(): ArrayList<Vector3Dd> {
        return this.polygon;
    }
}
