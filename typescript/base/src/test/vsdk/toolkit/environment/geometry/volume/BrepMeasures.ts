import type { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import type { PolyhedralBoundedSolid } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.js";

/** Measures of a boundary representation, independent of the library. */
export class BrepMeasures {
    /** Volume with sign: positive when the faces look outwards. */
    public static volume(solid: PolyhedralBoundedSolid): number {
        let sum = 0;
        BrepMeasures.visitEdges(solid, (loopStart, start, end) => {
            sum += loopStart.dotProduct(start.crossProduct(end)) / 6;
        });
        return sum;
    }

    public static maximumZ(solid: PolyhedralBoundedSolid): number {
        let result = Number.NEGATIVE_INFINITY;
        BrepMeasures.visitEdges(solid, (_loopStart, start) => {
            result = Math.max(result, start.z());
        });
        return result;
    }

    private static visitEdges(
        solid: PolyhedralBoundedSolid,
        visitor: (loopStart: Vector3Dd, start: Vector3Dd, end: Vector3Dd) => void,
    ): void {
        for (let i = 0; i < solid.getPolygonsList().size(); i++) {
            const face = solid.getPolygonsList().get(i)!;
            for (let j = 0; j < face.getBoundariesList().size(); j++) {
                const first = face.getBoundariesList().get(j)!.getBoundaryStartHalfEdge()!;
                let he = first;
                do {
                    visitor(
                        first.getStartingVertex()!.getPosition(),
                        he.getStartingVertex()!.getPosition(),
                        he.next()!.getStartingVertex()!.getPosition(),
                    );
                    he = he.next()!;
                } while (he !== first);
            }
        }
    }
}
