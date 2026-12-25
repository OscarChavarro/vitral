package vsdk.toolkit.render.illumination;

import vsdk.toolkit.common.color.ColorRgb;

/**
A scheme of indirect illumination (doc/commonMaterialPlan.md, section 4):
the irradiance that reaches a surface point by ways other than the direct
lights sampled by the shader.

Contract:
- `evaluateIrradiance` is in the units of the emission of the lights of the
  scene, so that the contribution of the scheme to the color is
  `getReflectance()` times it, channel by channel, as the direct terms of
  the CPU shaders and of the GLSL programs;
- `includesDirectDiffuse` tells whether that irradiance already carries the
  direct diffuse transport (i.e. a complete radiosity solution), so that
  the shader must not add its own direct diffuse term: every contribution
  is counted exactly once;
- a provider has no state that changes while rendering, so one provider can
  be read from many threads.
*/
public abstract class IndirectIlluminationProvider {
    public abstract ColorRgb evaluateIrradiance(IndirectIlluminationQuery query);

    public abstract IndirectIlluminationReflectance getReflectance();

    public abstract boolean includesDirectDiffuse();

    /**
    @return the name of the scheme, which is also the name of its GLSL module
    */
    public abstract String getName();

    /// OWN (return): new object; the caller holds it.
    public abstract IndirectIlluminationProvider copy();
}
