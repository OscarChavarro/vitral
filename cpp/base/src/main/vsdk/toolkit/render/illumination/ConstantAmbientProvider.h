#ifndef __CONSTANT_AMBIENT_PROVIDER__
#define __CONSTANT_AMBIENT_PROVIDER__

#include "vsdk/toolkit/render/illumination/IndirectIlluminationProvider.h"

/**
The classical ambient heuristic of the Whitted illumination model: a
constant irradiance, the sum of the emissions of the ambient lights of the
scene, scattered by the ambient coefficient of `SimpleMaterial`. It does
not depend on the point, its normal or its visibility.

GLSL counterpart: `etc/glslShaders/indirectIllumination/constantAmbient.glsl`.
*/
class ConstantAmbientProvider : public IndirectIlluminationProvider {
  public:
    ConstantAmbientProvider() {}
    virtual ~ConstantAmbientProvider() {}

    /** @return the sum of the emissions of the ambient lights of the query */
    virtual ColorRgb evaluateIrradiance(const IndirectIlluminationQuery& query) const override;
    virtual IndirectIlluminationReflectance getReflectance() const override;
    virtual bool includesDirectDiffuse() const override;
    /// BORROW (return): string constant; never deleted by the caller.
    virtual const char* getName() const override;
    /// OWN (return): new object; the caller deletes it.
    virtual IndirectIlluminationProvider* copy() const override;
};

#endif
