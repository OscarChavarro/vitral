#ifndef __NO_INDIRECT_ILLUMINATION_PROVIDER__
#define __NO_INDIRECT_ILLUMINATION_PROVIDER__

#include "vsdk/toolkit/render/illumination/IndirectIlluminationProvider.h"

/**
No indirect illumination: the ambient heuristic is disabled and only the
direct lights (and the reflected and transmitted rays) light the scene.

GLSL counterpart: `etc/glslShaders/indirectIllumination/noIndirectIllumination.glsl`.
*/
class NoIndirectIlluminationProvider : public IndirectIlluminationProvider {
  public:
    NoIndirectIlluminationProvider() {}
    virtual ~NoIndirectIlluminationProvider() {}

    /** @return black */
    virtual ColorRgb evaluateIrradiance(const IndirectIlluminationQuery& query) const override;
    virtual IndirectIlluminationReflectance getReflectance() const override;
    virtual bool includesDirectDiffuse() const override;
    /// BORROW (return): string constant; never deleted by the caller.
    virtual const char* getName() const override;
    /// OWN (return): new object; the caller deletes it.
    virtual IndirectIlluminationProvider* copy() const override;
};

#endif
