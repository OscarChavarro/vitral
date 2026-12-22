#ifndef __INDIRECT_ILLUMINATION_SELECTOR__
#define __INDIRECT_ILLUMINATION_SELECTOR__

#include "vsdk/toolkit/render/illumination/IndirectIlluminationComposition.h"

class RendererConfiguration;

/**
Builds the providers of the indirect illumination schemes that a
`RendererConfiguration` sets, as `ShaderSelector` builds its shader.
*/
class IndirectIlluminationSelector {
  public:
    /**
    @return one provider per scheme set in `configuration`, in the order of
    `IndirectIlluminationModel`; a `NoIndirectIlluminationProvider` when no
    scheme is set; the constant ambient term when `configuration` is null
    */
    static IndirectIlluminationComposition select(const RendererConfiguration* configuration);

    /** @return the composition of the bits of `models` (see `IndirectIlluminationModelUtil::bit`) */
    static IndirectIlluminationComposition select(int models);

  private:
    IndirectIlluminationSelector() {}
};

#endif
