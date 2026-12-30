package vsdk.toolkit.render.globalIllumination.galerkin.clustering;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinElement;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinState;
import vsdk.toolkit.render.raster.polygonScanConverter.PolygonVisibilityBuffer;
import vsdk.toolkit.environment.geometry.element.PlanarFace;

public final class ScratchRenderer implements ClusterLeafOperation {
    private final Vector3Dd eyePoint;
    private final PolygonVisibilityBuffer<GalerkinElement> target;

    public ScratchRenderer(Vector3Dd inEyePoint, PolygonVisibilityBuffer<GalerkinElement> inTarget) {
        eyePoint = inEyePoint;
        target = inTarget;
    }

    /// BORROW: `galerkinElementRef`, `galerkinStateRef`: valid during the call.
    @Override
    public void apply(
        GalerkinElement galerkinElementRef,
        GalerkinState galerkinStateRef,
        double epsilon)
    {
        final PlanarFace face = galerkinElementRef.getFace();
        Vector3Dd[] v = new Vector3Dd[4];

        // Backface culling test: only render the element if it is turned towards
        // the current eye point
        if ( face.getNormal().dotProduct(eyePoint) + face.getPlaneConstant() < epsilon ) {
            return;
        }

        for ( int i = 0; i < face.getNumberOfVertices(); i++ ) {
            v[i] = face.getPosition(i);
        }

        target.drawPolygon(face.getNumberOfVertices(), v, galerkinElementRef);
    }
}
