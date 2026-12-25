package vsdk.toolkit.render.illumination;

import vsdk.toolkit.common.color.ColorRgb;

/**
No indirect illumination: the ambient heuristic is disabled and only the
direct lights (and the reflected and transmitted rays) light the scene.

GLSL counterpart: `etc/glslShaders/indirectIllumination/noIndirectIllumination.glsl`.
*/
public class NoIndirectIlluminationProvider extends IndirectIlluminationProvider {
    public NoIndirectIlluminationProvider()
    {
    }

    /**
    @return black
    */
    @Override
    public ColorRgb evaluateIrradiance(IndirectIlluminationQuery query)
    {
        return new ColorRgb(0.0, 0.0, 0.0);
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
        return "noIndirectIllumination";
    }

    /// OWN (return): new object; the caller holds it.
    @Override
    public IndirectIlluminationProvider copy()
    {
        return new NoIndirectIlluminationProvider();
    }
}
