import { AxisAlignedBoundingBox } from "../../../../environment/geometry/boundingVolumeHierarchy/AxisAlignedBoundingBox.js";
import { PlanarFace } from "../../../../environment/geometry/element/PlanarFace.js";
import type { Ray } from "../../../../environment/geometry/element/Ray.js";
import type { GalerkinFaceTable } from "../hierarchicalModel/GalerkinFaceTable.js";
import { GalerkinGeometryNodeKind } from "../hierarchicalModel/GalerkinGeometryNodeKind.js";
import type { GalerkinGeometryTable } from "../hierarchicalModel/GalerkinGeometryTable.js";
import type { GalerkinCandidateList } from "./GalerkinCandidateList.js";
import type { GalerkinRayExclusions } from "./GalerkinRayExclusions.js";

/**
Ray tests of a Galerkin solve against its own data: faces of the
GalerkinFaceTable, nodes of the GalerkinGeometryTable and candidate lists of
shaft culling. They give the answers that RenderPark's face and geometry ray
tests (of the scene the tables were filled from) give on the same geometry,
in the same order, for the shadow rays of the solve: the first face hit is
returned (any hit, not the nearest one) and maximumDistance[0] becomes its
distance.

Stateless: every method is static and reads only its arguments. TypeScript:
the hit of the face test is a scratch object (one per worker, the tests do
not nest), and the distances are one element arrays.
*/
export class GalerkinOccluderTest {
    // Relative margin of the bounding box of a face set made by shaft culling
    private static readonly FACE_SET_RELATIVE_MARGIN = 1e-4;

    private static readonly scratchHit = new PlanarFace.RayHit();

    private constructor() {}

    /** The test of a bounding box before the faces or children inside it */
    private static boundsPreTest(
        bounds: AxisAlignedBoundingBox,
        ray: Ray,
        minimumDistance: number,
        maximumDistance: number[],
        epsilon: number,
    ): boolean {
        const start = ray.getOrigin().add(ray.getDirection().multiply(minimumDistance));
        if (!bounds.containsPointWithTolerance(start, 0.0)) {
            const tMinimum = [minimumDistance];
            const tMaximum = [maximumDistance[0]!];
            if (!bounds.clipRaySegment(ray, tMinimum, tMaximum, epsilon)) {
                return false;
            }
        }
        return true;
    }

    /**
    Whether the ray hits the face within [minimumDistance, maximumDistance[0]]
    from the sides accepted; on a hit maximumDistance[0] becomes its distance.
    An excluded face is never hit.
    */
    public static faceHit(
        faces: GalerkinFaceTable,
        face: number,
        ray: Ray,
        acceptFront: boolean,
        acceptBack: boolean,
        minimumDistance: number,
        maximumDistance: number[],
        exclusions: GalerkinRayExclusions,
    ): boolean {
        if (exclusions.excludesFace(face)) {
            return false;
        }
        const hit = GalerkinOccluderTest.scratchHit;
        if (
            faces
                .getFace(face)
                .rayHit(
                    ray.getOrigin(),
                    ray.getDirection(),
                    acceptFront,
                    acceptBack,
                    minimumDistance,
                    maximumDistance[0]!,
                    hit,
                )
        ) {
            maximumDistance[0] = hit.getDistance();
            return true;
        }
        return false;
    }

    /** The first face of the node faces (a primitive node) hit from the front, or -1 */
    public static nodeFacesFirstHit(
        faces: GalerkinFaceTable,
        geometries: GalerkinGeometryTable,
        node: number,
        ray: Ray,
        minimumDistance: number,
        maximumDistance: number[],
        exclusions: GalerkinRayExclusions,
    ): number {
        for (let k = 0; k < geometries.getNumberOfItems(node); k++) {
            const face = geometries.getItem(node, k);
            if (
                GalerkinOccluderTest.faceHit(
                    faces,
                    face,
                    ray,
                    true,
                    false,
                    minimumDistance,
                    maximumDistance,
                    exclusions,
                )
            ) {
                return face;
            }
        }
        return -1;
    }

    /**
    As the geometry ray test of RenderPark: an aggregate or a face set is
    skipped when excluded or when the ray misses its bounding box; a mesh tests
    its faces directly
    */
    private static nodeFirstHit(
        faces: GalerkinFaceTable,
        geometries: GalerkinGeometryTable,
        node: number,
        ray: Ray,
        minimumDistance: number,
        maximumDistance: number[],
        exclusions: GalerkinRayExclusions,
        epsilon: number,
    ): number {
        const kind = geometries.getKind(node);
        if (kind !== GalerkinGeometryNodeKind.MESH) {
            if (exclusions.excludesNode(node)) {
                return -1;
            }
            if (
                geometries.isBounded(node) &&
                !GalerkinOccluderTest.boundsPreTest(
                    geometries.getBounds(node),
                    ray,
                    minimumDistance,
                    maximumDistance,
                    epsilon,
                )
            ) {
                return -1;
            }
        }

        if (kind === GalerkinGeometryNodeKind.AGGREGATE) {
            for (let k = 0; k < geometries.getNumberOfItems(node); k++) {
                const hit = GalerkinOccluderTest.nodeFirstHit(
                    faces,
                    geometries,
                    geometries.getItem(node, k),
                    ray,
                    minimumDistance,
                    maximumDistance,
                    exclusions,
                    epsilon,
                );
                if (hit >= 0) {
                    return hit;
                }
            }
            return -1;
        }
        return GalerkinOccluderTest.nodeFacesFirstHit(
            faces,
            geometries,
            node,
            ray,
            minimumDistance,
            maximumDistance,
            exclusions,
        );
    }

    /** The first face of the candidate list hit from the front, or -1 */
    public static candidatesFirstHit(
        faces: GalerkinFaceTable,
        geometries: GalerkinGeometryTable,
        candidates: GalerkinCandidateList | null,
        ray: Ray,
        minimumDistance: number,
        maximumDistance: number[],
        exclusions: GalerkinRayExclusions,
        epsilon: number,
    ): number {
        for (let i = 0; candidates !== null && i < candidates.size(); i++) {
            if (!candidates.isFaceSet(i)) {
                const hit = GalerkinOccluderTest.nodeFirstHit(
                    faces,
                    geometries,
                    candidates.getNode(i),
                    ray,
                    minimumDistance,
                    maximumDistance,
                    exclusions,
                    epsilon,
                );
                if (hit >= 0) {
                    return hit;
                }
                continue;
            }

            // A face set made by shaft culling is never excluded as a whole
            if (
                !GalerkinOccluderTest.boundsPreTest(
                    candidates.getBounds(i),
                    ray,
                    minimumDistance,
                    maximumDistance,
                    epsilon,
                )
            ) {
                continue;
            }
            const hit = GalerkinOccluderTest.faceSetFirstHit(
                faces,
                candidates,
                i,
                ray,
                minimumDistance,
                maximumDistance,
                exclusions,
            );
            if (hit >= 0) {
                return hit;
            }
        }
        return -1;
    }

    /** The first face of a face set of the candidate list hit from the front, or -1 */
    public static faceSetFirstHit(
        faces: GalerkinFaceTable,
        candidates: GalerkinCandidateList,
        entry: number,
        ray: Ray,
        minimumDistance: number,
        maximumDistance: number[],
        exclusions: GalerkinRayExclusions,
    ): number {
        for (let k = 0; k < candidates.getNumberOfFaces(entry); k++) {
            const face = candidates.getFace(entry, k);
            if (
                GalerkinOccluderTest.faceHit(
                    faces,
                    face,
                    ray,
                    true,
                    false,
                    minimumDistance,
                    maximumDistance,
                    exclusions,
                )
            ) {
                return face;
            }
        }
        return -1;
    }

    /**
    As the face sets that shaft culling always made: the union of the face bounds,
    then enlarged by FACE_SET_RELATIVE_MARGIN (with epsilon as absolute floor)
    */
    public static faceSetBounds(
        faces: GalerkinFaceTable,
        faceList: readonly number[],
        epsilon: number,
    ): AxisAlignedBoundingBox {
        let faceBounds = AxisAlignedBoundingBox.empty();
        for (let i = 0; i < faceList.length; i++) {
            faceBounds = faceBounds.enclosing(faces.getBounds(faceList[i]!));
        }
        let bounds = AxisAlignedBoundingBox.empty();
        bounds = bounds.enclosing(faceBounds);
        return bounds.expandedByRelativeMargin(GalerkinOccluderTest.FACE_SET_RELATIVE_MARGIN, epsilon);
    }
}
