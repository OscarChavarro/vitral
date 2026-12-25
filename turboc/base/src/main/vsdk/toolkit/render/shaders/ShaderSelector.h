#ifndef __SHADER_SELECTOR__
#define __SHADER_SELECTOR__

class RendererConfiguration;
class Shader;

class ShaderSelector {
public:
    /// BORROW: `qualitySelectionRef`: valid during the call; never deleted here.
    /// OWN (return): new object; the caller deletes it.
    static Shader* select(const RendererConfiguration* qualitySelectionRef);
};

#endif
