import { ColorRgbMutable } from "../../../../common/color/ColorRgbMutable.js";
import { Ray } from "../../../../environment/geometry/element/Ray.js";
import { Vector2Dd } from "../../../../mathCore/linealAlgebra/Vector2Dd.js";
import { Vector3Dd } from "../../../../mathCore/linealAlgebra/Vector3Dd.js";
import { GalerkinBasis } from "../hierarchicalModel/GalerkinBasis.js";
import { GalerkinClusteringStrategy } from "../configuration/GalerkinClusteringStrategy.js";
import { GalerkinElement } from "../hierarchicalModel/GalerkinElement.js";
import { GalerkinIterationMethod } from "../configuration/GalerkinIterationMethod.js";
import { GalerkinRole } from "../hierarchicalModel/GalerkinRole.js";
import { GalerkinState } from "../hierarchicalModel/GalerkinState.js";
import { Interaction } from "../hierarchicalModel/Interaction.js";
import type { GalerkinCandidateList } from "../shaftCulling/GalerkinCandidateList.js";
import { GalerkinOccluderTest } from "../shaftCulling/GalerkinOccluderTest.js";
import { GalerkinRayExclusions } from "../shaftCulling/GalerkinRayExclusions.js";
import type { GalerkinVisibilityWorkspace } from "../shaftCulling/GalerkinVisibilityWorkspace.js";
import { ShadowCache } from "../shaftCulling/ShadowCache.js";
import type { CubatureRule } from "../../../../mathCore/numericalAnalysis/cubatureRules/CubatureRule.js";
import { AxisAlignedBoundingBox } from "../../../../environment/geometry/boundingVolumeHierarchy/AxisAlignedBoundingBox.js";
import { FormFactorClusteredStrategy } from "./FormFactorClusteredStrategy.js";
import { FormFactorWorkspace } from "../hierarchicalModel/FormFactorWorkspace.js";

export class FormFactorStrategy {
    // Start of the search of the minimum and maximum of the kernel over the cubature nodes
    private static readonly KERNEL_BOUND_START = 1e30;

    /// BORROW: `shadowCacheRef`, `galerkinStateRef`, `workspaceRef`: valid during the call
    private static cachedShadowTest(
        shadowCacheRef: ShadowCache,
        ray: Ray,
        shortenedDistance: number,
        galerkinStateRef: GalerkinState,
        exclusions: GalerkinRayExclusions,
        workspaceRef: FormFactorWorkspace,
        epsilon: number,
    ): boolean {
        const distance = workspaceRef.getKernelDistance();
        distance[0] = shortenedDistance;
        return shadowCacheRef.cacheHit(galerkinStateRef.getFaces()!, ray, distance, exclusions, epsilon) >= 0;
    }

    /**
    Tests whether the ray intersects a candidate occluder (or, for the world
    lists, the scene). Returns -1 if the ray hits nothing. Returns an arbitrary hit
    patch if the ray does intersect one or more geometries. Intersections
    further away than minimumDistance are ignored.
    */
    /// BORROW: `rayRef`, `candidatesRef`, `visibilityWorkspaceRef`, `shadowCacheRef`, `galerkinStateRef`,
    /// `workspaceRef`: valid during the call
    private static shadowTestDiscretization(
        rayRef: Ray,
        candidatesRef: GalerkinCandidateList | null,
        visibilityWorkspaceRef: GalerkinVisibilityWorkspace | null,
        shadowCacheRef: ShadowCache,
        minimumDistance: number,
        isSceneGeometry: boolean,
        isClusteredGeometry: boolean,
        galerkinStateRef: GalerkinState,
        exclusions: GalerkinRayExclusions,
        workspaceRef: FormFactorWorkspace,
        epsilon: number,
    ): number {
        /// BORROW: result of `FormFactorWorkspace.getShadowStatistics`; valid in this function
        const shadowStatisticsRef = workspaceRef.getShadowStatistics();
        shadowStatisticsRef.recordShadowRay();
        const faces = galerkinStateRef.getFaces()!;
        const dist = workspaceRef.getShadowTestDistance();
        dist[0] = minimumDistance;
        let hit = shadowCacheRef.cacheHit(faces, rayRef, dist, exclusions, epsilon);
        if (hit >= 0) {
            shadowStatisticsRef.recordShadowCacheHit();
            return hit;
        }

        if (!isClusteredGeometry && !isSceneGeometry) {
            hit = GalerkinOccluderTest.candidatesFirstHit(
                faces,
                galerkinStateRef.getGeometries()!,
                candidatesRef,
                rayRef,
                epsilon * dist[0]!,
                dist,
                exclusions,
                epsilon,
            );
        } else {
            hit = galerkinStateRef
                .getVisibility()!
                .anyFrontFaceHit(rayRef, epsilon * dist[0]!, dist, exclusions, visibilityWorkspaceRef!);
        }

        if (hit >= 0) {
            shadowCacheRef.addToShadowCache(hit);
        }
        return hit;
    }

    /// BORROW: `elementRef`, `galerkinStateRef`, `crRef`, `xRef`: valid during the call
    private static determineNodes(
        elementRef: GalerkinElement,
        role: GalerkinRole,
        galerkinStateRef: GalerkinState,
        crRef: Array<CubatureRule | null>,
        xRef: Vector3Dd[],
    ): void {
        if (elementRef === null || crRef === null || crRef.length === 0 || xRef === null) {
            return;
        }

        if (elementRef.isCluster()) {
            crRef[0] = galerkinStateRef.getClusterRule();
            const bb = elementRef.bounds(AxisAlignedBoundingBox.empty());
            const dx = bb.extent(0);
            const dy = bb.extent(1);
            const dz = bb.extent(2);
            const minX = bb.getMin().x();
            const minY = bb.getMin().y();
            const minZ = bb.getMin().z();
            for (
                let k = 0;
                crRef[0] !== null && k < (crRef[0] as CubatureRule).getNumberOfNodes() && k < xRef.length;
                k++
            ) {
                if (xRef[k] === null) {
                    xRef[k] = new Vector3Dd();
                }
                xRef[k]! = new Vector3Dd(
                    minX + (crRef[0] as CubatureRule).getU(k) * dx,
                    minY + (crRef[0] as CubatureRule).getV(k) * dy,
                    minZ + (crRef[0] as CubatureRule).getT(k) * dz,
                );
            }
            return;
        }

        switch (elementRef.getFace().getNumberOfVertices()) {
            case 3:
                crRef[0] =
                    role === GalerkinRole.RECEIVER
                        ? galerkinStateRef.getReceiverTriangleCubatureRule()
                        : galerkinStateRef.getSourceTriangleCubatureRule();
                break;
            case 4:
                crRef[0] =
                    role === GalerkinRole.RECEIVER
                        ? galerkinStateRef.getReceiverQuadCubatureRule()
                        : galerkinStateRef.getSourceQuadCubatureRule();
                break;
            default:
                crRef[0] = null;
                return;
        }

        const topTransform = elementRef.topTransform();

        for (
            let k = 0;
            crRef[0] !== null && k < (crRef[0] as CubatureRule).getNumberOfNodes() && k < xRef.length;
            k++
        ) {
            if (xRef[k] === null) {
                xRef[k] = new Vector3Dd();
            }
            let node = new Vector2Dd((crRef[0] as CubatureRule).getU(k), (crRef[0] as CubatureRule).getV(k));
            if (topTransform !== null) {
                node = topTransform.transformPoint(node);
            }
            xRef[k] = elementRef.getFace().uniformPointAt(node.x(), node.y());
        }
    }

    /**
    Computes the radiosity kernel without visibility, for the unit direction from a node of the
    source to one of the receiver and the distance between them. It is 0 when the nodes do not
    face each other. Equation [BEKA1996](1), without reflectivity term
    */
    /// ARENA: `receiverElementRef`, `sourceElementRef`: element of the `GalerkinElementTable` of the state; released
    /// with its tree by the solver
    private static unoccludedKernel(
        direction: Vector3Dd,
        distance: number,
        receiverElementRef: GalerkinElement,
        sourceElementRef: GalerkinElement,
    ): number {
        let cosThetaY: number;
        if (sourceElementRef.isCluster()) {
            cosThetaY = 0.25;
        } else {
            cosThetaY = direction.dotProduct(sourceElementRef.getFace().getNormal());
            if (cosThetaY <= 0.0) {
                return 0.0;
            }
        }

        let cosThetaX: number;
        if (receiverElementRef.isCluster()) {
            cosThetaX = 0.25;
        } else {
            cosThetaX = -direction.dotProduct(receiverElementRef.getFace().getNormal());
            if (cosThetaX <= 0.0) {
                return 0.0;
            }
        }

        return (cosThetaX * cosThetaY) / (globalThis.Math.PI * distance * distance);
    }

    /// ARENA: `receiverElementRef`, `sourceElementRef`: element of the `GalerkinElementTable` of the state; released
    /// with its tree by the solver
    /// BORROW: `shadowCacheRef`, `visibilityWorkspaceRef`, `shadowGeometryListRef`, `galerkinStateRef`, `workspaceRef`:
    /// valid during the call
    private static evaluatePointsPairKernel(
        shadowCacheRef: ShadowCache,
        visibilityWorkspaceRef: GalerkinVisibilityWorkspace | null,
        x: Vector3Dd,
        y: Vector3Dd,
        receiverElementRef: GalerkinElement,
        sourceElementRef: GalerkinElement,
        shadowGeometryListRef: GalerkinCandidateList | null,
        isSceneGeometry: boolean,
        isClusteredGeometry: boolean,
        galerkinStateRef: GalerkinState,
        exclusions: GalerkinRayExclusions,
        workspaceRef: FormFactorWorkspace,
        epsilon: number,
    ): number {
        let ray = Ray.fromAffine(y, x.subtract(y));
        const distance = ray.getDirection().length();
        if (distance < epsilon) {
            return 0.0;
        }
        ray = ray.withDirection(ray.getDirection().multiplyByInverse(distance, epsilon));

        const formFactorKernelTerm = FormFactorStrategy.unoccludedKernel(
            ray.getDirection(),
            distance,
            receiverElementRef,
            sourceElementRef,
        );
        if (formFactorKernelTerm <= 0.0) {
            return 0.0;
        }
        const shortenedDistance = distance * (1.0 - epsilon);

        let visibilityFactor: number;
        if (shadowGeometryListRef === null || shadowGeometryListRef.size() === 0) {
            visibilityFactor = 1.0;
        } else if (galerkinStateRef.getMultiResolutionVisibility() === 0) {
            const h = FormFactorStrategy.shadowTestDiscretization(
                ray,
                shadowGeometryListRef,
                visibilityWorkspaceRef,
                shadowCacheRef,
                shortenedDistance,
                isSceneGeometry,
                isClusteredGeometry,
                galerkinStateRef,
                exclusions,
                workspaceRef,
                epsilon,
            );
            visibilityFactor = h < 0 ? 1.0 : 0.0;
        } else if (
            FormFactorStrategy.cachedShadowTest(
                shadowCacheRef,
                ray,
                shortenedDistance,
                galerkinStateRef,
                exclusions,
                workspaceRef,
                epsilon,
            )
        ) {
            visibilityFactor = 0.0;
        } else {
            const minimumFeatureSize =
                2.0 *
                globalThis.Math.sqrt(
                    (galerkinStateRef.getRadiometry().getTotalArea() * galerkinStateRef.getRelMinElemArea()) /
                        globalThis.Math.PI,
                );
            visibilityFactor = FormFactorClusteredStrategy.geomListMultiResolutionVisibility(
                shadowGeometryListRef,
                shadowCacheRef,
                ray,
                shortenedDistance,
                sourceElementRef.getBlockerSize(),
                minimumFeatureSize,
                galerkinStateRef,
                exclusions,
                epsilon,
            );
        }

        return formFactorKernelTerm * visibilityFactor;
    }

    /// BORROW: `visibilityWorkspaceRef`, `formFactorWorkspaceRef`, `geometryShadowListRef`, `linkRef`,
    /// `galerkinStateRef`: valid during the call
    public static computeAreaToAreaFormFactorVisibility(
        visibilityWorkspaceRef: GalerkinVisibilityWorkspace | null,
        formFactorWorkspaceRef: FormFactorWorkspace,
        geometryShadowListRef: GalerkinCandidateList | null,
        isSceneGeometry: boolean,
        isClusteredGeometry: boolean,
        linkRef: Interaction,
        galerkinStateRef: GalerkinState,
        epsilon: number,
    ): void {
        /// BORROW: result of `Interaction.getReceiverElement`; valid in this function
        const receiverElementRef = linkRef.getReceiverElement();
        /// BORROW: result of `Interaction.getSourceElement`; valid in this function
        const sourceElementRef = linkRef.getSourceElement();
        if (receiverElementRef === null || sourceElementRef === null) {
            linkRef.setVisibility(0);
            return;
        }

        let m = linkRef.getNumberOfBasisFunctionsOnReceiver() * linkRef.getNumberOfBasisFunctionsOnSource();
        if (m <= 0) {
            m = 1;
        }
        const K = linkRef.getK(); // The row holds getCoefficientsPerLink >= m coefficients
        for (let i = 0; i < m; i++) {
            K[i] = 0.0;
        }

        if (receiverElementRef.isCluster() || sourceElementRef.isCluster()) {
            const receiverBoundingBox = receiverElementRef.bounds(AxisAlignedBoundingBox.empty());
            const sourceBoundingBox = sourceElementRef.bounds(AxisAlignedBoundingBox.empty());
            if (!receiverBoundingBox.isDisjointFrom(sourceBoundingBox)) {
                linkRef.setDeltaK(1.0);
                linkRef.setNumberOfReceiverCubaturePositions(1);
                linkRef.setVisibility(128);
                return;
            }
        } else if (receiverElementRef === sourceElementRef) {
            linkRef.setDeltaK(0.0);
            linkRef.setNumberOfReceiverCubaturePositions(1);
            linkRef.setVisibility(0);
            return;
        }

        // If the receiver is another one than before, determine the cubature rule to be
        // used on it and the nodes (positions on the patch); same for the source element
        // The cubature rules, nodes and kernel values of the last pair are kept in
        // the form factor workspace
        const cachedX = formFactorWorkspaceRef.getReceiverNodes();
        const cachedY = formFactorWorkspaceRef.getSourceNodes();
        const cachedGxy = formFactorWorkspaceRef.getKernel();
        const sameReceiver = receiverElementRef === formFactorWorkspaceRef.getLastReceiver();
        const sameSource = sourceElementRef === formFactorWorkspaceRef.getLastSource();
        if (!sameReceiver) {
            const receiverCubatureRuleRef: Array<CubatureRule | null> = [
                formFactorWorkspaceRef.getReceiverCubatureRule(),
            ];
            FormFactorStrategy.determineNodes(
                receiverElementRef,
                GalerkinRole.RECEIVER,
                galerkinStateRef,
                receiverCubatureRuleRef,
                cachedX,
            );
            formFactorWorkspaceRef.setReceiverCubatureRule(receiverCubatureRuleRef[0] ?? null);
        }
        if (!sameSource) {
            /// BORROW: result of `FormFactorWorkspace.getSourceCubatureRule`; valid in this function
            const sourceCubatureRuleRef: Array<CubatureRule | null> = [formFactorWorkspaceRef.getSourceCubatureRule()];
            FormFactorStrategy.determineNodes(
                sourceElementRef,
                GalerkinRole.SOURCE,
                galerkinStateRef,
                sourceCubatureRuleRef,
                cachedY,
            );
            formFactorWorkspaceRef.setSourceCubatureRule(sourceCubatureRuleRef[0] ?? null);
        }

        /// BORROW: result of `FormFactorWorkspace.getReceiverCubatureRule`; valid in this function
        const receiverCubatureRuleRef = formFactorWorkspaceRef.getReceiverCubatureRule();
        /// BORROW: result of `FormFactorWorkspace.getSourceCubatureRule`; valid in this function
        const sourceCubatureRuleRef = formFactorWorkspaceRef.getSourceCubatureRule();
        if (receiverCubatureRuleRef === null || sourceCubatureRuleRef === null) {
            linkRef.setDeltaK(0.0);
            linkRef.setNumberOfReceiverCubaturePositions(1);
            linkRef.setVisibility(0);
            return;
        }

        // Evaluate the radiosity kernel between each pair of nodes on the source and the
        // receiver element only if at least the receiver or the source changed since last time
        if (!sameReceiver || !sameSource) {
            const shadowCache = new ShadowCache();
            // Exclude the faces (and their twins) in order to avoid immediate
            // self-intersections, and the faces below a cluster
            /// BORROW: result of `GalerkinState.getFaces`; valid in this function
            const facesRef = galerkinStateRef.getFaces()!;
            /// BORROW: result of `GalerkinState.getGeometries`; valid in this function
            const geometriesRef = galerkinStateRef.getGeometries()!;
            const receiverFace = receiverElementRef.isCluster() ? -1 : receiverElementRef.getFaceIndex();
            const sourceFace = sourceElementRef.isCluster() ? -1 : sourceElementRef.getFaceIndex();
            const receiverTwin = receiverFace >= 0 ? facesRef.getTwin(receiverFace) : -1;
            const sourceTwin = sourceFace >= 0 ? facesRef.getTwin(sourceFace) : -1;
            const receiverNode = receiverElementRef.isCluster() ? receiverElementRef.getNode() : -1;
            const sourceNode = sourceElementRef.isCluster() ? sourceElementRef.getNode() : -1;
            const receiverFirstFace = receiverNode >= 0 ? geometriesRef.getFirstFace(receiverNode) : 0;
            const receiverLastFace = receiverNode >= 0 ? geometriesRef.getLastFace(receiverNode) : -1;
            const sourceFirstFace = sourceNode >= 0 ? geometriesRef.getFirstFace(sourceNode) : 0;
            const sourceLastFace = sourceNode >= 0 ? geometriesRef.getLastFace(sourceNode) : -1;
            const exclusions = new GalerkinRayExclusions(
                receiverFace,
                receiverTwin,
                sourceFace,
                sourceTwin,
                receiverNode,
                receiverFirstFace,
                receiverLastFace,
                sourceNode,
                sourceFirstFace,
                sourceLastFace,
            );

            let cachedMaximumKernelValue = 0.0;
            let cachedVisibilityCount = 0;
            for (let r = 0; r < receiverCubatureRuleRef.getNumberOfNodes(); r++) {
                for (let s = 0; s < sourceCubatureRuleRef.getNumberOfNodes(); s++) {
                    cachedGxy[r]![s] = FormFactorStrategy.evaluatePointsPairKernel(
                        shadowCache,
                        visibilityWorkspaceRef,
                        cachedX[r]!,
                        cachedY[s]!,
                        receiverElementRef,
                        sourceElementRef,
                        geometryShadowListRef,
                        isSceneGeometry,
                        isClusteredGeometry,
                        galerkinStateRef,
                        exclusions,
                        formFactorWorkspaceRef,
                        epsilon,
                    );
                    if (cachedGxy[r]![s]! > cachedMaximumKernelValue) {
                        cachedMaximumKernelValue = cachedGxy[r]![s]!;
                    }
                    if (globalThis.Math.abs(cachedGxy[r]![s]!) > epsilon) {
                        cachedVisibilityCount++;
                    }
                }
            }

            formFactorWorkspaceRef.setMaximumKernelValue(cachedMaximumKernelValue);
            formFactorWorkspaceRef.setVisibilityCount(cachedVisibilityCount);
            FormFactorStrategy.boundPointToAreaFormFactors(
                receiverCubatureRuleRef,
                sourceCubatureRuleRef,
                sourceElementRef.getArea(),
                cachedGxy,
            );
        }

        const maximumKernelValue = formFactorWorkspaceRef.getMaximumKernelValue();
        /// BORROW: `cachedGxy`; valid in this function
        const GxyRef = cachedGxy;
        const visibilityCount = formFactorWorkspaceRef.getVisibilityCount();

        if (visibilityCount !== 0) {
            if (
                linkRef.getNumberOfBasisFunctionsOnReceiver() === 1 &&
                linkRef.getNumberOfBasisFunctionsOnSource() === 1
            ) {
                FormFactorClusteredStrategy.doConstantAreaToAreaFormFactor(
                    linkRef,
                    receiverCubatureRuleRef,
                    sourceCubatureRuleRef,
                    GxyRef,
                );
            } else {
                FormFactorStrategy.doHigherOrderAreaToAreaFormFactor(
                    linkRef,
                    receiverCubatureRuleRef,
                    sourceCubatureRuleRef,
                    GxyRef,
                    galerkinStateRef,
                );
            }
        } else {
            linkRef.getK()[0]! = 0.0;
            linkRef.setDeltaK(0.0);
            linkRef.setNumberOfReceiverCubaturePositions(1);
        }

        linkRef.setVisibility(
            globalThis.Math.trunc(
                (255.0 * visibilityCount) /
                    (receiverCubatureRuleRef.getNumberOfNodes() * sourceCubatureRuleRef.getNumberOfNodes()),
            ),
        );
        if (
            galerkinStateRef.getExactVisibility() !== 0 &&
            geometryShadowListRef !== null &&
            linkRef.getVisibility() === 255
        ) {
            linkRef.setVisibility(254);
        }

        if (
            galerkinStateRef.getClusteringStrategy() === GalerkinClusteringStrategy.ISOTROPIC &&
            (receiverElementRef.isCluster() || sourceElementRef.isCluster())
        ) {
            linkRef.setDeltaK(maximumKernelValue * sourceElementRef.getArea());
            linkRef.setNumberOfReceiverCubaturePositions(1);
        }

        if (visibilityCount === 0) {
            let unoccludedKernelValue = 0.0;
            for (let r = 0; r < receiverCubatureRuleRef.getNumberOfNodes(); r++) {
                for (let s = 0; s < sourceCubatureRuleRef.getNumberOfNodes(); s++) {
                    const difference = cachedX[r]!.subtract(cachedY[s]!);
                    const distance = difference.length();
                    if (distance >= epsilon) {
                        unoccludedKernelValue = globalThis.Math.max(
                            unoccludedKernelValue,
                            FormFactorStrategy.unoccludedKernel(
                                difference.multiplyByInverse(distance, epsilon),
                                distance,
                                receiverElementRef,
                                sourceElementRef,
                            ),
                        );
                    }
                }
            }
            FormFactorStrategy.keepHiddenCluster(linkRef, unoccludedKernelValue);
        }
        formFactorWorkspaceRef.setLastPair(receiverElementRef, sourceElementRef);
    }

    /**
    The few rays of a cluster only test some of its points, so all of them may be
    stopped while a part of what it has inside is seen. Then the link is not
    forgotten: it carries no light, and its error is all the light that the pair
    would exchange without occluders. So the oracle divides the clusters of the
    pairs that matter, until the surfaces decide. Nothing changes in a link that
    has some visibility, or between two surfaces
    @param unoccludedKernelValue the maximum kernel of the node pairs, without visibility
    */
    /// BORROW: `linkRef`: valid during the call
    private static keepHiddenCluster(linkRef: Interaction, unoccludedKernelValue: number): void {
        const hasCluster = linkRef.getReceiverElement().isCluster() || linkRef.getSourceElement().isCluster();
        if (linkRef.getVisibility() !== 0 || !hasCluster || unoccludedKernelValue <= 0.0) {
            return;
        }
        linkRef
            .getK()
            .fill(0.0, 0, linkRef.getNumberOfBasisFunctionsOnReceiver() * linkRef.getNumberOfBasisFunctionsOnSource());
        linkRef.setNumberOfReceiverCubaturePositions(1);
        linkRef.setDeltaK(unoccludedKernelValue * linkRef.getSourceElement().getArea());
        linkRef.setVisibility(1);
    }

    /**
    Bounds the point-to-area form factor at every receiver node by 1. The form
    factor from a point x_k to the source, G(x_k) = A_s sum_l w_l G(x_k, y_l), is
    the fraction of the hemisphere over x_k that the source covers, so it never
    exceeds 1: summed over all sources it is at most 1, the bound [BEKA1996]
    section 4.1 states after its equation (11). The cubature estimate is the
    imprecise numerical integration of [BEKA1996] section 7, and it exceeds it when
    nodes of two elements nearly touch (elements meeting at an edge or a corner),
    where 1 / (pi r^2) explodes. With elements already at the minimum area the
    refinement cannot remove such a link, and a link with G > 1 and its reciprocal
    form a feedback loop of gain above 1 that makes the solution diverge (a tiny
    element turns into a bright emitter). The kernel values of a receiver node
    whose estimate exceeds 1 are scaled by the same factor, so that the node's
    estimate is 1 and its shape over the source (the higher order coefficients
    and the error estimate) is kept. Legitimate estimates are below 1 and stay
    untouched. With nodes on cluster bounding boxes (0.25 cosine terms) the same
    bound holds
    */
    /// BORROW: `receiverCubatureRuleRef`, `sourceCubatureRuleRef`, `GxyRef`: valid during the call
    private static boundPointToAreaFormFactors(
        receiverCubatureRuleRef: CubatureRule | null,
        sourceCubatureRuleRef: CubatureRule | null,
        sourceArea: number,
        GxyRef: number[][],
    ): void {
        for (
            let k = 0;
            receiverCubatureRuleRef !== null &&
            sourceCubatureRuleRef !== null &&
            k < receiverCubatureRuleRef.getNumberOfNodes();
            k++
        ) {
            let g = 0.0;
            for (let l = 0; l < sourceCubatureRuleRef.getNumberOfNodes(); l++) {
                g += sourceCubatureRuleRef.getWeight(l) * GxyRef[k]![l]!;
            }
            g *= sourceArea;
            if (g > 1.0) {
                const scale = 1.0 / g;
                for (let l = 0; l < sourceCubatureRuleRef.getNumberOfNodes(); l++) {
                    GxyRef[k]![l]! *= scale;
                }
            }
        }
    }

    /// BORROW: `twoPatchesInteractionRef`, `receiverCubatureRuleRef`, `sourceCubatureRuleRef`, `GxyRef`,
    /// `galerkinStateRef`: valid during the call
    private static doHigherOrderAreaToAreaFormFactor(
        twoPatchesInteractionRef: Interaction,
        receiverCubatureRuleRef: CubatureRule,
        sourceCubatureRuleRef: CubatureRule,
        GxyRef: number[][],
        galerkinStateRef: GalerkinState,
    ): void {
        /// BORROW: result of `Interaction.getReceiverElement`; valid in this function
        const receiverElementRef = twoPatchesInteractionRef.getReceiverElement();
        /// BORROW: result of `Interaction.getSourceElement`; valid in this function
        const sourceElementRef = twoPatchesInteractionRef.getSourceElement();

        /// BORROW: result of `GalerkinBasis.basisForVertexCount`; valid in this function
        const receiverBasisRef = receiverElementRef.isCluster()
            ? null
            : GalerkinBasis.basisForVertexCount(receiverElementRef.getFace().getNumberOfVertices());
        /// BORROW: result of `GalerkinBasis.basisForVertexCount`; valid in this function
        const sourceBasisRef = sourceElementRef.isCluster()
            ? null
            : GalerkinBasis.basisForVertexCount(sourceElementRef.getFace().getNumberOfVertices());

        /// BORROW: result of `GalerkinElement.getUnShotRadiance`, result of `GalerkinElement.getRadiance`; valid in
        /// this function
        const sourceRadianceRef =
            galerkinStateRef.getGalerkinIterationMethod() === GalerkinIterationMethod.SOUTH_WELL
                ? (sourceElementRef.getUnShotRadiance() as ColorRgbMutable[])
                : (sourceElementRef.getRadiance() as ColorRgbMutable[]);

        const deltaRadiance = new Array<ColorRgbMutable>(FormFactorWorkspace.MAXIMUM_CUBATURE_NODES);
        for (let i = 0; i < deltaRadiance.length; i++) {
            deltaRadiance[i] = new ColorRgbMutable();
        }
        const gMin = [FormFactorStrategy.KERNEL_BOUND_START];
        const gMax = [-FormFactorStrategy.KERNEL_BOUND_START];

        FormFactorStrategy.computeInteractionFormFactor(
            receiverCubatureRuleRef,
            sourceCubatureRuleRef,
            GxyRef,
            sourceElementRef,
            receiverElementRef,
            sourceBasisRef,
            receiverBasisRef,
            sourceRadianceRef,
            gMin,
            gMax,
            deltaRadiance,
            twoPatchesInteractionRef,
        );

        FormFactorStrategy.computeInteractionError(
            receiverCubatureRuleRef,
            receiverElementRef,
            gMin[0]!,
            gMax[0]!,
            sourceRadianceRef,
            deltaRadiance,
            twoPatchesInteractionRef,
        );
    }

    /// BORROW: `receiverCubatureRuleRef`, `receiverElementRef`, `sourceRadianceRef`, `deltaRadianceRef`, `linkRef`:
    /// valid during the call
    private static computeInteractionError(
        receiverCubatureRuleRef: CubatureRule,
        receiverElementRef: GalerkinElement,
        gMin: number,
        gMax: number,
        sourceRadianceRef: ColorRgbMutable[],
        deltaRadianceRef: ColorRgbMutable[],
        linkRef: Interaction,
    ): void {
        if (sourceRadianceRef[0]!.isBlack()) {
            const gAverage = linkRef.getK()[0]! / receiverElementRef.getArea();
            linkRef.setDeltaK(gMax - gAverage);
            if (gAverage - gMin > linkRef.getDeltaK()) {
                linkRef.setDeltaK(gAverage - gMin);
            }
        } else {
            linkRef.setDeltaK(0.0);
            for (let k = 0; k < receiverCubatureRuleRef.getNumberOfNodes(); k++) {
                deltaRadianceRef[k]!.divide(deltaRadianceRef[k]!, sourceRadianceRef[0]!);
                const delta = globalThis.Math.abs(deltaRadianceRef[k]!.maximumComponent());
                if (delta > linkRef.getDeltaK()) {
                    linkRef.setDeltaK(delta);
                }
            }
        }
        linkRef.setNumberOfReceiverCubaturePositions(1);
    }

    /// BORROW: `receiverCubatureRuleRef`, `sourceCubatureRuleRef`, `GxyRef`, `sourceElementRef`, `receiverElementRef`,
    /// `sourceBasisRef`, `receiverBasisRef`, `sourceRadianceRef`, `gMinRef`, `gMaxRef`, `deltaRadianceRef`,
    /// `twoPatchesInteractionRef`: valid during the call
    private static computeInteractionFormFactor(
        receiverCubatureRuleRef: CubatureRule,
        sourceCubatureRuleRef: CubatureRule,
        GxyRef: number[][],
        sourceElementRef: GalerkinElement,
        receiverElementRef: GalerkinElement,
        sourceBasisRef: GalerkinBasis | null,
        receiverBasisRef: GalerkinBasis | null,
        sourceRadianceRef: ColorRgbMutable[],
        gMinRef: number[],
        gMaxRef: number[],
        deltaRadianceRef: ColorRgbMutable[],
        twoPatchesInteractionRef: Interaction,
    ): void {
        const receiverPhi = new Array<number[]>(GalerkinBasis.MAX_BASIS_SIZE);
        for (let i = 0; i < GalerkinBasis.MAX_BASIS_SIZE; i++) {
            receiverPhi[i] = new Array<number>(FormFactorWorkspace.MAXIMUM_CUBATURE_NODES).fill(0.0);
        }

        for (let k = 0; k < receiverCubatureRuleRef.getNumberOfNodes(); k++) {
            if (receiverElementRef.isCluster()) {
                receiverPhi[0]![k] = 1.0;
            } else {
                for (
                    let alpha = 0;
                    alpha < twoPatchesInteractionRef.getNumberOfBasisFunctionsOnReceiver() && receiverBasisRef !== null;
                    alpha++
                ) {
                    receiverPhi[alpha]![k] = receiverBasisRef.getFunction(alpha)(
                        receiverCubatureRuleRef.getU(k),
                        receiverCubatureRuleRef.getV(k),
                    );
                }
            }
        }

        const sourcePhi = new Array<number>(FormFactorWorkspace.MAXIMUM_CUBATURE_NODES).fill(0.0);
        for (let k = 0; k < receiverCubatureRuleRef.getNumberOfNodes(); k++) {
            deltaRadianceRef[k]!.clear();
        }

        for (let beta = 0; beta < twoPatchesInteractionRef.getNumberOfBasisFunctionsOnSource(); beta++) {
            if (sourceElementRef.isCluster()) {
                for (let l = 0; l < sourceCubatureRuleRef.getNumberOfNodes(); l++) {
                    sourcePhi[l] = 1.0;
                }
            } else {
                for (let l = 0; l < sourceCubatureRuleRef.getNumberOfNodes() && sourceBasisRef !== null; l++) {
                    sourcePhi[l] = sourceBasisRef.getFunction(beta)(
                        sourceCubatureRuleRef.getU(l),
                        sourceCubatureRuleRef.getV(l),
                    );
                }
            }

            const gBeta = new Array<number>(FormFactorWorkspace.MAXIMUM_CUBATURE_NODES).fill(0.0);
            const deltaBeta = new Array<number>(FormFactorWorkspace.MAXIMUM_CUBATURE_NODES).fill(0.0);

            for (let k = 0; k < receiverCubatureRuleRef.getNumberOfNodes(); k++) {
                gBeta[k] = 0.0;
                for (let l = 0; l < sourceCubatureRuleRef.getNumberOfNodes(); l++) {
                    gBeta[k]! += sourceCubatureRuleRef.getWeight(l) * GxyRef[k]![l]! * sourcePhi[l]!;
                }
                gBeta[k]! *= sourceElementRef.getArea();
                deltaBeta[k] = -gBeta[k]!;
            }

            for (let alpha = 0; alpha < twoPatchesInteractionRef.getNumberOfBasisFunctionsOnReceiver(); alpha++) {
                let gAlphaBeta = 0.0;
                for (let k = 0; k < receiverCubatureRuleRef.getNumberOfNodes(); k++) {
                    gAlphaBeta += receiverCubatureRuleRef.getWeight(k) * receiverPhi[alpha]![k]! * gBeta[k]!;
                }
                twoPatchesInteractionRef.getK()[
                    alpha * twoPatchesInteractionRef.getNumberOfBasisFunctionsOnSource() + beta
                ] = receiverElementRef.getArea() * gAlphaBeta;
                for (let k = 0; k < receiverCubatureRuleRef.getNumberOfNodes(); k++) {
                    deltaBeta[k]! += gAlphaBeta * receiverPhi[alpha]![k]!;
                }
            }

            for (let k = 0; k < receiverCubatureRuleRef.getNumberOfNodes(); k++) {
                deltaRadianceRef[k]!.addScaled(deltaRadianceRef[k]!, deltaBeta[k]!, sourceRadianceRef[beta]!);
            }

            if (beta === 0) {
                for (let k = 0; k < receiverCubatureRuleRef.getNumberOfNodes(); k++) {
                    if (gBeta[k]! < gMinRef[0]!) {
                        gMinRef[0] = gBeta[k]!;
                    }
                    if (gBeta[k]! > gMaxRef[0]!) {
                        gMaxRef[0] = gBeta[k]!;
                    }
                }
            }
        }
    }
}
