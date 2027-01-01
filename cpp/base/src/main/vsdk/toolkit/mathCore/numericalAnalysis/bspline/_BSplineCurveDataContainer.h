// This is a private header file with template implementations for BSplineCurveAlgorithms
// It replaces the deprecated .gxx macro-based approach with modern C++ templates

#ifndef __B_SPLINE_CURVE_DATA_CONTAINER__
#define __B_SPLINE_CURVE_DATA_CONTAINER__

#include "vsdk/toolkit/mathCore/numericalAnalysis/bspline/BSplineCurveAlgorithms.h"

// Auxiliary structure providing buffers for poles and knots used in evaluation of bspline
// (allocated in the stack)
template <int Dimension>
class _BSplineCurveDataContainer {
private:
    double poles[(BSplineCurveAlgorithms::getMaximumDegree() + 1) * (Dimension + 1)];
    double knots[2 * BSplineCurveAlgorithms::getMaximumDegree()];
    double derivatives[Dimension * 4];

public:
    double* changeDerivatives() { return derivatives; }

    const double* getPoles() const { return poles; }

    double* changePoles() { return poles; }

    const double* getKnots() const { return knots; }

    double* changeKnots() { return knots; }
};

#endif
