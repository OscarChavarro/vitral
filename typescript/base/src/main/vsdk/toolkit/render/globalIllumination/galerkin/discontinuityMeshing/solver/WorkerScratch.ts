import { WeilerAthertonPolygonClipper } from "../../../../../environment/geometry/geometricProcessing/polygonClippers/genericPolygonClipper/WeilerAthertonPolygonClipper.js";
import type { GalerkinVisibilityQuery } from "../../shaftCulling/GalerkinVisibilityQuery.js";
import type { GalerkinVisibilityWorkspace } from "../../shaftCulling/GalerkinVisibilityWorkspace.js";
import type { TriangleElement } from "../hierarchy/TriangleElement.js";

/**
The mutable buffers of one worker of the discontinuity meshing solver: its
workspace for the visibility queries of the solve, a
Weiler-Atherton clipper (it has mutable state), the elements
whose split it requests during a refinement round, and its counters.
Owned and used by one thread at a time.
*/
export class WorkerScratch {
    /// OWN: part of this object; released with it
    private readonly visibilityWorkspace: GalerkinVisibilityWorkspace;
    private readonly clipper: WeilerAthertonPolygonClipper;
    /// ARENA: elements of the patch meshes; valid during one refinement round; released with their patch mesh
    private readonly splitRequests: TriangleElement[];
    private shadowRays: number;
    private linksToRefine: number;

    /// BORROW: `visibilityQueryRef`: valid during the call
    public constructor(visibilityQueryRef: GalerkinVisibilityQuery) {
        this.visibilityWorkspace = visibilityQueryRef.newWorkspace();
        this.clipper = new WeilerAthertonPolygonClipper();
        this.splitRequests = [];
        this.shadowRays = 0;
        this.linksToRefine = 0;
    }

    /// BORROW (return): attribute `visibilityWorkspace`
    public getVisibilityWorkspace(): GalerkinVisibilityWorkspace {
        return this.visibilityWorkspace;
    }

    /// BORROW (return): attribute `clipper`
    public getClipper(): WeilerAthertonPolygonClipper {
        return this.clipper;
    }

    /// BORROW (return): attribute `splitRequests`
    public getSplitRequests(): TriangleElement[] {
        return this.splitRequests;
    }

    public getShadowRays(): number {
        return this.shadowRays;
    }

    public countShadowRay(): void {
        this.shadowRays++;
    }

    /** Links of the current refinement round whose decision is a split */
    public getLinksToRefine(): number {
        return this.linksToRefine;
    }

    public countLinkToRefine(): void {
        this.linksToRefine++;
    }

    public clearLinksToRefine(): void {
        this.linksToRefine = 0;
    }
}
