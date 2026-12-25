import type { Ray } from "../element/Ray.js";
import type { PrimitiveRayTest } from "../spatialIndex/PrimitiveRayTest.js";
import { TriangleAccelerationStructure } from "./TriangleAccelerationStructure.js";

/**
The exact test of the grid query of `GridTriangleHierarchy`:
`Triangle.intersectRay` on one triangle, accepted when strictly closer than
the hit so far, or at the same parameter with a lower triangle index (the
brute force tie rule). Keeps the face coordinates of the accepted hit.
Reused through a `GridTraversalWorkspace`: `reset` starts a query.
*/
export class _GridTriangleRayTest implements PrimitiveRayTest {
    private ray: Ray | null;
    /// BORROW: vertex positions of the mesh of the query; valid during the query
    private positionsRef: ArrayLike<number> | null;
    /// BORROW: triangle indexes of the mesh of the query; valid during the query
    private indexesRef: ArrayLike<number> | null;
    private readonly rayParameter: number[] = [0];
    private readonly u: number[] = [0];
    private readonly v: number[] = [0];

    private best: number;
    private bestU: number;
    private bestV: number;

    public constructor() {
        this.ray = null;
        this.positionsRef = null;
        this.indexesRef = null;
        this.best = -1;
        this.bestU = 0;
        this.bestV = 0;
    }

    public getBestU(): number {
        return this.bestU;
    }

    public getBestV(): number {
        return this.bestV;
    }

    /** Starts a query of the ray against the triangles of a mesh */
    public reset(inRay: Ray, inPositions: ArrayLike<number>, inIndexes: ArrayLike<number>): void {
        this.ray = inRay;
        this.positionsRef = inPositions;
        this.indexesRef = inIndexes;
        this.best = -1;
        this.bestU = 0;
        this.bestV = 0;
    }

    /// BORROW: `hitTRef`: valid during the call
    public test(primitive: number, minimumT: number, maximumT: number, hitTRef: number[]): boolean {
        if (
            !TriangleAccelerationStructure.testTriangle(
                this.ray!,
                this.positionsRef!,
                this.indexesRef!,
                primitive,
                this.rayParameter,
                this.u,
                this.v,
            )
        ) {
            return false;
        }
        const t = this.rayParameter[0]!;
        if (t < minimumT || t > maximumT) {
            return false;
        }
        if (t === maximumT && !(this.best >= 0 && primitive < this.best)) {
            return false;
        }
        this.best = primitive;
        this.bestU = this.u[0]!;
        this.bestV = this.v[0]!;
        hitTRef[0] = t;
        return true;
    }
}
