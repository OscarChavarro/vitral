import { Vector3Dd } from "../../../mathCore/linealAlgebra/Vector3Dd.js";
import { Geometry } from "../Geometry.js";
import type { RayQueryWorkspace } from "../RayQueryWorkspace.js";
import { Ray } from "../element/Ray.js";
import { RayHit } from "../element/RayHit.js";
import { FunctionalExplicitSurface } from "../surface/FunctionalExplicitSurface.js";
import { TriangleMesh } from "../surface/TriangleMesh.js";
import { TriangleMeshGroup } from "../surface/TriangleMeshGroup.js";
import { Box } from "../volume/Box.js";

export class SurfaceRayIntersection {
    /** Whether the query of a geometry starts with a test of its box */
    /// BORROW: `geometryRef`: valid during the call
    public static testsBounds(geometryRef: Geometry | null): boolean {
        return (
            geometryRef instanceof TriangleMesh ||
            geometryRef instanceof TriangleMeshGroup ||
            geometryRef instanceof FunctionalExplicitSurface
        );
    }

    /**
    Java overloads `doIntersectionFirstHit(Geometry, Ray, RayHit)` and the
    same with the scratch of the calling thread (see
    `Geometry.doIntersectionFirstHit`).
    @param workspaceRef scratch of the calling thread, or null (or omitted)
    */
    /// BORROW: `geometryRef`, `outRef`: valid during the call
    /// BORROW: `workspaceRef`: kept in attribute `workspaceRef`
    public static doIntersectionFirstHit(
        geometryRef: Geometry | null,
        ray: Ray,
        outRef: RayHit,
        workspaceRef?: RayQueryWorkspace | null,
    ): boolean;
    /** The query with the answer of `testsBounds`, that the caller keeps */
    /// BORROW: `geometryRef`, `outRef`: valid during the call
    /// BORROW: `workspaceRef`: kept in attribute `workspaceRef`
    public static doIntersectionFirstHit(
        geometryRef: Geometry | null,
        withBoundsTest: boolean,
        ray: Ray,
        outRef: RayHit,
        workspaceRef: RayQueryWorkspace | null,
    ): boolean;
    public static doIntersectionFirstHit(
        geometryRef: Geometry | null,
        rayOrBoundsTest: Ray | boolean,
        outOrRay: RayHit | Ray,
        workspaceOrOut?: RayQueryWorkspace | RayHit | null,
        workspaceRef: RayQueryWorkspace | null = null,
    ): boolean {
        if (typeof rayOrBoundsTest !== "boolean") {
            return SurfaceRayIntersection.doIntersectionFirstHit(
                geometryRef,
                SurfaceRayIntersection.testsBounds(geometryRef),
                rayOrBoundsTest,
                outOrRay as RayHit,
                (workspaceOrOut ?? null) as RayQueryWorkspace | null,
            );
        }
        const ray = outOrRay as Ray;
        if (geometryRef === null || (rayOrBoundsTest && !this.rayIntersectsGeometryBounds(geometryRef, ray)))
            return false;
        return geometryRef.doIntersectionFirstHit(ray, workspaceOrOut as RayHit, workspaceRef);
    }

    /// BORROW: `geometryRef`: valid during the call
    private static rayIntersectsGeometryBounds(geometryRef: Geometry, ray: Ray): boolean {
        // Meshes with a prepared acceleration structure keep their bounds;
        // getMinMax() walks every vertex, on every ray.
        const prepared: number[] = [0, 0, 0, 0, 0, 0];
        const usePrepared =
            (geometryRef instanceof TriangleMesh && geometryRef.getPreparedMinMax(prepared)) ||
            (geometryRef instanceof TriangleMeshGroup && geometryRef.getPreparedMinMax(prepared));
        const mm = usePrepared ? prepared : geometryRef.getMinMax();
        const size = new Vector3Dd(mm[3]! - mm[0]!, mm[4]! - mm[1]!, mm[5]! - mm[2]!);
        const center = new Vector3Dd((mm[3]! + mm[0]!) / 2, (mm[4]! + mm[1]!) / 2, (mm[5]! + mm[2]!) / 2);
        return new Box(size).doIntersectionFirstHit(
            new Ray(ray.getOrigin().subtract(center), ray.getDirection(), ray.getT()),
            new RayHit(),
        );
    }
}
