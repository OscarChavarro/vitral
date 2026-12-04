#ifndef __PHONG_TEST_SUPPORT__
#define __PHONG_TEST_SUPPORT__

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"
#include "vsdk/toolkit/environment/material/PhongMaterial.h"
#include "vsdk/toolkit/environment/material/ScatteringFrame.h"

// Directions, points and checks shared by the tests of the Phong scattering
// model: conventions, normalization, sampling against density, roulette and
// component masks. Directions leave the surface (`in` back to the light), see
// PhongLobe.

static const Vector3Dd UP(0.0, 0.0, 1.0);

// A deterministic low-discrepancy pair: Hammersley points
// C++ port note: unsigned long indexes (the 1 << 16 points of a case do not
// fit in the 16 bit unsigned int of Turbo C++)
inline double radicalInverse(unsigned long i) {
    double inverse = 0.0;
    double base = 0.5;
    while ( i != 0 ) {
        if ( i & 1UL ) {
            inverse += base;
        }
        base *= 0.5;
        i >>= 1;
    }
    return inverse;
}

inline Vector3Dd unit(double x, double y, double z) {
    return scatteringArithmetic::normalize(Vector3Dd(x, y, z), 1e-6);
}

inline SurfaceShadingPoint pointWithNormal(const Vector3Dd &normal) {
    return SurfaceShadingPoint(normal, TRUE, Vector3Dd(), FALSE);
}

inline void expectColor(double r, double g, double b, const ColorRgb &color) {
    EXPECT_DOUBLE_EQ(r, color.getR());
    EXPECT_DOUBLE_EQ(g, color.getG());
    EXPECT_DOUBLE_EQ(b, color.getB());
}

#endif
