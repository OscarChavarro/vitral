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
    /// BORROW: `elementRef`, `directPotentialsRef`: valid during the call.
    protected static double pushPullPotential(GalerkinElement elementRef, double down, GalerkinDirectPotentials directPotentialsRef) {
        down += elementRef.getReceivedPotential() / elementRef.getArea();
        elementRef.setReceivedPotential(0.0);

        double up = 0.0;

        if ( elementRef.getRegularSubElements() == null && elementRef.getIrregularSubElements() == null ) {
            up = down + directPotentialsRef.get(elementRef.getFaceIndex());
        }

        if ( elementRef.getRegularSubElements() != null ) {
            for ( int i = 0; i < 4; i++ ) {
                up += 0.25 * GatheringStrategy.pushPullPotential(elementRef.getRegularSubElements()[i], down, directPotentialsRef);
            }
        }

        if ( elementRef.getIrregularSubElements() != null ) {
            for ( int i = 0; elementRef.getIrregularSubElements() != null && i < elementRef.getIrregularSubElements().size(); i++ ) {
                /// BORROW: element of a list; valid in this method.
                GalerkinElement subElementRef = elementRef.getIrregularSubElements().get(i);
                if ( !elementRef.isCluster() ) {
                    down = 0.0;
                }
                up += subElementRef.getArea() / elementRef.getArea() * GatheringStrategy.pushPullPotential(subElementRef, down, directPotentialsRef);
            }
        }

        elementRef.setPotential(up);
        return elementRef.getPotential();
    }

    public GatheringStrategy() {
    }

    /**
    One iteration over the faces. directPotentialsUpdated tells that the host
    rewrote the direct potentials of the faces (importance-driven solves) since
    the previous iteration. Sets galerkinState.isRadianceChanged() when the
    radiance of the faces changed. Returns true when converged
    */
    /// BORROW: `galerkinStateRef`: valid during the call.
    public abstract boolean doGatheringIteration(GalerkinState galerkinStateRef, boolean directPotentialsUpdated, double epsilon);
}
