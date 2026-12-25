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
    private static updatePotential(cluster: GalerkinElement): number {
        if ((cluster.getFlags() & GalerkinElementFlags.IS_CLUSTER_MASK) !== 0) {
            cluster.setPotential(0.0);
            for (
                let i = 0;
                cluster.getIrregularSubElements() !== null && i < cluster.getIrregularSubElements()!.length;
                i++
            ) {
                if (!(cluster.getIrregularSubElements()![i] instanceof GalerkinElement)) {
                    continue;
                }
                const subCluster = cluster.getIrregularSubElements()![i] as GalerkinElement;
                cluster.setPotential(
                    cluster.getPotential() +
                        subCluster.getArea() * GatheringClusteredStrategy.updatePotential(subCluster),
                );
            }
            cluster.setPotential(cluster.getPotential() / cluster.getArea());
        }
        return cluster.getPotential();
    }

    private static updateClusterDirectPotential(element: GalerkinElement, potentialIncrement: number): void {
        if (element.getRegularSubElements() !== null) {
            for (let i = 0; i < 4; i++) {
                if (element.getRegularSubElements()![i] instanceof GalerkinElement) {
                    GatheringClusteredStrategy.updateClusterDirectPotential(
                        element.getRegularSubElements()![i] as GalerkinElement,
                        potentialIncrement,
                    );
                }
            }
        }
        element.setDirectPotential(element.getDirectPotential() + potentialIncrement);
        element.setPotential(element.getPotential() + potentialIncrement);
    }

    public constructor() {
        super();
    }

    public override doGatheringIteration(
        galerkinState: GalerkinState,
        directPotentialsUpdated: boolean,
        epsilon: number,
    ): boolean {
        if (directPotentialsUpdated) {
            const faces = galerkinState.getFaces()!;
            for (let i = 0; i < faces.getNumberOfOrderedFaces(); i++) {
                const patch = faces.getFaceInOrder(i);
                const top = galerkinState.topLevelElement(patch);
                const potentialIncrement = galerkinState.getDirectPotentials()!.get(patch) - top.getDirectPotential();
                GatheringClusteredStrategy.updateClusterDirectPotential(top, potentialIncrement);
            }
            GatheringClusteredStrategy.updatePotential(galerkinState.getTopCluster() as GalerkinElement);
        }

        System.out.print(`Galerkin (clustered) iteration ${galerkinState.getIterationNumber()}\n`);

        if (galerkinState.getIterationNumber() <= 1) {
            LinkingClusteredStrategy.createInitialLinks(
                galerkinState.getTopCluster() as GalerkinElement,
                GalerkinRole.RECEIVER,
                galerkinState,
            );
        }

        const userErrorThreshold = galerkinState.getRelLinkErrorThreshold();
        if (galerkinState.getGalerkinIterationMethod() === GalerkinIterationMethod.PARALLEL_JACOBI) {
            HierarchicalRefinementStrategy.refineInteractionsInParallel(
                galerkinState.getTopCluster() as GalerkinElement,
                galerkinState,
                epsilon,
            );
        } else {
            HierarchicalRefinementStrategy.refineInteractions(
                galerkinState.getTopCluster() as GalerkinElement,
                galerkinState,
                epsilon,
            );
        }
        galerkinState.setRelLinkErrorThreshold(userErrorThreshold);

        GalerkinBasis.pushPullRadiance(galerkinState.getTopCluster(), galerkinState, epsilon);

        if (galerkinState.getImportanceDriven() !== 0) {
            GatheringStrategy.pushPullPotential(
                galerkinState.getTopCluster(),
                0.0,
                galerkinState.getDirectPotentials()!,
            );
        }

        // No visualisation with ambient term for gathering radiosity algorithms
        galerkinState.getAmbientRadiance().clear();

        // The radiance of every face may have changed
        galerkinState.setRadianceChanged(true);

        return false; // Never done
    }
}
