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
    /// BORROW: `galerkinElementRef`: valid during the call
    /// BORROW (return): result of `GalerkinElement.getIrregularSubElements`
    private static irregularSubElementsOf(galerkinElementRef: GalerkinElement): GalerkinElement[] {
        if (galerkinElementRef.getIrregularSubElements() === null) {
            galerkinElementRef.setIrregularSubElements([]);
        }
        return galerkinElementRef.getIrregularSubElements()!;
    }

    /**
    Creates a cluster hierarchy for the node and adds it to the sub-cluster list of the
    given parent cluster
    */
    /// ARENA: `galerkinElementRef`: element of the `GalerkinElementTable` of the state; released with its tree by the
    /// solver
    /// BORROW: `galerkinStateRef`: kept in attribute `galerkinStateRef`
    private static nodeAddClusterChild(
        node: number,
        galerkinElementRef: GalerkinElement,
        galerkinStateRef: GalerkinState,
    ): void {
        /// ARENA: cluster of the tree of the top cluster; held until `ClusterCreationStrategy.destroyClusterHierarchy`
        const clusterRef = ClusterCreationStrategy.createClusterHierarchy(node, galerkinStateRef);
        if (clusterRef !== null) {
            // C++ adds a null cluster too; a node of the cluster hierarchy is never -1
            ClusterCreationStrategy.irregularSubElementsOf(galerkinElementRef).push(clusterRef);
            clusterRef.setParent(galerkinElementRef);
        }
    }

    /**
    Adds the toplevel (surface) element of the face to the list of irregular
    sub-elements of the galerkinElement
    */
    /// ARENA: `galerkinElementRef`: element of the `GalerkinElementTable` of the state; released with its tree by the
    /// solver
    private static faceAddClusterChild(face: number, galerkinElementRef: GalerkinElement): void {
        /// BORROW: result of `GalerkinState.topLevelElement`; valid in this function
        const surfaceElementRef = galerkinElementRef.getGalerkinState().topLevelElement(face);
        ClusterCreationStrategy.irregularSubElementsOf(galerkinElementRef).push(surfaceElementRef);
        surfaceElementRef.setParent(galerkinElementRef);
    }

    /**
    Initializes the galerkinElement element. Called bottom-up: first the
    lowest level clusters and so up
    */
    /// BORROW: `galerkinElementRef`, `galerkinStateRef`: valid during the call
    private static clusterInit(galerkinElementRef: GalerkinElement, galerkinStateRef: GalerkinState): void {
        galerkinElementRef.setArea(0.0);
        galerkinElementRef.setNumberOfPatches(0);
        galerkinElementRef.setMinimumArea(Double.MAX_VALUE);
        ColorRgbMath.arrayClear(
            galerkinElementRef.getRadiance() as ColorRgbMutable[],
            galerkinElementRef.getBasisSize(),
        );

        for (
            let i = 0;
            galerkinElementRef.getIrregularSubElements() !== null &&
            i < galerkinElementRef.getIrregularSubElements()!.length;
            i++
        ) {
            /// BORROW: element of `galerkinElementRef.getIrregularSubElements()`; valid in this function
            const subClusterRef = galerkinElementRef.getIrregularSubElements()![i]!;
            galerkinElementRef.setArea(galerkinElementRef.getArea() + subClusterRef.getArea());
            galerkinElementRef.setNumberOfPatches(
                galerkinElementRef.getNumberOfPatches() + subClusterRef.getNumberOfPatches(),
            );
            (galerkinElementRef.getRadiance() as ColorRgbMutable[])[0]!.addScaled(
                (galerkinElementRef.getRadiance() as ColorRgbMutable[])[0]!,
                subClusterRef.getArea(),
                (subClusterRef.getRadiance() as ColorRgbMutable[])[0]!,
            );
            if (subClusterRef.getMinimumArea() < galerkinElementRef.getMinimumArea()) {
                galerkinElementRef.setMinimumArea(subClusterRef.getMinimumArea());
            }
            galerkinElementRef.setFlags(
                galerkinElementRef.getFlags() | (subClusterRef.getFlags() & GalerkinElementFlags.IS_LIGHT_SOURCE_MASK),
            );
            galerkinElementRef
                .getEd()
                .addScaled(galerkinElementRef.getEd(), subClusterRef.getArea(), subClusterRef.getEd());
        }

        (galerkinElementRef.getRadiance() as ColorRgbMutable[])[0]!.scale(1.0 / galerkinElementRef.getArea());
        const emittanceScale = 1.0 / galerkinElementRef.getArea();
        galerkinElementRef.getEd().scale(emittanceScale);

        if (galerkinStateRef.getGalerkinIterationMethod() === GalerkinIterationMethod.SOUTH_WELL) {
            ColorRgbMath.arrayClear(
                galerkinElementRef.getUnShotRadiance() as ColorRgbMutable[],
                galerkinElementRef.getBasisSize(),
            );
            for (
                let i = 0;
                galerkinElementRef.getIrregularSubElements() !== null &&
                i < galerkinElementRef.getIrregularSubElements()!.length;
                i++
            ) {
                /// BORROW: element of `galerkinElementRef.getIrregularSubElements()`; valid in this function
                const subClusterRef = galerkinElementRef.getIrregularSubElements()![i]!;
                (galerkinElementRef.getUnShotRadiance() as ColorRgbMutable[])[0]!.addScaled(
                    (galerkinElementRef.getUnShotRadiance() as ColorRgbMutable[])[0]!,
                    subClusterRef.getArea(),
                    (subClusterRef.getUnShotRadiance() as ColorRgbMutable[])[0]!,
                );
            }
            (galerkinElementRef.getUnShotRadiance() as ColorRgbMutable[])[0]!.scale(1.0 / galerkinElementRef.getArea());
        }

        galerkinElementRef.setBlockerSize(galerkinElementRef.getClusterBounds().maxExtent());
    }

    /**
    Creates a cluster for the node, recurse for the children nodes, initializes and
    returns the created cluster (null for node -1).
    Note that the node is always an aggregate or a face set.
    */
    /// BORROW: `galerkinStateRef`: kept in attribute `galerkinStateRef`
    /// ARENA (return): root of the new cluster tree, or null; held until
    /// `ClusterCreationStrategy.destroyClusterHierarchy`
    public static createClusterHierarchy(node: number, galerkinStateRef: GalerkinState): GalerkinElement | null {
        if (node < 0) {
            return null;
        }

        RefinementWorkers.prepareAllocator(galerkinStateRef); // TypeScript, see GalerkinSolver.createTopLevelElement
        // Parent element
        /// OWN: returned to the caller
        const newGalerkinElement = GalerkinElement.createCluster(galerkinStateRef, node);
        galerkinStateRef.setClusterElement(node, newGalerkinElement);

        // Recursively creates list of sub-clusters
        /// BORROW: result of `GalerkinState.getGeometries`; valid in this function
        const geometriesRef = galerkinStateRef.getGeometries()!;
        if (geometriesRef.isAggregate(node)) {
            for (let i = 0; i < geometriesRef.getNumberOfItems(node); i++) {
                ClusterCreationStrategy.nodeAddClusterChild(
                    geometriesRef.getItem(node, i),
                    newGalerkinElement,
                    galerkinStateRef,
                );
            }
        } else {
            for (let i = 0; i < geometriesRef.getNumberOfItems(node); i++) {
                ClusterCreationStrategy.faceAddClusterChild(geometriesRef.getItem(node, i), newGalerkinElement);
            }
        }

        ClusterCreationStrategy.clusterInit(newGalerkinElement, galerkinStateRef);

        return newGalerkinElement;
    }

    /** Deletes a cluster hierarchy, its clusters and their sub-element lists, not its surface elements */
    /// OWN: `clusterElement`: the cluster and its sub-clusters are released by the callee; its surface elements are not
    public static destroyClusterHierarchy(clusterElement: GalerkinElement | null): void {
        if (clusterElement === null || !clusterElement.isCluster()) {
            return;
        }

        /// BORROW: result of `GalerkinElement.getIrregularSubElements`; valid in this function
        const subElementsRef = clusterElement.getIrregularSubElements();
        for (let i = 0; subElementsRef !== null && i < subElementsRef.length; i++) {
            ClusterCreationStrategy.destroyClusterHierarchy(subElementsRef[i]!);
        }
        clusterElement.setIrregularSubElements(null);
        clusterElement.destroy();
    }
}
