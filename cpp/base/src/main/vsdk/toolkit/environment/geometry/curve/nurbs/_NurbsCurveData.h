#ifndef __NURBS_CURVE_DATA__
#define __NURBS_CURVE_DATA__

#include "vsdk/toolkit/common/dataStructures/RangedArray.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/bspline/BSplineBasis.h"

/**
 * What defines a NURBS curve, and nothing else: a basis, a pole for each function of the basis and a weight for each pole.
 *
 * The point of the curve at u is sum(Ni(u) * wi * Pi) / sum(Ni(u) * wi). When all the weights are equal the curve is not
 * rational, and the divisor is constant. This class only keeps the data consistent; _NurbsCurveEvaluation answers questions
 * about the curve, and _NurbsCurveModification changes its basis without changing its shape.
 *
 * The arrays start at 1.
 */
class _NurbsCurveData {
private:
    BSplineBasis basis;
    RangedArray<Vector3Dd> poles;
    RangedArray<double>
        weightsArray; // all of them 1, in memory of BSplineCurveAlgorithms, if the curve is not rational
    bool rational = false;

public:
    /** Without weights. Throws InvalidBSplineException if the data do not define a curve. */
    _NurbsCurveData(const RangedArray<Vector3Dd>& poles, const RangedArray<double>& knots,
        const RangedArray<int>& multiplicities, int degree, bool periodic);

    /**
     * Throws InvalidBSplineException if the data do not define a curve.
     * @param checkRational if it is false, the curve is rational also when all the weights are equal
     */
    _NurbsCurveData(const RangedArray<Vector3Dd>& poles, const RangedArray<double>& weights,
        const RangedArray<double>& knots, const RangedArray<int>& multiplicities, int degree, bool periodic,
        bool checkRational);

    _NurbsCurveData(const _NurbsCurveData& other);
    _NurbsCurveData(_NurbsCurveData&& other) noexcept = default;
    _NurbsCurveData& operator=(const _NurbsCurveData& other) = delete;
    _NurbsCurveData& operator=(_NurbsCurveData&& other) noexcept = default;
    ~_NurbsCurveData() = default;

    const BSplineBasis& getBasis() const { return basis; }

    BSplineBasis& changeBasis() { return basis; }

    const RangedArray<Vector3Dd>& getPoles() const { return poles; }

    int getNumberOfPoles() const { return poles.getLength(); }

    /** The array of weights, also when the curve is not rational: then all of them are 1. */
    const RangedArray<double>& getWeightsArray() const { return weightsArray; }

    /** The array of weights, or null when the curve is not rational. */
    const RangedArray<double>* getWeights() const { return rational ? &weightsArray : nullptr; }

    bool isRational() const { return rational; }

    /** Changes a pole. Throws IndexOutOfBoundsException. */
    void setPole(int index, const Vector3Dd& pole);

    /** Takes as many poles as there were. */
    void setPoles(RangedArray<Vector3Dd>&& value);

    /** Changes a weight. The curve can start or stop being rational. */
    void setWeight(int index, double weight);

    /** Takes the poles and, if the curve is rational, the weights; otherwise the weights are not used. */
    void setPolesAndWeights(RangedArray<Vector3Dd>&& newPoles, RangedArray<double>&& newWeights);

    /** Multiplies the poles by the matrix. */
    void transform(const Matrix4x4d& matrix);

    /** Tells if the basis, the poles and the weights are equal, the poles within the tolerance. */
    bool isEqual(const _NurbsCurveData& other, double tolerance) const;
};

#endif
