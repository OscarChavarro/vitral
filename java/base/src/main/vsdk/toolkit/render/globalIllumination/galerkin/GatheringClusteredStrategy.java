package vsdk.toolkit.render.globalIllumination.galerkin;

import vsdk.toolkit.common.color.ColorRgb;

import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinBasis;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinElement;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinElementFlags;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinFaceTable;
import vsdk.toolkit.render.globalIllumination.galerkin.configuration.GalerkinIterationMethod;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinState;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinRole;
import vsdk.toolkit.render.globalIllumination.galerkin.linking.LinkingClusteredStrategy;
import vsdk.toolkit.render.globalIllumination.galerkin.refinement.HierarchicalRefinementStrategy;

public final class GatheringClusteredStrategy extends GatheringStrategy {
    /// BORROW: `clusterRef`: valid during the call.
    private static double updatePotential(GalerkinElement clusterRef) {
        if ( (clusterRef.getFlags() & GalerkinElementFlags.IS_CLUSTER_MASK) != 0 ) {
            clusterRef.setPotential(0.0);
            for ( int i = 0; clusterRef.getIrregularSubElements() != null && i < clusterRef.getIrregularSubElements().size(); i++ ) {
                /// BORROW: element of a list; valid in this method.
                GalerkinElement subClusterRef = clusterRef.getIrregularSubElements().get(i);
                clusterRef.setPotential(clusterRef.getPotential() + (subClusterRef.getArea() * GatheringClusteredStrategy.updatePotential(subClusterRef)));
            }
            clusterRef.setPotential(clusterRef.getPotential() / (clusterRef.getArea()));
        }
        return clusterRef.getPotential();
    }

    /// BORROW: `elementRef`: valid during the call.
    private static void updateClusterDirectPotential(GalerkinElement elementRef, double potentialIncrement) {
        if ( elementRef.getRegularSubElements() != null ) {
            for ( int i = 0; i < 4; i++ ) {
                GatheringClusteredStrategy.updateClusterDirectPotential(elementRef.getRegularSubElements()[i], potentialIncrement);
            }
        }
        elementRef.setDirectPotential(elementRef.getDirectPotential() + (potentialIncrement));
        elementRef.setPotential(elementRef.getPotential() + (potentialIncrement));
    }

    public GatheringClusteredStrategy() {
    }

    /// BORROW: `galerkinStateRef`: valid during the call.
    @Override
    public boolean doGatheringIteration(GalerkinState galerkinStateRef, boolean directPotentialsUpdated, double epsilon) {
        if ( directPotentialsUpdated ) {
            /// BORROW: result of `GalerkinState.getFaces`; valid in this method.
            final GalerkinFaceTable facesRef = galerkinStateRef.getFaces();
            for ( int i = 0; i < facesRef.getNumberOfOrderedFaces(); i++ ) {
                final int patch = facesRef.getFaceInOrder(i);
                /// BORROW: result of `GalerkinState.topLevelElement`; valid in this method.
                GalerkinElement topRef = galerkinStateRef.topLevelElement(patch);
                double potentialIncrement = galerkinStateRef.getDirectPotentials().get(patch) - topRef.getDirectPotential();
                GatheringClusteredStrategy.updateClusterDirectPotential(topRef, potentialIncrement);
            }
            GatheringClusteredStrategy.updatePotential(galerkinStateRef.getTopCluster());
        }

        System.out.printf("Galerkin (clustered) iteration %d\n", galerkinStateRef.getIterationNumber());

        // Initial linking stage is replaced by the creation of a self-link between
        // the whole scene and itself
        if ( galerkinStateRef.getIterationNumber() <= 1 ) {
            LinkingClusteredStrategy.createInitialLinks(galerkinStateRef.getTopCluster(), GalerkinRole.RECEIVER, galerkinStateRef);
        }

        double userErrorThreshold = galerkinStateRef.getRelLinkErrorThreshold();

        // Refines and computes light transport over the refined links
        if ( galerkinStateRef.getGalerkinIterationMethod() == GalerkinIterationMethod.PARALLEL_JACOBI ) {
            HierarchicalRefinementStrategy.refineInteractionsInParallel(galerkinStateRef.getTopCluster(), galerkinStateRef, epsilon);
        }
        else {
            HierarchicalRefinementStrategy.refineInteractions(galerkinStateRef.getTopCluster(), galerkinStateRef, epsilon);
        }

        galerkinStateRef.setRelLinkErrorThreshold(userErrorThreshold);

        // Push received radiance down and pull up
        GalerkinBasis.pushPullRadiance(galerkinStateRef.getTopCluster(), galerkinStateRef, epsilon);

        if ( galerkinStateRef.getImportanceDriven() != 0 ) {
            GatheringStrategy.pushPullPotential(galerkinStateRef.getTopCluster(), 0.0, galerkinStateRef.getDirectPotentials());
        }

        // No visualisation with ambient term for gathering radiosity algorithms
        galerkinStateRef.setAmbientRadiance(new ColorRgb(0.0, 0.0, 0.0));

        // The radiance of every face may have changed
        galerkinStateRef.setRadianceChanged(true);

        return false; // Never done
    }
}
