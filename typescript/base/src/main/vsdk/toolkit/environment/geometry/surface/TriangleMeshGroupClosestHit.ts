import type { RayQueryWorkspace } from "../RayQueryWorkspace.js";
import type { BinnedSahLeafVisitor } from "../boundingVolumeHierarchy/BinnedSahLeafVisitor.js";
import type { Ray } from "../element/Ray.js";
import { RayHit } from "../element/RayHit.js";
import type { TriangleMesh } from "./TriangleMesh.js";

/**
Closest hit over the meshes of a group: the leaf test of the top level
hierarchy and, called for every mesh in order, the linear loop. Keeps the
first (lowest index) mesh among equal distances, as the linear loop does.

Reused through a `RayQueryWorkspace`: `reset` starts the query of a
`TriangleMeshGroup`, whose meshes are queried with the same workspace.
*/
export class TriangleMeshGroupClosestHit implements BinnedSahLeafVisitor {
    /// BORROW: meshes of the group of the query; valid during the query
    private meshesRef: TriangleMesh[] | null;
    private ray: Ray | null;
    /// BORROW: workspace of the calling thread, may be null; valid during the query
    private workspaceRef: RayQueryWorkspace | null;
    /// OWN: part of this object; released with it
    private readonly meshHit: RayHit;
    private readonly triangle: number[];
    private readonly bestHit: RayHit;
    private hasBest: boolean;
    private bestMesh: number;
    private bestTriangle: number;

    public constructor() {
        this.meshesRef = null;
        this.ray = null;
        this.workspaceRef = null;
        this.meshHit = new RayHit();
        this.triangle = [-1];
        this.bestHit = new RayHit();
        this.hasBest = false;
        this.bestMesh = -1;
        this.bestTriangle = -1;
    }

    /**
    Starts a query.
    @param inWorkspaceRef scratch the meshes are queried with, or null
    */
    /// BORROW: `inWorkspaceRef`: kept in attribute `workspaceRef`
    public reset(inMeshes: TriangleMesh[], inRay: Ray, inWorkspaceRef: RayQueryWorkspace | null): void {
        this.meshesRef = inMeshes;
        this.ray = inRay;
        this.workspaceRef = inWorkspaceRef;
        this.clearBest();
    }

    /** Forgets the best hit (the query restarts with the linear loop) */
    public clearBest(): void {
        this.hasBest = false;
        this.bestMesh = -1;
        this.bestTriangle = -1;
    }

    /** Java `hasBestHit()`: the field is `hasBest`, as a TypeScript class
    has one member namespace */
    public hasBestHit(): boolean {
        return this.hasBest;
    }

    /// BORROW (return): attribute `bestHit`
    public getBestHit(): RayHit {
        return this.bestHit;
    }

    public getBestMesh(): number {
        return this.bestMesh;
    }

    public getBestTriangle(): number {
        return this.bestTriangle;
    }

    public visit(mesh: number, inOutBestT: number[]): void {
        this.meshHit.setStoreRay(true);
        this.meshHit.reset(RayHit.DETAIL_ALL);
        this.triangle[0] = -1;
        if (
            !this.meshesRef![mesh]!.doIntersectionFirstHit(this.ray!, this.meshHit, this.triangle, this.workspaceRef) ||
            this.meshHit.getRay() === null
        ) {
            return;
        }
        const t = this.meshHit.getRay()!.getT();
        if (t < inOutBestT[0]! || (t === inOutBestT[0] && this.hasBest && mesh < this.bestMesh)) {
            inOutBestT[0] = t;
            this.bestHit.clone(this.meshHit);
            this.bestMesh = mesh;
            this.bestTriangle = this.triangle[0]!;
            this.hasBest = true;
        }
    }
}
