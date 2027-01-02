import type { ArrayList } from "../../../../../../java/util/ArrayList.js";
import { Vector3Dd } from "../../../../mathCore/linealAlgebra/Vector3Dd.js";

/**
Measures of a convex polygon in space.
Stateless.
*/
export class _ConvexPolygon {
    private constructor() {}

    /** As long as the area, to where its corners are counterclockwise */
    public static areaVectorOf(polygon: ArrayList<Vector3Dd>): Vector3Dd {
        let sum = new Vector3Dd();
        for (let i = 2; i < polygon.size(); i++) {
            const first = polygon.get(i - 1).subtract(polygon.get(0));
            sum = sum.add(first.crossProduct(polygon.get(i).subtract(polygon.get(0))));
        }
        return sum.multiply(0.5);
    }

    public static areaOf(polygon: ArrayList<Vector3Dd>): number {
        return _ConvexPolygon.areaVectorOf(polygon).length();
    }

    public static perimeterOf(polygon: ArrayList<Vector3Dd>): number {
        let length = 0;
        for (let i = 0; i < polygon.size(); i++) {
            length += polygon.get(i).distance(polygon.get((i + 1) % polygon.size()));
        }
        return length;
    }

    public static middleOf(polygon: ArrayList<Vector3Dd>): Vector3Dd {
        let sum = new Vector3Dd();
        for (let i = 0; i < polygon.size(); i++) {
            sum = sum.add(polygon.get(i));
        }
        return sum.multiply(1 / polygon.size());
    }

    /**
    The unit normal of an edge, to out of the polygon and in its plane
    @param normal unit normal of the plane of the polygon, at any of its sides
    */
    public static edgeNormalOf(polygon: ArrayList<Vector3Dd>, edge: number, normal: Vector3Dd): Vector3Dd {
        const along = polygon.get((edge + 1) % polygon.size()).subtract(polygon.get(edge));
        const side = along.crossProduct(normal);
        const sign = _ConvexPolygon.areaVectorOf(polygon).dotProduct(normal) < 0 ? -1 : 1;
        return side.multiply(sign / side.length());
    }
}
