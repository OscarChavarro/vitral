package vsdk.toolkit.render.globalIllumination.galerkin.clustering;

import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.ColorRgbMath;
import java.util.ArrayList;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinElement;
import vsdk.toolkit.render.globalIllumination.galerkin.configuration.GalerkinIterationMethod;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinState;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinElementFlags;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinGeometryTable;

/**
Creates the cluster elements of a solve, one per node of the cluster
hierarchy of the GalerkinGeometryTable of the state, and binds each one to
its node in the state. The irregular sub-element lists of the clusters are
owned by the clusters: destroyClusterHierarchy releases them with the clusters.
*/
public class ClusterCreationStrategy {
    /**
    The irregular sub-element list of the cluster, created when it has none yet
    */
    /// BORROW: `galerkinElementRef`: valid during the call.
    /// BORROW (return): result of `GalerkinElement.getIrregularSubElements`.
    private static ArrayList<GalerkinElement> irregularSubElementsOf(GalerkinElement galerkinElementRef) {
        if ( galerkinElementRef.getIrregularSubElements() == null ) {
            galerkinElementRef.setIrregularSubElements(new ArrayList<>());
        }
        return galerkinElementRef.getIrregularSubElements();
    }

    /**
    Creates a cluster hierarchy for the node and adds it to the sub-cluster list of the
    given parent cluster
    */
    /// ARENA: `galerkinElementRef`: element of the `GalerkinElementTable` of the state; released
    /// with its tree by the solver.
    /// BORROW: `galerkinStateRef`: kept in attribute `galerkinStateRef` (see its owner).
    private static void nodeAddClusterChild(int node, GalerkinElement galerkinElementRef, GalerkinState galerkinStateRef) {
        /// ARENA: cluster of the tree of the top cluster; released by
        /// `ClusterCreationStrategy.destroyClusterHierarchy`.
        GalerkinElement clusterRef = ClusterCreationStrategy.createClusterHierarchy(node, galerkinStateRef);
        irregularSubElementsOf(galerkinElementRef).add(clusterRef);
        if ( clusterRef != null ) {
            clusterRef.setParent(galerkinElementRef);
        }
    }

    /**
    Adds the toplevel (surface) element of the face to the list of irregular
    sub-elements of the galerkinElement
    */
    /// ARENA: `galerkinElementRef`: element of the `GalerkinElementTable` of the state; released
    /// with its tree by the solver.
    private static void faceAddClusterChild(int face, GalerkinElement galerkinElementRef) {
        /// BORROW: result of `GalerkinState.topLevelElement`; valid in this method.
        GalerkinElement surfaceElementRef = galerkinElementRef.getGalerkinState().topLevelElement(face);
        irregularSubElementsOf(galerkinElementRef).add(surfaceElementRef);
        surfaceElementRef.setParent(galerkinElementRef);
    }

    /**
Initializes the galerkinElement element. Called bottom-up: first the
lowest level clusters and so up
*/
    /// BORROW: `galerkinElementRef`, `galerkinStateRef`: valid during the call.
    private static void clusterInit(GalerkinElement galerkinElementRef, GalerkinState galerkinStateRef) {
        // Total area of surfaces inside the galerkinElement is sum of the areas of the sub-clusters + pull radiance
        galerkinElementRef.setArea(0.0);
        galerkinElementRef.setNumberOfPatches(0);
        galerkinElementRef.setMinimumArea(Double.MAX_VALUE);
        ColorRgbMath.arrayClear(galerkinElementRef.getRadiance(), galerkinElementRef.getBasisSize());
        double[] emittance = {galerkinElementRef.getEd().getR(), galerkinElementRef.getEd().getG(), galerkinElementRef.getEd().getB()};
        for ( int i = 0;
              galerkinElementRef.getIrregularSubElements() != null && i < galerkinElementRef.getIrregularSubElements().size();
              i++ ) {
            /// BORROW: element of a list; valid in this method.
            GalerkinElement subClusterRef = galerkinElementRef.getIrregularSubElements().get(i);
            galerkinElementRef.setArea(galerkinElementRef.getArea() + (subClusterRef.getArea()));
            galerkinElementRef.setNumberOfPatches(galerkinElementRef.getNumberOfPatches() + (subClusterRef.getNumberOfPatches()));
            galerkinElementRef.getRadiance()[0].set(galerkinElementRef.getRadiance()[0].addScaled(subClusterRef.getArea(), subClusterRef.getRadiance()[0]));
            if ( subClusterRef.getMinimumArea() < galerkinElementRef.getMinimumArea() ) {
                galerkinElementRef.setMinimumArea(subClusterRef.getMinimumArea());
            }
            galerkinElementRef.setFlags(galerkinElementRef.getFlags() | ((subClusterRef.getFlags() & GalerkinElementFlags.IS_LIGHT_SOURCE_MASK)));
            emittance[0] += subClusterRef.getArea() * subClusterRef.getEd().getR();
            emittance[1] += subClusterRef.getArea() * subClusterRef.getEd().getG();
            emittance[2] += subClusterRef.getArea() * subClusterRef.getEd().getB();
        }
        galerkinElementRef.getRadiance()[0].set(galerkinElementRef.getRadiance()[0].multiply(1.0 / galerkinElementRef.getArea()));
        final double emittanceScale = 1.0 / galerkinElementRef.getArea();
        galerkinElementRef.setEd(new ColorRgb(emittance[0] * emittanceScale, emittance[1] * emittanceScale, emittance[2] * emittanceScale));

        // Also pull un-shot radiance for the "shooting" methods
        if ( galerkinStateRef.getGalerkinIterationMethod() == GalerkinIterationMethod.SOUTH_WELL ) {
            ColorRgbMath.arrayClear(galerkinElementRef.getUnShotRadiance(), galerkinElementRef.getBasisSize());
            for ( int i = 0;
                  galerkinElementRef.getIrregularSubElements() != null && i < galerkinElementRef.getIrregularSubElements().size();
                  i++ ) {
                /// BORROW: element of a list; valid in this method.
                GalerkinElement subClusterRef = galerkinElementRef.getIrregularSubElements().get(i);
                galerkinElementRef.getUnShotRadiance()[0].set(galerkinElementRef.getUnShotRadiance()[0].addScaled(subClusterRef.getArea(), subClusterRef.getUnShotRadiance()[0]));
            }
            galerkinElementRef.getUnShotRadiance()[0].set(galerkinElementRef.getUnShotRadiance()[0].multiply(1.0 / galerkinElementRef.getArea()));
        }

        // Compute equivalent blocker (or blocker complement) size for multi-resolution visibility
        galerkinElementRef.setBlockerSize(galerkinElementRef.getClusterBounds().maxExtent());
    }

    /**
    Creates a cluster for the node, recurse for the children nodes, initializes and
    returns the created cluster (null for node -1).
    Note that the node is always an aggregate or a face set.
    */
    /// BORROW: `galerkinStateRef`: kept in attribute `galerkinStateRef` (see its owner).
    /// ARENA (return): root of the new cluster tree, or null; released by
    /// `ClusterCreationStrategy.destroyClusterHierarchy`.
    public static GalerkinElement createClusterHierarchy(int node, GalerkinState galerkinStateRef) {
        if ( node < 0 ) {
            return null;
        }

        // Parent element
        /// OWN: handed to list `clusterElements`, handed to `parentRef`, returned to the caller.
        GalerkinElement newGalerkinElement = GalerkinElement.createCluster(galerkinStateRef, node);
        galerkinStateRef.setClusterElement(node, newGalerkinElement);

        // Recursively creates list of sub-clusters
        /// BORROW: result of `GalerkinState.getGeometries`; valid in this method.
        final GalerkinGeometryTable geometriesRef = galerkinStateRef.getGeometries();
        if ( geometriesRef.isAggregate(node) ) {
            for ( int i = 0; i < geometriesRef.getNumberOfItems(node); i++ ) {
                nodeAddClusterChild(geometriesRef.getItem(node, i), newGalerkinElement, galerkinStateRef);
            }
        }
        else {
            for ( int i = 0; i < geometriesRef.getNumberOfItems(node); i++ ) {
                faceAddClusterChild(geometriesRef.getItem(node, i), newGalerkinElement);
            }
        }

        ClusterCreationStrategy.clusterInit(newGalerkinElement, galerkinStateRef);

        return newGalerkinElement;
    }

    /**
    Destroys a cluster hierarchy, its clusters and their sub-element lists, not
    its surface elements (Java counterpart of the C++ deletes: destroy())
    */
    /// OWN: `clusterElement`: the cluster and its sub-clusters are released by the callee; its
    /// surface elements are not.
    public static void destroyClusterHierarchy(GalerkinElement clusterElement) {
        if ( clusterElement == null || !clusterElement.isCluster() ) {
            return;
        }

        /// BORROW: result of `GalerkinElement.getIrregularSubElements`; valid in this method.
        ArrayList<GalerkinElement> subElementsRef = clusterElement.getIrregularSubElements();
        for ( int i = 0; subElementsRef != null && i < subElementsRef.size(); i++ ) {
            /// ARENA: cluster of this tree, released below, or surface element of the state; may be
            /// null.
            GalerkinElement subElementRef = subElementsRef.get(i);
            if ( subElementRef != null && !subElementRef.isCluster() ) {
                // The surface element outlives its cluster
                subElementRef.setParent(null);
            }
            else {
                ClusterCreationStrategy.destroyClusterHierarchy(subElementRef);
            }
        }
        clusterElement.setIrregularSubElements(null);
        clusterElement.destroy();
    }
}
