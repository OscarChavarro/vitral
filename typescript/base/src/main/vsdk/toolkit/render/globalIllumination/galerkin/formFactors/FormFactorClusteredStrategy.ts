import type { Ray } from "../../../../environment/geometry/element/Ray.js";
import { Logger } from "../../../../common/logging/Logger.js";
import type { GalerkinState } from "../hierarchicalModel/GalerkinState.js";
import type { Interaction } from "../hierarchicalModel/Interaction.js";
import type { GalerkinCandidateList } from "../shaftCulling/GalerkinCandidateList.js";
import { GalerkinOccluderTest } from "../shaftCulling/GalerkinOccluderTest.js";
import type { GalerkinRayExclusions } from "../shaftCulling/GalerkinRayExclusions.js";
import type { ShadowCache } from "../shaftCulling/ShadowCache.js";
import type { CubatureRule } from "../../../../mathCore/numericalAnalysis/cubatureRules/CubatureRule.js";

export class FormFactorClusteredStrategy {
    // Start of the search of the minimum and maximum of the kernel over the cubature nodes
    private static readonly KERNEL_BOUND_START = 1e30;

    /// BORROW: `linkRef`, `cubatureRuleRcvRef`, `cubatureRuleSrcRef`, `GxyRef`: valid during the call
    public static doConstantAreaToAreaFormFactor(
        linkRef: Interaction,
        cubatureRuleRcvRef: CubatureRule,
        cubatureRuleSrcRef: CubatureRule,
        GxyRef: number[][],
    ): void {
        /// BORROW: result of `Interaction.getReceiverElement`; valid in this function
        const receiverElementRef = linkRef.getReceiverElement();
        /// BORROW: result of `Interaction.getSourceElement`; valid in this function
        const sourceElementRef = linkRef.getSourceElement();

        let G = 0.0;
        let gMin = FormFactorClusteredStrategy.KERNEL_BOUND_START;
        let gMax = -FormFactorClusteredStrategy.KERNEL_BOUND_START;

        for (let k = 0; k < cubatureRuleRcvRef.getNumberOfNodes(); k++) {
            let Gx = 0.0;
            for (let l = 0; l < cubatureRuleSrcRef.getNumberOfNodes(); l++) {
                Gx += cubatureRuleSrcRef.getWeight(l) * GxyRef[k]![l]!;
            }
            Gx *= sourceElementRef.getArea();

            G += cubatureRuleRcvRef.getWeight(k) * Gx;

            if (Gx > gMax) {
                gMax = Gx;
            }
            if (Gx < gMin) {
                gMin = Gx;
            }
        }

        // The constant cluster kernel (0.25 cosine terms, cubature nodes on bounding box
        // corners) can produce a form factor G = K / receiverArea far above 1 for nearly
        // touching clusters (e.g. the office3 bookshelf boards, ~1 cm apart): sample node
        // pairs almost coincide and 1/(PI*d^2) explodes. Reciprocal links with G > 1 form a
        // feedback loop with gain above 1 that makes the radiosity solution diverge (red
        // glow on the shelf). Energy conservation bounds any real form factor by 1, so the
        // estimate is clamped here; legitimate links always satisfy G < 1 and are unaffected.
        if (G > 1.0) {
            G = 1.0;
        }

        linkRef.getK()[0] = receiverElementRef.getArea() * G;

        linkRef.setDeltaK(G - gMin);
        if (gMax - G > linkRef.getDeltaK()) {
            linkRef.setDeltaK(gMax - G);
        }
        linkRef.setNumberOfReceiverCubaturePositions(1);
    }

    /**
    Returns visibility through the occluder candidates. The source size
    is the diameter of the source surface. min feature size is the minimal
    diameter of a feature (umbra or whole lit region on the receiver)
    that one is interested in. Approximate visibility computations are allowed
    for occluders that cast features with diameter smaller than
    min feature size. If there is a "hard" occlusion, the first patch tested that
    lead to this conclusion is added to the shadow cache
    */
    /// BORROW: `geometryOccluderListRef`, `shadowCacheRef`, `rayRef`, `galerkinStateRef`: valid during the call
    public static geomListMultiResolutionVisibility(
        geometryOccluderListRef: GalerkinCandidateList | null,
        shadowCacheRef: ShadowCache,
        rayRef: Ray,
        rcvDist: number,
        srcSize: number,
        minimumFeatureSize: number,
        galerkinStateRef: GalerkinState,
        exclusions: GalerkinRayExclusions,
        epsilon: number,
    ): number {
        let vis = 1.0;

        for (let i = 0; geometryOccluderListRef !== null && i < geometryOccluderListRef.size(); i++) {
            const v = FormFactorClusteredStrategy.occluderMultiResolutionVisibility(
                shadowCacheRef,
                geometryOccluderListRef.getNode(i),
                geometryOccluderListRef,
                i,
                rayRef,
                rcvDist,
                srcSize,
                minimumFeatureSize,
                galerkinStateRef,
                exclusions,
                epsilon,
            );
            if (v < epsilon) {
                return 0.0;
            } else {
                vis *= v;
            }
        }

        return vis;
    }

    /**
    Visibility through one occluder: a node of the geometry table (with its
    cluster element, if any) or, when node is -1, the face set of an entry of
    a candidate list (entry of candidates)
    */
    /// BORROW: `shadowCacheRef`, `candidatesRef`, `rayRef`, `galerkinStateRef`: valid during the call
    private static occluderMultiResolutionVisibility(
        shadowCacheRef: ShadowCache,
        node: number,
        candidatesRef: GalerkinCandidateList | null,
        entry: number,
        rayRef: Ray,
        rcvDist: number,
        srcSize: number,
        minimumFeatureSize: number,
        galerkinStateRef: GalerkinState,
        exclusions: GalerkinRayExclusions,
        epsilon: number,
    ): number {
        /// BORROW: result of `GalerkinState.getGeometries`; valid in this function
        const geometriesRef = galerkinStateRef.getGeometries()!;
        if (exclusions.excludesNode(node)) {
            return 1.0;
        }

        // A face set made by shaft culling is bounded and has no cluster element
        if (node >= 0 && !geometriesRef.isBounded(node)) {
            Logger.reportMessage(
                "FormFactorClusteredStrategy",
                Logger.FATAL_ERROR,
                "geometryMultiResolutionVisibility",
                "Don't know what to do with unbounded geoms",
            );
        }

        let fSize = Number.MAX_VALUE;
        const tMinimum = [rcvDist * epsilon];
        const tMaximum = [rcvDist];
        /// BORROW: result of `GalerkinGeometryTable.getBounds`, result of `GalerkinCandidateList.getBounds`; valid in
        /// this function
        const boundingBoxRef = node >= 0 ? geometriesRef.getBounds(node) : candidatesRef!.getBounds(entry);

        // Check ray/bounding volume intersection and compute feature size of occluder
        /// BORROW: result of `GalerkinState.clusterElement`; valid in this function
        const clusterRef = galerkinStateRef.clusterElement(node);

        const vectorTmp = rayRef.getOrigin().add(rayRef.getDirection().multiply(tMinimum[0]!));
        if (!boundingBoxRef.containsPointWithTolerance(vectorTmp, 0.0)) {
            if (!boundingBoxRef.clipRaySegment(rayRef, tMinimum, tMaximum, epsilon)) {
                // Ray doesn't intersect the bounding box of the occluder within
                // distance interval tMinimum ... tMaximum
                return 1.0;
            }

            if (clusterRef !== null) {
                // Compute feature size using equivalent blocker size of the occluder
                const t = (tMinimum[0]! + tMaximum[0]!) / 2.0; // Put the centre of the equivalent blocker halfway tMinimum and tMaximum
                fSize = srcSize + (rcvDist / t) * (clusterRef.getBlockerSize() - srcSize);
            }
        }

        if (fSize < minimumFeatureSize) {
            let kappa = 0.0;

            const vol =
                (boundingBoxRef.extent(0) + epsilon) *
                (boundingBoxRef.extent(1) + epsilon) *
                (boundingBoxRef.extent(2) + epsilon);

            if (clusterRef !== null) {
                kappa = clusterRef.getArea() / (4.0 * vol);
            }
            return Math.exp(-kappa * (tMaximum[0]! - tMinimum[0]!));
        } else {
            if (node >= 0 && geometriesRef.isAggregate(node)) {
                let vis = 1.0;
                for (let i = 0; i < geometriesRef.getNumberOfItems(node); i++) {
                    const v = FormFactorClusteredStrategy.occluderMultiResolutionVisibility(
                        shadowCacheRef,
                        geometriesRef.getItem(node, i),
                        null,
                        -1,
                        rayRef,
                        rcvDist,
                        srcSize,
                        minimumFeatureSize,
                        galerkinStateRef,
                        exclusions,
                        epsilon,
                    );
                    if (v < epsilon) {
                        return 0.0;
                    } else {
                        vis *= v;
                    }
                }
                return vis;
            } else {
                const faces = galerkinStateRef.getFaces()!;
                const distance = [rcvDist];
                const hit =
                    node >= 0
                        ? GalerkinOccluderTest.nodeFacesFirstHit(
                              faces,
                              geometriesRef,
                              node,
                              rayRef,
                              rcvDist * epsilon,
                              distance,
                              exclusions,
                          )
                        : GalerkinOccluderTest.faceSetFirstHit(
                              faces,
                              candidatesRef!,
                              entry,
                              rayRef,
                              rcvDist * epsilon,
                              distance,
                              exclusions,
                          );

                if (hit >= 0) {
                    shadowCacheRef.addToShadowCache(hit);
                    return 0.0;
                } else {
                    return 1.0;
                }
            }
        }
    }
}
