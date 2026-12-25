package vsdk.toolkit.render.illumination;

import java.util.List;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.environment.light.Light;

/**
The classical ambient heuristic of the Whitted illumination model: a
constant irradiance, the sum of the emissions of the ambient lights of the
scene, scattered by the ambient coefficient of `SimpleMaterial`. It does
not depend on the point, its normal or its visibility.

GLSL counterpart: `etc/glslShaders/indirectIllumination/constantAmbient.glsl`.
*/
public class ConstantAmbientProvider extends IndirectIlluminationProvider {
    public ConstantAmbientProvider()
    {
    }

    /**
    @return the sum of the emissions of the ambient lights of the query
    */
    @Override
    public ColorRgb evaluateIrradiance(IndirectIlluminationQuery query)
    {
        List<Light> lights = query.getLights();
        double r = 0.0;
        double g = 0.0;
        double b = 0.0;
        for ( int i = 0; i < lights.size(); i++ ) {
            /// BORROW: element of `lights`; valid in this method.
            Light lightRef = lights.get(i);
            if ( lightRef == null || !lightRef.isAmbient() ) {
                continue;
            }
            ColorRgb emission = lightRef.getEmission();
            r += emission.r();
            g += emission.g();
            b += emission.b();
        }
        return new ColorRgb(r, g, b);
    }

    @Override
    public IndirectIlluminationReflectance getReflectance()
    {
        return IndirectIlluminationReflectance.AMBIENT_COEFFICIENT;
    }

    @Override
    public boolean includesDirectDiffuse()
    {
        return false;
    }

    @Override
    public String getName()
    {
        return "constantAmbient";
    }

    /// OWN (return): new object; the caller holds it.
    @Override
    public IndirectIlluminationProvider copy()
    {
        return new ConstantAmbientProvider();
    }
}
