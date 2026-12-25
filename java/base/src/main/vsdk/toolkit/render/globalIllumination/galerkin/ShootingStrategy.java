package vsdk.toolkit.render.globalIllumination.galerkin;

import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.ColorRgbMath;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinBasis;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinDirectPotentials;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinElement;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinElementFlags;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinFaceTable;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinRole;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinState;
import vsdk.toolkit.render.globalIllumination.galerkin.linking.LinkingClusteredStrategy;
import vsdk.toolkit.render.globalIllumination.galerkin.linking.LinkingSimpleStrategy;
import vsdk.toolkit.render.globalIllumination.galerkin.refinement.HierarchicalRefinementStrategy;

/**
Reference:
[COHE1993] Cohen, M. Wallace, J. "Radiosity and Realistic Image Synthesis",
     Academic Press Professional, 1993.
*/

/**
See [COHE1993].5.3.3. section
*/
public class ShootingStrategy {
    /// BORROW: `galerkinStateRef`: valid during the call.
    private static double galerkinGetPotential(GalerkinState galerkinStateRef, int patch) {
        return galerkinStateRef.topLevelElement(patch).getPotential();
    }

    /// BORROW: `galerkinStateRef`: valid during the call.
    private static double galerkinGetUnShotPotential(GalerkinState galerkinStateRef, int patch) {
        return galerkinStateRef.topLevelElement(patch).getUnShotPotential();
    }

    /** The face index of the shooting face, or -1 */
    /// BORROW: `directPotentialsRef`, `galerkinStateRef`: valid during the call.
    private static int chooseRadianceShootingPatch(GalerkinDirectPotentials directPotentialsRef, GalerkinState galerkinStateRef) {
        /// BORROW: result of `GalerkinState.getFaces`; valid in this method.
        final GalerkinFaceTable facesRef = galerkinStateRef.getFaces();
        int shootingPatch = -1;
        int potentialShootingPatch = -1;
        double maximumPower = 0.0;
        double maximumPowerImportance = 0.0;

        for ( int i = 0; i < facesRef.getNumberOfOrderedFaces(); i++ ) {
            final int patch = facesRef.getFaceInOrder(i);
            double power = (double)(Math.PI * facesRef.getFace(patch).getArea() * galerkinStateRef.topLevelElement(patch).getUnShotRadiance()[0].sumAbsComponents());
            if ( power > maximumPower ) {
                shootingPatch = patch;
                maximumPower = power;
            }

            if ( galerkinStateRef.getImportanceDriven() != 0 ) {
                // For importance-driven progressive refinement radiosity, choose the patch
                // with highest indirectly received potential times power.
                double powerImportance = (galerkinGetPotential(galerkinStateRef, patch) - directPotentialsRef.get(patch)) * power;
                if ( powerImportance > maximumPowerImportance ) {
                    potentialShootingPatch = patch;
                    maximumPowerImportance = powerImportance;
                }
            }
        }

        if ( galerkinStateRef.getImportanceDriven() != 0 && potentialShootingPatch >= 0 ) {
            return potentialShootingPatch;
        }
        return shootingPatch;
    }

    /// BORROW: `elemRef`: valid during the call.
    private static void clearUnShotRadianceAndPotential(GalerkinElement elemRef) {
        if ( elemRef.getRegularSubElements() != null ) {
            for ( int i = 0; i < 4; i++ ) {
                clearUnShotRadianceAndPotential(elemRef.getRegularSubElements()[i]);
            }
        }

        for ( int i = 0; elemRef.getIrregularSubElements() != null && i < elemRef.getIrregularSubElements().size(); i++ ) {
            clearUnShotRadianceAndPotential(elemRef.getIrregularSubElements().get(i));
        }

        ColorRgbMath.arrayClear(elemRef.getUnShotRadiance(), elemRef.getBasisSize());
        elemRef.setUnShotPotential(0.0);
    }

    /// BORROW: `galerkinStateRef`: valid during the call.
    private static void patchPropagateUnShotRadianceAndPotential(
        int patch,
        GalerkinState galerkinStateRef,
        double epsilon)
    {
        /// BORROW: result of `GalerkinState.topLevelElement`; valid in this method.
        GalerkinElement topLevelElementRef = galerkinStateRef.topLevelElement(patch);

        if ( (topLevelElementRef.getFlags() & GalerkinElementFlags.INTERACTIONS_CREATED_MASK) == 0 ) {
            if ( galerkinStateRef.getClustered() != 0 ) {
                LinkingClusteredStrategy.createInitialLinks(topLevelElementRef, GalerkinRole.SOURCE, galerkinStateRef);
            }
            else {
                LinkingSimpleStrategy.createInitialLinks(galerkinStateRef, GalerkinRole.SOURCE, topLevelElementRef, epsilon);
            }
            topLevelElementRef.setFlags(topLevelElementRef.getFlags() | (GalerkinElementFlags.INTERACTIONS_CREATED_MASK));
        }

        HierarchicalRefinementStrategy.refineInteractions(topLevelElementRef, galerkinStateRef, epsilon);
        clearUnShotRadianceAndPotential(topLevelElementRef);
    }

    /// BORROW: `elementRef`: valid during the call.
    private static double shootingPushPullPotential(GalerkinElement elementRef, double down) {
        down += elementRef.getReceivedPotential() / elementRef.getArea();
        elementRef.setReceivedPotential(0.0);

        double up = 0.0;

        if ( elementRef.getRegularSubElements() == null && elementRef.getIrregularSubElements() == null ) {
            up = down;
        }

        if ( elementRef.getRegularSubElements() != null ) {
            for ( int i = 0; i < 4; i++ ) {
                up += 0.25 * shootingPushPullPotential(elementRef.getRegularSubElements()[i], down);
            }
        }

        if ( elementRef.getIrregularSubElements() != null ) {
            for ( int j = 0; elementRef.getIrregularSubElements() != null && j < elementRef.getIrregularSubElements().size(); j++ ) {
                /// BORROW: element of a list; valid in this method.
                GalerkinElement subElementRef = elementRef.getIrregularSubElements().get(j);
                if ( !elementRef.isCluster() ) {
                    down = 0.0;
                }
                up += subElementRef.getArea() / elementRef.getArea() * shootingPushPullPotential(subElementRef, down);
            }
        }

        elementRef.setPotential(elementRef.getPotential() + (up));
        elementRef.setUnShotPotential(elementRef.getUnShotPotential() + (up));
        return up;
    }

    /// BORROW: `galerkinStateRef`: valid during the call.
    private static void patchUpdateRadianceAndPotential(int patch, GalerkinState galerkinStateRef, double epsilon) {
        /// BORROW: result of `GalerkinState.topLevelElement`; valid in this method.
        GalerkinElement topLevelElementRef = galerkinStateRef.topLevelElement(patch);

        if ( galerkinStateRef.getImportanceDriven() != 0 ) {
            shootingPushPullPotential(topLevelElementRef, 0.0);
        }
        GalerkinBasis.pushPullRadiance(topLevelElementRef, galerkinStateRef, epsilon);

        galerkinStateRef.setAmbientRadiance(galerkinStateRef.getAmbientRadiance().addScaled(galerkinStateRef.getFaces().getFace(patch).getArea(), galerkinStateRef.topLevelElement(patch).getUnShotRadiance()[0].toColorRgb()));
    }

    /// BORROW: `galerkinStateRef`: valid during the call.
    private static void doPropagate(int shootingPatch, GalerkinState galerkinStateRef, double epsilon) {
        /// BORROW: result of `GalerkinState.getFaces`; valid in this method.
        final GalerkinFaceTable facesRef = galerkinStateRef.getFaces();

        // Propagate the un-shot power of the shooting patch into the environment.
        patchPropagateUnShotRadianceAndPotential(shootingPatch, galerkinStateRef, epsilon);

        // Recompute the colors of all patches, not only the patches that received
        // radiance from the shooting patch, since the ambient term has also changed.
        if ( galerkinStateRef.getClustered() != 0 ) {
            if ( galerkinStateRef.getImportanceDriven() != 0 ) {
                shootingPushPullPotential(galerkinStateRef.getTopCluster(), 0.0);
            }
            GalerkinBasis.pushPullRadiance(galerkinStateRef.getTopCluster(), galerkinStateRef, epsilon);
            galerkinStateRef.setAmbientRadiance(galerkinStateRef.getTopCluster().getUnShotRadiance()[0].toColorRgb());
        }
        else {
            galerkinStateRef.setAmbientRadiance(new ColorRgb(0.0, 0.0, 0.0));
            for ( int i = 0; i < facesRef.getNumberOfOrderedFaces(); i++ ) {
                patchUpdateRadianceAndPotential(facesRef.getFaceInOrder(i), galerkinStateRef, epsilon);
            }
            galerkinStateRef.setAmbientRadiance(galerkinStateRef.getAmbientRadiance().multiply(1.0 / galerkinStateRef.getRadiometry().getTotalArea()));
        }

        galerkinStateRef.setRadianceChanged(true);
    }

    /// BORROW: `galerkinStateRef`: valid during the call.
    private static boolean propagateRadiance(GalerkinState galerkinStateRef, double epsilon) {
        // Choose a shooting patch. also accumulates the total un-shot power into
        // galerkinState.ambientRadiance
        final int shootingPatch = chooseRadianceShootingPatch(galerkinStateRef.getDirectPotentials(), galerkinStateRef);
        if ( shootingPatch < 0 ) {
            return true;
        }

        doPropagate(shootingPatch, galerkinStateRef, epsilon);
        return false;
    }

    /// BORROW: `clusterElementRef`: valid during the call.
    private static void clusterUpdatePotential(GalerkinElement clusterElementRef) {
        if ( clusterElementRef.isCluster() ) {
            clusterElementRef.setPotential(0.0);
            clusterElementRef.setUnShotPotential(0.0);
            for ( int i = 0; clusterElementRef.getIrregularSubElements() != null && i < clusterElementRef.getIrregularSubElements().size(); i++ ) {
                /// BORROW: element of a list; valid in this method.
                GalerkinElement subClusterRef = clusterElementRef.getIrregularSubElements().get(i);
                clusterUpdatePotential(subClusterRef);
                clusterElementRef.setPotential(clusterElementRef.getPotential() + (subClusterRef.getArea() * subClusterRef.getPotential()));
                clusterElementRef.setUnShotPotential(clusterElementRef.getUnShotPotential() + (subClusterRef.getArea() * subClusterRef.getUnShotPotential()));
            }
            clusterElementRef.setPotential(clusterElementRef.getPotential() / (clusterElementRef.getArea()));
            clusterElementRef.setUnShotPotential(clusterElementRef.getUnShotPotential() / (clusterElementRef.getArea()));
        }
    }

    /** The face index of the shooting face, or -1 */
    /// BORROW: `galerkinStateRef`: valid during the call.
    private static int choosePotentialShootingPatch(GalerkinState galerkinStateRef) {
        /// BORROW: result of `GalerkinState.getFaces`; valid in this method.
        final GalerkinFaceTable facesRef = galerkinStateRef.getFaces();
        double maximumImportance = 0.0;
        int shootingPatch = -1;

        for ( int i = 0; i < facesRef.getNumberOfOrderedFaces(); i++ ) {
            final int patch = facesRef.getFaceInOrder(i);
            double importance = (double)(facesRef.getFace(patch).getArea() * Math.abs(galerkinGetUnShotPotential(galerkinStateRef, patch)));
            if ( importance > maximumImportance ) {
                shootingPatch = patch;
                maximumImportance = importance;
            }
        }

        return shootingPatch;
    }

    /// BORROW: `galerkinStateRef`: valid during the call.
    private static void propagatePotential(GalerkinState galerkinStateRef, double epsilon) {
        final int shootingPatch = choosePotentialShootingPatch(galerkinStateRef);
        if ( shootingPatch >= 0 ) {
            doPropagate(shootingPatch, galerkinStateRef, epsilon);
        }
        else {
            System.err.printf("No patches with un-shot potential??\n");
        }
    }

    /// BORROW: `galerkinElementRef`: valid during the call.
    private static void shootingUpdateDirectPotential(GalerkinElement galerkinElementRef, double potentialIncrement) {
        if ( galerkinElementRef.getRegularSubElements() != null ) {
            for ( int i = 0; i < 4; i++ ) {
                shootingUpdateDirectPotential(galerkinElementRef.getRegularSubElements()[i], potentialIncrement);
            }
        }
        galerkinElementRef.setDirectPotential(galerkinElementRef.getDirectPotential() + (potentialIncrement));
        galerkinElementRef.setPotential(galerkinElementRef.getPotential() + (potentialIncrement));
        galerkinElementRef.setUnShotPotential(galerkinElementRef.getUnShotPotential() + (potentialIncrement));
    }

    /**
    One step of progressive refinement radiosity. directPotentialsUpdated
    tells that the host rewrote the direct potentials of the faces
    (importance-driven solves) since the previous step. Sets
    galerkinState.isRadianceChanged() when the radiance of the faces changed.
    Returns true when converged
    */
    /// BORROW: `galerkinStateRef`: valid during the call.
    public static boolean doShootingStep(GalerkinState galerkinStateRef, boolean directPotentialsUpdated, double epsilon) {
        if ( galerkinStateRef.getImportanceDriven() != 0 ) {
            if ( directPotentialsUpdated ) {
                /// BORROW: result of `GalerkinState.getFaces`; valid in this method.
                final GalerkinFaceTable facesRef = galerkinStateRef.getFaces();
                for ( int i = 0; i < facesRef.getNumberOfOrderedFaces(); i++ ) {
                    final int patch = facesRef.getFaceInOrder(i);
                    /// BORROW: result of `GalerkinState.topLevelElement`; valid in this method.
                    GalerkinElement topLevelElementRef = galerkinStateRef.topLevelElement(patch);
                    double potentialIncrement = galerkinStateRef.getDirectPotentials().get(patch) - topLevelElementRef.getDirectPotential();
                    shootingUpdateDirectPotential(topLevelElementRef, potentialIncrement);
                }
                if ( galerkinStateRef.getClustered() != 0 ) {
                    clusterUpdatePotential(galerkinStateRef.getTopCluster());
                }
            }
            propagatePotential(galerkinStateRef, epsilon);
        }
        return propagateRadiance(galerkinStateRef, epsilon);
    }
}
