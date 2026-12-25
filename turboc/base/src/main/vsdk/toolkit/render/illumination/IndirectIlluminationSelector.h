#ifndef __INDIRECT_ILLUM_SELECTOR__
#define __INDIRECT_ILLUM_SELECTOR__

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/render/illumination/IndirectIlluminationComposition.h"

class RendererConfiguration;

/**
Builds the providers of the indirect illumination schemes that a
`RendererConfiguration` sets, as `ShaderSelector` builds its shader.
*/
class IndirectIlluminationSelector {
  public:
    /**
    @return one provider per scheme set in `configurationRef`, in the order of
    `IndirectIlluminationModel`; a `NoIndirectIlluminationProvider` when no
    scheme is set; the constant ambient term when `configurationRef` is null
    */
    /// BORROW: `configurationRef`: valid during the call; never deleted here.
    static IndirectIlluminationComposition select(const RendererConfiguration* configurationRef);

    /** @return the composition of the bits of `models` (see `IndirectIlluminationModelUtil::bit`) */
    static IndirectIlluminationComposition select(int models);

  private:
    IndirectIlluminationSelector() {}
};

#endif
