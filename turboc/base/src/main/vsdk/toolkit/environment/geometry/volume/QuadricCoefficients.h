#ifndef __QUADRIC_COEFFICIENTS__
#define __QUADRIC_COEFFICIENTS__

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/volume/QuadricSurface.h"

// The ten coefficients of a QuadricSurface by value, for tables that are read
// in the innermost loop of a ray query without visiting the surface object.
// It has the accessors that QuadricRayExpansion reads.
class QuadricCoefficients {
private:
    Vector3Dd square;
    Vector3Dd mixed;
    Vector3Dd linear;
    double constant;

public:
    QuadricCoefficients() : square(), mixed(), linear(), constant(0.0) {}
    explicit QuadricCoefficients(const QuadricSurface& surface) :
        square(surface.squareCoefficients()), mixed(surface.mixedCoefficients()),
        linear(surface.linearCoefficients()), constant(surface.constantCoefficient()) {}

    const Vector3Dd& squareCoefficients() const { return square; }
    const Vector3Dd& mixedCoefficients() const { return mixed; }
    const Vector3Dd& linearCoefficients() const { return linear; }
    double constantCoefficient() const { return constant; }
};

#endif
