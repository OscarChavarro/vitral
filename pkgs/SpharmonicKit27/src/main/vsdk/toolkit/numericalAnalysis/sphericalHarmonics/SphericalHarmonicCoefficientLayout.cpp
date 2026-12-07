#include <stdlib.h>
#include "vsdk/toolkit/numericalAnalysis/sphericalHarmonics/SphericalHarmonicCoefficientLayout.h"

SphericalHarmonicCoefficientLayout::SphericalHarmonicCoefficientLayout(
    int bandwidth) :
    bandwidth(bandwidth)
{
}

int
SphericalHarmonicCoefficientLayout::getBandwidth() const
{
    return bandwidth;
}

/**
bandwidth * bandwidth: one per pair (m, l) with |m| <= l < bandwidth.
*/
int
SphericalHarmonicCoefficientLayout::getNumberOfCoefficients() const
{
    return bandwidth * bandwidth;
}

/**
Index of f(m, l), for |m| <= l < bandwidth (negative m included).
*/
int
SphericalHarmonicCoefficientLayout::getIndex(int m, int l) const
{
    int bigL;

    bigL = bandwidth - 1;

    if ( m >= 0 ) {
        return (m * (bigL + 1) - ((m * (m - 1)) / 2) + (l - m));
    }
    return (((bigL * (bigL + 3)) / 2) + 1 +
            ((bigL + m) * (bigL + m + 1) / 2) + (l - abs(m)));
}
