import { String as JavaString } from "../../../../../../java/lang/String.js";
import { ColorRgbMutable } from "../../../../common/color/ColorRgbMutable.js";
import { Logger as VsdkLogger } from "../../../../common/logging/Logger.js";
import { Vector3Dd } from "../../../../mathCore/linealAlgebra/Vector3Dd.js";
import { GalerkinClusteringStrategy } from "../configuration/GalerkinClusteringStrategy.js";
import { GalerkinElement } from "../hierarchicalModel/GalerkinElement.js";
import { GalerkinState } from "../hierarchicalModel/GalerkinState.js";
import { Interaction } from "../hierarchicalModel/Interaction.js";
import { ClusterLeafOperation } from "./ClusterLeafOperation.js";
import { MaximumRadianceAccumulator } from "./MaximumRadianceAccumulator.js";
import { OrientedGatherer } from "./OrientedGatherer.js";
import { PowerAccumulator } from "./PowerAccumulator.js";
import { ProjectedAreaAccumulator } from "./ProjectedAreaAccumulator.js";
import { ElementSamples } from "../hierarchicalModel/ElementSamples.js";
import { ScratchVisibilityStrategy } from "./ScratchVisibilityStrategy.js";
import type { ScratchVisibilityWorkspace } from "../hierarchicalModel/ScratchVisibilityWorkspace.js";

/**
The scratch workspace, used by the Z-visibility clustering strategy only (it
may be null for the others), is the one of the calling thread
*/
export class ClusterTraversalStrategy {
    /// BORROW: `leafOperationRef`, `parentElementRef`, `galerkinStateRef`: valid during the call
    public static traverseAllLeafElements(
        leafOperationRef: ClusterLeafOperation,
        parentElementRef: GalerkinElement,
        galerkinStateRef: GalerkinState,
        epsilon: number,
    ): void {
        if (parentElementRef === null) {
            return;
        }
        if (!parentElementRef.isCluster()) {
            leafOperationRef.apply(parentElementRef, galerkinStateRef, epsilon);
        } else {
            for (
                let i = 0;
                parentElementRef.getIrregularSubElements() !== null &&
                i < parentElementRef.getIrregularSubElements()!.length;
                i++
            ) {
                if (parentElementRef.getIrregularSubElements()![i] instanceof GalerkinElement) {
                    /// BORROW: element of `parentElementRef.getIrregularSubElements()`; valid in this function
                    const childClusterRef = parentElementRef.getIrregularSubElements()![i] as GalerkinElement;
                    ClusterTraversalStrategy.traverseAllLeafElements(
                        leafOperationRef,
                        childClusterRef,
                        galerkinStateRef,
                        epsilon,
                    );
                }
            }
        }
    }

    /// ARENA: `sourceElementRef`: element of the `GalerkinElementTable` of the state; released with its tree by the
    /// solver
    /// BORROW: `scratchRef`, `galerkinStateRef`: valid during the call
    public static clusterRadianceToSamplePoint(
        sourceElementRef: GalerkinElement,
        samplePoint: Vector3Dd,
        scratchRef: ScratchVisibilityWorkspace | null,
        galerkinStateRef: GalerkinState,
        epsilon: number,
    ): ColorRgbMutable {
        if (sourceElementRef === null || galerkinStateRef === null) {
            return new ColorRgbMutable();
        }
        switch (galerkinStateRef.getClusteringStrategy()) {
            case GalerkinClusteringStrategy.ISOTROPIC:
                return new ColorRgbMutable((sourceElementRef.getRadiance() as ColorRgbMutable[])[0]!); // C++ returns the value
            case GalerkinClusteringStrategy.ORIENTED: {
                let sourceRadiance = new ColorRgbMutable();
                sourceRadiance.clear();
                const leafOperation = new PowerAccumulator(sourceRadiance, samplePoint);
                ClusterTraversalStrategy.traverseAllLeafElements(
                    leafOperation,
                    sourceElementRef,
                    galerkinStateRef,
                    epsilon,
                );
                sourceRadiance = leafOperation.getAccumulatedRadiance();
                sourceRadiance.scale(4.0 / sourceElementRef.getArea());
                return sourceRadiance;
            }
            case GalerkinClusteringStrategy.Z_VISIBILITY:
                if (
                    !sourceElementRef.isCluster() ||
                    sourceElementRef.getClusterBounds().containsPointWithTolerance(samplePoint, 0.0)
                ) {
                    return new ColorRgbMutable((sourceElementRef.getRadiance() as ColorRgbMutable[])[0]!); // C++ returns the value
                } else {
                    // Render pointers to the elements in the source cluster into the scratch frame
                    // buffer, seen from the samplePoint point
                    const boundingBox = ScratchVisibilityStrategy.scratchRenderElements(
                        sourceElementRef,
                        samplePoint,
                        scratchRef!,
                        galerkinStateRef,
                        epsilon,
                    );

                    // Compute average radiance on the virtual screen
                    const sourceRadiance = ScratchVisibilityStrategy.scratchRadiance(scratchRef!, galerkinStateRef);

                    // Area factor = area of virtual screen / source cluster area used for
                    // form factor computation
                    const areaFactor =
                        (boundingBox.extent(0) * boundingBox.extent(1)) / (0.25 * sourceElementRef.getArea());
                    sourceRadiance.scale(areaFactor);
                    return sourceRadiance;
                }
            default:
                VsdkLogger.reportMessage(
                    null,
                    VsdkLogger.FATAL_ERROR,
                    "clusterRadianceToSamplePoint",
                    JavaString.format(
                        "Invalid clustering strategy %s\n",
                        galerkinStateRef.getClusteringStrategy(),
                    ).toString(),
                );
                return new ColorRgbMutable();
        }
    }

    /// BORROW: `linkRef`, `scratchRef`, `galerkinStateRef`: valid during the call
    public static sourceClusterRadiance(
        linkRef: Interaction,
        scratchRef: ScratchVisibilityWorkspace | null,
        galerkinStateRef: GalerkinState,
        epsilon: number,
    ): ColorRgbMutable {
        /// BORROW: result of `Interaction.getSourceElement`; valid in this function
        const sourceElementRef = linkRef.getSourceElement();
        /// BORROW: result of `Interaction.getReceiverElement`; valid in this function
        const receiverElementRef = linkRef.getReceiverElement();
        if (
            sourceElementRef === null ||
            receiverElementRef === null ||
            !sourceElementRef.isCluster() ||
            sourceElementRef === receiverElementRef
        ) {
            VsdkLogger.reportMessage(
                null,
                VsdkLogger.FATAL_ERROR,
                "sourceClusterRadiance",
                "Source and receiver are the same or receiver is not a cluster",
            );
        }
        return ClusterTraversalStrategy.clusterRadianceToSamplePoint(
            sourceElementRef,
            receiverElementRef.midPoint(),
            scratchRef,
            galerkinStateRef,
            epsilon,
        );
    }

    /// BORROW: `receiverElementRef`: valid during the call
    public static surfaceProjectedAreaToSamplePoint(receiverElementRef: GalerkinElement, epsilon: number): number {
        let rcvCos: number;
        let dir = new Vector3Dd();
        const samplePoint = new Vector3Dd();

        dir = samplePoint.subtract(receiverElementRef.getFace().getMidPoint());
        const distance = dir.length();
        if (distance < epsilon) {
            rcvCos = 1.0;
        } else {
            rcvCos = dir.dotProduct(receiverElementRef.getFace().getNormal()) / distance;
        }
        if (rcvCos <= 0.0) {
            return 0.0;
        }
        return rcvCos * receiverElementRef.getArea();
    }

    /// BORROW: `linkRef`, `scratchRef`, `galerkinStateRef`: valid during the call
    public static receiverArea(
        linkRef: Interaction,
        scratchRef: ScratchVisibilityWorkspace | null,
        galerkinStateRef: GalerkinState,
        epsilon: number,
    ): number {
        /// BORROW: result of `Interaction.getSourceElement`; valid in this function
        const sourceElementRef = linkRef.getSourceElement();
        /// BORROW: result of `Interaction.getReceiverElement`; valid in this function
        const receiverElementRef = linkRef.getReceiverElement();
        if (receiverElementRef === null || sourceElementRef === null) {
            return 0.0;
        }
        if (!receiverElementRef.isCluster() || sourceElementRef === receiverElementRef) {
            return receiverElementRef.getArea();
        }

        switch (galerkinStateRef.getClusteringStrategy()) {
            case GalerkinClusteringStrategy.ISOTROPIC:
                return receiverElementRef.getArea();
            case GalerkinClusteringStrategy.ORIENTED: {
                const leafOperation = new ProjectedAreaAccumulator();
                ClusterTraversalStrategy.traverseAllLeafElements(
                    leafOperation,
                    receiverElementRef,
                    galerkinStateRef,
                    epsilon,
                );
                return leafOperation.getTotalProjectedArea();
            }
            case GalerkinClusteringStrategy.Z_VISIBILITY: {
                const samplePoint = sourceElementRef.midPoint();
                if (receiverElementRef.getClusterBounds().containsPointWithTolerance(samplePoint, 0.0)) {
                    return receiverElementRef.getArea();
                } else {
                    const boundingBox = ScratchVisibilityStrategy.scratchRenderElements(
                        receiverElementRef,
                        samplePoint,
                        scratchRef!,
                        galerkinStateRef,
                        epsilon,
                    );

                    // Projected area is the number of non-background pixels over
                    // the total number of pixels * area of the virtual screen
                    const projectedArea =
                        (ScratchVisibilityStrategy.scratchNonBackgroundPixels(scratchRef!) *
                            boundingBox.extent(0) *
                            boundingBox.extent(1)) /
                        (scratchRef!.getBuffer().getViewportWidth() * scratchRef!.getBuffer().getViewportHeight());
                    return projectedArea;
                }
            }
            default:
                VsdkLogger.reportMessage(
                    null,
                    VsdkLogger.FATAL_ERROR,
                    "receiverArea",
                    JavaString.format(
                        "Invalid clustering strategy %s",
                        galerkinStateRef.getClusteringStrategy(),
                    ).toString(),
                );
                return receiverElementRef.getArea();
        }
    }

    /// BORROW: `rcvRef`, `linkRef`, `sourceRadianceRef`: valid during the call
    public static isotropicGatherRadiance(
        rcvRef: GalerkinElement,
        areaFactor: number,
        linkRef: Interaction,
        sourceRadianceRef: ColorRgbMutable[],
    ): void {
        /// BORROW: result of `GalerkinElement.getReceivedRadiance`; valid in this function
        const rcvRadRef = rcvRef.getReceivedRadiance() as ColorRgbMutable[];

        if (linkRef.getNumberOfBasisFunctionsOnReceiver() === 1 && linkRef.getNumberOfBasisFunctionsOnSource() === 1) {
            rcvRadRef[0]!.addScaled(rcvRadRef[0]!, areaFactor * linkRef.getK()[0]!, sourceRadianceRef[0]!);
        } else {
            const a = globalThis.Math.min(linkRef.getNumberOfBasisFunctionsOnReceiver(), rcvRef.getBasisSize());
            const b = globalThis.Math.min(
                linkRef.getNumberOfBasisFunctionsOnSource(),
                linkRef.getSourceElement().getBasisSize(),
            );
            for (let alpha = 0; alpha < a; alpha++) {
                for (let beta = 0; beta < b; beta++) {
                    rcvRadRef[alpha]!.addScaled(
                        rcvRadRef[alpha]!,
                        areaFactor * linkRef.getK()[alpha * linkRef.getNumberOfBasisFunctionsOnSource() + beta]!,
                        sourceRadianceRef[beta]!,
                    );
                }
            }
        }
    }

    /// ARENA: `linkRef`: link of the `GalerkinLinkTable` of the state; its row is given back with `Interaction.release`
    /// BORROW: `srcRadRef`: kept in attribute `sourceRadianceRef`
    /// BORROW: `scratchRef`, `galerkinStateRef`: valid during the call
    public static gatherRadiance(
        linkRef: Interaction,
        srcRadRef: ColorRgbMutable[],
        scratchRef: ScratchVisibilityWorkspace | null,
        galerkinStateRef: GalerkinState,
        epsilon: number,
    ): void {
        /// BORROW: result of `Interaction.getSourceElement`; valid in this function
        const sourceElementRef = linkRef.getSourceElement();
        /// BORROW: result of `Interaction.getReceiverElement`; valid in this function
        const receiverElementRef = linkRef.getReceiverElement();
        if (!receiverElementRef.isCluster() || sourceElementRef === receiverElementRef) {
            VsdkLogger.reportMessage(
                null,
                VsdkLogger.FATAL_ERROR,
                "gatherRadiance",
                "Source and receiver are the same or receiver is not a cluster",
            );
        }

        switch (galerkinStateRef.getClusteringStrategy()) {
            case GalerkinClusteringStrategy.ISOTROPIC:
                ClusterTraversalStrategy.isotropicGatherRadiance(receiverElementRef, 1.0, linkRef, srcRadRef);
                break;
            case GalerkinClusteringStrategy.ORIENTED: {
                const leafOperation = new OrientedGatherer(linkRef, srcRadRef);
                ClusterTraversalStrategy.traverseAllLeafElements(
                    leafOperation,
                    receiverElementRef,
                    galerkinStateRef,
                    epsilon,
                );
                break;
            }
            case GalerkinClusteringStrategy.Z_VISIBILITY: {
                const pixelArea = [0.0];
                if (
                    ClusterTraversalStrategy.receiverSamples(linkRef, scratchRef!, galerkinStateRef, pixelArea, epsilon)
                ) {
                    const visible = scratchRef!.getVisibleElements();
                    ClusterTraversalStrategy.gatherRadianceFromSamples(
                        linkRef,
                        srcRadRef,
                        pixelArea[0]!,
                        visible,
                        0,
                        visible.length,
                    );
                } else {
                    const leafOperation = new OrientedGatherer(linkRef, srcRadRef);
                    ClusterTraversalStrategy.traverseAllLeafElements(
                        leafOperation,
                        receiverElementRef,
                        galerkinStateRef,
                        epsilon,
                    );
                }
                break;
            }
            default:
                VsdkLogger.reportMessage(
                    null,
                    VsdkLogger.FATAL_ERROR,
                    "gatherRadiance",
                    JavaString.format(
                        "Invalid clustering strategy %s",
                        galerkinStateRef.getClusteringStrategy(),
                    ).toString(),
                );
        }
    }

    /**
    Z-visibility clustering: when the receiver cluster of the link is seen from
    outside (the midpoint of the source lies outside its bounding box), renders
    its elements seen from that point and counts, in the workspace, how many
    samples each one covers. Returns false, rendering nothing, otherwise.
    @param pixelAreaRef out: [0] is the area of the virtual screen a sample covers
    */
    /// BORROW: `linkRef`, `scratchRef`, `galerkinStateRef`, `pixelAreaRef`: valid during the call
    public static receiverSamples(
        linkRef: Interaction,
        scratchRef: ScratchVisibilityWorkspace,
        galerkinStateRef: GalerkinState,
        pixelAreaRef: number[],
        epsilon: number,
    ): boolean {
        /// BORROW: result of `Interaction.getReceiverElement`; valid in this function
        const receiverElementRef = linkRef.getReceiverElement();
        const samplePoint = linkRef.getSourceElement().midPoint();
        if (receiverElementRef.getClusterBounds().containsPointWithTolerance(samplePoint, 0.0)) {
            return false;
        }

        const boundingBox = ScratchVisibilityStrategy.scratchRenderElements(
            receiverElementRef,
            samplePoint,
            scratchRef,
            galerkinStateRef,
            epsilon,
        );

        // Count how many pixels each element occupies in the scratch frame buffer
        ScratchVisibilityStrategy.scratchPixelsPerElement(scratchRef, galerkinStateRef);

        // Area corresponding to one pixel in the scratch frame buffer (virtual screen)
        pixelAreaRef[0] = ScratchVisibilityStrategy.scratchPixelArea(boundingBox, scratchRef);
        return true;
    }

    /**
    Gathers the radiance to each element of the receiver cluster that occupies at
    least one sample of its rendering, as counted by receiverSamples. The visible
    fraction of an element is estimated from its samples times pixelArea,
    normalized by one quarter of the receiver area. Each element receives one
    sum, so the order of the elements does not change the result: only the
    visible ones are visited, not every leaf of the cluster.
    TypeScript: the elements are numberOfVisibleElements of visibleElements from
    firstVisibleElement on (C++ takes a pointer to the first)
    */
    /// BORROW: `linkRef`, `srcRadRef`, `visibleElementsRef`: valid during the call
    public static gatherRadianceFromSamples(
        linkRef: Interaction,
        srcRadRef: ColorRgbMutable[],
        pixelArea: number,
        visibleElementsRef: readonly ElementSamples[],
        firstVisibleElement: number,
        numberOfVisibleElements: number,
    ): void {
        for (let i = 0; i < numberOfVisibleElements; i++) {
            const visible = visibleElementsRef[firstVisibleElement + i]!;
            const areaFactor = (pixelArea * visible.getSamples()) / (0.25 * linkRef.getReceiverElement().getArea());
            ClusterTraversalStrategy.isotropicGatherRadiance(visible.getElement(), areaFactor, linkRef, srcRadRef);
        }
    }

    /// BORROW: `clusterRef`, `galerkinStateRef`: valid during the call
    public static maxRadiance(
        clusterRef: GalerkinElement,
        galerkinStateRef: GalerkinState,
        epsilon: number,
    ): ColorRgbMutable {
        const leafOperation = new MaximumRadianceAccumulator();
        ClusterTraversalStrategy.traverseAllLeafElements(leafOperation, clusterRef, galerkinStateRef, epsilon);
        return leafOperation.getAccumulatedRadiance();
    }
}
