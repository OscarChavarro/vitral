package vsdk.toolkit.render.globalIllumination.galerkin;

import vsdk.toolkit.common.color.ColorRgb;

import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinBasis;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinDirectPotentials;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinElement;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinElementFlags;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinFaceTable;
import vsdk.toolkit.render.globalIllumination.galerkin.configuration.GalerkinIterationMethod;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinState;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinRole;
import vsdk.toolkit.render.globalIllumination.galerkin.linking.LinkingSimpleStrategy;
import vsdk.toolkit.render.globalIllumination.galerkin.refinement.HierarchicalRefinementStrategy;

public final class GatheringSimpleStrategy extends GatheringStrategy {
    private static void patchUpdatePotential(int patch, GalerkinDirectPotentials directPotentials, GalerkinState galerkinState) {
        GalerkinElement topLevelElement = galerkinState.topLevelElement(patch);
        GatheringStrategy.pushPullPotential(topLevelElement, 0.0, directPotentials);
    }

    /**
    Converts the accumulated received radiance into exitant radiance, making the
    hierarchical representation consistent and marks the radiance of the solution as changed
    */
    private static void patchUpdateRadiance(int patch, GalerkinState galerkinState, double epsilon) {
        GalerkinElement topLevelElement = galerkinState.topLevelElement(patch);
        GalerkinBasis.pushPullRadiance(topLevelElement, galerkinState, epsilon);
        galerkinState.setRadianceChanged(true);
    }

    private static void patchLazyCreateInteractions(
        int patch,
        GalerkinState galerkinState,
        double epsilon)
    {
        GalerkinElement topLevelElement = galerkinState.topLevelElement(patch);

        if ( !topLevelElement.getRadiance()[0].isBlack()
             && (topLevelElement.getFlags() & GalerkinElementFlags.INTERACTIONS_CREATED_MASK) == 0 ) {
            LinkingSimpleStrategy.createInitialLinks(galerkinState, GalerkinRole.SOURCE, topLevelElement, epsilon);
            topLevelElement.setFlags(topLevelElement.getFlags() | (GalerkinElementFlags.INTERACTIONS_CREATED_MASK));
        }
    }

    private static void patchGather(
        int patch,
        GalerkinState galerkinState,
        double epsilon)
    {
        GalerkinElement topLevelElement = galerkinState.topLevelElement(patch);

        // Don't gather to patches without importance. This optimisation can not
        // be combined with lazy linking based on radiance
        if ( galerkinState.getImportanceDriven() != 0
             && topLevelElement.getPotential() < galerkinState.getDirectPotentials().getMaximumPotential() * epsilon ) {
            return;
        }

        if ( (galerkinState.getGalerkinIterationMethod() == GalerkinIterationMethod.GAUSS_SEIDEL
              || galerkinState.getLazyLinking() == 0
              || galerkinState.getImportanceDriven() != 0)
             && (topLevelElement.getFlags() & GalerkinElementFlags.INTERACTIONS_CREATED_MASK) == 0 ) {
            LinkingSimpleStrategy.createInitialLinks(galerkinState, GalerkinRole.RECEIVER, topLevelElement, epsilon);
            topLevelElement.setFlags(topLevelElement.getFlags() | (GalerkinElementFlags.INTERACTIONS_CREATED_MASK));
        }

        // Refine the interactions and compute light transport at the leaves
        HierarchicalRefinementStrategy.refineInteractions(topLevelElement, galerkinState, epsilon);

        // Immediately convert received radiance into radiance, make the representation
        // consistent and recompute the color of the patch when doing Gauss-Seidel.
        if ( galerkinState.getGalerkinIterationMethod() == GalerkinIterationMethod.GAUSS_SEIDEL ) {
            GatheringSimpleStrategy.patchUpdateRadiance(patch, galerkinState, epsilon);
        }
    }

    public GatheringSimpleStrategy() {
    }

    @Override
    public boolean doGatheringIteration(GalerkinState galerkinState, boolean directPotentialsUpdated, double epsilon) {
        final GalerkinFaceTable faces = galerkinState.getFaces();

        // Not importance-driven Jacobi iterations with lazy linking
        if ( galerkinState.getGalerkinIterationMethod() != GalerkinIterationMethod.GAUSS_SEIDEL
             && galerkinState.getLazyLinking() != 0
             && galerkinState.getImportanceDriven() == 0 ) {
            for ( int i = 0; i < faces.getNumberOfOrderedFaces(); i++ ) {
                GatheringSimpleStrategy.patchLazyCreateInteractions(faces.getFaceInOrder(i), galerkinState, epsilon);
            }
        }

        // No visualisation with ambient term for gathering radiosity algorithms
        galerkinState.setAmbientRadiance(new ColorRgb(0.0, 0.0, 0.0));

        // One iteration = gather to all patches
        for ( int i = 0; i < faces.getNumberOfOrderedFaces(); i++ ) {
            GatheringSimpleStrategy.patchGather(faces.getFaceInOrder(i), galerkinState, epsilon);
        }

        // Update the radiosity after gathering to all patches with Jacobi
        if ( galerkinState.isJacobi() ) {
            for ( int i = 0; i < faces.getNumberOfOrderedFaces(); i++ ) {
                GatheringSimpleStrategy.patchUpdateRadiance(faces.getFaceInOrder(i), galerkinState, epsilon);
            }
        }

        if ( galerkinState.getImportanceDriven() != 0 ) {
            for ( int i = 0; i < faces.getNumberOfOrderedFaces(); i++ ) {
                GatheringSimpleStrategy.patchUpdatePotential(faces.getFaceInOrder(i), galerkinState.getDirectPotentials(), galerkinState);
            }
        }

        return false; // Never done, until we have a better criteria
    }
}
