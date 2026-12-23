package vsdk.toolkit.render.globalIllumination.galerkin;

import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinDirectPotentials;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinElement;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinState;

/**
Reference:
[COHE1993] Cohen, M. Wallace, J. "Radiosity and Realistic Image Synthesis",
     Academic Press Professional, 1993.
*/

/**
Numerical integration for Jacobi or Gauss-Seidel Galerkin radiosity.
See [COHE1993] section 5.3.2.
*/
public abstract class GatheringStrategy {
    protected static double pushPullPotential(GalerkinElement element, double down, GalerkinDirectPotentials directPotentials) {
        down += element.getReceivedPotential() / element.getArea();
        element.setReceivedPotential(0.0);

        double up = 0.0;

        if ( element.getRegularSubElements() == null && element.getIrregularSubElements() == null ) {
            up = down + directPotentials.get(element.getFaceIndex());
        }

        if ( element.getRegularSubElements() != null ) {
            for ( int i = 0; i < 4; i++ ) {
                up += 0.25 * GatheringStrategy.pushPullPotential(element.getRegularSubElements()[i], down, directPotentials);
            }
        }

        if ( element.getIrregularSubElements() != null ) {
            for ( int i = 0; element.getIrregularSubElements() != null && i < element.getIrregularSubElements().size(); i++ ) {
                GalerkinElement subElement = element.getIrregularSubElements().get(i);
                if ( !element.isCluster() ) {
                    down = 0.0;
                }
                up += subElement.getArea() / element.getArea() * GatheringStrategy.pushPullPotential(subElement, down, directPotentials);
            }
        }

        element.setPotential(up);
        return element.getPotential();
    }

    public GatheringStrategy() {
    }

    /**
    One iteration over the faces. directPotentialsUpdated tells that the host
    rewrote the direct potentials of the faces (importance-driven solves) since
    the previous iteration. Sets galerkinState.isRadianceChanged() when the
    radiance of the faces changed. Returns true when converged
    */
    public abstract boolean doGatheringIteration(GalerkinState galerkinState, boolean directPotentialsUpdated, double epsilon);
}
