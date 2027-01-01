#include "vsdk/toolkit/environment/geometry/surface/nurbs/_NurbsSurfaceModification.h"

#include <cmath>

#include "java/lang/IndexOutOfBoundsException.h"
#include "java/lang/Math.h"

#include "vsdk/toolkit/common/dataStructures/RangedArray.h"
#include "vsdk/toolkit/common/dataStructures/RangedArray2D.h"
#include "vsdk/toolkit/environment/geometry/curve/nurbs/InvalidNurbsSegmentException.h"
#include "vsdk/toolkit/environment/geometry/curve/nurbs/NurbsTolerances.h"
#include "vsdk/toolkit/environment/geometry/surface/nurbs/_NurbsSurfaceData.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/bspline/BSplineBasis.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/bspline/BSplineCurveAlgorithms.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/bspline/BSplineCurveDegreeElevation.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/bspline/BSplineCurveKnotModification.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/bspline/BSplineKnotAlgorithms.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/bspline/BSplineSurfaceAlgorithms.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/bspline/BSplineSurfaceDeformation.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/bspline/BSplineSurfaceKnotModification.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/bspline/InvalidBSplineException.h"

namespace {

/** Poles and weights that an algorithm computes, for a surface with another number of poles in one of the parameters. */
class NewPoles {
private:
    RangedArray2D<Vector3Dd> poles;
    RangedArray2D<double> weights; // empty if the surface is not rational
    bool rational;

public:
    NewPoles(const _NurbsSurfaceData& surface, const int numberOfUPoles, const int numberOfVPoles)
        : poles(1, numberOfUPoles, 1, numberOfVPoles), rational(surface.isRational())
    {
        if (rational) {
            weights = RangedArray2D<double>::filled(1, numberOfUPoles, 1, numberOfVPoles, 0.0);
        }
    }

    NewPoles(const _NurbsSurfaceData& surface, const bool inUDirection, const int numberOfPoles)
        : NewPoles(surface, inUDirection ? numberOfPoles : surface.getNumberOfUPoles(),
              inUDirection ? surface.getNumberOfVPoles() : numberOfPoles)
    {}

    RangedArray2D<Vector3Dd>& changePoles() { return poles; }

    /** The argument of the algorithms: null if the surface is not rational. */
    RangedArray2D<double>* changeWeights() { return rational ? &weights : BSplineSurfaceAlgorithms::noWeights(); }

    /** Takes a pole of the surface, with its weight. */
    void copy(
        const int row, const int column, const _NurbsSurfaceData& surface, const int sourceRow, const int sourceColumn)
    {
        poles(row, column) = surface.getPoles()(sourceRow, sourceColumn);
        if (rational) {
            weights(row, column) = surface.getWeightsArray()(sourceRow, sourceColumn);
        }
    }

    void moveTo(_NurbsSurfaceData& surface)
    {
        surface.setPolesAndWeights(
            static_cast<RangedArray2D<Vector3Dd>&&>(poles), static_cast<RangedArray2D<double>&&>(weights));
    }
};

/** The parameter inside of the domain, or at the knot that it touches. */
double
normalize(const BSplineBasis& basis, const double parameter)
{
    const RangedArray<double>& knots = basis.getKnots();
    int knotIndex = 0;
    double newParameter;
    BSplineKnotAlgorithms::locateParameter(basis.getDegree(), knots, basis.getMultiplicities(), parameter,
        basis.isPeriodic(), knots.getLower(), knots.getUpper(), knotIndex, newParameter);
    return newParameter;
}

/** Knot where the interval of the parameter starts, or the next one if it is equal within the tolerance. It is always after the taken one. */
int
findKnot(const BSplineBasis& basis, const double parameter, const double tolerance, const int takenKnot = -1)
{
    const RangedArray<double>& knots = basis.getKnots();
    int knotIndex = 0;
    double newParameter;
    BSplineKnotAlgorithms::locateParameter(basis.getDegree(), knots, basis.getMultiplicities(), parameter,
        basis.isPeriodic(), knots.getLower(), knots.getUpper(), knotIndex, newParameter);
    return java::Math::max(
        std::abs(knots(knotIndex + 1) - newParameter) <= tolerance ? knotIndex + 1 : knotIndex, takenKnot + 1);
}

/** Makes the multiplicity of a knot equal to the degree, if it is lower. */
void
completeMultiplicity(_NurbsSurfaceData& surface, const bool inUDirection, const int knotIndex)
{
    const BSplineBasis& basis = surface.getBasis(inUDirection);
    const int missing = basis.getDegree() - basis.getMultiplicities()(knotIndex);
    if (missing > 0) {
        _NurbsSurfaceModification::insertKnots(surface, inUDirection,
            RangedArray<double>::filled(1, 1, basis.getKnots()(knotIndex)), RangedArray<int>::filled(1, 1, missing),
            java::Math::ulp(1.), true);
    }
}

/** Cut of a surface in one of its parameters, by steps, because the ones of u and v alternate. */
class DirectionCut {
private:
    _NurbsSurfaceData& surface;
    const bool inUDirection;
    const _NurbsSurfaceModification::Interval& interval;
    double period = 0.0; // null if the direction is not periodic
    double length;
    double start = 0.0; // of the interval, inside of the domain
    int firstKnot = 0;
    int lastKnot = 0;

    int getPoleIndex(const int knotIndex) const
    {
        const BSplineBasis& basis = surface.getBasis(inUDirection);
        return BSplineKnotAlgorithms::getPoleIndex(
                   basis.getDegree(), knotIndex, basis.isPeriodic(), basis.getMultiplicities()) +
            1;
    }

public:
    DirectionCut(
        _NurbsSurfaceData& surface, const bool inUDirection, const _NurbsSurfaceModification::Interval& interval)
        : surface(surface),
          inUDirection(inUDirection),
          interval(interval),
          length(interval.getLast() - interval.getFirst())
    {
        const BSplineBasis& basis = surface.getBasis(inUDirection);
        if (basis.isPeriodic()) {
            period = basis.getKnots().getLast() - basis.getKnots().getFirst();
            if (length - period > NurbsTolerances::PARAMETRIC_CONFUSION) {
                throw InvalidNurbsSegmentException("NurbsSurface::segment");
            }
            length = java::Math::min(length, period);
        } else if (interval.isCut() &&
            std::abs(basis.getKnots().getLast() - normalize(basis, interval.getFirst())) <= interval.getTolerance()) {
            throw InvalidNurbsSegmentException("NurbsSurface::segment: it starts at the end of the surface");
        }
    }

    /** Inserts the ends of the interval in the knots. */
    void insertEnds()
    {
        const BSplineBasis& basis = surface.getBasis(inUDirection);
        start = normalize(basis, interval.getFirst());
        const double endParameter = normalize(basis, interval.getLast());
        if (interval.isCut()) {
            RangedArray<double> endParameters(1, 2);
            endParameters(1) = java::Math::min(start, endParameter);
            endParameters(2) = java::Math::max(start, endParameter);
            _NurbsSurfaceModification::insertKnots(surface, inUDirection, endParameters,
                RangedArray<int>::filled(1, 2, basis.getDegree()), interval.getTolerance(), true);
        }
    }

    /** Finds the knots of the interval, in a surface that starts at it and is not periodic. */
    void findKnots()
    {
        const BSplineBasis& basis = surface.getBasis(inUDirection);
        const double tolerance = interval.getTolerance();
        if (basis.isPeriodic() && interval.isCut()) {
            _NurbsSurfaceModification::setOrigin(
                surface, inUDirection, findKnot(basis, interval.getFirst(), tolerance));
            if (std::abs(basis.getLastParameter() - start) <= tolerance) { // the same iso at the end of the period
                start = basis.getFirstParameter();
            }
            _NurbsSurfaceModification::setNotPeriodic(surface, inUDirection);
        }
        if (!interval.isCut()) {
            firstKnot = 1;
            lastKnot = basis.getKnots().getLength();
            return;
        }
        firstKnot = findKnot(basis, start, tolerance);
        lastKnot = findKnot(basis, start + length, tolerance, firstKnot);
        completeMultiplicity(surface, inUDirection, firstKnot);
        completeMultiplicity(surface, inUDirection, lastKnot);
    }

    int getFirstPole() const { return interval.isCut() ? getPoleIndex(firstKnot) : 1; }

    int getLastPole() const
    {
        const int numberOfPoles = surface.getNumberOfPoles(inUDirection);
        return interval.isCut() ? java::Math::min(getPoleIndex(lastKnot), numberOfPoles) : numberOfPoles;
    }

    /** Leaves only the knots of the interval. The ones of a periodic direction return to the period where it starts. */
    void cutBasis()
    {
        const BSplineBasis& basis = surface.getBasis(inUDirection);
        const int degree = basis.getDegree();
        const int numberOfKnots = lastKnot - firstKnot + 1;
        RangedArray<double> knots(1, numberOfKnots);
        RangedArray<int> multiplicities(1, numberOfKnots);
        for (int knotIndex = 1; knotIndex <= numberOfKnots; knotIndex++) {
            knots(knotIndex) = basis.getKnots()(firstKnot + knotIndex - 1);
            multiplicities(knotIndex) = basis.getMultiplicities()(firstKnot + knotIndex - 1);
        }
        if (interval.isCut()) {
            multiplicities(1) = degree + 1;
            multiplicities(numberOfKnots) = degree + 1;
        }
        const double shift = start - interval.getFirst();
        // a start that only moved to a knot that it touches is in its period
        if (period > 0 && interval.isCut() && length > 0 && std::abs(shift) > period / 2) {
            for (int knotIndex = 2; knotIndex < numberOfKnots; knotIndex++) {
                knots(knotIndex) -= shift;
            }
            knots(1) = interval.getFirst();
            knots(numberOfKnots) = interval.getFirst() + length;
        }
        surface.changeBasis(inUDirection)
            .assign(static_cast<RangedArray<double>&&>(knots), static_cast<RangedArray<int>&&>(multiplicities), degree,
                basis.isPeriodic());
    }
};

} // namespace

bool
_NurbsSurfaceModification::increaseDegree(_NurbsSurfaceData& surface, const bool inUDirection, const int degree)
{
    const BSplineBasis& basis = surface.getBasis(inUDirection);
    const int oldDegree = basis.getDegree();
    if (degree == oldDegree) {
        return false;
    }
    if (degree < oldDegree || degree > BSplineCurveAlgorithms::getMaximumDegree()) {
        throw InvalidBSplineException("NurbsSurface::increaseDegree: bad degree value");
    }

    NewPoles newPoles(surface, inUDirection,
        surface.getNumberOfPoles(inUDirection) +
            (degree - oldDegree) * (basis.getLastKnotIndex() - basis.getFirstKnotIndex()));
    const int numberOfKnots = BSplineCurveDegreeElevation::increaseDegreeCountKnots(
        oldDegree, degree, basis.isPeriodic(), basis.getMultiplicities());
    RangedArray<double> knots(1, numberOfKnots);
    RangedArray<int> multiplicities(1, numberOfKnots);
    BSplineSurfaceKnotModification::increaseDegree(inUDirection, oldDegree, degree, basis.isPeriodic(),
        surface.getPoles(), surface.getWeights(), basis.getKnots(), basis.getMultiplicities(), newPoles.changePoles(),
        newPoles.changeWeights(), knots, multiplicities);

    newPoles.moveTo(surface);
    surface.changeBasis(inUDirection)
        .assign(static_cast<RangedArray<double>&&>(knots), static_cast<RangedArray<int>&&>(multiplicities), degree,
            basis.isPeriodic());
    return true;
}

bool
_NurbsSurfaceModification::insertKnots(_NurbsSurfaceData& surface, const bool inUDirection,
    const RangedArray<double>& newKnots, const RangedArray<int>& newMultiplicities, const double tolerance,
    const bool addMultiplicities)
{
    const BSplineBasis& basis = surface.getBasis(inUDirection);
    int numberOfPoles;
    int numberOfKnots;
    if (!BSplineCurveKnotModification::prepareInsertKnots(basis.getDegree(), basis.isPeriodic(), basis.getKnots(),
            basis.getMultiplicities(), newKnots, &newMultiplicities, numberOfPoles, numberOfKnots, tolerance,
            addMultiplicities)) {
        throw InvalidBSplineException("NurbsSurface::insertKnots");
    }
    if (numberOfPoles == surface.getNumberOfPoles(inUDirection)) {
        return false;
    }

    NewPoles newPoles(surface, inUDirection, numberOfPoles);
    RangedArray<double> knots(1, numberOfKnots);
    RangedArray<int> multiplicities(1, numberOfKnots);
    BSplineSurfaceKnotModification::insertKnots(inUDirection, basis.getDegree(), basis.isPeriodic(), surface.getPoles(),
        surface.getWeights(), basis.getKnots(), basis.getMultiplicities(), newKnots, &newMultiplicities,
        newPoles.changePoles(), newPoles.changeWeights(), knots, multiplicities, tolerance, addMultiplicities);

    newPoles.moveTo(surface);
    surface.changeBasis(inUDirection)
        .assign(static_cast<RangedArray<double>&&>(knots), static_cast<RangedArray<int>&&>(multiplicities),
            basis.getDegree(), basis.isPeriodic());
    return true;
}

bool
_NurbsSurfaceModification::removeKnot(_NurbsSurfaceData& surface, const bool inUDirection, const int knotIndex,
    const int multiplicity, const double tolerance, bool& changed)
{
    changed = false;
    if (multiplicity < 0) {
        return true;
    }

    const BSplineBasis& basis = surface.getBasis(inUDirection);
    const int firstKnot = basis.getFirstKnotIndex();
    const int lastKnot = basis.getLastKnotIndex();
    if (basis.isPeriodic() ? (knotIndex < firstKnot || knotIndex > lastKnot)
                           : (knotIndex <= firstKnot || knotIndex >= lastKnot)) {
        throw java::IndexOutOfBoundsException("NurbsSurface::removeKnot: invalid Index");
    }

    const int numberOfRemovals = basis.getMultiplicities()(knotIndex) - multiplicity;
    if (numberOfRemovals <= 0) {
        return true;
    }

    const int numberOfKnots = basis.getKnots().getLength() - (multiplicity == 0 ? 1 : 0);
    NewPoles newPoles(surface, inUDirection, surface.getNumberOfPoles(inUDirection) - numberOfRemovals);
    RangedArray<double> knots(1, numberOfKnots);
    RangedArray<int> multiplicities(1, numberOfKnots);
    if (!BSplineSurfaceKnotModification::removeKnot(inUDirection, knotIndex, multiplicity, basis.getDegree(),
            basis.isPeriodic(), surface.getPoles(), surface.getWeights(), basis.getKnots(), basis.getMultiplicities(),
            newPoles.changePoles(), newPoles.changeWeights(), knots, multiplicities, tolerance)) {
        return false;
    }

    newPoles.moveTo(surface);
    surface.changeBasis(inUDirection)
        .assign(static_cast<RangedArray<double>&&>(knots), static_cast<RangedArray<int>&&>(multiplicities),
            basis.getDegree(), basis.isPeriodic());
    changed = true;
    return true;
}

void
_NurbsSurfaceModification::reverse(_NurbsSurfaceData& surface, const bool inUDirection)
{
    const BSplineBasis& basis = surface.getBasis(inUDirection);
    const int lastPole = basis.isPeriodic() ? basis.getFlatKnots().getUpper() - basis.getDegree() - 1
                                            : surface.getNumberOfPoles(inUDirection);
    RangedArray2D<Vector3Dd> poles(surface.getPoles());
    BSplineSurfaceKnotModification::reverse(poles, lastPole, inUDirection);
    RangedArray2D<double> weights;
    if (surface.isRational()) {
        weights = surface.getWeightsArray();
        BSplineSurfaceKnotModification::reverse(weights, lastPole, inUDirection);
    }
    surface.setPolesAndWeights(
        static_cast<RangedArray2D<Vector3Dd>&&>(poles), static_cast<RangedArray2D<double>&&>(weights));
    surface.changeBasis(inUDirection).reverse();
}

void
_NurbsSurfaceModification::segment(_NurbsSurfaceData& surface, const Interval& uInterval, const Interval& vInterval)
{
    DirectionCut uCut(surface, true, uInterval);
    DirectionCut vCut(surface, false, vInterval);
    uCut.insertEnds();
    vCut.insertEnds();
    uCut.findKnots();
    vCut.findKnots();

    const int uFirstPole = uCut.getFirstPole();
    const int vFirstPole = vCut.getFirstPole();
    const int numberOfUPoles = uCut.getLastPole() - uFirstPole + 1;
    const int numberOfVPoles = vCut.getLastPole() - vFirstPole + 1;
    NewPoles newPoles(surface, numberOfUPoles, numberOfVPoles);
    for (int row = 1; row <= numberOfUPoles; row++) {
        for (int column = 1; column <= numberOfVPoles; column++) {
            newPoles.copy(row, column, surface, uFirstPole + row - 1, vFirstPole + column - 1);
        }
    }

    newPoles.moveTo(surface);
    uCut.cutBasis();
    vCut.cutBasis();
}

void
_NurbsSurfaceModification::setPeriodic(_NurbsSurfaceData& surface, const bool inUDirection)
{
    surface.changeBasis(inUDirection).makePeriodic();
    const int numberOfUPoles = inUDirection ? surface.getUBasis().getNumberOfFunctions() : surface.getNumberOfUPoles();
    const int numberOfVPoles = inUDirection ? surface.getNumberOfVPoles() : surface.getVBasis().getNumberOfFunctions();
    RangedArray2D<Vector3Dd> poles(surface.getPoles());
    poles.resizeWithTrim(1, numberOfUPoles, 1, numberOfVPoles, true);
    RangedArray2D<double> weights;
    if (surface.isRational()) {
        weights = surface.getWeightsArray();
        weights.resizeWithTrim(1, numberOfUPoles, 1, numberOfVPoles, true);
    }
    surface.setPolesAndWeights(
        static_cast<RangedArray2D<Vector3Dd>&&>(poles), static_cast<RangedArray2D<double>&&>(weights));
}

bool
_NurbsSurfaceModification::setNotPeriodic(_NurbsSurfaceData& surface, const bool inUDirection)
{
    const BSplineBasis& basis = surface.getBasis(inUDirection);
    if (!basis.isPeriodic()) {
        return false;
    }

    int numberOfKnots;
    int numberOfPoles;
    BSplineCurveKnotModification::prepareUnperiodize(
        basis.getDegree(), basis.getMultiplicities(), numberOfKnots, numberOfPoles);
    NewPoles newPoles(surface, inUDirection, numberOfPoles);
    RangedArray<double> knots(1, numberOfKnots);
    RangedArray<int> multiplicities(1, numberOfKnots);
    BSplineSurfaceKnotModification::unperiodize(inUDirection, basis.getDegree(), basis.getMultiplicities(),
        basis.getKnots(), surface.getPoles(), surface.getWeights(), multiplicities, knots, newPoles.changePoles(),
        newPoles.changeWeights());

    newPoles.moveTo(surface);
    surface.changeBasis(inUDirection)
        .assign(static_cast<RangedArray<double>&&>(knots), static_cast<RangedArray<int>&&>(multiplicities),
            basis.getDegree(), false);
    return true;
}

void
_NurbsSurfaceModification::setOrigin(_NurbsSurfaceData& surface, const bool inUDirection, const int knotIndex)
{
    const int offset = surface.changeBasis(inUDirection).moveOrigin(knotIndex) - 1;
    const int numberOfUPoles = surface.getNumberOfUPoles();
    const int numberOfVPoles = surface.getNumberOfVPoles();
    NewPoles newPoles(surface, numberOfUPoles, numberOfVPoles);
    for (int row = 1; row <= numberOfUPoles; row++) {
        for (int column = 1; column <= numberOfVPoles; column++) {
            newPoles.copy(row, column, surface, inUDirection ? (row - 1 + offset) % numberOfUPoles + 1 : row,
                inUDirection ? column : (column - 1 + offset) % numberOfVPoles + 1);
        }
    }
    newPoles.moveTo(surface);
}

bool
_NurbsSurfaceModification::movePoint(_NurbsSurfaceData& surface, const double uParameter, const double vParameter,
    const Vector3Dd& displacement, const int uFirstPole, const int uLastPole, const int vFirstPole, const int vLastPole,
    int& uFirstModifiedPole, int& uLastModifiedPole, int& vFirstModifiedPole, int& vLastModifiedPole)
{
    const int numberOfUPoles = surface.getNumberOfUPoles();
    const int numberOfVPoles = surface.getNumberOfVPoles();
    if (uFirstPole < 1 || uLastPole > numberOfUPoles || uFirstPole > uLastPole || vFirstPole < 1 ||
        vLastPole > numberOfVPoles || vFirstPole > vLastPole) {
        throw java::IndexOutOfBoundsException("NurbsSurface::movePoint: Index and #pole mismatch");
    }

    const BSplineBasis& uBasis = surface.getUBasis();
    const BSplineBasis& vBasis = surface.getVBasis();
    double uNormalizedParameter = uParameter;
    double vNormalizedParameter = vParameter;
    uBasis.normalizeParameter(uNormalizedParameter);
    vBasis.normalizeParameter(vNormalizedParameter);
    RangedArray2D<Vector3Dd> poles(1, numberOfUPoles, 1, numberOfVPoles);
    BSplineSurfaceDeformation::movePoint(uNormalizedParameter, vNormalizedParameter, displacement, uFirstPole,
        uLastPole, vFirstPole, vLastPole, uBasis.getDegree(), vBasis.getDegree(), surface.isRational(),
        surface.getPoles(), surface.getWeightsArray(), uBasis.getFlatKnots(), vBasis.getFlatKnots(), uFirstModifiedPole,
        uLastModifiedPole, vFirstModifiedPole, vLastModifiedPole, poles);
    if (uFirstModifiedPole == 0) {
        return false;
    }
    surface.setPoles(static_cast<RangedArray2D<Vector3Dd>&&>(poles));
    return true;
}
