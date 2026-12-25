import { ColorRgbMutable } from "../../../../common/color/ColorRgbMutable.js";
import { Ray } from "../../../../environment/geometry/element/Ray.js";
import { Vector2Dd } from "../../../../common/linealAlgebra/Vector2Dd.js";
import { Vector3Dd } from "../../../../common/linealAlgebra/Vector3Dd.js";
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
import type { CubatureRule } from "../../../../numericalAnalysis/cubatureRules/CubatureRule.js";
import { AxisAlignedBoundingBox } from "../../../../environment/geometry/boundingVolumeHierarchy/AxisAlignedBoundingBox.js";
import { FormFactorClusteredStrategy } from "./FormFactorClusteredStrategy.js";
import { FormFactorWorkspace } from "../hierarchicalModel/FormFactorWorkspace.js";

export class FormFactorStrategy {
    // Start of the search of the minimum and maximum of the kernel over the cubature nodes
    private static readonly KERNEL_BOUND_START = 1e30;

    private static cachedShadowTest(
        shadowCache: ShadowCache,
        ray: Ray,
        shortenedDistance: number,
        galerkinState: GalerkinState,
        exclusions: GalerkinRayExclusions,
        workspace: FormFactorWorkspace,
        epsilon: number,
    ): boolean {
        const distance = workspace.getKernelDistance();
        distance[0] = shortenedDistance;
        return shadowCache.cacheHit(galerkinState.getFaces()!, ray, distance, exclusions, epsilon) >= 0;
    }

    /**
    Tests whether the ray intersects a candidate occluder (or, for the world
    lists, the scene). Returns -1 if the ray hits nothing. Returns an arbitrary hit
    patch if the ray does intersect one or more geometries. Intersections
    further away than minimumDistance are ignored.
    */
    private static shadowTestDiscretization(
        ray: Ray,
        candidates: GalerkinCandidateList | null,
        visibilityWorkspace: GalerkinVisibilityWorkspace | null,
        shadowCache: ShadowCache,
        minimumDistance: number,
        isSceneGeometry: boolean,
        isClusteredGeometry: boolean,
        galerkinState: GalerkinState,
        exclusions: GalerkinRayExclusions,
        workspace: FormFactorWorkspace,
        epsilon: number,
    ): number {
        const shadowStatistics = workspace.getShadowStatistics();
        shadowStatistics.recordShadowRay();
        const faces = galerkinState.getFaces()!;
        const dist = workspace.getShadowTestDistance();
        dist[0] = minimumDistance;
        let hit = shadowCache.cacheHit(faces, ray, dist, exclusions, epsilon);
        if (hit >= 0) {
            shadowStatistics.recordShadowCacheHit();
            return hit;
        }

        if (!isClusteredGeometry && !isSceneGeometry) {
            hit = GalerkinOccluderTest.candidatesFirstHit(
                faces,
                galerkinState.getGeometries()!,
                candidates,
                ray,
                epsilon * dist[0]!,
                dist,
                exclusions,
                epsilon,
            );
        } else {
            hit = galerkinState
                .getVisibility()!
                .anyFrontFaceHit(ray, epsilon * dist[0]!, dist, exclusions, visibilityWorkspace!);
        }

        if (hit >= 0) {
            shadowCache.addToShadowCache(hit);
        }
        return hit;
    }

    private static determineNodes(
        element: GalerkinElement,
        role: GalerkinRole,
        galerkinState: GalerkinState,
        cr: Array<CubatureRule | null>,
        x: Vector3Dd[],
    ): void {
        if (element === null || cr === null || cr.length === 0 || x === null) {
            return;
        }

        if (element.isCluster()) {
            cr[0] = galerkinState.getClusterRule();
            const bb = element.bounds(AxisAlignedBoundingBox.empty());
            const dx = bb.extent(0);
            const dy = bb.extent(1);
            const dz = bb.extent(2);
            const minX = bb.getMin().x();
            const minY = bb.getMin().y();
            const minZ = bb.getMin().z();
            for (let k = 0; cr[0] !== null && k < (cr[0] as CubatureRule).getNumberOfNodes() && k < x.length; k++) {
                if (x[k] === null) {
                    x[k] = new Vector3Dd();
                }
                x[k]! = new Vector3Dd(
                    minX + (cr[0] as CubatureRule).getU(k) * dx,
                    minY + (cr[0] as CubatureRule).getV(k) * dy,
                    minZ + (cr[0] as CubatureRule).getT(k) * dz,
                );
            }
            return;
        }

        switch (element.getFace().getNumberOfVertices()) {
            case 3:
                cr[0] =
                    role === GalerkinRole.RECEIVER
                        ? galerkinState.getReceiverTriangleCubatureRule()
                        : galerkinState.getSourceTriangleCubatureRule();
                break;
            case 4:
                cr[0] =
                    role === GalerkinRole.RECEIVER
                        ? galerkinState.getReceiverQuadCubatureRule()
                        : galerkinState.getSourceQuadCubatureRule();
                break;
            default:
                cr[0] = null;
                return;
        }

        const topTransform = element.topTransform();

        for (let k = 0; cr[0] !== null && k < (cr[0] as CubatureRule).getNumberOfNodes() && k < x.length; k++) {
            if (x[k] === null) {
                x[k] = new Vector3Dd();
            }
            let node = new Vector2Dd((cr[0] as CubatureRule).getU(k), (cr[0] as CubatureRule).getV(k));
            if (topTransform !== null) {
                node = topTransform.transformPoint(node);
            }
            x[k] = element.getFace().uniformPointAt(node.x(), node.y());
        }
    }

    private static evaluatePointsPairKernel(
        shadowCache: ShadowCache,
        visibilityWorkspace: GalerkinVisibilityWorkspace | null,
        x: Vector3Dd,
        y: Vector3Dd,
        receiverElement: GalerkinElement,
        sourceElement: GalerkinElement,
        shadowGeometryList: GalerkinCandidateList | null,
        isSceneGeometry: boolean,
        isClusteredGeometry: boolean,
        galerkinState: GalerkinState,
        exclusions: GalerkinRayExclusions,
        workspace: FormFactorWorkspace,
        epsilon: number,
    ): number {
        let ray = Ray.fromAffine(y, x.subtract(y));
        const distance = ray.getDirection().length();
        if (distance < epsilon) {
            return 0.0;
        }
        ray = ray.withDirection(ray.getDirection().multiplyByInverse(distance, epsilon));

        let cosThetaY: number;
        if (sourceElement.isCluster()) {
            cosThetaY = 0.25;
        } else {
            cosThetaY = ray.getDirection().dotProduct(sourceElement.getFace().getNormal());
            if (cosThetaY <= 0.0) {
                return 0.0;
            }
        }

        let cosThetaX: number;
        if (receiverElement.isCluster()) {
            cosThetaX = 0.25;
        } else {
            cosThetaX = -ray.getDirection().dotProduct(receiverElement.getFace().getNormal());
            if (cosThetaX <= 0.0) {
                return 0.0;
            }
        }

        const formFactorKernelTerm = (cosThetaX * cosThetaY) / (globalThis.Math.PI * distance * distance);
        const shortenedDistance = distance * (1.0 - epsilon);

        let visibilityFactor: number;
        if (shadowGeometryList === null || shadowGeometryList.size() === 0) {
            visibilityFactor = 1.0;
        } else if (galerkinState.getMultiResolutionVisibility() === 0) {
            const h = FormFactorStrategy.shadowTestDiscretization(
                ray,
                shadowGeometryList,
                visibilityWorkspace,
                shadowCache,
                shortenedDistance,
                isSceneGeometry,
                isClusteredGeometry,
                galerkinState,
                exclusions,
                workspace,
                epsilon,
            );
            visibilityFactor = h < 0 ? 1.0 : 0.0;
        } else if (
            FormFactorStrategy.cachedShadowTest(
                shadowCache,
                ray,
                shortenedDistance,
                galerkinState,
                exclusions,
                workspace,
                epsilon,
            )
        ) {
            visibilityFactor = 0.0;
        } else {
            const minimumFeatureSize =
                2.0 *
                globalThis.Math.sqrt(
                    (galerkinState.getRadiometry().getTotalArea() * galerkinState.getRelMinElemArea()) /
                        globalThis.Math.PI,
                );
            visibilityFactor = FormFactorClusteredStrategy.geomListMultiResolutionVisibility(
                shadowGeometryList,
                shadowCache,
                ray,
                shortenedDistance,
                sourceElement.getBlockerSize(),
                minimumFeatureSize,
                galerkinState,
                exclusions,
                epsilon,
            );
        }

        return formFactorKernelTerm * visibilityFactor;
    }

    public static computeAreaToAreaFormFactorVisibility(
        visibilityWorkspace: GalerkinVisibilityWorkspace | null,
        formFactorWorkspace: FormFactorWorkspace,
        geometryShadowList: GalerkinCandidateList | null,
        isSceneGeometry: boolean,
        isClusteredGeometry: boolean,
        link: Interaction,
        galerkinState: GalerkinState,
        epsilon: number,
    ): void {
        const receiverElement = link.getReceiverElement();
        const sourceElement = link.getSourceElement();
        if (receiverElement === null || sourceElement === null) {
            link.setVisibility(0);
            return;
        }

        let m = link.getNumberOfBasisFunctionsOnReceiver() * link.getNumberOfBasisFunctionsOnSource();
        if (m <= 0) {
            m = 1;
        }
        const K = link.getK(); // The row holds getCoefficientsPerLink >= m coefficients
        for (let i = 0; i < m; i++) {
            K[i] = 0.0;
        }

        if (receiverElement.isCluster() || sourceElement.isCluster()) {
            const receiverBoundingBox = receiverElement.bounds(AxisAlignedBoundingBox.empty());
            const sourceBoundingBox = sourceElement.bounds(AxisAlignedBoundingBox.empty());
            if (!receiverBoundingBox.isDisjointFrom(sourceBoundingBox)) {
                link.setDeltaK(1.0);
                link.setNumberOfReceiverCubaturePositions(1);
                link.setVisibility(128);
                return;
            }
        } else if (receiverElement === sourceElement) {
            link.setDeltaK(0.0);
            link.setNumberOfReceiverCubaturePositions(1);
            link.setVisibility(0);
            return;
        }

        // If the receiver is another one than before, determine the cubature rule to be
        // used on it and the nodes (positions on the patch); same for the source element
        // The cubature rules, nodes and kernel values of the last pair are kept in
        // the form factor workspace
        const cachedX = formFactorWorkspace.getReceiverNodes();
        const cachedY = formFactorWorkspace.getSourceNodes();
        const cachedGxy = formFactorWorkspace.getKernel();
        const sameReceiver = receiverElement === formFactorWorkspace.getLastReceiver();
        const sameSource = sourceElement === formFactorWorkspace.getLastSource();
        if (!sameReceiver) {
            const receiverCubatureRuleRef: Array<CubatureRule | null> = [formFactorWorkspace.getReceiverCubatureRule()];
            FormFactorStrategy.determineNodes(
                receiverElement,
                GalerkinRole.RECEIVER,
                galerkinState,
                receiverCubatureRuleRef,
                cachedX,
            );
            formFactorWorkspace.setReceiverCubatureRule(receiverCubatureRuleRef[0] ?? null);
        }
        if (!sameSource) {
            const sourceCubatureRuleRef: Array<CubatureRule | null> = [formFactorWorkspace.getSourceCubatureRule()];
            FormFactorStrategy.determineNodes(
                sourceElement,
                GalerkinRole.SOURCE,
                galerkinState,
                sourceCubatureRuleRef,
                cachedY,
            );
            formFactorWorkspace.setSourceCubatureRule(sourceCubatureRuleRef[0] ?? null);
        }

        const receiverCubatureRule = formFactorWorkspace.getReceiverCubatureRule();
        const sourceCubatureRule = formFactorWorkspace.getSourceCubatureRule();
        if (receiverCubatureRule === null || sourceCubatureRule === null) {
            link.setDeltaK(0.0);
            link.setNumberOfReceiverCubaturePositions(1);
            link.setVisibility(0);
            return;
        }

        // Evaluate the radiosity kernel between each pair of nodes on the source and the
        // receiver element only if at least the receiver or the source changed since last time
        if (!sameReceiver || !sameSource) {
            const shadowCache = new ShadowCache();
            // Exclude the faces (and their twins) in order to avoid immediate
            // self-intersections, and the faces below a cluster
            const faces = galerkinState.getFaces()!;
            const geometries = galerkinState.getGeometries()!;
            const receiverFace = receiverElement.isCluster() ? -1 : receiverElement.getFaceIndex();
            const sourceFace = sourceElement.isCluster() ? -1 : sourceElement.getFaceIndex();
            const receiverTwin = receiverFace >= 0 ? faces.getTwin(receiverFace) : -1;
            const sourceTwin = sourceFace >= 0 ? faces.getTwin(sourceFace) : -1;
            const receiverNode = receiverElement.isCluster() ? receiverElement.getNode() : -1;
            const sourceNode = sourceElement.isCluster() ? sourceElement.getNode() : -1;
            const receiverFirstFace = receiverNode >= 0 ? geometries.getFirstFace(receiverNode) : 0;
            const receiverLastFace = receiverNode >= 0 ? geometries.getLastFace(receiverNode) : -1;
            const sourceFirstFace = sourceNode >= 0 ? geometries.getFirstFace(sourceNode) : 0;
            const sourceLastFace = sourceNode >= 0 ? geometries.getLastFace(sourceNode) : -1;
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
            for (let r = 0; r < receiverCubatureRule.getNumberOfNodes(); r++) {
                for (let s = 0; s < sourceCubatureRule.getNumberOfNodes(); s++) {
                    cachedGxy[r]![s] = FormFactorStrategy.evaluatePointsPairKernel(
                        shadowCache,
                        visibilityWorkspace,
                        cachedX[r]!,
                        cachedY[s]!,
                        receiverElement,
                        sourceElement,
                        geometryShadowList,
                        isSceneGeometry,
                        isClusteredGeometry,
                        galerkinState,
                        exclusions,
                        formFactorWorkspace,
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

            formFactorWorkspace.setMaximumKernelValue(cachedMaximumKernelValue);
            formFactorWorkspace.setVisibilityCount(cachedVisibilityCount);
            FormFactorStrategy.boundPointToAreaFormFactors(
                receiverCubatureRule,
                sourceCubatureRule,
                sourceElement.getArea(),
                cachedGxy,
            );
        }

        const maximumKernelValue = formFactorWorkspace.getMaximumKernelValue();
        const Gxy = cachedGxy;
        const visibilityCount = formFactorWorkspace.getVisibilityCount();

        if (visibilityCount !== 0) {
            if (link.getNumberOfBasisFunctionsOnReceiver() === 1 && link.getNumberOfBasisFunctionsOnSource() === 1) {
                FormFactorClusteredStrategy.doConstantAreaToAreaFormFactor(
                    link,
                    receiverCubatureRule,
                    sourceCubatureRule,
                    Gxy,
                );
            } else {
                FormFactorStrategy.doHigherOrderAreaToAreaFormFactor(
                    link,
                    receiverCubatureRule,
                    sourceCubatureRule,
                    Gxy,
                    galerkinState,
                );
            }
        } else {
            link.getK()[0]! = 0.0;
            link.setDeltaK(0.0);
            link.setNumberOfReceiverCubaturePositions(1);
        }

        link.setVisibility(
            globalThis.Math.trunc(
                (255.0 * visibilityCount) /
                    (receiverCubatureRule.getNumberOfNodes() * sourceCubatureRule.getNumberOfNodes()),
            ),
        );
        if (galerkinState.getExactVisibility() !== 0 && geometryShadowList !== null && link.getVisibility() === 255) {
            link.setVisibility(254);
        }

        if (
            galerkinState.getClusteringStrategy() === GalerkinClusteringStrategy.ISOTROPIC &&
            (receiverElement.isCluster() || sourceElement.isCluster())
        ) {
            link.setDeltaK(maximumKernelValue * sourceElement.getArea());
            link.setNumberOfReceiverCubaturePositions(1);
        }
        formFactorWorkspace.setLastPair(receiverElement, sourceElement);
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
    private static boundPointToAreaFormFactors(
        receiverCubatureRule: CubatureRule | null,
        sourceCubatureRule: CubatureRule | null,
        sourceArea: number,
        Gxy: number[][],
    ): void {
        for (
            let k = 0;
            receiverCubatureRule !== null && sourceCubatureRule !== null && k < receiverCubatureRule.getNumberOfNodes();
            k++
        ) {
            let g = 0.0;
            for (let l = 0; l < sourceCubatureRule.getNumberOfNodes(); l++) {
                g += sourceCubatureRule.getWeight(l) * Gxy[k]![l]!;
            }
            g *= sourceArea;
            if (g > 1.0) {
                const scale = 1.0 / g;
                for (let l = 0; l < sourceCubatureRule.getNumberOfNodes(); l++) {
                    Gxy[k]![l]! *= scale;
                }
            }
        }
    }

    private static doHigherOrderAreaToAreaFormFactor(
        twoPatchesInteraction: Interaction,
        receiverCubatureRule: CubatureRule,
        sourceCubatureRule: CubatureRule,
        Gxy: number[][],
        galerkinState: GalerkinState,
    ): void {
        const receiverElement = twoPatchesInteraction.getReceiverElement();
        const sourceElement = twoPatchesInteraction.getSourceElement();

        const receiverBasis = receiverElement.isCluster()
            ? null
            : GalerkinBasis.basisForVertexCount(receiverElement.getFace().getNumberOfVertices());
        const sourceBasis = sourceElement.isCluster()
            ? null
            : GalerkinBasis.basisForVertexCount(sourceElement.getFace().getNumberOfVertices());

        const sourceRadiance =
            galerkinState.getGalerkinIterationMethod() === GalerkinIterationMethod.SOUTH_WELL
                ? (sourceElement.getUnShotRadiance() as ColorRgbMutable[])
                : (sourceElement.getRadiance() as ColorRgbMutable[]);

        const deltaRadiance = new Array<ColorRgbMutable>(FormFactorWorkspace.MAXIMUM_CUBATURE_NODES);
        for (let i = 0; i < deltaRadiance.length; i++) {
            deltaRadiance[i] = new ColorRgbMutable();
        }
        const gMin = [FormFactorStrategy.KERNEL_BOUND_START];
        const gMax = [-FormFactorStrategy.KERNEL_BOUND_START];

        FormFactorStrategy.computeInteractionFormFactor(
            receiverCubatureRule,
            sourceCubatureRule,
            Gxy,
            sourceElement,
            receiverElement,
            sourceBasis,
            receiverBasis,
            sourceRadiance,
            gMin,
            gMax,
            deltaRadiance,
            twoPatchesInteraction,
        );

        FormFactorStrategy.computeInteractionError(
            receiverCubatureRule,
            receiverElement,
            gMin[0]!,
            gMax[0]!,
            sourceRadiance,
            deltaRadiance,
            twoPatchesInteraction,
        );
    }

    private static computeInteractionError(
        receiverCubatureRule: CubatureRule,
        receiverElement: GalerkinElement,
        gMin: number,
        gMax: number,
        sourceRadiance: ColorRgbMutable[],
        deltaRadiance: ColorRgbMutable[],
        link: Interaction,
    ): void {
        if (sourceRadiance[0]!.isBlack()) {
            const gAverage = link.getK()[0]! / receiverElement.getArea();
            link.setDeltaK(gMax - gAverage);
            if (gAverage - gMin > link.getDeltaK()) {
                link.setDeltaK(gAverage - gMin);
            }
        } else {
            link.setDeltaK(0.0);
            for (let k = 0; k < receiverCubatureRule.getNumberOfNodes(); k++) {
                deltaRadiance[k]!.divide(deltaRadiance[k]!, sourceRadiance[0]!);
                const delta = globalThis.Math.abs(deltaRadiance[k]!.maximumComponent());
                if (delta > link.getDeltaK()) {
                    link.setDeltaK(delta);
                }
            }
        }
        link.setNumberOfReceiverCubaturePositions(1);
    }

    private static computeInteractionFormFactor(
        receiverCubatureRule: CubatureRule,
        sourceCubatureRule: CubatureRule,
        Gxy: number[][],
        sourceElement: GalerkinElement,
        receiverElement: GalerkinElement,
        sourceBasis: GalerkinBasis | null,
        receiverBasis: GalerkinBasis | null,
        sourceRadiance: ColorRgbMutable[],
        gMin: number[],
        gMax: number[],
        deltaRadiance: ColorRgbMutable[],
        twoPatchesInteraction: Interaction,
    ): void {
        const receiverPhi = new Array<number[]>(GalerkinBasis.MAX_BASIS_SIZE);
        for (let i = 0; i < GalerkinBasis.MAX_BASIS_SIZE; i++) {
            receiverPhi[i] = new Array<number>(FormFactorWorkspace.MAXIMUM_CUBATURE_NODES).fill(0.0);
        }

        for (let k = 0; k < receiverCubatureRule.getNumberOfNodes(); k++) {
            if (receiverElement.isCluster()) {
                receiverPhi[0]![k] = 1.0;
            } else {
                for (
                    let alpha = 0;
                    alpha < twoPatchesInteraction.getNumberOfBasisFunctionsOnReceiver() && receiverBasis !== null;
                    alpha++
                ) {
                    receiverPhi[alpha]![k] = receiverBasis.getFunction(alpha)(
                        receiverCubatureRule.getU(k),
                        receiverCubatureRule.getV(k),
                    );
                }
            }
        }

        const sourcePhi = new Array<number>(FormFactorWorkspace.MAXIMUM_CUBATURE_NODES).fill(0.0);
        for (let k = 0; k < receiverCubatureRule.getNumberOfNodes(); k++) {
            deltaRadiance[k]!.clear();
        }

        for (let beta = 0; beta < twoPatchesInteraction.getNumberOfBasisFunctionsOnSource(); beta++) {
            if (sourceElement.isCluster()) {
                for (let l = 0; l < sourceCubatureRule.getNumberOfNodes(); l++) {
                    sourcePhi[l] = 1.0;
                }
            } else {
                for (let l = 0; l < sourceCubatureRule.getNumberOfNodes() && sourceBasis !== null; l++) {
                    sourcePhi[l] = sourceBasis.getFunction(beta)(
                        sourceCubatureRule.getU(l),
                        sourceCubatureRule.getV(l),
                    );
                }
            }

            const gBeta = new Array<number>(FormFactorWorkspace.MAXIMUM_CUBATURE_NODES).fill(0.0);
            const deltaBeta = new Array<number>(FormFactorWorkspace.MAXIMUM_CUBATURE_NODES).fill(0.0);

            for (let k = 0; k < receiverCubatureRule.getNumberOfNodes(); k++) {
                gBeta[k] = 0.0;
                for (let l = 0; l < sourceCubatureRule.getNumberOfNodes(); l++) {
                    gBeta[k]! += sourceCubatureRule.getWeight(l) * Gxy[k]![l]! * sourcePhi[l]!;
                }
                gBeta[k]! *= sourceElement.getArea();
                deltaBeta[k] = -gBeta[k]!;
            }

            for (let alpha = 0; alpha < twoPatchesInteraction.getNumberOfBasisFunctionsOnReceiver(); alpha++) {
                let gAlphaBeta = 0.0;
                for (let k = 0; k < receiverCubatureRule.getNumberOfNodes(); k++) {
                    gAlphaBeta += receiverCubatureRule.getWeight(k) * receiverPhi[alpha]![k]! * gBeta[k]!;
                }
                twoPatchesInteraction.getK()[alpha * twoPatchesInteraction.getNumberOfBasisFunctionsOnSource() + beta] =
                    receiverElement.getArea() * gAlphaBeta;
                for (let k = 0; k < receiverCubatureRule.getNumberOfNodes(); k++) {
                    deltaBeta[k]! += gAlphaBeta * receiverPhi[alpha]![k]!;
                }
            }

            for (let k = 0; k < receiverCubatureRule.getNumberOfNodes(); k++) {
                deltaRadiance[k]!.addScaled(deltaRadiance[k]!, deltaBeta[k]!, sourceRadiance[beta]!);
            }

            if (beta === 0) {
                for (let k = 0; k < receiverCubatureRule.getNumberOfNodes(); k++) {
                    if (gBeta[k]! < gMin[0]!) {
                        gMin[0] = gBeta[k]!;
                    }
                    if (gBeta[k]! > gMax[0]!) {
                        gMax[0] = gBeta[k]!;
                    }
                }
            }
        }
    }
}
