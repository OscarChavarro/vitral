import { Vector3Dd } from "../../../common/linealAlgebra/Vector3Dd.js";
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
    public static testsBounds(geometry: Geometry | null): boolean {
        return (
            geometry instanceof TriangleMesh ||
            geometry instanceof TriangleMeshGroup ||
            geometry instanceof FunctionalExplicitSurface
        );
    }

    /**
    Java overloads `doIntersectionFirstHit(Geometry, Ray, RayHit)` and the
    same with the scratch of the calling thread (see
    `Geometry.doIntersectionFirstHit`).
    @param workspace scratch of the calling thread, or null (or omitted)
    */
    public static doIntersectionFirstHit(
        geometry: Geometry | null,
        ray: Ray,
        out: RayHit,
        workspace?: RayQueryWorkspace | null,
    ): boolean;
    /** The query with the answer of `testsBounds`, that the caller keeps */
    public static doIntersectionFirstHit(
        geometry: Geometry | null,
        withBoundsTest: boolean,
        ray: Ray,
        out: RayHit,
        workspace: RayQueryWorkspace | null,
    ): boolean;
    public static doIntersectionFirstHit(
        geometry: Geometry | null,
        rayOrBoundsTest: Ray | boolean,
        outOrRay: RayHit | Ray,
        workspaceOrOut?: RayQueryWorkspace | RayHit | null,
        workspace: RayQueryWorkspace | null = null,
    ): boolean {
        if (typeof rayOrBoundsTest !== "boolean") {
            return SurfaceRayIntersection.doIntersectionFirstHit(
                geometry,
                SurfaceRayIntersection.testsBounds(geometry),
                rayOrBoundsTest,
                outOrRay as RayHit,
                (workspaceOrOut ?? null) as RayQueryWorkspace | null,
            );
        }
        const ray = outOrRay as Ray;
        if (geometry === null || (rayOrBoundsTest && !this.rayIntersectsGeometryBounds(geometry, ray))) return false;
        return geometry.doIntersectionFirstHit(ray, workspaceOrOut as RayHit, workspace);
    }

    private static rayIntersectsGeometryBounds(geometry: Geometry, ray: Ray): boolean {
        // Meshes with a prepared acceleration structure keep their bounds;
        // getMinMax() walks every vertex, on every ray.
        const prepared: number[] = [0, 0, 0, 0, 0, 0];
        const usePrepared =
            (geometry instanceof TriangleMesh && geometry.getPreparedMinMax(prepared)) ||
            (geometry instanceof TriangleMeshGroup && geometry.getPreparedMinMax(prepared));
        const mm = usePrepared ? prepared : geometry.getMinMax();
        const size = new Vector3Dd(mm[3]! - mm[0]!, mm[4]! - mm[1]!, mm[5]! - mm[2]!);
        const center = new Vector3Dd((mm[3]! + mm[0]!) / 2, (mm[4]! + mm[1]!) / 2, (mm[5]! + mm[2]!) / 2);
        return new Box(size).doIntersectionFirstHit(
            new Ray(ray.getOrigin().subtract(center), ray.getDirection(), ray.getT()),
            new RayHit(),
        );
    }
}
