#ifndef __NURBS_SURFACE_DATA__
#define __NURBS_SURFACE_DATA__

#include "vsdk/toolkit/common/dataStructures/RangedArray.h"
#include "vsdk/toolkit/common/dataStructures/RangedArray2D.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/bspline/BSplineBasis.h"

/**
 * What defines a NURBS surface, and nothing else: a basis for each parameter, a grid of poles and a weight for each pole.
 *
 * The point of the surface at (u, v) is sum(Ni(u) * Nj(v) * wij * Pij) / sum(Ni(u) * Nj(v) * wij). The row of a pole is the
 * index of its function of u, and the column the one of its function of v. This class only keeps the data consistent;
 * _NurbsSurfaceEvaluation answers questions about the surface, and _NurbsSurfaceModification changes its bases.
 *
 * The arrays start at 1. Where a method works in one of the two directions, `inUDirection` chooses it.
 */
class _NurbsSurfaceData {
private:
    BSplineBasis uBasis;
    BSplineBasis vBasis;
    RangedArray2D<Vector3Dd> poles;
    RangedArray2D<double>
        weightsArray; // all of them 1, in memory of BSplineSurfaceAlgorithms, if the surface is not rational
    bool uRational = false;
    bool vRational = false;

    void prepareWeightChange();
    void updateRational();

public:
    /** Without weights. Throws InvalidBSplineException if the data do not define a surface. */
    _NurbsSurfaceData(const RangedArray2D<Vector3Dd>& poles, const RangedArray<double>& uKnots,
        const RangedArray<double>& vKnots, const RangedArray<int>& uMultiplicities,
        const RangedArray<int>& vMultiplicities, int uDegree, int vDegree, bool uPeriodic, bool vPeriodic);

    /** Throws InvalidBSplineException if the data do not define a surface. */
    _NurbsSurfaceData(const RangedArray2D<Vector3Dd>& poles, const RangedArray2D<double>& weights,
        const RangedArray<double>& uKnots, const RangedArray<double>& vKnots, const RangedArray<int>& uMultiplicities,
        const RangedArray<int>& vMultiplicities, int uDegree, int vDegree, bool uPeriodic, bool vPeriodic);

    _NurbsSurfaceData(const _NurbsSurfaceData& other);
    _NurbsSurfaceData(_NurbsSurfaceData&& other) noexcept = default;
    _NurbsSurfaceData& operator=(const _NurbsSurfaceData& other) = delete;
    _NurbsSurfaceData& operator=(_NurbsSurfaceData&& other) noexcept = default;
    ~_NurbsSurfaceData() = default;

    const BSplineBasis& getUBasis() const { return uBasis; }

    const BSplineBasis& getVBasis() const { return vBasis; }

    const BSplineBasis& getBasis(const bool inUDirection) const { return inUDirection ? uBasis : vBasis; }

    BSplineBasis& changeBasis(const bool inUDirection) { return inUDirection ? uBasis : vBasis; }

    const RangedArray2D<Vector3Dd>& getPoles() const { return poles; }

    int getNumberOfUPoles() const { return poles.getColLength(); }

    int getNumberOfVPoles() const { return poles.getRowLength(); }

    int getNumberOfPoles(const bool inUDirection) const
    {
        return inUDirection ? getNumberOfUPoles() : getNumberOfVPoles();
    }

    /** The grid of weights, also when the surface is not rational: then all of them are 1. */
    const RangedArray2D<double>& getWeightsArray() const { return weightsArray; }

    /** The grid of weights, or null when the surface is not rational. */
    const RangedArray2D<double>* getWeights() const { return isRational() ? &weightsArray : nullptr; }

    /** Tells if the weights change along the rows. */
    bool isURational() const { return uRational; }

    /** Tells if the weights change along the columns. */
    bool isVRational() const { return vRational; }

    bool isRational() const { return uRational || vRational; }

    void setPole(int uIndex, int vIndex, const Vector3Dd& pole);

    /** Changes poles of a row (the ones with the same index of u) or of a column, in the range of the array. */
    void setPoleLine(bool isRow, int index, const RangedArray<Vector3Dd>& lineValues);

    /** Changes a weight. The surface can start or stop being rational. */
    void setWeight(int uIndex, int vIndex, double weight);

    /** Changes weights of a row (the ones with the same index of u) or of a column, in the range of the array. */
    void setWeightLine(bool isRow, int index, const RangedArray<double>& lineValues);

    /** Takes as many poles as there were. */
    void setPoles(RangedArray2D<Vector3Dd>&& value);

    /** Takes the poles and, if the surface is rational, the weights; otherwise the weights are not used. */
    void setPolesAndWeights(RangedArray2D<Vector3Dd>&& newPoles, RangedArray2D<double>&& newWeights);

    /** The parameters u and v change their places. */
    void exchangeUV();

    /** Multiplies the poles by the matrix. */
    void transform(const Matrix4x4d& matrix);
};

#endif
