// This is a private header file with template implementations for BSplineCurveAlgorithms

#ifndef __B_SPLINE_CURVE_DATA_CONT__
#define __B_SPLINE_CURVE_DATA_CONT__

#include "vsdk/toolkit/mathCore/numericalAnalysis/polynomial/PolynomialAlgorithms.h"

// Auxiliary structure providing buffers for poles and knots used in evaluation of bspline
// (allocated in the stack), with room for a curve of any dimension up to 3
class _BSplineCurveDataContainer {
private:
    double poles[(PolynomialAlgorithms::MAXIMUM_DEGREE + 1) * (3 + 1)];
    double knots[2 * PolynomialAlgorithms::MAXIMUM_DEGREE];
    double derivatives[3 * 4];

public:
    double* changeDerivatives() { return derivatives; }

    const double* getPoles() const { return poles; }

    double* changePoles() { return poles; }

    const double* getKnots() const { return knots; }

    double* changeKnots() { return knots; }
};

#endif
