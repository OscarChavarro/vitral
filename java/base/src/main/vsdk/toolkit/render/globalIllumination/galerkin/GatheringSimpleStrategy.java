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
    /// BORROW: `directPotentialsRef`, `galerkinStateRef`: valid during the call.
    private static void patchUpdatePotential(int patch, GalerkinDirectPotentials directPotentialsRef, GalerkinState galerkinStateRef) {
        /// BORROW: result of `GalerkinState.topLevelElement`; valid in this method.
        GalerkinElement topLevelElementRef = galerkinStateRef.topLevelElement(patch);
        GatheringStrategy.pushPullPotential(topLevelElementRef, 0.0, directPotentialsRef);
    }

    /**
    Converts the accumulated received radiance into exitant radiance, making the
    hierarchical representation consistent and marks the radiance of the solution as changed
    */
    /// BORROW: `galerkinStateRef`: valid during the call.
    private static void patchUpdateRadiance(int patch, GalerkinState galerkinStateRef, double epsilon) {
        /// BORROW: result of `GalerkinState.topLevelElement`; valid in this method.
        GalerkinElement topLevelElementRef = galerkinStateRef.topLevelElement(patch);
        GalerkinBasis.pushPullRadiance(topLevelElementRef, galerkinStateRef, epsilon);
        galerkinStateRef.setRadianceChanged(true);
    }

    /// BORROW: `galerkinStateRef`: valid during the call.
    private static void patchLazyCreateInteractions(
        int patch,
        GalerkinState galerkinStateRef,
        double epsilon)
    {
        /// BORROW: result of `GalerkinState.topLevelElement`; valid in this method.
        GalerkinElement topLevelElementRef = galerkinStateRef.topLevelElement(patch);

        if ( !topLevelElementRef.getRadiance()[0].isBlack()
             && (topLevelElementRef.getFlags() & GalerkinElementFlags.INTERACTIONS_CREATED_MASK) == 0 ) {
            LinkingSimpleStrategy.createInitialLinks(galerkinStateRef, GalerkinRole.SOURCE, topLevelElementRef, epsilon);
            topLevelElementRef.setFlags(topLevelElementRef.getFlags() | (GalerkinElementFlags.INTERACTIONS_CREATED_MASK));
        }
    }

    /// BORROW: `galerkinStateRef`: valid during the call.
    private static void patchGather(
        int patch,
        GalerkinState galerkinStateRef,
        double epsilon)
    {
        /// BORROW: result of `GalerkinState.topLevelElement`; valid in this method.
        GalerkinElement topLevelElementRef = galerkinStateRef.topLevelElement(patch);

        // Don't gather to patches without importance. This optimisation can not
        // be combined with lazy linking based on radiance
        if ( galerkinStateRef.getImportanceDriven() != 0
             && topLevelElementRef.getPotential() < galerkinStateRef.getDirectPotentials().getMaximumPotential() * epsilon ) {
            return;
        }

        if ( (galerkinStateRef.getGalerkinIterationMethod() == GalerkinIterationMethod.GAUSS_SEIDEL
              || galerkinStateRef.getLazyLinking() == 0
              || galerkinStateRef.getImportanceDriven() != 0)
             && (topLevelElementRef.getFlags() & GalerkinElementFlags.INTERACTIONS_CREATED_MASK) == 0 ) {
            LinkingSimpleStrategy.createInitialLinks(galerkinStateRef, GalerkinRole.RECEIVER, topLevelElementRef, epsilon);
            topLevelElementRef.setFlags(topLevelElementRef.getFlags() | (GalerkinElementFlags.INTERACTIONS_CREATED_MASK));
        }

        // Refine the interactions and compute light transport at the leaves
        HierarchicalRefinementStrategy.refineInteractions(topLevelElementRef, galerkinStateRef, epsilon);

        // Immediately convert received radiance into radiance, make the representation
        // consistent and recompute the color of the patch when doing Gauss-Seidel.
        if ( galerkinStateRef.getGalerkinIterationMethod() == GalerkinIterationMethod.GAUSS_SEIDEL ) {
            GatheringSimpleStrategy.patchUpdateRadiance(patch, galerkinStateRef, epsilon);
        }
    }

    public GatheringSimpleStrategy() {
    }

    /// BORROW: `galerkinStateRef`: valid during the call.
    @Override
    public boolean doGatheringIteration(GalerkinState galerkinStateRef, boolean directPotentialsUpdated, double epsilon) {
        /// BORROW: result of `GalerkinState.getFaces`; valid in this method.
        final GalerkinFaceTable facesRef = galerkinStateRef.getFaces();

        // Not importance-driven Jacobi iterations with lazy linking
        if ( galerkinStateRef.getGalerkinIterationMethod() != GalerkinIterationMethod.GAUSS_SEIDEL
             && galerkinStateRef.getLazyLinking() != 0
             && galerkinStateRef.getImportanceDriven() == 0 ) {
            for ( int i = 0; i < facesRef.getNumberOfOrderedFaces(); i++ ) {
                GatheringSimpleStrategy.patchLazyCreateInteractions(facesRef.getFaceInOrder(i), galerkinStateRef, epsilon);
            }
        }

        // No visualisation with ambient term for gathering radiosity algorithms
        galerkinStateRef.setAmbientRadiance(new ColorRgb(0.0, 0.0, 0.0));

        // One iteration = gather to all patches
        for ( int i = 0; i < facesRef.getNumberOfOrderedFaces(); i++ ) {
            GatheringSimpleStrategy.patchGather(facesRef.getFaceInOrder(i), galerkinStateRef, epsilon);
        }

        // Update the radiosity after gathering to all patches with Jacobi
        if ( galerkinStateRef.isJacobi() ) {
            for ( int i = 0; i < facesRef.getNumberOfOrderedFaces(); i++ ) {
                GatheringSimpleStrategy.patchUpdateRadiance(facesRef.getFaceInOrder(i), galerkinStateRef, epsilon);
            }
        }

        if ( galerkinStateRef.getImportanceDriven() != 0 ) {
            for ( int i = 0; i < facesRef.getNumberOfOrderedFaces(); i++ ) {
                GatheringSimpleStrategy.patchUpdatePotential(facesRef.getFaceInOrder(i), galerkinStateRef.getDirectPotentials(), galerkinStateRef);
            }
        }

        return false; // Never done, until we have a better criteria
    }
}
