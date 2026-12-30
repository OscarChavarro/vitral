package vsdk.toolkit.environment.material;

/**
Schemes of indirect illumination that a `RendererConfiguration` can combine
(see doc/agents/commonMaterialPlan.md). Each scheme is a bit of
`RendererConfiguration.getIndirectIlluminationModels`; the renderers add the
contributions of the schemes that are set, in the order of this enumeration.
No scheme set means no indirect illumination at all.

To add a scheme: add a constant here, its bit and names in
`IndirectIlluminationModelUtil`, an `IndirectIlluminationProvider` subclass
with its case in `IndirectIlluminationSelector.select`, and a GLSL module
of the `indirectIllumination` slot in `etc/glslShaders/indirectIllumination`.
*/
public enum IndirectIlluminationModel {
    /**
    The classical heuristic: the ambient coefficient of the material times
    the emission of the ambient lights of the scene.
    */
    CONSTANT_AMBIENT
}
