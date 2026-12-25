#ifndef __NO_INDIRECT_ILLUM_PROVIDER__
#define __NO_INDIRECT_ILLUM_PROVIDER__

#include "vsdk/toolkit/common/VSDK.h"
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
    virtual ColorRgb evaluateIrradiance(const IndirectIlluminationQuery& query) const;
    virtual IndirectIlluminationReflectance::Value getReflectance() const;
    virtual BOOLEAN includesDirectDiffuse() const;
    /// BORROW (return): string constant; never deleted by the caller.
    virtual const char* getName() const;
    /// OWN (return): new object; the caller deletes it.
    virtual IndirectIlluminationProvider* copy() const;
};

#endif
