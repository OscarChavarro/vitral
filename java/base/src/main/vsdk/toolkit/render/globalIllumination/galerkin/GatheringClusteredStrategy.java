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
    private static double updatePotential(GalerkinElement cluster) {
        if ( (cluster.getFlags() & GalerkinElementFlags.IS_CLUSTER_MASK) != 0 ) {
            cluster.setPotential(0.0);
            for ( int i = 0; cluster.getIrregularSubElements() != null && i < cluster.getIrregularSubElements().size(); i++ ) {
                GalerkinElement subCluster = cluster.getIrregularSubElements().get(i);
                cluster.setPotential(cluster.getPotential() + (subCluster.getArea() * GatheringClusteredStrategy.updatePotential(subCluster)));
            }
            cluster.setPotential(cluster.getPotential() / (cluster.getArea()));
        }
        return cluster.getPotential();
    }

    private static void updateClusterDirectPotential(GalerkinElement element, double potentialIncrement) {
        if ( element.getRegularSubElements() != null ) {
            for ( int i = 0; i < 4; i++ ) {
                GatheringClusteredStrategy.updateClusterDirectPotential(element.getRegularSubElements()[i], potentialIncrement);
            }
        }
        element.setDirectPotential(element.getDirectPotential() + (potentialIncrement));
        element.setPotential(element.getPotential() + (potentialIncrement));
    }

    public GatheringClusteredStrategy() {
    }

    @Override
    public boolean doGatheringIteration(GalerkinState galerkinState, boolean directPotentialsUpdated, double epsilon) {
        if ( directPotentialsUpdated ) {
            final GalerkinFaceTable faces = galerkinState.getFaces();
            for ( int i = 0; i < faces.getNumberOfOrderedFaces(); i++ ) {
                final int patch = faces.getFaceInOrder(i);
                GalerkinElement top = galerkinState.topLevelElement(patch);
                double potentialIncrement = galerkinState.getDirectPotentials().get(patch) - top.getDirectPotential();
                GatheringClusteredStrategy.updateClusterDirectPotential(top, potentialIncrement);
            }
            GatheringClusteredStrategy.updatePotential(galerkinState.topCluster);
        }

        System.out.printf("Galerkin (clustered) iteration %d\n", galerkinState.iterationNumber);

        // Initial linking stage is replaced by the creation of a self-link between
        // the whole scene and itself
        if ( galerkinState.iterationNumber <= 1 ) {
            LinkingClusteredStrategy.createInitialLinks(galerkinState.topCluster, GalerkinRole.RECEIVER, galerkinState);
        }

        double userErrorThreshold = galerkinState.relLinkErrorThreshold;

        // Refines and computes light transport over the refined links
        if ( galerkinState.galerkinIterationMethod == GalerkinIterationMethod.PARALLEL_JACOBI ) {
            HierarchicalRefinementStrategy.refineInteractionsInParallel(galerkinState.topCluster, galerkinState, epsilon);
        }
        else {
            HierarchicalRefinementStrategy.refineInteractions(galerkinState.topCluster, galerkinState, epsilon);
        }

        galerkinState.relLinkErrorThreshold = userErrorThreshold;

        // Push received radiance down and pull up
        GalerkinBasis.pushPullRadiance(galerkinState.topCluster, galerkinState, epsilon);

        if ( galerkinState.importanceDriven != 0 ) {
            GatheringStrategy.pushPullPotential(galerkinState.topCluster, 0.0, galerkinState.getDirectPotentials());
        }

        // No visualisation with ambient term for gathering radiosity algorithms
        galerkinState.ambientRadiance = new ColorRgb(0.0, 0.0, 0.0);

        // The radiance of every face may have changed
        galerkinState.setRadianceChanged(true);

        return false; // Never done
    }
}
