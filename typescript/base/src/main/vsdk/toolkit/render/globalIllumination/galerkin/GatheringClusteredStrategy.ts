import { GalerkinBasis } from "./hierarchicalModel/GalerkinBasis.js";
import { GalerkinElement } from "./hierarchicalModel/GalerkinElement.js";
import { GalerkinIterationMethod } from "./configuration/GalerkinIterationMethod.js";
import { GalerkinRole } from "./hierarchicalModel/GalerkinRole.js";
import { GalerkinState } from "./hierarchicalModel/GalerkinState.js";
import { GalerkinElementFlags } from "./hierarchicalModel/GalerkinElementFlags.js";
import { System } from "../../../../../java/lang/System.js";
import { GatheringStrategy } from "./GatheringStrategy.js";
import { HierarchicalRefinementStrategy } from "./refinement/HierarchicalRefinementStrategy.js";
import { LinkingClusteredStrategy } from "./linking/LinkingClusteredStrategy.js";

export class GatheringClusteredStrategy extends GatheringStrategy {
    /// BORROW: `clusterRef`: valid during the call
    private static updatePotential(clusterRef: GalerkinElement): number {
        if ((clusterRef.getFlags() & GalerkinElementFlags.IS_CLUSTER_MASK) !== 0) {
            clusterRef.setPotential(0.0);
            for (
                let i = 0;
                clusterRef.getIrregularSubElements() !== null && i < clusterRef.getIrregularSubElements()!.length;
                i++
            ) {
                if (!(clusterRef.getIrregularSubElements()![i] instanceof GalerkinElement)) {
                    continue;
                }
                /// BORROW: element of `clusterRef.getIrregularSubElements()`; valid in this function
                const subClusterRef = clusterRef.getIrregularSubElements()![i] as GalerkinElement;
                clusterRef.setPotential(
                    clusterRef.getPotential() +
                        subClusterRef.getArea() * GatheringClusteredStrategy.updatePotential(subClusterRef),
                );
            }
            clusterRef.setPotential(clusterRef.getPotential() / clusterRef.getArea());
        }
        return clusterRef.getPotential();
    }

    /// BORROW: `elementRef`: valid during the call
    private static updateClusterDirectPotential(elementRef: GalerkinElement, potentialIncrement: number): void {
        if (elementRef.getRegularSubElements() !== null) {
            for (let i = 0; i < 4; i++) {
                if (elementRef.getRegularSubElements()![i] instanceof GalerkinElement) {
                    GatheringClusteredStrategy.updateClusterDirectPotential(
                        elementRef.getRegularSubElements()![i] as GalerkinElement,
                        potentialIncrement,
                    );
                }
            }
        }
        elementRef.setDirectPotential(elementRef.getDirectPotential() + potentialIncrement);
        elementRef.setPotential(elementRef.getPotential() + potentialIncrement);
    }

    public constructor() {
        super();
    }

    /// BORROW: `galerkinStateRef`: valid during the call
    public override doGatheringIteration(
        galerkinStateRef: GalerkinState,
        directPotentialsUpdated: boolean,
        epsilon: number,
    ): boolean {
        if (directPotentialsUpdated) {
            /// BORROW: result of `GalerkinState.getFaces`; valid in this function
            const facesRef = galerkinStateRef.getFaces()!;
            for (let i = 0; i < facesRef.getNumberOfOrderedFaces(); i++) {
                const patch = facesRef.getFaceInOrder(i);
                /// BORROW: result of `GalerkinState.topLevelElement`; valid in this function
                const topRef = galerkinStateRef.topLevelElement(patch);
                const potentialIncrement =
                    galerkinStateRef.getDirectPotentials()!.get(patch) - topRef.getDirectPotential();
                GatheringClusteredStrategy.updateClusterDirectPotential(topRef, potentialIncrement);
            }
            GatheringClusteredStrategy.updatePotential(galerkinStateRef.getTopCluster() as GalerkinElement);
        }

        System.out.print(`Galerkin (clustered) iteration ${galerkinStateRef.getIterationNumber()}\n`);

        if (galerkinStateRef.getIterationNumber() <= 1) {
            LinkingClusteredStrategy.createInitialLinks(
                galerkinStateRef.getTopCluster() as GalerkinElement,
                GalerkinRole.RECEIVER,
                galerkinStateRef,
            );
        }

        const userErrorThreshold = galerkinStateRef.getRelLinkErrorThreshold();
        if (galerkinStateRef.getGalerkinIterationMethod() === GalerkinIterationMethod.PARALLEL_JACOBI) {
            HierarchicalRefinementStrategy.refineInteractionsInParallel(
                galerkinStateRef.getTopCluster() as GalerkinElement,
                galerkinStateRef,
                epsilon,
            );
        } else {
            HierarchicalRefinementStrategy.refineInteractions(
                galerkinStateRef.getTopCluster() as GalerkinElement,
                galerkinStateRef,
                epsilon,
            );
        }
        galerkinStateRef.setRelLinkErrorThreshold(userErrorThreshold);

        GalerkinBasis.pushPullRadiance(galerkinStateRef.getTopCluster(), galerkinStateRef, epsilon);

        if (galerkinStateRef.getImportanceDriven() !== 0) {
            GatheringStrategy.pushPullPotential(
                galerkinStateRef.getTopCluster(),
                0.0,
                galerkinStateRef.getDirectPotentials()!,
            );
        }

        // No visualisation with ambient term for gathering radiosity algorithms
        galerkinStateRef.getAmbientRadiance().clear();

        // The radiance of every face may have changed
        galerkinStateRef.setRadianceChanged(true);

        return false; // Never done
    }
}
