import { ColorRgbMutable } from "../../../../common/color/ColorRgbMutable.js";
import { Vector3Dd } from "../../../../mathCore/linealAlgebra/Vector3Dd.js";
import { Logger as VsdkLogger } from "../../../../common/logging/Logger.js";
import { RenderRayStatistics } from "../../../../mathCore/statistics/RenderRayStatistics.js";
import { GalerkinElement } from "../hierarchicalModel/GalerkinElement.js";
import { GalerkinClusteringStrategy } from "../configuration/GalerkinClusteringStrategy.js";
import { GalerkinErrorNorm } from "../configuration/GalerkinErrorNorm.js";
import { GalerkinIterationMethod } from "../configuration/GalerkinIterationMethod.js";
import { GalerkinShaftCullMode } from "../shaftCulling/GalerkinShaftCullMode.js";
import { GalerkinState } from "../hierarchicalModel/GalerkinState.js";
import { Interaction } from "../hierarchicalModel/Interaction.js";
import { Shaft } from "../shaftCulling/Shaft.js";
import { GalerkinCandidateList } from "../shaftCulling/GalerkinCandidateList.js";
import { ShaftPolygon } from "../shaftCulling/ShaftPolygon.js";
import { GalerkinElementFlags } from "../hierarchicalModel/GalerkinElementFlags.js";
import type { ColorRgb } from "../../../../common/color/ColorRgb.js";
import { AxisAlignedBoundingBox } from "../../../../environment/geometry/boundingVolumeHierarchy/AxisAlignedBoundingBox.js";
import { ClusterTransportPlan } from "../clustering/ClusterTransportPlan.js";
import { ClusterTraversalStrategy } from "../clustering/ClusterTraversalStrategy.js";
import { ElementSamples } from "../hierarchicalModel/ElementSamples.js";
import { FormFactorStrategy } from "../formFactors/FormFactorStrategy.js";
import { FormFactorWorkspace } from "../hierarchicalModel/FormFactorWorkspace.js";
import { InteractionEvaluationCode } from "./InteractionEvaluationCode.js";
import { RefinementWorkers } from "./RefinementWorkers.js";
import { RefinementWorkerInput, type RefinementWorkerInputData } from "./RefinementWorkerInput.js";
import type { GalerkinElementTable } from "../hierarchicalModel/GalerkinElementTable.js";
import { ScratchVisibilityWorkspace } from "../hierarchicalModel/ScratchVisibilityWorkspace.js";
import {
    RefinementEvent,
    RefinementGroup,
    RefinementRecord,
    RefinementScheduler,
    RefinementTask,
    RefinementWorkspace,
} from "./RefinementWorkspace.js";
import { Double } from "../../../../../../java/lang/Double.js";

export class HierarchicalRefinementStrategy {
    /// BORROW: `galerkinStateRef`: valid during the call
    private static prepareRefinementIterationState(galerkinStateRef: GalerkinState): void {
        const radiometry = galerkinStateRef.getRadiometry();
        galerkinStateRef.setRefinementMinimumArea(radiometry.getTotalArea() * galerkinStateRef.getRelMinElemArea());
        galerkinStateRef.setRefinementRadianceErrorThreshold(
            HierarchicalRefinementStrategy.hierarchicRefinementColorToError(radiometry.getMaxSelfEmittedRadiance()) *
                galerkinStateRef.getRelLinkErrorThreshold(),
        );
        galerkinStateRef.setRefinementPowerErrorThresholdNumerator(
            HierarchicalRefinementStrategy.hierarchicRefinementColorToError(radiometry.getMaxSelfEmittedPower()) *
                galerkinStateRef.getRelLinkErrorThreshold(),
        );
        galerkinStateRef.setRefinementMaxDirectPotential(galerkinStateRef.getDirectPotentials()!.getMaximumPotential());
    }

    private static refineTreeDepth = 0;

    /// BORROW: `candidatesListRef`, `interactionRef`, `galerkinStateRef`: valid during the call
    private static hierarchicRefinementCull(
        candidatesListRef: Array<GalerkinCandidateList | null>,
        interactionRef: Interaction,
        isClusteredGeometry: boolean,
        galerkinStateRef: GalerkinState,
        epsilon: number,
    ): void {
        if (candidatesListRef[0] === null) {
            return;
        }

        if (
            galerkinStateRef.getShaftCullMode() === GalerkinShaftCullMode.DO_SHAFT_CULLING_FOR_REFINEMENT ||
            galerkinStateRef.getShaftCullMode() === GalerkinShaftCullMode.ALWAYS_DO_SHAFT_CULLING
        ) {
            const shaft = new Shaft(galerkinStateRef.getFaces()!, galerkinStateRef.getGeometries()!);
            // Keep these temporaries alive during the full culling pass because Shaft
            // stores references used later in cullNode/doCulling.
            const rcvPolygon = new ShaftPolygon();
            const srcPolygon = new ShaftPolygon();

            if (
                galerkinStateRef.getExactVisibility() !== 0 &&
                !interactionRef.getReceiverElement().isCluster() &&
                !interactionRef.getSourceElement().isCluster()
            ) {
                interactionRef.getReceiverElement().initPolygon(rcvPolygon);
                interactionRef.getSourceElement().initPolygon(srcPolygon);
                shaft.constructFromPolygonToPolygon(rcvPolygon, srcPolygon, epsilon);
            } else {
                shaft.constructFromBoundingBoxes(
                    interactionRef.getReceiverElement().bounds(AxisAlignedBoundingBox.empty()),
                    interactionRef.getSourceElement().bounds(AxisAlignedBoundingBox.empty()),
                    epsilon,
                );
            }

            if (interactionRef.getReceiverElement().isCluster()) {
                shaft.setShaftDontOpen(interactionRef.getReceiverElement().getNode());
            } else {
                shaft.setShaftOmit(interactionRef.getReceiverElement().getFaceIndex());
            }

            if (interactionRef.getSourceElement().isCluster()) {
                shaft.setShaftDontOpen(interactionRef.getSourceElement().getNode());
            } else {
                shaft.setShaftOmit(interactionRef.getSourceElement().getFaceIndex());
            }

            /// OWN: new list given to the caller as its candidate list; held until `hierarchicRefinementUnCull`
            const culled = new GalerkinCandidateList();
            if (isClusteredGeometry) {
                shaft.cullNode(
                    galerkinStateRef.getGeometries()!.getClusterRoot(),
                    culled,
                    galerkinStateRef.getShaftCullStrategy(),
                    epsilon,
                );
            } else {
                shaft.doCulling(candidatesListRef[0] ?? null, culled, galerkinStateRef.getShaftCullStrategy(), epsilon);
            }
            candidatesListRef[0] = culled;
        }
    }

    /**
    Forgets the culled candidate list (C++ deletes it; here the garbage
    collector does): the caller restores its own list afterwards
    */
    /// BORROW: `_candidatesListRef`, `_galerkinStateRef`: valid during the call
    private static hierarchicRefinementUnCull(
        _candidatesListRef: Array<GalerkinCandidateList | null>,
        _galerkinStateRef: GalerkinState,
    ): void {}

    private static hierarchicRefinementColorToError(radiance: ColorRgbMutable | ColorRgb): number {
        return radiance !== null ? radiance.maximumComponent() : 0.0;
    }

    /// BORROW: `interactionRef`, `galerkinStateRef`: valid during the call
    private static hierarchicRefinementLinkErrorThreshold(
        interactionRef: Interaction,
        receiverArea: number,
        galerkinStateRef: GalerkinState,
    ): number {
        let threshold: number;
        switch (galerkinStateRef.getErrorNorm()) {
            case GalerkinErrorNorm.RADIANCE_ERROR:
                threshold = galerkinStateRef.getRefinementRadianceErrorThreshold();
                break;
            case GalerkinErrorNorm.POWER_ERROR:
                threshold =
                    galerkinStateRef.getRefinementPowerErrorThresholdNumerator() / (globalThis.Math.PI * receiverArea);
                break;
            default:
                threshold = galerkinStateRef.getRelLinkErrorThreshold();
                break;
        }

        if (
            galerkinStateRef.getImportanceDriven() !== 0 &&
            (galerkinStateRef.isJacobi() ||
                galerkinStateRef.getGalerkinIterationMethod() === GalerkinIterationMethod.GAUSS_SEIDEL)
        ) {
            threshold /=
                (2.0 * interactionRef.getReceiverElement().getPotential()) /
                galerkinStateRef.getRefinementMaxDirectPotential();
        }
        return threshold;
    }

    /// BORROW: `interactionRef`, `scratchRef`, `galerkinStateRef`: valid during the call
    private static hierarchicRefinementApproximationError(
        interactionRef: Interaction,
        srcRho: ColorRgbMutable,
        rcvRho: ColorRgbMutable,
        scratchRef: ScratchVisibilityWorkspace | null,
        galerkinStateRef: GalerkinState,
        epsilon: number,
    ): number {
        const error = new ColorRgbMutable();
        let srcRad: ColorRgbMutable;

        if (
            galerkinStateRef.getGalerkinIterationMethod() === GalerkinIterationMethod.GAUSS_SEIDEL ||
            galerkinStateRef.isJacobi()
        ) {
            if (
                interactionRef.getSourceElement().isCluster() &&
                interactionRef.getSourceElement() !== interactionRef.getReceiverElement()
            ) {
                srcRad = ClusterTraversalStrategy.maxRadiance(
                    interactionRef.getSourceElement(),
                    galerkinStateRef,
                    epsilon,
                );
            } else {
                srcRad = (interactionRef.getSourceElement().getRadiance() as ColorRgbMutable[])[0]!;
            }
        } else {
            if (
                interactionRef.getSourceElement().isCluster() &&
                interactionRef.getSourceElement() !== interactionRef.getReceiverElement()
            ) {
                srcRad = ClusterTraversalStrategy.sourceClusterRadiance(
                    interactionRef,
                    scratchRef,
                    galerkinStateRef,
                    epsilon,
                );
            } else {
                srcRad = (interactionRef.getSourceElement().getUnShotRadiance() as ColorRgbMutable[])[0]!;
            }
        }

        error.scalarProductScaled(rcvRho, interactionRef.getDeltaK(), srcRad);
        error.abs();
        let approxError = HierarchicalRefinementStrategy.hierarchicRefinementColorToError(error);

        if (
            galerkinStateRef.getGalerkinIterationMethod() === GalerkinIterationMethod.SOUTH_WELL &&
            galerkinStateRef.getImportanceDriven() !== 0 &&
            interactionRef.getReceiverElement().isCluster()
        ) {
            // Make sure the interaction is also suited for transport of un-shot
            // potential from source to receiver. Note that it makes no sense to
            // subdivide receiver patches (potential is only used to help choosing
            // a radiance shooting patch)
            let approxError2 =
                HierarchicalRefinementStrategy.hierarchicRefinementColorToError(srcRho) *
                interactionRef.getDeltaK() *
                interactionRef.getSourceElement().getUnShotPotential();

            // Compare potential error w.r.t. maximum direct potential or importance
            // instead of self-emitted radiance or power
            switch (galerkinStateRef.getErrorNorm()) {
                case GalerkinErrorNorm.RADIANCE_ERROR:
                    approxError2 *=
                        HierarchicalRefinementStrategy.hierarchicRefinementColorToError(
                            galerkinStateRef.getRadiometry().getMaxSelfEmittedRadiance(),
                        ) / galerkinStateRef.getDirectPotentials()!.getMaximumPotential();
                    break;
                case GalerkinErrorNorm.POWER_ERROR:
                    approxError2 *=
                        HierarchicalRefinementStrategy.hierarchicRefinementColorToError(
                            galerkinStateRef.getRadiometry().getMaxSelfEmittedPower(),
                        ) /
                        globalThis.Math.PI /
                        galerkinStateRef.getDirectPotentials()!.getMaximumImportance();
                    break;
                default:
                    break;
            }
            if (approxError2 > approxError) {
                approxError = approxError2;
            }
        }
        return approxError;
    }

    /// BORROW: `interactionRef`, `scratchRef`, `galerkinStateRef`: valid during the call
    private static sourceClusterRadianceVariationError(
        interactionRef: Interaction,
        rcvRho: ColorRgbMutable,
        receiverArea: number,
        scratchRef: ScratchVisibilityWorkspace | null,
        galerkinStateRef: GalerkinState,
        epsilon: number,
    ): number {
        const K = interactionRef.getK()[0]!;
        if (
            K === 0.0 ||
            rcvRho.isBlack() ||
            (interactionRef.getSourceElement().getRadiance() as ColorRgbMutable[])[0]!.isBlack()
        ) {
            return 0.0;
        }

        const rcVertices: Vector3Dd[] = [
            new Vector3Dd(),
            new Vector3Dd(),
            new Vector3Dd(),
            new Vector3Dd(),
            new Vector3Dd(),
            new Vector3Dd(),
            new Vector3Dd(),
            new Vector3Dd(),
        ];
        const numberOfReceiverVertices = interactionRef.getReceiverElement().vertices(rcVertices);

        const minimumSourceRadiance = new ColorRgbMutable();
        const maximumSourceRadiance = new ColorRgbMutable();
        const error = new ColorRgbMutable();
        minimumSourceRadiance.setMonochrome(Double.MAX_VALUE);
        maximumSourceRadiance.setMonochrome(-Double.MAX_VALUE);

        for (let i = 0; i < numberOfReceiverVertices; i++) {
            const radiance = ClusterTraversalStrategy.clusterRadianceToSamplePoint(
                interactionRef.getSourceElement(),
                rcVertices[i]!,
                scratchRef,
                galerkinStateRef,
                epsilon,
            );
            minimumSourceRadiance.minimum(minimumSourceRadiance, radiance);
            maximumSourceRadiance.maximum(maximumSourceRadiance, radiance);
        }
        error.subtract(maximumSourceRadiance, minimumSourceRadiance);
        error.scalarProductScaled(rcvRho, K / receiverArea, error);
        error.abs();
        return HierarchicalRefinementStrategy.hierarchicRefinementColorToError(error);
    }

    /// BORROW: `interactionRef`, `scratchRef`, `galerkinStateRef`: valid during the call
    private static hierarchicRefinementEvaluateInteraction(
        interactionRef: Interaction,
        scratchRef: ScratchVisibilityWorkspace | null,
        galerkinStateRef: GalerkinState,
        epsilon: number,
    ): InteractionEvaluationCode {
        if (!galerkinStateRef.isHierarchical()) {
            return InteractionEvaluationCode.ACCURATE_ENOUGH;
        }

        let receiverArea: number;
        const rcvRho = new ColorRgbMutable();
        if (interactionRef.getReceiverElement().isCluster()) {
            rcvRho.setMonochrome(1.0);
            receiverArea = ClusterTraversalStrategy.receiverArea(interactionRef, scratchRef, galerkinStateRef, epsilon);
        } else {
            rcvRho.set(
                galerkinStateRef.topLevelElement(interactionRef.getReceiverElement().getFaceIndex()).getRd().getRed(),
                galerkinStateRef.topLevelElement(interactionRef.getReceiverElement().getFaceIndex()).getRd().getGreen(),
                galerkinStateRef.topLevelElement(interactionRef.getReceiverElement().getFaceIndex()).getRd().getBlue(),
            );
            receiverArea = interactionRef.getReceiverElement().getArea();
        }

        const srcRho = new ColorRgbMutable();
        if (interactionRef.getSourceElement().isCluster()) {
            srcRho.setMonochrome(1.0);
        } else {
            srcRho.set(
                galerkinStateRef.topLevelElement(interactionRef.getSourceElement().getFaceIndex()).getRd().getRed(),
                galerkinStateRef.topLevelElement(interactionRef.getSourceElement().getFaceIndex()).getRd().getGreen(),
                galerkinStateRef.topLevelElement(interactionRef.getSourceElement().getFaceIndex()).getRd().getBlue(),
            );
        }

        const threshold = HierarchicalRefinementStrategy.hierarchicRefinementLinkErrorThreshold(
            interactionRef,
            receiverArea,
            galerkinStateRef,
        );
        let error = HierarchicalRefinementStrategy.hierarchicRefinementApproximationError(
            interactionRef,
            srcRho,
            rcvRho,
            scratchRef,
            galerkinStateRef,
            epsilon,
        );

        if (
            interactionRef.getSourceElement().isCluster() &&
            error < threshold &&
            galerkinStateRef.getClusteringStrategy() !== GalerkinClusteringStrategy.ISOTROPIC
        ) {
            error += HierarchicalRefinementStrategy.sourceClusterRadianceVariationError(
                interactionRef,
                rcvRho,
                receiverArea,
                scratchRef,
                galerkinStateRef,
                epsilon,
            );
        }

        const minimumArea = galerkinStateRef.getRefinementMinimumArea();

        if (error <= threshold) {
            return InteractionEvaluationCode.ACCURATE_ENOUGH;
        }

        if (
            !(
                interactionRef.getSourceElement().isCluster() &&
                (interactionRef.getSourceElement().getFlags() & GalerkinElementFlags.IS_LIGHT_SOURCE_MASK) !== 0
            ) &&
            receiverArea > interactionRef.getSourceElement().getArea()
        ) {
            if (receiverArea > minimumArea) {
                if (interactionRef.getReceiverElement().isCluster()) {
                    return InteractionEvaluationCode.SUBDIVIDE_RECEIVER_CLUSTER;
                }
                return InteractionEvaluationCode.REGULAR_SUBDIVIDE_RECEIVER;
            }
        } else {
            if (interactionRef.getSourceElement().isCluster()) {
                return InteractionEvaluationCode.SUBDIVIDE_SOURCE_CLUSTER;
            } else if (interactionRef.getSourceElement().getArea() > minimumArea) {
                return InteractionEvaluationCode.REGULAR_SUBDIVIDE_SOURCE;
            }
        }

        return InteractionEvaluationCode.ACCURATE_ENOUGH;
    }

    /// ARENA: `interactionRef`: link of the `GalerkinLinkTable` of the state; its row is given back with
    /// `Interaction.release`
    /// BORROW: `scratchRef`, `galerkinStateRef`: valid during the call
    private static hierarchicRefinementComputeLightTransport(
        interactionRef: Interaction,
        scratchRef: ScratchVisibilityWorkspace | null,
        galerkinStateRef: GalerkinState,
        epsilon: number,
    ): void {
        HierarchicalRefinementStrategy.receiverLightTransport(
            interactionRef,
            scratchRef,
            null,
            null,
            galerkinStateRef,
            epsilon,
        );
        HierarchicalRefinementStrategy.sourceLightTransport(interactionRef, galerkinStateRef);
    }

    /**
    The part of light transport that writes the receiver: the number of
    effectively used radiance coefficients and the received radiance. It reads
    only the source radiance (frozen during gathering). What the plan, when given,
    holds is used instead of computing it (see planClusterTransport)
    */
    /// ARENA: `interactionRef`: link of the `GalerkinLinkTable` of the state; its row is given back with
    /// `Interaction.release`
    /// BORROW: `scratchRef`, `planRef`, `samplePoolsRef`, `galerkinStateRef`: valid during the call
    private static receiverLightTransport(
        interactionRef: Interaction,
        scratchRef: ScratchVisibilityWorkspace | null,
        planRef: ClusterTransportPlan | null,
        samplePoolsRef: ElementSamples[][] | null,
        galerkinStateRef: GalerkinState,
        epsilon: number,
    ): void {
        const a = globalThis.Math.min(
            interactionRef.getNumberOfBasisFunctionsOnReceiver(),
            interactionRef.getReceiverElement().getBasisSize(),
        );
        const b = globalThis.Math.min(
            interactionRef.getNumberOfBasisFunctionsOnSource(),
            interactionRef.getSourceElement().getBasisSize(),
        );
        if (a > interactionRef.getReceiverElement().getBasisUsed()) {
            interactionRef.getReceiverElement().setBasisUsed(a);
        }

        /// BORROW: result of `GalerkinElement.getRadiance`, result of `GalerkinElement.getUnShotRadiance`,
        /// `linkClusterRad`; valid in this function
        let srcRadRef: ColorRgbMutable[];
        if (galerkinStateRef.getGalerkinIterationMethod() === GalerkinIterationMethod.SOUTH_WELL) {
            srcRadRef = interactionRef.getSourceElement().getUnShotRadiance() as ColorRgbMutable[];
        } else {
            srcRadRef = interactionRef.getSourceElement().getRadiance() as ColorRgbMutable[];
        }

        if (
            interactionRef.getSourceElement().isCluster() &&
            interactionRef.getSourceElement() !== interactionRef.getReceiverElement()
        ) {
            let linkClusterRad: ColorRgbMutable;
            if (planRef !== null && planRef.hasSourceRadiance()) {
                linkClusterRad = planRef.getSourceRadiance();
            } else {
                linkClusterRad = ClusterTraversalStrategy.sourceClusterRadiance(
                    interactionRef,
                    scratchRef,
                    galerkinStateRef,
                    epsilon,
                );
            }
            srcRadRef = [linkClusterRad];
        }

        if (
            interactionRef.getReceiverElement().isCluster() &&
            interactionRef.getSourceElement() !== interactionRef.getReceiverElement()
        ) {
            if (planRef !== null && planRef.hasReceiverSamples()) {
                ClusterTraversalStrategy.gatherRadianceFromSamples(
                    interactionRef,
                    srcRadRef,
                    planRef.getPixelArea(),
                    samplePoolsRef![planRef.getPool()]!,
                    planRef.getFirstSample(),
                    planRef.getNumberOfSamples(),
                );
            } else {
                ClusterTraversalStrategy.gatherRadiance(
                    interactionRef,
                    srcRadRef,
                    scratchRef,
                    galerkinStateRef,
                    epsilon,
                );
            }
        } else {
            /// BORROW: result of `GalerkinElement.getReceivedRadiance`; valid in this function
            const rcvRadRef = interactionRef.getReceiverElement().getReceivedRadiance() as ColorRgbMutable[];
            if (
                interactionRef.getNumberOfBasisFunctionsOnReceiver() === 1 &&
                interactionRef.getNumberOfBasisFunctionsOnSource() === 1
            ) {
                rcvRadRef[0]!.addScaled(rcvRadRef[0]!, interactionRef.getK()[0]!, srcRadRef[0]!);
            } else {
                for (let alpha = 0; alpha < a; alpha++) {
                    for (let beta = 0; beta < b; beta++) {
                        rcvRadRef[alpha]!.addScaled(
                            rcvRadRef[alpha]!,
                            interactionRef.getK()[alpha * interactionRef.getNumberOfBasisFunctionsOnSource() + beta]!,
                            srcRadRef[beta]!,
                        );
                    }
                }
            }
        }

        if (
            galerkinStateRef.getImportanceDriven() !== 0 &&
            galerkinStateRef.getGalerkinIterationMethod() === GalerkinIterationMethod.SOUTH_WELL
        ) {
            const K = interactionRef.getK()[0]!;
            const srcRho = new ColorRgbMutable();
            if (interactionRef.getSourceElement().isCluster()) {
                srcRho.setMonochrome(1.0);
            } else {
                srcRho.set(
                    galerkinStateRef.topLevelElement(interactionRef.getSourceElement().getFaceIndex()).getRd().getRed(),
                    galerkinStateRef
                        .topLevelElement(interactionRef.getSourceElement().getFaceIndex())
                        .getRd()
                        .getGreen(),
                    galerkinStateRef
                        .topLevelElement(interactionRef.getSourceElement().getFaceIndex())
                        .getRd()
                        .getBlue(),
                );
            }
            interactionRef
                .getReceiverElement()
                .setReceivedPotential(
                    interactionRef.getReceiverElement().getReceivedPotential() +
                        K *
                            HierarchicalRefinementStrategy.hierarchicRefinementColorToError(srcRho) *
                            interactionRef.getSourceElement().getUnShotPotential(),
                );
        }
    }

    /**
    The part of light transport that writes the source: the number of effectively
    used radiance coefficients and, for importance-driven gathering, the received
    potential. It reads only the receiver potential (frozen during gathering)
    */
    /// BORROW: `interactionRef`, `galerkinStateRef`: valid during the call
    private static sourceLightTransport(interactionRef: Interaction, galerkinStateRef: GalerkinState): void {
        const b = globalThis.Math.min(
            interactionRef.getNumberOfBasisFunctionsOnSource(),
            interactionRef.getSourceElement().getBasisSize(),
        );
        if (b > interactionRef.getSourceElement().getBasisUsed()) {
            interactionRef.getSourceElement().setBasisUsed(b);
        }

        if (galerkinStateRef.getImportanceDriven() !== 0) {
            if (
                galerkinStateRef.getGalerkinIterationMethod() === GalerkinIterationMethod.GAUSS_SEIDEL ||
                galerkinStateRef.isJacobi()
            ) {
                const K = interactionRef.getK()[0]!;
                const rcvRho = new ColorRgbMutable();
                if (interactionRef.getReceiverElement().isCluster()) {
                    rcvRho.setMonochrome(1.0);
                } else {
                    rcvRho.set(
                        galerkinStateRef
                            .topLevelElement(interactionRef.getReceiverElement().getFaceIndex())
                            .getRd()
                            .getRed(),
                        galerkinStateRef
                            .topLevelElement(interactionRef.getReceiverElement().getFaceIndex())
                            .getRd()
                            .getGreen(),
                        galerkinStateRef
                            .topLevelElement(interactionRef.getReceiverElement().getFaceIndex())
                            .getRd()
                            .getBlue(),
                    );
                }
                interactionRef
                    .getSourceElement()
                    .setReceivedPotential(
                        interactionRef.getSourceElement().getReceivedPotential() +
                            K *
                                HierarchicalRefinementStrategy.hierarchicRefinementColorToError(rcvRho) *
                                interactionRef.getReceiverElement().getPotential(),
                    );
            }
        }
    }

    /// ARENA: `receiverElementRef`, `sourceElementRef`: element of the hierarchy of its patch or cluster, kept in the
    /// new link; released with the hierarchy
    /// BORROW: `candidatesListRef`, `interactionRef`, `galerkinStateRef`, `workspaceRef`: valid during the call
    private static hierarchicRefinementCreateSubdivisionLink(
        candidatesListRef: GalerkinCandidateList | null,
        receiverElementRef: GalerkinElement,
        sourceElementRef: GalerkinElement,
        interactionRef: Interaction,
        galerkinStateRef: GalerkinState,
        workspaceRef: RefinementWorkspace,
        epsilon: number,
    ): number {
        interactionRef.setReceiverElement(receiverElementRef);
        interactionRef.setSourceElement(sourceElementRef);

        if (interactionRef.getReceiverElement().isCluster()) {
            interactionRef.setNumberOfBasisFunctionsOnReceiver(1);
        } else {
            interactionRef.setNumberOfBasisFunctionsOnReceiver(receiverElementRef.getBasisSize());
        }

        if (interactionRef.getSourceElement().isCluster()) {
            interactionRef.setNumberOfBasisFunctionsOnSource(1);
        } else {
            interactionRef.setNumberOfBasisFunctionsOnSource(sourceElementRef.getBasisSize());
        }

        const isSceneGeometry = candidatesListRef === galerkinStateRef.getSceneWorld();
        const isClusteredGeometry = candidatesListRef === galerkinStateRef.getClusterWorld();
        FormFactorStrategy.computeAreaToAreaFormFactorVisibility(
            workspaceRef.getVisibilityWorkspace(),
            workspaceRef.getFormFactorWorkspace(),
            candidatesListRef,
            isSceneGeometry,
            isClusteredGeometry,
            interactionRef,
            galerkinStateRef,
            epsilon,
        );
        return interactionRef.getVisibility() !== 0 ? 1 : 0;
    }

    /// BORROW: `interactionRef`, `galerkinStateRef`, `workspaceRef`: valid during the call
    private static hierarchicRefinementStoreInteraction(
        interactionRef: Interaction,
        galerkinStateRef: GalerkinState,
        workspaceRef: RefinementWorkspace,
    ): void {
        /// BORROW: result of `RefinementWorkspace.getRecord`; valid in this function
        const recordRef = workspaceRef.getRecord();
        if (recordRef !== null) {
            // Parallel Jacobi: counted, stored and transported over when committed
            recordRef.addLink(interactionRef);
            return;
        }

        /// BORROW: result of `Interaction.interactionDuplicate`; valid in this function
        const newInteractionRef = Interaction.interactionDuplicate(interactionRef);
        if (newInteractionRef === null) {
            return;
        }
        if (galerkinStateRef.getGalerkinIterationMethod() === GalerkinIterationMethod.SOUTH_WELL) {
            interactionRef.getSourceElement().addInteraction(newInteractionRef);
        } else {
            interactionRef.getReceiverElement().addInteraction(newInteractionRef);
        }
    }

    /**
    Regular subdivision of a surface element. Parallel Jacobi threads record the
    event (subdivision is idempotent, and the children only depend on the frozen
    state of the parent). TypeScript: in the meantime the thread works with
    uncommitted children of its own (RefinementWorkspace.subdivideUncommitted);
    the commit makes the committed ones, with the numbers and ids of the serial
    order
    */
    /// ARENA: `elementRef`: element of the `GalerkinElementTable` of the state; released with its tree by the solver
    /// BORROW: `workspaceRef`: valid during the call
    private static regularSubDivide(
        elementRef: GalerkinElement,
        workspaceRef: RefinementWorkspace,
        epsilon: number,
    ): void {
        /// BORROW: result of `RefinementWorkspace.getRecord`; valid in this function
        const recordRef = workspaceRef.getRecord();
        if (recordRef === null) {
            elementRef.regularSubDivide(epsilon);
            return;
        }
        workspaceRef.subdivideUncommitted(elementRef, epsilon);
        if (elementRef.getRegularSubElements() === null) {
            VsdkLogger.reportMessage(
                null,
                VsdkLogger.FATAL_ERROR,
                "HierarchicalRefinementStrategy::regularSubDivide",
                "Element that can not be subdivided in a parallel Jacobi iteration",
            );
        }
        recordRef.addSubdivision(elementRef);
    }

    /**
    Creates the interaction between the receiver and the source (sub-elements of
    a refined interaction), refines it and, if it needs no further refinement,
    stores it. A parallel Jacobi worker may instead leave it to another worker as
    a new task: the FORK event keeps its place in the serial order
    */
    /// ARENA: `receiverElementRef`, `sourceElementRef`: element of the `GalerkinElementTable` of the state; released
    /// with its tree by the solver
    /// BORROW: `candidatesListRef`: kept in attribute `candidatesListRef`
    /// BORROW: `galerkinStateRef`, `workspaceRef`: valid during the call
    private static refineOrForkSubInteraction(
        candidatesListRef: GalerkinCandidateList | null,
        receiverElementRef: GalerkinElement,
        sourceElementRef: GalerkinElement,
        galerkinStateRef: GalerkinState,
        workspaceRef: RefinementWorkspace,
        epsilon: number,
    ): void {
        /// BORROW: result of `RefinementWorkspace.getScheduler`; valid in this function
        const schedulerRef = workspaceRef.getScheduler();
        if (schedulerRef !== null && schedulerRef.wantsMoreTasks()) {
            const task = schedulerRef.fork(receiverElementRef, sourceElementRef, candidatesListRef);
            workspaceRef.getRecord()!.addFork(task);
            return;
        }
        HierarchicalRefinementStrategy.refineSubInteraction(
            candidatesListRef,
            receiverElementRef,
            sourceElementRef,
            galerkinStateRef,
            workspaceRef,
            epsilon,
        );
    }

    /// BORROW: `candidatesListRef`, `receiverElementRef`, `sourceElementRef`, `galerkinStateRef`, `workspaceRef`: valid
    /// during the call
    private static refineSubInteraction(
        candidatesListRef: GalerkinCandidateList | null,
        receiverElementRef: GalerkinElement,
        sourceElementRef: GalerkinElement,
        galerkinStateRef: GalerkinState,
        workspaceRef: RefinementWorkspace,
        epsilon: number,
    ): void {
        /// BORROW: result of `RefinementWorkspace.createWorkLink`; valid in this function
        const subInteractionRef = workspaceRef.createWorkLink(galerkinStateRef);

        /// BORROW: parameter `candidatesListRef`; valid in this function
        const candidatesRef: Array<GalerkinCandidateList | null> = [candidatesListRef];
        if (
            HierarchicalRefinementStrategy.hierarchicRefinementCreateSubdivisionLink(
                candidatesRef[0] ?? null,
                receiverElementRef,
                sourceElementRef,
                subInteractionRef,
                galerkinStateRef,
                workspaceRef,
                epsilon,
            ) !== 0 &&
            !HierarchicalRefinementStrategy.refineRecursive(
                candidatesRef,
                subInteractionRef,
                galerkinStateRef,
                workspaceRef,
                epsilon,
            )
        ) {
            HierarchicalRefinementStrategy.hierarchicRefinementStoreInteraction(
                subInteractionRef,
                galerkinStateRef,
                workspaceRef,
            );
        }

        Interaction.releaseWork(subInteractionRef);
    }

    /**
    An element that could not be regularly subdivided: light transport is done
    over the interaction instead (TypeScript safeguard, not expected)
    */
    /// BORROW: `interactionRef`, `galerkinStateRef`, `workspaceRef`: valid during the call
    private static unsubdividedLightTransport(
        interactionRef: Interaction,
        galerkinStateRef: GalerkinState,
        workspaceRef: RefinementWorkspace,
        epsilon: number,
    ): void {
        if (workspaceRef.getRecord() !== null) {
            VsdkLogger.reportMessage(
                null,
                VsdkLogger.FATAL_ERROR,
                "HierarchicalRefinementStrategy::unsubdividedLightTransport",
                "Element that can not be subdivided in a parallel Jacobi iteration",
            );
        }
        HierarchicalRefinementStrategy.hierarchicRefinementComputeLightTransport(
            interactionRef,
            workspaceRef.getScratchVisibilityWorkspace(),
            galerkinStateRef,
            epsilon,
        );
    }

    /// BORROW: `candidatesListRef`, `interactionRef`, `galerkinStateRef`, `workspaceRef`: valid during the call
    private static hierarchicRefinementRegularSubdivideSource(
        candidatesListRef: Array<GalerkinCandidateList | null>,
        interactionRef: Interaction,
        isClusteredGeometry: boolean,
        galerkinStateRef: GalerkinState,
        workspaceRef: RefinementWorkspace,
        epsilon: number,
    ): void {
        /// BORROW: element of `candidatesListRef`; valid in this function
        const backupRef = candidatesListRef[0];
        HierarchicalRefinementStrategy.hierarchicRefinementCull(
            candidatesListRef,
            interactionRef,
            isClusteredGeometry,
            galerkinStateRef,
            epsilon,
        );
        /// BORROW: result of `Interaction.getSourceElement`; valid in this function
        const sourceElementRef = interactionRef.getSourceElement();
        /// BORROW: result of `Interaction.getReceiverElement`; valid in this function
        const receiverElementRef = interactionRef.getReceiverElement();

        HierarchicalRefinementStrategy.regularSubDivide(sourceElementRef, workspaceRef, epsilon);
        if (sourceElementRef.getRegularSubElements() === null) {
            HierarchicalRefinementStrategy.unsubdividedLightTransport(
                interactionRef,
                galerkinStateRef,
                workspaceRef,
                epsilon,
            );
            return;
        }

        for (let i = 0; i < 4; i++) {
            if (!(sourceElementRef.getRegularSubElements()![i] instanceof GalerkinElement)) {
                continue;
            }
            /// BORROW: element of `sourceElementRef.getRegularSubElements()`; valid in this function
            const childRef = sourceElementRef.getRegularSubElements()![i] as GalerkinElement;
            HierarchicalRefinementStrategy.refineOrForkSubInteraction(
                candidatesListRef[0] ?? null,
                receiverElementRef,
                childRef,
                galerkinStateRef,
                workspaceRef,
                epsilon,
            );
        }
        HierarchicalRefinementStrategy.hierarchicRefinementUnCull(candidatesListRef, galerkinStateRef);
        candidatesListRef[0] = backupRef ?? null;
    }

    /// BORROW: `candidatesListRef`, `interactionRef`, `galerkinStateRef`, `workspaceRef`: valid during the call
    private static hierarchicRefinementRegularSubdivideReceiver(
        candidatesListRef: Array<GalerkinCandidateList | null>,
        interactionRef: Interaction,
        isClusteredGeometry: boolean,
        galerkinStateRef: GalerkinState,
        workspaceRef: RefinementWorkspace,
        epsilon: number,
    ): void {
        /// BORROW: element of `candidatesListRef`; valid in this function
        const backupRef = candidatesListRef[0];
        HierarchicalRefinementStrategy.hierarchicRefinementCull(
            candidatesListRef,
            interactionRef,
            isClusteredGeometry,
            galerkinStateRef,
            epsilon,
        );
        /// BORROW: result of `Interaction.getSourceElement`; valid in this function
        const sourceElementRef = interactionRef.getSourceElement();
        /// BORROW: result of `Interaction.getReceiverElement`; valid in this function
        const receiverElementRef = interactionRef.getReceiverElement();

        HierarchicalRefinementStrategy.regularSubDivide(receiverElementRef, workspaceRef, epsilon);
        if (receiverElementRef.getRegularSubElements() === null) {
            HierarchicalRefinementStrategy.unsubdividedLightTransport(
                interactionRef,
                galerkinStateRef,
                workspaceRef,
                epsilon,
            );
            return;
        }

        for (let i = 0; i < 4; i++) {
            if (!(receiverElementRef.getRegularSubElements()![i] instanceof GalerkinElement)) {
                continue;
            }
            /// BORROW: element of `receiverElementRef.getRegularSubElements()`; valid in this function
            const childRef = receiverElementRef.getRegularSubElements()![i] as GalerkinElement;
            HierarchicalRefinementStrategy.refineOrForkSubInteraction(
                candidatesListRef[0] ?? null,
                childRef,
                sourceElementRef,
                galerkinStateRef,
                workspaceRef,
                epsilon,
            );
        }
        HierarchicalRefinementStrategy.hierarchicRefinementUnCull(candidatesListRef, galerkinStateRef);
        candidatesListRef[0] = backupRef ?? null;
    }

    /// BORROW: `candidatesListRef`, `interactionRef`, `galerkinStateRef`, `workspaceRef`: valid during the call
    private static hierarchicRefinementSubdivideSourceCluster(
        candidatesListRef: Array<GalerkinCandidateList | null>,
        interactionRef: Interaction,
        isClusteredGeometry: boolean,
        galerkinStateRef: GalerkinState,
        workspaceRef: RefinementWorkspace,
        epsilon: number,
    ): void {
        /// BORROW: element of `candidatesListRef`; valid in this function
        const backupRef = candidatesListRef[0];
        HierarchicalRefinementStrategy.hierarchicRefinementCull(
            candidatesListRef,
            interactionRef,
            isClusteredGeometry,
            galerkinStateRef,
            epsilon,
        );
        /// BORROW: result of `Interaction.getSourceElement`; valid in this function
        const sourceElementRef = interactionRef.getSourceElement();
        /// BORROW: result of `Interaction.getReceiverElement`; valid in this function
        const receiverElementRef = interactionRef.getReceiverElement();

        for (
            let i = 0;
            sourceElementRef.getIrregularSubElements() !== null &&
            i < sourceElementRef.getIrregularSubElements()!.length;
            i++
        ) {
            if (!(sourceElementRef.getIrregularSubElements()![i] instanceof GalerkinElement)) {
                continue;
            }
            /// BORROW: element of `sourceElementRef.getIrregularSubElements()`; valid in this function
            const childElementRef = sourceElementRef.getIrregularSubElements()![i] as GalerkinElement;
            if (!childElementRef.isCluster()) {
                const theFace = childElementRef.getFace();
                if (
                    (receiverElementRef.isCluster() &&
                        receiverElementRef
                            .getClusterBounds()
                            .isBehindPlane(theFace.getNormal(), theFace.getPlaneConstant())) ||
                    (!receiverElementRef.isCluster() && !receiverElementRef.getFace().facing(theFace))
                ) {
                    continue;
                }
            }
            HierarchicalRefinementStrategy.refineOrForkSubInteraction(
                candidatesListRef[0] ?? null,
                receiverElementRef,
                childElementRef,
                galerkinStateRef,
                workspaceRef,
                epsilon,
            );
        }
        HierarchicalRefinementStrategy.hierarchicRefinementUnCull(candidatesListRef, galerkinStateRef);
        candidatesListRef[0] = backupRef ?? null;
    }

    /// BORROW: `candidatesListRef`, `interactionRef`, `galerkinStateRef`, `workspaceRef`: valid during the call
    private static hierarchicRefinementSubdivideReceiverCluster(
        candidatesListRef: Array<GalerkinCandidateList | null>,
        interactionRef: Interaction,
        isClusteredGeometry: boolean,
        galerkinStateRef: GalerkinState,
        workspaceRef: RefinementWorkspace,
        epsilon: number,
    ): void {
        /// BORROW: element of `candidatesListRef`; valid in this function
        const backupRef = candidatesListRef[0];
        HierarchicalRefinementStrategy.hierarchicRefinementCull(
            candidatesListRef,
            interactionRef,
            isClusteredGeometry,
            galerkinStateRef,
            epsilon,
        );
        /// BORROW: result of `Interaction.getSourceElement`; valid in this function
        const sourceElementRef = interactionRef.getSourceElement();
        /// BORROW: result of `Interaction.getReceiverElement`; valid in this function
        const receiverElementRef = interactionRef.getReceiverElement();

        for (
            let i = 0;
            receiverElementRef.getIrregularSubElements() !== null &&
            i < receiverElementRef.getIrregularSubElements()!.length;
            i++
        ) {
            if (!(receiverElementRef.getIrregularSubElements()![i] instanceof GalerkinElement)) {
                continue;
            }
            /// BORROW: element of `receiverElementRef.getIrregularSubElements()`; valid in this function
            const childRef = receiverElementRef.getIrregularSubElements()![i] as GalerkinElement;
            if (!childRef.isCluster()) {
                const theFace = childRef.getFace();
                if (
                    (sourceElementRef.isCluster() &&
                        sourceElementRef
                            .getClusterBounds()
                            .isBehindPlane(theFace.getNormal(), theFace.getPlaneConstant())) ||
                    (!sourceElementRef.isCluster() && !sourceElementRef.getFace().facing(theFace))
                ) {
                    continue;
                }
            }
            HierarchicalRefinementStrategy.refineOrForkSubInteraction(
                candidatesListRef[0] ?? null,
                childRef,
                sourceElementRef,
                galerkinStateRef,
                workspaceRef,
                epsilon,
            );
        }
        HierarchicalRefinementStrategy.hierarchicRefinementUnCull(candidatesListRef, galerkinStateRef);
        candidatesListRef[0] = backupRef ?? null;
    }

    /// ARENA: `interactionRef`: link of the `GalerkinLinkTable` of the state; its row is given back with
    /// `Interaction.release`
    /// BORROW: `candidatesListRef`, `galerkinStateRef`, `workspaceRef`: valid during the call
    private static refineRecursive(
        candidatesListRef: Array<GalerkinCandidateList | null>,
        interactionRef: Interaction,
        galerkinStateRef: GalerkinState,
        workspaceRef: RefinementWorkspace,
        epsilon: number,
    ): boolean {
        let refined: boolean;

        const isClusteredGeometry = candidatesListRef[0] === galerkinStateRef.getClusterWorld();
        switch (
            HierarchicalRefinementStrategy.hierarchicRefinementEvaluateInteraction(
                interactionRef,
                workspaceRef.getScratchVisibilityWorkspace(),
                galerkinStateRef,
                epsilon,
            )
        ) {
            case InteractionEvaluationCode.ACCURATE_ENOUGH:
                // A parallel Jacobi worker leaves light transport to the commit
                if (workspaceRef.getRecord() === null) {
                    HierarchicalRefinementStrategy.hierarchicRefinementComputeLightTransport(
                        interactionRef,
                        workspaceRef.getScratchVisibilityWorkspace(),
                        galerkinStateRef,
                        epsilon,
                    );
                }
                refined = false;
                break;
            case InteractionEvaluationCode.REGULAR_SUBDIVIDE_SOURCE:
                HierarchicalRefinementStrategy.hierarchicRefinementRegularSubdivideSource(
                    candidatesListRef,
                    interactionRef,
                    isClusteredGeometry,
                    galerkinStateRef,
                    workspaceRef,
                    epsilon,
                );
                refined = true;
                break;
            case InteractionEvaluationCode.REGULAR_SUBDIVIDE_RECEIVER:
                HierarchicalRefinementStrategy.hierarchicRefinementRegularSubdivideReceiver(
                    candidatesListRef,
                    interactionRef,
                    isClusteredGeometry,
                    galerkinStateRef,
                    workspaceRef,
                    epsilon,
                );
                refined = true;
                break;
            case InteractionEvaluationCode.SUBDIVIDE_SOURCE_CLUSTER:
                HierarchicalRefinementStrategy.hierarchicRefinementSubdivideSourceCluster(
                    candidatesListRef,
                    interactionRef,
                    isClusteredGeometry,
                    galerkinStateRef,
                    workspaceRef,
                    epsilon,
                );
                refined = true;
                break;
            case InteractionEvaluationCode.SUBDIVIDE_RECEIVER_CLUSTER:
                HierarchicalRefinementStrategy.hierarchicRefinementSubdivideReceiverCluster(
                    candidatesListRef,
                    interactionRef,
                    isClusteredGeometry,
                    galerkinStateRef,
                    workspaceRef,
                    epsilon,
                );
                refined = true;
                break;
            default:
                refined = false;
                break;
        }

        return refined;
    }

    /// ARENA: `interactionRef`: link of the `GalerkinLinkTable` of the state; its row is given back with
    /// `Interaction.release`
    /// BORROW: `galerkinStateRef`, `workspaceRef`: valid during the call
    private static refineInteraction(
        interactionRef: Interaction,
        galerkinStateRef: GalerkinState,
        workspaceRef: RefinementWorkspace,
        epsilon: number,
    ): boolean {
        /// BORROW: result of `GalerkinState.getClusterWorld`; valid in this function
        let candidateOccluderListRef: GalerkinCandidateList | null = galerkinStateRef.getClusterWorld();

        if (galerkinStateRef.getExactVisibility() !== 0 && interactionRef.getVisibility() === 255) {
            candidateOccluderListRef = null;
        }

        const arr: Array<GalerkinCandidateList | null> = [candidateOccluderListRef];
        return HierarchicalRefinementStrategy.refineRecursive(
            arr,
            interactionRef,
            galerkinStateRef,
            workspaceRef,
            epsilon,
        );
    }

    /// BORROW: `parentElementRef`, `galerkinStateRef`: valid during the call
    public static refineInteractions(
        parentElementRef: GalerkinElement,
        galerkinStateRef: GalerkinState,
        epsilon: number,
    ): void {
        HierarchicalRefinementStrategy.prepareRefinementIterationState(galerkinStateRef);
        const workspace = new RefinementWorkspace(
            galerkinStateRef.getVisibilityWorkspace(),
            galerkinStateRef.getFormFactorWorkspace(),
            galerkinStateRef.getScratchVisibilityWorkspace(),
            null,
            null,
            null,
            epsilon,
        );
        const activePath = new Set<number>();
        HierarchicalRefinementStrategy.refineInteractionsInternal(
            parentElementRef,
            galerkinStateRef,
            activePath,
            workspace,
            epsilon,
        );
    }

    /// BORROW: `parentElementRef`, `galerkinStateRef`, `workspaceRef`: valid during the call
    private static refineInteractionsInternal(
        parentElementRef: GalerkinElement,
        galerkinStateRef: GalerkinState,
        activePath: Set<number>,
        workspaceRef: RefinementWorkspace,
        epsilon: number,
    ): void {
        if (parentElementRef === null) {
            return;
        }

        const treeDepth = HierarchicalRefinementStrategy.refineTreeDepth;

        if (activePath.has(parentElementRef.getId())) {
            return;
        }

        activePath.add(parentElementRef.getId());
        HierarchicalRefinementStrategy.refineTreeDepth = treeDepth + 1;
        try {
            for (
                let i = 0;
                parentElementRef.getIrregularSubElements() !== null &&
                i < parentElementRef.getIrregularSubElements()!.length;
                i++
            ) {
                if (parentElementRef.getIrregularSubElements()![i] instanceof GalerkinElement) {
                    HierarchicalRefinementStrategy.refineInteractionsInternal(
                        parentElementRef.getIrregularSubElements()![i] as GalerkinElement,
                        galerkinStateRef,
                        activePath,
                        workspaceRef,
                        epsilon,
                    );
                }
            }

            if (parentElementRef.getRegularSubElements() !== null) {
                for (let i = 0; i < 4; i++) {
                    if (parentElementRef.getRegularSubElements()![i] instanceof GalerkinElement) {
                        HierarchicalRefinementStrategy.refineInteractionsInternal(
                            parentElementRef.getRegularSubElements()![i] as GalerkinElement,
                            galerkinStateRef,
                            activePath,
                            workspaceRef,
                            epsilon,
                        );
                    }
                }
            }

            // Refined interactions are removed with order-preserving in-place compaction
            // to avoid one temporary list plus O(n) indexOf/splice scans per element.
            // Only the interactions present when the loop starts are refined: the links
            // that their refinement stores in this same list (the receiver kept, the
            // source subdivided) already had their light transport when created. The
            // original RenderPark prepends them (InteractionListAdd), out of the
            // iteration's way; this list appends them, so they are kept but not
            // visited, or their light would be transported twice in the iteration
            const numberOfInteractions = parentElementRef.getNumberOfInteractions();
            let writeIndex = 0;
            for (let readIndex = 0; readIndex < parentElementRef.getNumberOfInteractions(); readIndex++) {
                /// ARENA: result of `GalerkinElement.getInteraction`; valid in this function
                const interactionRef = parentElementRef.getInteraction(readIndex);
                if (
                    readIndex < numberOfInteractions &&
                    HierarchicalRefinementStrategy.refineInteraction(
                        interactionRef,
                        galerkinStateRef,
                        workspaceRef,
                        epsilon,
                    )
                ) {
                    Interaction.interactionDestroy(interactionRef);
                } else {
                    if (writeIndex !== readIndex) {
                        parentElementRef.setInteraction(writeIndex, interactionRef);
                    }
                    writeIndex++;
                }
            }
            parentElementRef.truncateInteractions(writeIndex);
        } finally {
            activePath.delete(parentElementRef.getId());
            HierarchicalRefinementStrategy.refineTreeDepth = treeDepth;
        }
    }

    /**
    Parallel Jacobi refinement.
    With Jacobi iterations, refinement only reads state frozen during the
    iteration (radiance, potential, reflectivity, error thresholds), so the
    refinement of each interaction is independent of the others, except for what
    it changes: received radiance and potential (light transport), interaction
    lists (new links), the regular subdivision of elements and their ids and the
    shadow ray counters. The workers refine and compute form factors with their
    own scratch and record those changes; the commit then does them in the order
    of the serial refinement (refineInteractionsInternal), so that every floating
    point sum and every list is the serial one.
    Interactions are those of the element lists when the iteration starts, in the
    serial post-order. Neither the serial refinement nor the commit visits the links
    that an element's own refinement appends to its list (receiver kept, source
    subdivided): their light transport was done when they were created.
    TypeScript: the workers attach the main thread's shared tables and write
    only their records (see RefinementWorkers); the main thread alone commits.
    */
    /// BORROW: `galerkinStateRef`: valid during the call
    private static parallelRefinementSupported(galerkinStateRef: GalerkinState): boolean {
        return (
            (galerkinStateRef.getClusteringStrategy() === GalerkinClusteringStrategy.ISOTROPIC ||
                galerkinStateRef.getClusteringStrategy() === GalerkinClusteringStrategy.Z_VISIBILITY) &&
            galerkinStateRef.getShaftCullMode() === GalerkinShaftCullMode.NEVER_DO_SHAFT_CULLING &&
            galerkinStateRef.getMultiResolutionVisibility() === 0
        );
    }

    /// BORROW: `galerkinStateRef`: valid during the call
    private static numberOfRefinementThreads(galerkinStateRef: GalerkinState): number {
        let threads = galerkinStateRef.getNumberOfThreads();
        if (threads <= 0) {
            // As VITRAL's ParallelRaytracer.availableProcessors
            const count: number | undefined =
                typeof navigator !== "undefined" ? navigator.hardwareConcurrency : undefined;
            threads = count !== undefined && count > 0 ? count : 1;
        }
        return threads < 1 ? 1 : globalThis.Math.trunc(threads);
    }

    /**
    Collects, in the order of refineInteractionsInternal, the elements having
    interactions and their interactions
    */
    /// ARENA: `parentElementRef`: element of the `GalerkinElementTable` of the state; released with its tree by the
    /// solver
    /// BORROW: `groupsRef`, `itemsRef`: valid during the call
    private static collectRefinementItems(
        parentElementRef: GalerkinElement,
        groupsRef: RefinementGroup[],
        itemsRef: number[],
        activePath: Set<number>,
    ): void {
        if (activePath.has(parentElementRef.getId())) {
            return;
        }
        activePath.add(parentElementRef.getId());
        for (
            let i = 0;
            parentElementRef.getIrregularSubElements() !== null &&
            i < parentElementRef.getIrregularSubElements()!.length;
            i++
        ) {
            if (parentElementRef.getIrregularSubElements()![i] instanceof GalerkinElement) {
                HierarchicalRefinementStrategy.collectRefinementItems(
                    parentElementRef.getIrregularSubElements()![i] as GalerkinElement,
                    groupsRef,
                    itemsRef,
                    activePath,
                );
            }
        }

        if (parentElementRef.getRegularSubElements() !== null) {
            for (let i = 0; i < 4; i++) {
                if (parentElementRef.getRegularSubElements()![i] instanceof GalerkinElement) {
                    HierarchicalRefinementStrategy.collectRefinementItems(
                        parentElementRef.getRegularSubElements()![i] as GalerkinElement,
                        groupsRef,
                        itemsRef,
                        activePath,
                    );
                }
            }
        }
        activePath.delete(parentElementRef.getId());

        const numberOfInteractions = parentElementRef.getNumberOfInteractions();
        if (numberOfInteractions > 0) {
            groupsRef.push(new RefinementGroup(parentElementRef, itemsRef.length, numberOfInteractions));
            for (let i = 0; i < numberOfInteractions; i++) {
                itemsRef.push(parentElementRef.getInteraction(i).getRow());
            }
        }
    }

    /**
    Light transport over the interactions, as if done one after the other in
    their order.
    With a clustering strategy other than isotropic, light transport to a receiver
    cluster writes the surface elements in it, which other receivers (the clusters
    containing it, or contained in it) write too, so it is done serially, with the
    solver's scratch visibility workspace; with Z-visibility, its renderings are
    made ahead (applyClusterLightTransports).
    TypeScript: in the main thread, the only one that writes the shared state
    (see RefinementWorkers); C++ splits it among its threads by the element
    written
    */
    /// BORROW: `transportsRef`, `galerkinStateRef`: valid during the call
    private static applyLightTransports(
        transportsRef: Interaction[],
        galerkinStateRef: GalerkinState,
        numberOfThreads: number,
        epsilon: number,
    ): void {
        if (
            numberOfThreads > 1 &&
            galerkinStateRef.getClusteringStrategy() === GalerkinClusteringStrategy.Z_VISIBILITY
        ) {
            HierarchicalRefinementStrategy.applyClusterLightTransports(
                transportsRef,
                galerkinStateRef,
                numberOfThreads,
                epsilon,
            );
            return;
        }
        const n = transportsRef.length;
        for (let i = 0; i < n; i++) {
            HierarchicalRefinementStrategy.hierarchicRefinementComputeLightTransport(
                transportsRef[i]!,
                galerkinStateRef.getScratchVisibilityWorkspace(),
                galerkinStateRef,
                epsilon,
            );
        }
    }

    /**
    Computes ahead, in the plan, what the light transport over the interaction
    takes from the scratch visibility renderer (Z-visibility clustering): the
    radiance of a source cluster and the samples of a receiver cluster seen from
    outside. It reads only state frozen during the iteration
    */
    /// BORROW: `interactionRef`, `scratchRef`, `galerkinStateRef`, `samplePoolRef`, `planRef`: valid during the call
    private static planClusterTransport(
        interactionRef: Interaction,
        scratchRef: ScratchVisibilityWorkspace,
        galerkinStateRef: GalerkinState,
        pool: number,
        samplePoolRef: ElementSamples[],
        planRef: ClusterTransportPlan,
        epsilon: number,
    ): void {
        if (interactionRef.getSourceElement() === interactionRef.getReceiverElement()) {
            return;
        }
        if (interactionRef.getSourceElement().isCluster()) {
            planRef.setSourceRadiance(
                ClusterTraversalStrategy.sourceClusterRadiance(interactionRef, scratchRef, galerkinStateRef, epsilon),
            );
        }
        const pixelArea = HierarchicalRefinementStrategy.planPixelArea;
        if (
            interactionRef.getReceiverElement().isCluster() &&
            ClusterTraversalStrategy.receiverSamples(interactionRef, scratchRef, galerkinStateRef, pixelArea, epsilon)
        ) {
            const visible = scratchRef.getVisibleElements();
            planRef.setReceiverSamples(pixelArea[0]!, pool, samplePoolRef.length, visible.length);
            for (let i = 0; i < visible.length; i++) {
                samplePoolRef.push(visible[i]!);
            }
        }
    }

    // Out parameter of receiverSamples in planClusterTransport, reused
    private static readonly planPixelArea: number[] = [0.0];

    /**
    Light transport over the interactions with Z-visibility clustering, as if
    done one after the other in their order. In batches, the workers first render
    what each interaction needs into their own scratch visibility workspaces
    (planClusterTransport); then the transport sums are done serially, in order,
    from those plans.
    TypeScript: the planning of a batch is done in the main thread too, with
    one workspace and one sample pool (the workers take part only in the
    refinement phase, see RefinementWorkers), and the plans are reused from one
    batch to the next; the result is the same as C++'s, which plans with its
    numberOfThreads workers
    */
    /// BORROW: `transportsRef`, `galerkinStateRef`: valid during the call
    private static applyClusterLightTransports(
        transportsRef: Interaction[],
        galerkinStateRef: GalerkinState,
        _numberOfThreads: number,
        epsilon: number,
    ): void {
        const n = transportsRef.length;
        const batchSize = 16384;
        /// OWN: released at the end of this function
        const workspace = new ScratchVisibilityWorkspace(galerkinStateRef.getScratchFrameBufferSize());
        // The samples the plans count; cleared, keeping their storage, from one
        // batch to the next
        /// OWN: released at the end of this function
        const samplePools: ElementSamples[][] = [[]];
        const samplePool = samplePools[0]!;
        /// OWN: released at the end of this function
        const plans: ClusterTransportPlan[] = new Array<ClusterTransportPlan>(globalThis.Math.min(batchSize, n));
        for (let i = 0; i < plans.length; i++) {
            plans[i] = new ClusterTransportPlan();
        }
        for (let first = 0; first < n; first += batchSize) {
            const end = globalThis.Math.min(first + batchSize, n);
            samplePool.length = 0;
            for (let i = first; i < end; i++) {
                /// BORROW: element of `plans`; valid in this function
                const planRef = plans[i - first]!;
                planRef.clear();
                HierarchicalRefinementStrategy.planClusterTransport(
                    transportsRef[i]!,
                    workspace,
                    galerkinStateRef,
                    0,
                    samplePool,
                    planRef,
                    epsilon,
                );
            }
            for (let i = first; i < end; i++) {
                HierarchicalRefinementStrategy.receiverLightTransport(
                    transportsRef[i]!,
                    galerkinStateRef.getScratchVisibilityWorkspace(),
                    plans[i - first]!,
                    samplePools,
                    galerkinStateRef,
                    epsilon,
                );
                HierarchicalRefinementStrategy.sourceLightTransport(transportsRef[i]!, galerkinStateRef);
            }
        }
    }

    /**
    Does what the refinement task recorded, in its order: ids for new children,
    counting and storing each new link with its receiver, and the events of the
    tasks it forked, where it forked them. The interactions to transport light
    over (new links, and the interaction itself when it was not refined) are
    appended to transports, in the serial order.
    @return true when the task was a top-level interaction that was refined, so
    that it is to be destroyed
    */
    /// BORROW: `schedulerRef`, `taskRef`, `transportsRef`, `workersRef`, `elementsRef`: valid during the call
    private static commitRefinementTask(
        schedulerRef: RefinementScheduler,
        workersRef: RefinementWorkers,
        taskRef: RefinementTask,
        elementsRef: GalerkinElementTable,
        transportsRef: Interaction[],
        epsilon: number,
    ): boolean {
        /// BORROW: result of `RefinementWorkers.getRecordEvents`; valid in this function
        const eventsRef = workersRef.getRecordEvents(taskRef.getWorker());
        const event = new RefinementEvent();
        // The commit subdivides in the shared tables (the element is not subdivided
        // yet, or already is: then nothing is done)
        const subdivider = (element: GalerkinElement): void => {
            if (element.getRegularSubElements() === null) {
                element.regularSubDivide(epsilon);
            }
        };

        let offset = taskRef.getFirstEvent();
        const end = taskRef.getEndEvent();
        while (offset < end) {
            offset = event.read(eventsRef, offset, elementsRef, subdivider);
            switch (event.getKind()) {
                case RefinementEvent.SUBDIVISION:
                    // The committed subdivision, in the serial order (reserve(4) gives
                    // the numbers, the constructor the ids, of the serial run)
                    subdivider(event.getReceiver());
                    break;
                case RefinementEvent.LINK: {
                    /// BORROW: result of `RefinementEvent.getLink`; valid in this function
                    const linkRef = event.getLink();
                    Interaction.countCreated(linkRef);
                    transportsRef.push(linkRef);
                    linkRef.getReceiverElement().addInteraction(linkRef);
                    break;
                }
                case RefinementEvent.FORK:
                    HierarchicalRefinementStrategy.commitRefinementTask(
                        schedulerRef,
                        workersRef,
                        schedulerRef.getForked(event.getTask()),
                        elementsRef,
                        transportsRef,
                        epsilon,
                    );
                    break;
                default:
                    break;
            }
        }

        const interaction = taskRef.getInteraction();
        if (interaction instanceof Interaction && !taskRef.isRefined()) {
            transportsRef.push(interaction);
        }
        return taskRef.isRefined();
    }

    /**
    The refinement phase of a parallel Jacobi iteration, in every thread (the
    workers run it from RefinementWorkerRuntime): takes items and forked tasks
    and refines them, writing the thread's record
    */
    /// BORROW: `galerkinStateRef`, `workersRef`: valid during the call
    /// OWN (return): new object; the caller owns it
    public static refinementPhase(
        galerkinStateRef: GalerkinState,
        workersRef: RefinementWorkers,
        numberOfThreads: number,
        epsilon: number,
    ): RefinementWorkspace {
        const numberOfItems = workersRef.getNumberOfItems();
        const chunk = globalThis.Math.max(
            1,
            globalThis.Math.min(64, globalThis.Math.trunc(numberOfItems / (8 * numberOfThreads))),
        );
        /// OWN: released at the end of this function
        const scheduler = new RefinementScheduler(workersRef, chunk, 4 * numberOfThreads, galerkinStateRef);
        const w = workersRef.getWorker();
        /// OWN: released at the end of this function
        const record = new RefinementRecord(workersRef.getRecordEvents(w));
        /// OWN: released at the end of this function
        const shadowStatistics = new RenderRayStatistics();
        /// OWN: released at the end of this function
        let scratchVisibilityWorkspace: ScratchVisibilityWorkspace | null = null;
        if (galerkinStateRef.getClusteringStrategy() === GalerkinClusteringStrategy.Z_VISIBILITY) {
            scratchVisibilityWorkspace = new ScratchVisibilityWorkspace(galerkinStateRef.getScratchFrameBufferSize());
        }
        /// OWN: returned to the caller
        const workspace = new RefinementWorkspace(
            galerkinStateRef.getVisibilityWorkspace(),
            new FormFactorWorkspace(shadowStatistics),
            scratchVisibilityWorkspace,
            record,
            scheduler,
            galerkinStateRef,
            epsilon,
        );
        let failure: unknown = null;
        try {
            const range = [0, 0];
            scheduler.startItems();
            while (scheduler.takeItems(range)) {
                for (let i = range[0]!; i < range[1]!; i++) {
                    /// OWN: released at the end of this function
                    const task = scheduler.getItem(i);
                    const firstEvent = record.getSize();
                    const interaction = task.getInteraction();
                    const refined =
                        interaction instanceof Interaction &&
                        HierarchicalRefinementStrategy.refineInteraction(
                            interaction,
                            galerkinStateRef,
                            workspace,
                            epsilon,
                        );
                    scheduler.setResult(task, w, firstEvent, record.getSize(), refined);
                }
            }
            scheduler.done();
            /// OWN: released at the end of this function
            for (
                let task = scheduler.takeForked(workspace.getSubdivider());
                task !== null;
                task = scheduler.takeForked(workspace.getSubdivider())
            ) {
                const firstEvent = record.getSize();
                HierarchicalRefinementStrategy.refineSubInteraction(
                    task.getCandidatesList(),
                    task.getReceiver(),
                    task.getSource(),
                    galerkinStateRef,
                    workspace,
                    epsilon,
                );
                scheduler.setResult(task, w, firstEvent, record.getSize(), false);
                scheduler.done();
            }
        } catch (error: unknown) {
            failure = error;
            scheduler.fail();
        }
        if (failure !== null || scheduler.hasFailed()) {
            VsdkLogger.reportMessage(
                null,
                VsdkLogger.FATAL_ERROR,
                "refineInteractionsInParallel",
                "A refinement worker failed" + (failure instanceof Error ? ": " + failure.message : ""),
            );
        }
        workersRef.endRefinement(record.getSize(), shadowStatistics);
        // The phase is over: this thread's uncommitted sub-elements are forgotten
        workspace.dropUncommitted();
        return workspace;
    }

    /**
    Same result as refineInteractions with Jacobi iterations, bit for bit, but
    the refinement and form factors of the interactions are computed by
    GalerkinState.numberOfThreads workers, and what they change (light
    transport, new interactions, element ids) is then committed in the serial
    order. Configurations whose refinement reads or writes shared scratch
    (oriented clustering, shaft culling, multi-resolution visibility) are refined
    serially; with Z-visibility clustering each worker renders into its own
    scratch visibility workspace
    */
    /// ARENA: `parentElementRef`: element of the `GalerkinElementTable` of the state; released with its tree by the
    /// solver
    /// BORROW: `galerkinStateRef`: valid during the call
    public static refineInteractionsInParallel(
        parentElementRef: GalerkinElement,
        galerkinStateRef: GalerkinState,
        epsilon: number,
    ): void {
        if (!HierarchicalRefinementStrategy.parallelRefinementSupported(galerkinStateRef)) {
            if (galerkinStateRef.getIterationNumber() <= 1) {
                VsdkLogger.reportMessage(
                    null,
                    VsdkLogger.WARNING,
                    "refineInteractionsInParallel",
                    "Parallel Jacobi needs isotropic or Z-visibility clustering, no shaft culling " +
                        "and no multi-resolution visibility: refining serially",
                );
            }
            HierarchicalRefinementStrategy.refineInteractions(parentElementRef, galerkinStateRef, epsilon);
            return;
        }

        const numberOfThreads = HierarchicalRefinementStrategy.numberOfRefinementThreads(galerkinStateRef);

        HierarchicalRefinementStrategy.prepareRefinementIterationState(galerkinStateRef);

        // The interactions of the element lists are the items, in the serial order
        const groups: RefinementGroup[] = [];
        const itemRows: number[] = [];
        HierarchicalRefinementStrategy.collectRefinementItems(parentElementRef, groups, itemRows, new Set<number>());
        /// BORROW: result of `RefinementWorkers.forThreads`; valid in this function
        const workersRef = RefinementWorkers.forThreads(numberOfThreads, galerkinStateRef);
        workersRef.startIteration(itemRows, parentElementRef, galerkinStateRef, (): RefinementWorkerInputData =>
            RefinementWorkerInput.capture(galerkinStateRef, epsilon),
        );

        // Phase 1: all the threads refine the items, and the sub-interactions subdivisions fork
        HierarchicalRefinementStrategy.refinementPhase(galerkinStateRef, workersRef, numberOfThreads, epsilon);
        workersRef.addShadowStatistics(galerkinStateRef.getShadowStatistics());

        // Phase 2: commit in the serial order; light transport is collected, in
        // that order, and done at the end
        const scheduler = new RefinementScheduler(workersRef, 1, 0, galerkinStateRef);
        /// BORROW: result of `GalerkinState.getElements`; valid in this function
        const elementsRef = galerkinStateRef.getElements();
        const transports: Interaction[] = [];
        for (let g = 0; g < groups.length; g++) {
            const group = groups[g]!;
            /// ARENA: result of `RefinementGroup.getElement`; valid in this function
            const groupElementRef = group.getElement();
            let writeIndex = 0;
            for (let readIndex = 0; readIndex < groupElementRef.getNumberOfInteractions(); readIndex++) {
                /// ARENA: result of `GalerkinElement.getInteraction`; valid in this function
                const oRef = groupElementRef.getInteraction(readIndex);
                // A link appended by this element's refinement (readIndex beyond the
                // items) is kept: its light transport was collected when committed
                let refined = false;
                if (readIndex < group.getNumberOfItems()) {
                    refined = HierarchicalRefinementStrategy.commitRefinementTask(
                        scheduler,
                        workersRef,
                        scheduler.getItemWithResult(group.getFirstItem() + readIndex),
                        elementsRef,
                        transports,
                        epsilon,
                    );
                }
                if (refined) {
                    Interaction.interactionDestroy(oRef);
                } else {
                    if (writeIndex !== readIndex) {
                        groupElementRef.setInteraction(writeIndex, oRef);
                    }
                    writeIndex++;
                }
            }
            groupElementRef.truncateInteractions(writeIndex);
        }
        HierarchicalRefinementStrategy.applyLightTransports(transports, galerkinStateRef, numberOfThreads, epsilon);
    }
}
