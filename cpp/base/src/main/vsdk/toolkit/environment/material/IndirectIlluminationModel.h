#ifndef __INDIRECT_ILLUMINATION_MODEL__
#define __INDIRECT_ILLUMINATION_MODEL__

/**
Schemes of indirect illumination that a `RendererConfiguration` can combine
(see doc/agents/commonMaterialPlan.md). Each scheme is a bit of
`RendererConfiguration::getIndirectIlluminationModels`; the renderers add the
contributions of the schemes that are set, in the order of this enumeration.
No scheme set means no indirect illumination at all.

To add a scheme: add a constant here, its bit and names in
`IndirectIlluminationModelUtil`, an `IndirectIlluminationProvider` subclass
with its case in `IndirectIlluminationSelector::select`, and a GLSL module
of the `indirectIllumination` slot in `etc/glslShaders/indirectIllumination`.
*/
enum class IndirectIlluminationModel {
    /**
    The classical heuristic: the ambient coefficient of the material times
    the emission of the ambient lights of the scene.
    */
    CONSTANT_AMBIENT
};

class IndirectIlluminationModelUtil {
  public:
    static const int COUNT = 1;
    /** The bits of no scheme */
    static const int NONE = 0;
    /** The bits of the default configuration: the constant ambient term */
    static const int DEFAULT_MODELS = 1;

    static IndirectIlluminationModel fromCode(int code);
    /** @return the bit of `value` in a set of schemes */
    static int bit(IndirectIlluminationModel value);
    /** Short name used by command lines and GLSL modules: "constantAmbient" */
    /// BORROW (return): string constant; never deleted by the caller.
    static const char *name(IndirectIlluminationModel value);
    /** Inverse of `nameRef`; false when the name is unknown */
    /// BORROW: `nameRef`: valid during the call; never deleted here.
    static bool fromName(const char *nameRef, IndirectIlluminationModel &outValue);
};

#endif
