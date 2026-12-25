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
    private static double galerkinGetPotential(GalerkinState galerkinState, int patch) {
        return galerkinState.topLevelElement(patch).getPotential();
    }

    private static double galerkinGetUnShotPotential(GalerkinState galerkinState, int patch) {
        return galerkinState.topLevelElement(patch).getUnShotPotential();
    }

    /** The face index of the shooting face, or -1 */
    private static int chooseRadianceShootingPatch(GalerkinDirectPotentials directPotentials, GalerkinState galerkinState) {
        final GalerkinFaceTable faces = galerkinState.getFaces();
        int shootingPatch = -1;
        int potentialShootingPatch = -1;
        double maximumPower = 0.0;
        double maximumPowerImportance = 0.0;

        for ( int i = 0; i < faces.getNumberOfOrderedFaces(); i++ ) {
            final int patch = faces.getFaceInOrder(i);
            double power = (double)(Math.PI * faces.getFace(patch).getArea() * galerkinState.topLevelElement(patch).getUnShotRadiance()[0].sumAbsComponents());
            if ( power > maximumPower ) {
                shootingPatch = patch;
                maximumPower = power;
            }

            if ( galerkinState.getImportanceDriven() != 0 ) {
                // For importance-driven progressive refinement radiosity, choose the patch
                // with highest indirectly received potential times power.
                double powerImportance = (galerkinGetPotential(galerkinState, patch) - directPotentials.get(patch)) * power;
                if ( powerImportance > maximumPowerImportance ) {
                    potentialShootingPatch = patch;
                    maximumPowerImportance = powerImportance;
                }
            }
        }

        if ( galerkinState.getImportanceDriven() != 0 && potentialShootingPatch >= 0 ) {
            return potentialShootingPatch;
        }
        return shootingPatch;
    }

    private static void clearUnShotRadianceAndPotential(GalerkinElement elem) {
        if ( elem.getRegularSubElements() != null ) {
            for ( int i = 0; i < 4; i++ ) {
                clearUnShotRadianceAndPotential(elem.getRegularSubElements()[i]);
            }
        }

        for ( int i = 0; elem.getIrregularSubElements() != null && i < elem.getIrregularSubElements().size(); i++ ) {
            clearUnShotRadianceAndPotential(elem.getIrregularSubElements().get(i));
        }

        ColorRgbMath.arrayClear(elem.getUnShotRadiance(), elem.getBasisSize());
        elem.setUnShotPotential(0.0);
    }

    private static void patchPropagateUnShotRadianceAndPotential(
        int patch,
        GalerkinState galerkinState,
        double epsilon)
    {
        GalerkinElement topLevelElement = galerkinState.topLevelElement(patch);

        if ( (topLevelElement.getFlags() & GalerkinElementFlags.INTERACTIONS_CREATED_MASK) == 0 ) {
            if ( galerkinState.getClustered() != 0 ) {
                LinkingClusteredStrategy.createInitialLinks(topLevelElement, GalerkinRole.SOURCE, galerkinState);
            }
            else {
                LinkingSimpleStrategy.createInitialLinks(galerkinState, GalerkinRole.SOURCE, topLevelElement, epsilon);
            }
            topLevelElement.setFlags(topLevelElement.getFlags() | (GalerkinElementFlags.INTERACTIONS_CREATED_MASK));
        }

        HierarchicalRefinementStrategy.refineInteractions(topLevelElement, galerkinState, epsilon);
        clearUnShotRadianceAndPotential(topLevelElement);
    }

    private static double shootingPushPullPotential(GalerkinElement element, double down) {
        down += element.getReceivedPotential() / element.getArea();
        element.setReceivedPotential(0.0);

        double up = 0.0;

        if ( element.getRegularSubElements() == null && element.getIrregularSubElements() == null ) {
            up = down;
        }

        if ( element.getRegularSubElements() != null ) {
            for ( int i = 0; i < 4; i++ ) {
                up += 0.25 * shootingPushPullPotential(element.getRegularSubElements()[i], down);
            }
        }

        if ( element.getIrregularSubElements() != null ) {
            for ( int j = 0; element.getIrregularSubElements() != null && j < element.getIrregularSubElements().size(); j++ ) {
                GalerkinElement subElement = element.getIrregularSubElements().get(j);
                if ( !element.isCluster() ) {
                    down = 0.0;
                }
                up += subElement.getArea() / element.getArea() * shootingPushPullPotential(subElement, down);
            }
        }

        element.setPotential(element.getPotential() + (up));
        element.setUnShotPotential(element.getUnShotPotential() + (up));
        return up;
    }

    private static void patchUpdateRadianceAndPotential(int patch, GalerkinState galerkinState, double epsilon) {
        GalerkinElement topLevelElement = galerkinState.topLevelElement(patch);

        if ( galerkinState.getImportanceDriven() != 0 ) {
            shootingPushPullPotential(topLevelElement, 0.0);
        }
        GalerkinBasis.pushPullRadiance(topLevelElement, galerkinState, epsilon);

        galerkinState.setAmbientRadiance(galerkinState.getAmbientRadiance().addScaled(galerkinState.getFaces().getFace(patch).getArea(), galerkinState.topLevelElement(patch).getUnShotRadiance()[0].toColorRgb()));
    }

    private static void doPropagate(int shootingPatch, GalerkinState galerkinState, double epsilon) {
        final GalerkinFaceTable faces = galerkinState.getFaces();

        // Propagate the un-shot power of the shooting patch into the environment.
        patchPropagateUnShotRadianceAndPotential(shootingPatch, galerkinState, epsilon);

        // Recompute the colors of all patches, not only the patches that received
        // radiance from the shooting patch, since the ambient term has also changed.
        if ( galerkinState.getClustered() != 0 ) {
            if ( galerkinState.getImportanceDriven() != 0 ) {
                shootingPushPullPotential(galerkinState.getTopCluster(), 0.0);
            }
            GalerkinBasis.pushPullRadiance(galerkinState.getTopCluster(), galerkinState, epsilon);
            galerkinState.setAmbientRadiance(galerkinState.getTopCluster().getUnShotRadiance()[0].toColorRgb());
        }
        else {
            galerkinState.setAmbientRadiance(new ColorRgb(0.0, 0.0, 0.0));
            for ( int i = 0; i < faces.getNumberOfOrderedFaces(); i++ ) {
                patchUpdateRadianceAndPotential(faces.getFaceInOrder(i), galerkinState, epsilon);
            }
            galerkinState.setAmbientRadiance(galerkinState.getAmbientRadiance().multiply(1.0 / galerkinState.getRadiometry().getTotalArea()));
        }

        galerkinState.setRadianceChanged(true);
    }

    private static boolean propagateRadiance(GalerkinState galerkinState, double epsilon) {
        // Choose a shooting patch. also accumulates the total un-shot power into
        // galerkinState.ambientRadiance
        final int shootingPatch = chooseRadianceShootingPatch(galerkinState.getDirectPotentials(), galerkinState);
        if ( shootingPatch < 0 ) {
            return true;
        }

        doPropagate(shootingPatch, galerkinState, epsilon);
        return false;
    }

    private static void clusterUpdatePotential(GalerkinElement clusterElement) {
        if ( clusterElement.isCluster() ) {
            clusterElement.setPotential(0.0);
            clusterElement.setUnShotPotential(0.0);
            for ( int i = 0; clusterElement.getIrregularSubElements() != null && i < clusterElement.getIrregularSubElements().size(); i++ ) {
                GalerkinElement subCluster = clusterElement.getIrregularSubElements().get(i);
                clusterUpdatePotential(subCluster);
                clusterElement.setPotential(clusterElement.getPotential() + (subCluster.getArea() * subCluster.getPotential()));
                clusterElement.setUnShotPotential(clusterElement.getUnShotPotential() + (subCluster.getArea() * subCluster.getUnShotPotential()));
            }
            clusterElement.setPotential(clusterElement.getPotential() / (clusterElement.getArea()));
            clusterElement.setUnShotPotential(clusterElement.getUnShotPotential() / (clusterElement.getArea()));
        }
    }

    /** The face index of the shooting face, or -1 */
    private static int choosePotentialShootingPatch(GalerkinState galerkinState) {
        final GalerkinFaceTable faces = galerkinState.getFaces();
        double maximumImportance = 0.0;
        int shootingPatch = -1;

        for ( int i = 0; i < faces.getNumberOfOrderedFaces(); i++ ) {
            final int patch = faces.getFaceInOrder(i);
            double importance = (double)(faces.getFace(patch).getArea() * Math.abs(galerkinGetUnShotPotential(galerkinState, patch)));
            if ( importance > maximumImportance ) {
                shootingPatch = patch;
                maximumImportance = importance;
            }
        }

        return shootingPatch;
    }

    private static void propagatePotential(GalerkinState galerkinState, double epsilon) {
        final int shootingPatch = choosePotentialShootingPatch(galerkinState);
        if ( shootingPatch >= 0 ) {
            doPropagate(shootingPatch, galerkinState, epsilon);
        }
        else {
            System.err.printf("No patches with un-shot potential??\n");
        }
    }

    private static void shootingUpdateDirectPotential(GalerkinElement galerkinElement, double potentialIncrement) {
        if ( galerkinElement.getRegularSubElements() != null ) {
            for ( int i = 0; i < 4; i++ ) {
                shootingUpdateDirectPotential(galerkinElement.getRegularSubElements()[i], potentialIncrement);
            }
        }
        galerkinElement.setDirectPotential(galerkinElement.getDirectPotential() + (potentialIncrement));
        galerkinElement.setPotential(galerkinElement.getPotential() + (potentialIncrement));
        galerkinElement.setUnShotPotential(galerkinElement.getUnShotPotential() + (potentialIncrement));
    }

    /**
    One step of progressive refinement radiosity. directPotentialsUpdated
    tells that the host rewrote the direct potentials of the faces
    (importance-driven solves) since the previous step. Sets
    galerkinState.isRadianceChanged() when the radiance of the faces changed.
    Returns true when converged
    */
    public static boolean doShootingStep(GalerkinState galerkinState, boolean directPotentialsUpdated, double epsilon) {
        if ( galerkinState.getImportanceDriven() != 0 ) {
            if ( directPotentialsUpdated ) {
                final GalerkinFaceTable faces = galerkinState.getFaces();
                for ( int i = 0; i < faces.getNumberOfOrderedFaces(); i++ ) {
                    final int patch = faces.getFaceInOrder(i);
                    GalerkinElement topLevelElement = galerkinState.topLevelElement(patch);
                    double potentialIncrement = galerkinState.getDirectPotentials().get(patch) - topLevelElement.getDirectPotential();
                    shootingUpdateDirectPotential(topLevelElement, potentialIncrement);
                }
                if ( galerkinState.getClustered() != 0 ) {
                    clusterUpdatePotential(galerkinState.getTopCluster());
                }
            }
            propagatePotential(galerkinState, epsilon);
        }
        return propagateRadiance(galerkinState, epsilon);
    }
}
