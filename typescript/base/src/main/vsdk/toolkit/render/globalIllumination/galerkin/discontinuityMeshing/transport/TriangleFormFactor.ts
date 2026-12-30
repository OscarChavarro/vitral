import type { Vector3Dd } from "../../../../../mathCore/linealAlgebra/Vector3Dd.js";
import { Ray } from "../../../../../environment/geometry/element/Ray.js";
import type { CubatureRule } from "../../../../../mathCore/numericalAnalysis/cubatureRules/CubatureRule.js";
import { GalerkinRayExclusions } from "../../shaftCulling/GalerkinRayExclusions.js";
import type { GalerkinVisibilityQuery } from "../../shaftCulling/GalerkinVisibilityQuery.js";
import { ShadowRegions } from "../discontinuities/ShadowRegions.js";
import type { TriangleElement } from "../hierarchy/TriangleElement.js";
import { TriangleLink } from "../linking/TriangleLink.js";
import type { WorkerScratch } from "../solver/WorkerScratch.js";
import type { VisibilityClassifier } from "./VisibilityClassifier.js";

/**
Element-to-element form factor of two triangles by cubature: a rule on the
receiver and one on the source, the point-to-point kernel
cos(theta_x) cos(theta_y) / (pi r^2) times the visibility of a shadow ray
through the scene's visibility query, as the Galerkin engine computes it
([BEKA1996] equation 1). The point-to-source form factor at a receiver node
is bounded by 1 (see FormFactorStrategy.boundPointToAreaFormFactors for
why the cubature estimate exceeds it near shared edges). The visibility
class of the link decides: no link in the umbra, no shadow ray outside the
penumbra.
Stateless: the rules are given, the buffers are the worker's.
TypeScript: the visible kernel of the C++ (double *) is a one element array.
*/
export class TriangleFormFactor {
    private constructor() {}

    /** Whether the segment from y to x is free of front faces, the receiver and source patches excluded */
    /// BORROW: `receiverRef`, `sourceRef`, `visibilityQueryRef`, `scratchRef`: valid during the call
    public static unoccluded(
        x: Vector3Dd,
        y: Vector3Dd,
        receiverRef: TriangleElement,
        sourceRef: TriangleElement,
        visibilityQueryRef: GalerkinVisibilityQuery,
        scratchRef: WorkerScratch,
        epsilon: number,
    ): boolean {
        let direction = x.subtract(y);
        const distance = direction.length();
        if (distance < epsilon) {
            return true;
        }
        direction = direction.multiply(1.0 / distance);
        /// BORROW: result of `TriangleElement.getMesh`; valid in this function
        const receiverMeshRef = receiverRef.getMesh();
        /// BORROW: result of `TriangleElement.getMesh`; valid in this function
        const sourceMeshRef = sourceRef.getMesh();
        const exclusions = new GalerkinRayExclusions(
            receiverMeshRef.getFaceIndex(),
            receiverMeshRef.getTwinFaceIndex(),
            sourceMeshRef.getFaceIndex(),
            sourceMeshRef.getTwinFaceIndex(),
            -1,
            0,
            -1,
            -1,
            0,
            -1,
        );
        // The direction as given, not normalized again (C++ Ray::setDirection)
        const ray = Ray.fromAffine(y, direction);
        const shortenedDistance = [distance * (1.0 - epsilon)];
        scratchRef.countShadowRay();
        return (
            visibilityQueryRef.anyFrontFaceHit(
                ray,
                epsilon * shortenedDistance[0]!,
                shortenedDistance,
                exclusions,
                scratchRef.getVisibilityWorkspace(),
            ) < 0
        );
    }

    /** The unoccluded kernel, and the visible one through visibleKernel[0] */
    /// BORROW: `receiverRef`, `sourceRef`, `visibilityQueryRef`, `scratchRef`, `visibleKernelRef`: valid during the
    /// call
    private static kernel(
        x: Vector3Dd,
        y: Vector3Dd,
        receiverRef: TriangleElement,
        sourceRef: TriangleElement,
        sampleVisibility: boolean,
        visibilityQueryRef: GalerkinVisibilityQuery,
        scratchRef: WorkerScratch,
        epsilon: number,
        visibleKernelRef: number[],
    ): number {
        visibleKernelRef[0] = 0.0;
        // From source to receiver (y to x), for the one-sided surfaces
        let direction = x.subtract(y);
        const distance = direction.length();
        if (distance < epsilon) {
            return 0.0;
        }
        direction = direction.multiply(1.0 / distance);
        const cosThetaY = direction.dotProduct(sourceRef.getMesh().getFrame().getNormal());
        if (cosThetaY <= 0.0) {
            return 0.0;
        }
        const cosThetaX = -direction.dotProduct(receiverRef.getMesh().getFrame().getNormal());
        if (cosThetaX <= 0.0) {
            return 0.0;
        }
        const value = (cosThetaX * cosThetaY) / (Math.PI * distance * distance);
        if (
            !sampleVisibility ||
            TriangleFormFactor.unoccluded(x, y, receiverRef, sourceRef, visibilityQueryRef, scratchRef, epsilon)
        ) {
            visibleKernelRef[0] = value;
        }
        return value;
    }

    /**
    The link from source to receiver, or null when the form factor is 0
    (facing away, in the umbra, or occluded at every cubature node)
    */
    /// ARENA: `receiverRef`, `sourceRef`: element of the tree of its `PatchMesh`; released with the patch mesh
    /// BORROW: `visibilityQueryRef`, `scratchRef`: valid during the call
    /// OWN (return): new object; the caller owns it
    public static createLink(
        receiverRef: TriangleElement,
        sourceRef: TriangleElement,
        receiverRule: CubatureRule,
        sourceRule: CubatureRule,
        classifier: VisibilityClassifier,
        visibilityQueryRef: GalerkinVisibilityQuery,
        scratchRef: WorkerScratch,
        epsilon: number,
    ): TriangleLink | null {
        const visibility = classifier.classify(receiverRef, sourceRef);
        if (visibility === ShadowRegions.Visibility.OCCLUDED) {
            return null;
        }
        const sampleVisibility = visibility === ShadowRegions.Visibility.PARTIAL;
        const sourceNode: Vector3Dd[] = [];
        const numberOfSourceNodes = sourceRule.getNumberOfNodes();
        for (let l = 0; l < numberOfSourceNodes; l++) {
            sourceNode.push(sourceRef.spacePointAt(sourceRule.getU(l), sourceRule.getV(l)));
        }

        let formFactor = 0.0;
        let unoccludedFormFactor = 0.0;
        let minimum = 0.0;
        let maximum = 0.0;
        const visible = [0.0];
        for (let k = 0; k < receiverRule.getNumberOfNodes(); k++) {
            const x = receiverRef.spacePointAt(receiverRule.getU(k), receiverRule.getV(k));
            let pointFormFactor = 0.0;
            let unoccludedPointFormFactor = 0.0;
            for (let l = 0; l < numberOfSourceNodes; l++) {
                unoccludedPointFormFactor +=
                    sourceRule.getWeight(l) *
                    TriangleFormFactor.kernel(
                        x,
                        sourceNode[l]!,
                        receiverRef,
                        sourceRef,
                        sampleVisibility,
                        visibilityQueryRef,
                        scratchRef,
                        epsilon,
                        visible,
                    );
                pointFormFactor += sourceRule.getWeight(l) * visible[0]!;
            }
            pointFormFactor *= sourceRef.getArea();
            unoccludedPointFormFactor *= sourceRef.getArea();
            if (unoccludedPointFormFactor > 1.0) {
                // The same scale for both, so that the visible fraction is kept
                pointFormFactor /= unoccludedPointFormFactor;
                unoccludedPointFormFactor = 1.0;
            }
            formFactor += receiverRule.getWeight(k) * pointFormFactor;
            unoccludedFormFactor += receiverRule.getWeight(k) * unoccludedPointFormFactor;
            if (k === 0 || pointFormFactor < minimum) {
                minimum = pointFormFactor;
            }
            if (k === 0 || pointFormFactor > maximum) {
                maximum = pointFormFactor;
            }
        }

        if (maximum <= 0.0) {
            return null;
        }
        return new TriangleLink(receiverRef, sourceRef, formFactor, minimum, maximum, unoccludedFormFactor, visibility);
    }
}
