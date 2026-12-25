import { Double } from "../../../../../java/lang/Double.js";
import type { GeometryBounds } from "../element/GeometryBounds.js";
import type { PolygonMesh } from "./PolygonMesh.js";
import type { PolyhedralBoundedSolid } from "../volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.js";
import type { Ray } from "../element/Ray.js";
import { RayBoundary } from "../element/RayBoundary.js";
import { RayCrossing } from "../element/RayCrossing.js";
import { RayCrossingQuery } from "../element/RayCrossingQuery.js";
import type { RayCrossingSink } from "../element/RayCrossingSink.js";
import type { RayCrossingSupport } from "../element/RayCrossingSupport.js";
import { RayFirstHitStatus } from "../element/RayFirstHitStatus.js";
import { RayHit } from "../element/RayHit.js";
import { Surface } from "./Surface.js";
import { VSDK } from "../../../common/VSDK.js";

/**
A surface given by parameters of its own (an elevation grid, an extrusion)
whose shape is a fixed mesh of planar polygons, generated once from them.
Ray queries and bounds are those of that mesh, reported as hits of this
surface; the surface index of a hit is the index of the polygon.

Subclasses generate the mesh and may refine the detail of a hit (i.e. a
normal per quadrilateral of the source).
*/
export class PolygonalSurface extends Surface {
    private mesh: PolygonMesh;

    protected constructor(mesh: PolygonMesh) {
        super();
        this.mesh = mesh;
    }

    protected getMesh(): PolygonMesh {
        return this.mesh;
    }

    /**
    Changes the detail of a hit on polygon `face` after the mesh filled it.
    The default changes nothing.
    */
    /// BORROW: `_hitRef`: valid during the call
    protected refineDetail(_face: number, _normalReversed: boolean, _hitRef: RayHit): void {}

    public getPolygonCount(): number {
        return this.mesh.getFaceCount();
    }

    /// BORROW: `outHitRef`: valid during the call
    public override doIntersectionFirstHit(inRay: Ray, outHitRef: RayHit): boolean {
        let local: RayHit = new RayHit();
        return (
            this.queryFirstHit(
                inRay,
                new RayCrossingQuery(VSDK.EPSILON, Double.POSITIVE_INFINITY),
                outHitRef !== null ? outHitRef : local,
            ) === RayFirstHitStatus.Hit
        );
    }

    /// BORROW: `outHitRef`: valid during the call
    public override doExtraInformation(inRay: Ray, inT: number, outHitRef: RayHit): void {
        if (outHitRef !== null) {
            const t = new Float64Array([inT]);
            this.mesh.getFaceNear(inRay, inT, t);
            this.queryFirstHit(inRay, new RayCrossingQuery(t[0]!, t[0]!), outHitRef);
        }
    }

    public override emitRayCrossings(ray: Ray, query: RayCrossingQuery, sink: RayCrossingSink): RayCrossingSupport {
        // Passes the crossings of the mesh on as crossings of the surface
        let owned: RayCrossingSink = {
            crossing: (event: RayCrossing): void => {
                const relabeled: RayCrossing = new RayCrossing(event);
                relabeled.setGeometry(this);
                sink.crossing(relabeled);
            },
        };
        return this.mesh.emitRayCrossings(ray, query, owned);
    }

    /// BORROW: `resultRef`, `boundaryRef`: valid during the call
    public override queryFirstHit(
        ray: Ray,
        query: RayCrossingQuery,
        resultRef: RayHit | null,
        boundaryRef: RayBoundary | null = null,
    ): RayFirstHitStatus {
        let inner: RayBoundary = new RayBoundary();
        let status: RayFirstHitStatus = this.mesh.queryFirstHit(ray, query, resultRef, inner);
        if (boundaryRef !== null) {
            boundaryRef.assign(new RayBoundary());
        }
        if (status !== RayFirstHitStatus.Hit) {
            return status;
        }
        if (boundaryRef !== null) {
            boundaryRef.assign(new RayBoundary(inner.getT(), this, false, inner.getSurfaceIndex()));
        }
        if (resultRef !== null && resultRef.needsAnySurfaceData()) {
            this.refineDetail(Math.trunc(inner.getSurfaceIndex()), false, resultRef);
        }
        return status;
    }

    /// BORROW: `hitRef`: valid during the call
    public override querySurfaceDetail(ray: Ray, boundary: RayBoundary, hitRef: RayHit): RayFirstHitStatus {
        if (boundary.getGeometry() !== this) {
            if (hitRef !== null) {
                hitRef.clear();
            }
            return RayFirstHitStatus.InvalidInput;
        }
        let inner: RayBoundary = new RayBoundary(boundary);
        inner.setGeometry(this.mesh);
        let status: RayFirstHitStatus = this.mesh.querySurfaceDetail(ray, inner, hitRef);
        if (status === RayFirstHitStatus.Hit) {
            this.refineDetail(Math.trunc(boundary.getSurfaceIndex()), boundary.isNormalReversed(), hitRef);
        }
        return status;
    }

    public override getBounds(result: GeometryBounds): void {
        this.mesh.getBounds(result);
    }

    /// OWN (return): new object; the caller owns it
    public override getMinMax(): Float64Array {
        return this.mesh.getMinMax();
    }

    /**
    @return the boundary representation of the mesh (see
    `PolygonMesh.exportToPolyhedralBoundedSolid`), owned by the caller, or
    nullptr
    */
    /// OWN (return): new solid, null when it can not be built; the caller owns it
    public exportToPolyhedralBoundedSolid(): PolyhedralBoundedSolid | null {
        return this.mesh.exportToPolyhedralBoundedSolid();
    }
}
