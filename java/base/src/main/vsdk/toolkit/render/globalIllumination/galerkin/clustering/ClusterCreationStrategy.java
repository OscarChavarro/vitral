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
    private static ArrayList<GalerkinElement> irregularSubElementsOf(GalerkinElement galerkinElement) {
        if ( galerkinElement.getIrregularSubElements() == null ) {
            galerkinElement.setIrregularSubElements(new ArrayList<>());
        }
        return galerkinElement.getIrregularSubElements();
    }

    /**
    Creates a cluster hierarchy for the node and adds it to the sub-cluster list of the
    given parent cluster
    */
    private static void nodeAddClusterChild(int node, GalerkinElement galerkinElement, GalerkinState galerkinState) {
        GalerkinElement cluster = ClusterCreationStrategy.createClusterHierarchy(node, galerkinState);
        irregularSubElementsOf(galerkinElement).add(cluster);
        if ( cluster != null ) {
            cluster.setParent(galerkinElement);
        }
    }

    /**
    Adds the toplevel (surface) element of the face to the list of irregular
    sub-elements of the galerkinElement
    */
    private static void faceAddClusterChild(int face, GalerkinElement galerkinElement) {
        GalerkinElement surfaceElement = galerkinElement.getGalerkinState().topLevelElement(face);
        irregularSubElementsOf(galerkinElement).add(surfaceElement);
        surfaceElement.setParent(galerkinElement);
    }

    /**
Initializes the galerkinElement element. Called bottom-up: first the
lowest level clusters and so up
*/
    private static void clusterInit(GalerkinElement galerkinElement, GalerkinState galerkinState) {
        // Total area of surfaces inside the galerkinElement is sum of the areas of the sub-clusters + pull radiance
        galerkinElement.setArea(0.0);
        galerkinElement.setNumberOfPatches(0);
        galerkinElement.setMinimumArea(Double.MAX_VALUE);
        ColorRgbMath.arrayClear(galerkinElement.getRadiance(), galerkinElement.getBasisSize());
        double[] emittance = {galerkinElement.getEd().getR(), galerkinElement.getEd().getG(), galerkinElement.getEd().getB()};
        for ( int i = 0;
              galerkinElement.getIrregularSubElements() != null && i < galerkinElement.getIrregularSubElements().size();
              i++ ) {
            GalerkinElement subCluster = galerkinElement.getIrregularSubElements().get(i);
            galerkinElement.setArea(galerkinElement.getArea() + (subCluster.getArea()));
            galerkinElement.setNumberOfPatches(galerkinElement.getNumberOfPatches() + (subCluster.getNumberOfPatches()));
            galerkinElement.getRadiance()[0].set(galerkinElement.getRadiance()[0].addScaled(subCluster.getArea(), subCluster.getRadiance()[0]));
            if ( subCluster.getMinimumArea() < galerkinElement.getMinimumArea() ) {
                galerkinElement.setMinimumArea(subCluster.getMinimumArea());
            }
            galerkinElement.setFlags(galerkinElement.getFlags() | ((subCluster.getFlags() & GalerkinElementFlags.IS_LIGHT_SOURCE_MASK)));
            emittance[0] += subCluster.getArea() * subCluster.getEd().getR();
            emittance[1] += subCluster.getArea() * subCluster.getEd().getG();
            emittance[2] += subCluster.getArea() * subCluster.getEd().getB();
        }
        galerkinElement.getRadiance()[0].set(galerkinElement.getRadiance()[0].multiply(1.0 / galerkinElement.getArea()));
        final double emittanceScale = 1.0 / galerkinElement.getArea();
        galerkinElement.setEd(new ColorRgb(emittance[0] * emittanceScale, emittance[1] * emittanceScale, emittance[2] * emittanceScale));

        // Also pull un-shot radiance for the "shooting" methods
        if ( galerkinState.getGalerkinIterationMethod() == GalerkinIterationMethod.SOUTH_WELL ) {
            ColorRgbMath.arrayClear(galerkinElement.getUnShotRadiance(), galerkinElement.getBasisSize());
            for ( int i = 0;
                  galerkinElement.getIrregularSubElements() != null && i < galerkinElement.getIrregularSubElements().size();
                  i++ ) {
                GalerkinElement subCluster = galerkinElement.getIrregularSubElements().get(i);
                galerkinElement.getUnShotRadiance()[0].set(galerkinElement.getUnShotRadiance()[0].addScaled(subCluster.getArea(), subCluster.getUnShotRadiance()[0]));
            }
            galerkinElement.getUnShotRadiance()[0].set(galerkinElement.getUnShotRadiance()[0].multiply(1.0 / galerkinElement.getArea()));
        }

        // Compute equivalent blocker (or blocker complement) size for multi-resolution visibility
        galerkinElement.setBlockerSize(galerkinElement.getClusterBounds().maxExtent());
    }

    /**
    Creates a cluster for the node, recurse for the children nodes, initializes and
    returns the created cluster (null for node -1).
    Note that the node is always an aggregate or a face set.
    */
    public static GalerkinElement createClusterHierarchy(int node, GalerkinState galerkinState) {
        if ( node < 0 ) {
            return null;
        }

        // Parent element
        GalerkinElement newGalerkinElement = GalerkinElement.createCluster(galerkinState, node);
        galerkinState.setClusterElement(node, newGalerkinElement);

        // Recursively creates list of sub-clusters
        final GalerkinGeometryTable geometries = galerkinState.getGeometries();
        if ( geometries.isAggregate(node) ) {
            for ( int i = 0; i < geometries.getNumberOfItems(node); i++ ) {
                nodeAddClusterChild(geometries.getItem(node, i), newGalerkinElement, galerkinState);
            }
        }
        else {
            for ( int i = 0; i < geometries.getNumberOfItems(node); i++ ) {
                faceAddClusterChild(geometries.getItem(node, i), newGalerkinElement);
            }
        }

        ClusterCreationStrategy.clusterInit(newGalerkinElement, galerkinState);

        return newGalerkinElement;
    }

    /**
    Destroys a cluster hierarchy, its clusters and their sub-element lists, not
    its surface elements (Java counterpart of the C++ deletes: destroy())
    */
    public static void destroyClusterHierarchy(GalerkinElement clusterElement) {
        if ( clusterElement == null || !clusterElement.isCluster() ) {
            return;
        }

        ArrayList<GalerkinElement> subElements = clusterElement.getIrregularSubElements();
        for ( int i = 0; subElements != null && i < subElements.size(); i++ ) {
            ClusterCreationStrategy.destroyClusterHierarchy(subElements.get(i));
        }
        clusterElement.setIrregularSubElements(null);
        clusterElement.destroy();
    }
}
