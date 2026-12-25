import type { Ray } from "../../../../environment/geometry/element/Ray.js";
import type { GalerkinFaceTable } from "../hierarchicalModel/GalerkinFaceTable.js";
import { GalerkinOccluderTest } from "./GalerkinOccluderTest.js";
import type { GalerkinRayExclusions } from "./GalerkinRayExclusions.js";

/**
The last faces (face indices of the GalerkinFaceTable) that blocked a shadow
ray of a form factor computation, tested first by the next shadow rays.
Mutable, owned by one form factor computation.
*/
export class ShadowCache {
    private static readonly MAX_CACHE = 5;
    private readonly faceCache: Int32Array;
    private numberOfCachedFaces: number;

    /** Initialize/empty the shadow cache */
    public constructor() {
        this.numberOfCachedFaces = 0;
        this.faceCache = new Int32Array(ShadowCache.MAX_CACHE).fill(-1);
    }

    /**
    The first cached face that the ray hits from the front within
    [epsilon * distance[0], distance[0]], or -1; on a hit distance[0] becomes
    its distance
    */
    /// BORROW: `rayRef`, `distanceRef`: valid during the call
    public cacheHit(
        faces: GalerkinFaceTable,
        rayRef: Ray,
        distanceRef: number[],
        exclusions: GalerkinRayExclusions,
        epsilon: number,
    ): number {
        for (let i = 0; i < this.numberOfCachedFaces; i++) {
            const face = this.faceCache[i]!;
            if (
                GalerkinOccluderTest.faceHit(
                    faces,
                    face,
                    rayRef,
                    true,
                    false,
                    epsilon * distanceRef[0]!,
                    distanceRef,
                    exclusions,
                )
            ) {
                return face;
            }
        }
        return -1;
    }

    /** Replace least recently added face */
    public addToShadowCache(face: number): void {
        this.faceCache[this.numberOfCachedFaces % ShadowCache.MAX_CACHE] = face;
        if (this.numberOfCachedFaces < ShadowCache.MAX_CACHE) {
            this.numberOfCachedFaces++;
        }
    }
}
