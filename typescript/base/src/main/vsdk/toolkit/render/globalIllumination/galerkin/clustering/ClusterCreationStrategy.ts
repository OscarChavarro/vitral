import { ColorRgbMath } from "../hierarchicalModel/ColorRgbMath.js";
import type { ColorRgbMutable } from "../../../../common/color/ColorRgbMutable.js";
import { GalerkinElement } from "../hierarchicalModel/GalerkinElement.js";
import { GalerkinElementFlags } from "../hierarchicalModel/GalerkinElementFlags.js";
import { GalerkinIterationMethod } from "../configuration/GalerkinIterationMethod.js";
import type { GalerkinState } from "../hierarchicalModel/GalerkinState.js";
import { RefinementWorkers } from "../refinement/RefinementWorkers.js";
import { Double } from "../../../../../../java/lang/Double.js";

/**
Creates the cluster elements of a solve, one per node of the cluster
hierarchy of the GalerkinGeometryTable of the state, and binds each one to
its node in the state. The irregular sub-element lists of the clusters are
owned by the clusters: destroyClusterHierarchy deletes them with the clusters.
*/
export class ClusterCreationStrategy {
    /** The irregular sub-element list of the cluster, created when it has none yet */
    private static irregularSubElementsOf(galerkinElement: GalerkinElement): GalerkinElement[] {
        if (galerkinElement.getIrregularSubElements() === null) {
            galerkinElement.setIrregularSubElements([]);
        }
        return galerkinElement.getIrregularSubElements()!;
    }

    /**
    Creates a cluster hierarchy for the node and adds it to the sub-cluster list of the
    given parent cluster
    */
    private static nodeAddClusterChild(
        node: number,
        galerkinElement: GalerkinElement,
        galerkinState: GalerkinState,
    ): void {
        const cluster = ClusterCreationStrategy.createClusterHierarchy(node, galerkinState);
        if (cluster !== null) {
            // C++ adds a null cluster too; a node of the cluster hierarchy is never -1
            ClusterCreationStrategy.irregularSubElementsOf(galerkinElement).push(cluster);
            cluster.setParent(galerkinElement);
        }
    }

    /**
    Adds the toplevel (surface) element of the face to the list of irregular
    sub-elements of the galerkinElement
    */
    private static faceAddClusterChild(face: number, galerkinElement: GalerkinElement): void {
        const surfaceElement = galerkinElement.getGalerkinState().topLevelElement(face);
        ClusterCreationStrategy.irregularSubElementsOf(galerkinElement).push(surfaceElement);
        surfaceElement.setParent(galerkinElement);
    }

    /**
    Initializes the galerkinElement element. Called bottom-up: first the
    lowest level clusters and so up
    */
    private static clusterInit(galerkinElement: GalerkinElement, galerkinState: GalerkinState): void {
        galerkinElement.setArea(0.0);
        galerkinElement.setNumberOfPatches(0);
        galerkinElement.setMinimumArea(Double.MAX_VALUE);
        ColorRgbMath.arrayClear(galerkinElement.getRadiance() as ColorRgbMutable[], galerkinElement.getBasisSize());

        for (
            let i = 0;
            galerkinElement.getIrregularSubElements() !== null && i < galerkinElement.getIrregularSubElements()!.length;
            i++
        ) {
            const subCluster = galerkinElement.getIrregularSubElements()![i]!;
            galerkinElement.setArea(galerkinElement.getArea() + subCluster.getArea());
            galerkinElement.setNumberOfPatches(galerkinElement.getNumberOfPatches() + subCluster.getNumberOfPatches());
            (galerkinElement.getRadiance() as ColorRgbMutable[])[0]!.addScaled(
                (galerkinElement.getRadiance() as ColorRgbMutable[])[0]!,
                subCluster.getArea(),
                (subCluster.getRadiance() as ColorRgbMutable[])[0]!,
            );
            if (subCluster.getMinimumArea() < galerkinElement.getMinimumArea()) {
                galerkinElement.setMinimumArea(subCluster.getMinimumArea());
            }
            galerkinElement.setFlags(
                galerkinElement.getFlags() | (subCluster.getFlags() & GalerkinElementFlags.IS_LIGHT_SOURCE_MASK),
            );
            galerkinElement.getEd().addScaled(galerkinElement.getEd(), subCluster.getArea(), subCluster.getEd());
        }

        (galerkinElement.getRadiance() as ColorRgbMutable[])[0]!.scale(1.0 / galerkinElement.getArea());
        const emittanceScale = 1.0 / galerkinElement.getArea();
        galerkinElement.getEd().scale(emittanceScale);

        if (galerkinState.getGalerkinIterationMethod() === GalerkinIterationMethod.SOUTH_WELL) {
            ColorRgbMath.arrayClear(
                galerkinElement.getUnShotRadiance() as ColorRgbMutable[],
                galerkinElement.getBasisSize(),
            );
            for (
                let i = 0;
                galerkinElement.getIrregularSubElements() !== null &&
                i < galerkinElement.getIrregularSubElements()!.length;
                i++
            ) {
                const subCluster = galerkinElement.getIrregularSubElements()![i]!;
                (galerkinElement.getUnShotRadiance() as ColorRgbMutable[])[0]!.addScaled(
                    (galerkinElement.getUnShotRadiance() as ColorRgbMutable[])[0]!,
                    subCluster.getArea(),
                    (subCluster.getUnShotRadiance() as ColorRgbMutable[])[0]!,
                );
            }
            (galerkinElement.getUnShotRadiance() as ColorRgbMutable[])[0]!.scale(1.0 / galerkinElement.getArea());
        }

        galerkinElement.setBlockerSize(galerkinElement.getClusterBounds().maxExtent());
    }

    /**
    Creates a cluster for the node, recurse for the children nodes, initializes and
    returns the created cluster (null for node -1).
    Note that the node is always an aggregate or a face set.
    */
    public static createClusterHierarchy(node: number, galerkinState: GalerkinState): GalerkinElement | null {
        if (node < 0) {
            return null;
        }

        RefinementWorkers.prepareAllocator(galerkinState); // TypeScript, see GalerkinSolver.createTopLevelElement
        // Parent element
        const newGalerkinElement = GalerkinElement.createCluster(galerkinState, node);
        galerkinState.setClusterElement(node, newGalerkinElement);

        // Recursively creates list of sub-clusters
        const geometries = galerkinState.getGeometries()!;
        if (geometries.isAggregate(node)) {
            for (let i = 0; i < geometries.getNumberOfItems(node); i++) {
                ClusterCreationStrategy.nodeAddClusterChild(
                    geometries.getItem(node, i),
                    newGalerkinElement,
                    galerkinState,
                );
            }
        } else {
            for (let i = 0; i < geometries.getNumberOfItems(node); i++) {
                ClusterCreationStrategy.faceAddClusterChild(geometries.getItem(node, i), newGalerkinElement);
            }
        }

        ClusterCreationStrategy.clusterInit(newGalerkinElement, galerkinState);

        return newGalerkinElement;
    }

    /** Deletes a cluster hierarchy, its clusters and their sub-element lists, not its surface elements */
    public static destroyClusterHierarchy(clusterElement: GalerkinElement | null): void {
        if (clusterElement === null || !clusterElement.isCluster()) {
            return;
        }

        const subElements = clusterElement.getIrregularSubElements();
        for (let i = 0; subElements !== null && i < subElements.length; i++) {
            ClusterCreationStrategy.destroyClusterHierarchy(subElements[i]!);
        }
        clusterElement.setIrregularSubElements(null);
        clusterElement.destroy();
    }
}
