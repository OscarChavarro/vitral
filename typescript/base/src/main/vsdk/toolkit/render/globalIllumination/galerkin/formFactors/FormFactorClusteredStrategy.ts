import type { Ray } from "../../../../environment/geometry/element/Ray.js";
import { Logger } from "../../../../common/logging/Logger.js";
import type { GalerkinState } from "../hierarchicalModel/GalerkinState.js";
import type { Interaction } from "../hierarchicalModel/Interaction.js";
import type { GalerkinCandidateList } from "../shaftCulling/GalerkinCandidateList.js";
import { GalerkinOccluderTest } from "../shaftCulling/GalerkinOccluderTest.js";
import type { GalerkinRayExclusions } from "../shaftCulling/GalerkinRayExclusions.js";
import type { ShadowCache } from "../shaftCulling/ShadowCache.js";
import type { CubatureRule } from "../../../../numericalAnalysis/cubatureRules/CubatureRule.js";

export class FormFactorClusteredStrategy {
    // Start of the search of the minimum and maximum of the kernel over the cubature nodes
    private static readonly KERNEL_BOUND_START = 1e30;

    public static doConstantAreaToAreaFormFactor(
        link: Interaction,
        cubatureRuleRcv: CubatureRule,
        cubatureRuleSrc: CubatureRule,
        Gxy: number[][],
    ): void {
        const receiverElement = link.getReceiverElement();
        const sourceElement = link.getSourceElement();

        let G = 0.0;
        let gMin = FormFactorClusteredStrategy.KERNEL_BOUND_START;
        let gMax = -FormFactorClusteredStrategy.KERNEL_BOUND_START;

        for (let k = 0; k < cubatureRuleRcv.getNumberOfNodes(); k++) {
            let Gx = 0.0;
            for (let l = 0; l < cubatureRuleSrc.getNumberOfNodes(); l++) {
                Gx += cubatureRuleSrc.getWeight(l) * Gxy[k]![l]!;
            }
            Gx *= sourceElement.getArea();

            G += cubatureRuleRcv.getWeight(k) * Gx;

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

        link.getK()[0] = receiverElement.getArea() * G;

        link.setDeltaK(G - gMin);
        if (gMax - G > link.getDeltaK()) {
            link.setDeltaK(gMax - G);
        }
        link.setNumberOfReceiverCubaturePositions(1);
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
    public static geomListMultiResolutionVisibility(
        geometryOccluderList: GalerkinCandidateList | null,
        shadowCache: ShadowCache,
        ray: Ray,
        rcvDist: number,
        srcSize: number,
        minimumFeatureSize: number,
        galerkinState: GalerkinState,
        exclusions: GalerkinRayExclusions,
        epsilon: number,
    ): number {
        let vis = 1.0;

        for (let i = 0; geometryOccluderList !== null && i < geometryOccluderList.size(); i++) {
            const v = FormFactorClusteredStrategy.occluderMultiResolutionVisibility(
                shadowCache,
                geometryOccluderList.getNode(i),
                geometryOccluderList,
                i,
                ray,
                rcvDist,
                srcSize,
                minimumFeatureSize,
                galerkinState,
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
    private static occluderMultiResolutionVisibility(
        shadowCache: ShadowCache,
        node: number,
        candidates: GalerkinCandidateList | null,
        entry: number,
        ray: Ray,
        rcvDist: number,
        srcSize: number,
        minimumFeatureSize: number,
        galerkinState: GalerkinState,
        exclusions: GalerkinRayExclusions,
        epsilon: number,
    ): number {
        const geometries = galerkinState.getGeometries()!;
        if (exclusions.excludesNode(node)) {
            return 1.0;
        }

        // A face set made by shaft culling is bounded and has no cluster element
        if (node >= 0 && !geometries.isBounded(node)) {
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
        const boundingBox = node >= 0 ? geometries.getBounds(node) : candidates!.getBounds(entry);

        // Check ray/bounding volume intersection and compute feature size of occluder
        const cluster = galerkinState.clusterElement(node);

        const vectorTmp = ray.getOrigin().add(ray.getDirection().multiply(tMinimum[0]!));
        if (!boundingBox.containsPointWithTolerance(vectorTmp, 0.0)) {
            if (!boundingBox.clipRaySegment(ray, tMinimum, tMaximum, epsilon)) {
                // Ray doesn't intersect the bounding box of the occluder within
                // distance interval tMinimum ... tMaximum
                return 1.0;
            }

            if (cluster !== null) {
                // Compute feature size using equivalent blocker size of the occluder
                const t = (tMinimum[0]! + tMaximum[0]!) / 2.0; // Put the centre of the equivalent blocker halfway tMinimum and tMaximum
                fSize = srcSize + (rcvDist / t) * (cluster.getBlockerSize() - srcSize);
            }
        }

        if (fSize < minimumFeatureSize) {
            let kappa = 0.0;

            const vol =
                (boundingBox.extent(0) + epsilon) *
                (boundingBox.extent(1) + epsilon) *
                (boundingBox.extent(2) + epsilon);

            if (cluster !== null) {
                kappa = cluster.getArea() / (4.0 * vol);
            }
            return Math.exp(-kappa * (tMaximum[0]! - tMinimum[0]!));
        } else {
            if (node >= 0 && geometries.isAggregate(node)) {
                let vis = 1.0;
                for (let i = 0; i < geometries.getNumberOfItems(node); i++) {
                    const v = FormFactorClusteredStrategy.occluderMultiResolutionVisibility(
                        shadowCache,
                        geometries.getItem(node, i),
                        null,
                        -1,
                        ray,
                        rcvDist,
                        srcSize,
                        minimumFeatureSize,
                        galerkinState,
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
                const faces = galerkinState.getFaces()!;
                const distance = [rcvDist];
                const hit =
                    node >= 0
                        ? GalerkinOccluderTest.nodeFacesFirstHit(
                              faces,
                              geometries,
                              node,
                              ray,
                              rcvDist * epsilon,
                              distance,
                              exclusions,
                          )
                        : GalerkinOccluderTest.faceSetFirstHit(
                              faces,
                              candidates!,
                              entry,
                              ray,
                              rcvDist * epsilon,
                              distance,
                              exclusions,
                          );

                if (hit >= 0) {
                    shadowCache.addToShadowCache(hit);
                    return 0.0;
                } else {
                    return 1.0;
                }
            }
        }
    }
}
