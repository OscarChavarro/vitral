#include "vsdk/toolkit/environment/geometry/surface/nurbs/_NurbsSurfaceModification.h"

#include <math.h>

#include "java/lang/IndexOutOfBoundsException.h"
#include "java/lang/Math.h"

#include "vsdk/toolkit/common/VSDK.h"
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

/** Poles and weights that an algorithm computes, for a surface with another number of poles in one of the parameters. */
class NewPoles {
private:
    RangedArray2D<Vector3Dd> poles;
    RangedArray2D<double> weights; // empty if the surface is not rational
    BOOLEAN rational;

public:
    NewPoles(const _NurbsSurfaceData& surface, const int numberOfUPoles, const int numberOfVPoles)
        : poles(1, numberOfUPoles, 1, numberOfVPoles), rational(surface.isRational())
    {
        if (rational) {
            weights.resize(1, numberOfUPoles, 1, numberOfVPoles, FALSE);
            weights.init(0.0);
        }
    }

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
        surface.setPolesAndWeights(poles, weights);
    }
};

/** New poles when only the number of the ones of one direction changes. */
class NewDirectionPoles : public NewPoles {
public:
    NewDirectionPoles(const _NurbsSurfaceData& surface, const BOOLEAN inUDirection, const int numberOfPoles)
        : NewPoles(surface, inUDirection ? numberOfPoles : surface.getNumberOfUPoles(),
              inUDirection ? surface.getNumberOfVPoles() : numberOfPoles)
    {}
};

/** The parameter inside of the domain, or at the knot that it touches. */
static double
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
static int
findKnot(const BSplineBasis& basis, const double parameter, const double tolerance, const int takenKnot = -1)
{
    const RangedArray<double>& knots = basis.getKnots();
    int knotIndex = 0;
    double newParameter;
    BSplineKnotAlgorithms::locateParameter(basis.getDegree(), knots, basis.getMultiplicities(), parameter,
        basis.isPeriodic(), knots.getLower(), knots.getUpper(), knotIndex, newParameter);
    return Math::max(
        fabs(knots(knotIndex + 1) - newParameter) <= tolerance ? knotIndex + 1 : knotIndex, takenKnot + 1);
}

/** Makes the multiplicity of a knot equal to the degree, if it is lower. */
static void
completeMultiplicity(_NurbsSurfaceData& surface, const BOOLEAN inUDirection, const int knotIndex)
{
    const BSplineBasis& basis = surface.getBasis(inUDirection);
    const int missing = basis.getDegree() - basis.getMultiplicities()(knotIndex);
    if (missing > 0) {
        _NurbsSurfaceModification::insertKnots(surface, inUDirection,
            RangedArray<double>::filled(1, 1, basis.getKnots()(knotIndex)), RangedArray<int>::filled(1, 1, missing),
            Math::ulp(1.), TRUE);
    }
}

/** Cut of a surface in one of its parameters, by steps, because the ones of u and v alternate. */
class DirectionCut {
private:
    _NurbsSurfaceData& surface;
    const BOOLEAN inUDirection;
    const _NurbsSurfaceModification::Interval& interval;
    double period; // null if the direction is not periodic
    double length;
    double start; // of the interval, inside of the domain
    int firstKnot;
    int lastKnot;

    // Not implemented
    DirectionCut& operator=(const DirectionCut& other);

    int getPoleIndex(const int knotIndex) const
    {
        const BSplineBasis& basis = surface.getBasis(inUDirection);
        return BSplineKnotAlgorithms::getPoleIndex(
                   basis.getDegree(), knotIndex, basis.isPeriodic(), basis.getMultiplicities()) +
            1;
    }

public:
    DirectionCut(
        _NurbsSurfaceData& surface, const BOOLEAN inUDirection, const _NurbsSurfaceModification::Interval& interval)
        : surface(surface),
          inUDirection(inUDirection),
          interval(interval),
          period(0.0),
          length(interval.getLast() - interval.getFirst()),
          start(0.0),
          firstKnot(0),
          lastKnot(0)
    {
        const BSplineBasis& basis = surface.getBasis(inUDirection);
        if (basis.isPeriodic()) {
            period = basis.getKnots().getLast() - basis.getKnots().getFirst();
            if (length - period > NurbsTolerances::PARAMETRIC_CONFUSION) {
                throw InvalidNurbsSegmentException("NurbsSurface::segment");
            }
            length = Math::min(length, period);
        } else if (interval.isCut() &&
            fabs(basis.getKnots().getLast() - normalize(basis, interval.getFirst())) <= interval.getTolerance()) {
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
            endParameters(1) = Math::min(start, endParameter);
            endParameters(2) = Math::max(start, endParameter);
            _NurbsSurfaceModification::insertKnots(surface, inUDirection, endParameters,
                RangedArray<int>::filled(1, 2, basis.getDegree()), interval.getTolerance(), TRUE);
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
            if (fabs(basis.getLastParameter() - start) <= tolerance) { // the same iso at the end of the period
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
        return interval.isCut() ? Math::min(getPoleIndex(lastKnot), numberOfPoles) : numberOfPoles;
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
        if (period > 0 && interval.isCut() && length > 0 && fabs(shift) > period / 2) {
            for (int knotIndex = 2; knotIndex < numberOfKnots; knotIndex++) {
                knots(knotIndex) -= shift;
            }
            knots(1) = interval.getFirst();
            knots(numberOfKnots) = interval.getFirst() + length;
        }
        surface.changeBasis(inUDirection).assign(knots, multiplicities, degree, basis.isPeriodic());
    }
};

BOOLEAN
_NurbsSurfaceModification::increaseDegree(_NurbsSurfaceData& surface, const BOOLEAN inUDirection, const int degree)
{
    const BSplineBasis& basis = surface.getBasis(inUDirection);
    const int oldDegree = basis.getDegree();
    if (degree == oldDegree) {
        return FALSE;
    }
    if (degree < oldDegree || degree > BSplineCurveAlgorithms::getMaximumDegree()) {
        throw InvalidBSplineException("NurbsSurface::increaseDegree: bad degree value");
    }

    NewDirectionPoles newPoles(surface, inUDirection,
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
    surface.changeBasis(inUDirection).assign(knots, multiplicities, degree, basis.isPeriodic());
    return TRUE;
}

BOOLEAN
_NurbsSurfaceModification::insertKnots(_NurbsSurfaceData& surface, const BOOLEAN inUDirection,
    const RangedArray<double>& newKnots, const RangedArray<int>& newMultiplicities, const double tolerance,
    const BOOLEAN addMultiplicities)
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
        return FALSE;
    }

    NewDirectionPoles newPoles(surface, inUDirection, numberOfPoles);
    RangedArray<double> knots(1, numberOfKnots);
    RangedArray<int> multiplicities(1, numberOfKnots);
    BSplineSurfaceKnotModification::insertKnots(inUDirection, basis.getDegree(), basis.isPeriodic(), surface.getPoles(),
        surface.getWeights(), basis.getKnots(), basis.getMultiplicities(), newKnots, &newMultiplicities,
        newPoles.changePoles(), newPoles.changeWeights(), knots, multiplicities, tolerance, addMultiplicities);

    newPoles.moveTo(surface);
    surface.changeBasis(inUDirection).assign(knots, multiplicities, basis.getDegree(), basis.isPeriodic());
    return TRUE;
}

BOOLEAN
_NurbsSurfaceModification::removeKnot(_NurbsSurfaceData& surface, const BOOLEAN inUDirection, const int knotIndex,
    const int multiplicity, const double tolerance, BOOLEAN& changed)
{
    changed = FALSE;
    if (multiplicity < 0) {
        return TRUE;
    }

    const BSplineBasis& basis = surface.getBasis(inUDirection);
    const int firstKnot = basis.getFirstKnotIndex();
    const int lastKnot = basis.getLastKnotIndex();
    if (basis.isPeriodic() ? (knotIndex < firstKnot || knotIndex > lastKnot)
                           : (knotIndex <= firstKnot || knotIndex >= lastKnot)) {
        throw IndexOutOfBoundsException("NurbsSurface::removeKnot: invalid Index");
    }

    const int numberOfRemovals = basis.getMultiplicities()(knotIndex) - multiplicity;
    if (numberOfRemovals <= 0) {
        return TRUE;
    }

    const int numberOfKnots = basis.getKnots().getLength() - (multiplicity == 0 ? 1 : 0);
    NewDirectionPoles newPoles(surface, inUDirection, surface.getNumberOfPoles(inUDirection) - numberOfRemovals);
    RangedArray<double> knots(1, numberOfKnots);
    RangedArray<int> multiplicities(1, numberOfKnots);
    if (!BSplineSurfaceKnotModification::removeKnot(inUDirection, knotIndex, multiplicity, basis.getDegree(),
            basis.isPeriodic(), surface.getPoles(), surface.getWeights(), basis.getKnots(), basis.getMultiplicities(),
            newPoles.changePoles(), newPoles.changeWeights(), knots, multiplicities, tolerance)) {
        return FALSE;
    }

    newPoles.moveTo(surface);
    surface.changeBasis(inUDirection).assign(knots, multiplicities, basis.getDegree(), basis.isPeriodic());
    changed = TRUE;
    return TRUE;
}

void
_NurbsSurfaceModification::reverse(_NurbsSurfaceData& surface, const BOOLEAN inUDirection)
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
    surface.setPolesAndWeights(poles, weights);
    surface.changeBasis(inUDirection).reverse();
}

void
_NurbsSurfaceModification::segment(_NurbsSurfaceData& surface, const Interval& uInterval, const Interval& vInterval)
{
    DirectionCut uCut(surface, TRUE, uInterval);
    DirectionCut vCut(surface, FALSE, vInterval);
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
_NurbsSurfaceModification::setPeriodic(_NurbsSurfaceData& surface, const BOOLEAN inUDirection)
{
    surface.changeBasis(inUDirection).makePeriodic();
    const int numberOfUPoles = inUDirection ? surface.getUBasis().getNumberOfFunctions() : surface.getNumberOfUPoles();
    const int numberOfVPoles = inUDirection ? surface.getNumberOfVPoles() : surface.getVBasis().getNumberOfFunctions();
    RangedArray2D<Vector3Dd> poles(surface.getPoles());
    poles.resizeWithTrim(1, numberOfUPoles, 1, numberOfVPoles, TRUE);
    RangedArray2D<double> weights;
    if (surface.isRational()) {
        weights = surface.getWeightsArray();
        weights.resizeWithTrim(1, numberOfUPoles, 1, numberOfVPoles, TRUE);
    }
    surface.setPolesAndWeights(poles, weights);
}

BOOLEAN
_NurbsSurfaceModification::setNotPeriodic(_NurbsSurfaceData& surface, const BOOLEAN inUDirection)
{
    const BSplineBasis& basis = surface.getBasis(inUDirection);
    if (!basis.isPeriodic()) {
        return FALSE;
    }

    int numberOfKnots;
    int numberOfPoles;
    BSplineCurveKnotModification::prepareUnperiodize(
        basis.getDegree(), basis.getMultiplicities(), numberOfKnots, numberOfPoles);
    NewDirectionPoles newPoles(surface, inUDirection, numberOfPoles);
    RangedArray<double> knots(1, numberOfKnots);
    RangedArray<int> multiplicities(1, numberOfKnots);
    BSplineSurfaceKnotModification::unperiodize(inUDirection, basis.getDegree(), basis.getMultiplicities(),
        basis.getKnots(), surface.getPoles(), surface.getWeights(), multiplicities, knots, newPoles.changePoles(),
        newPoles.changeWeights());

    newPoles.moveTo(surface);
    surface.changeBasis(inUDirection).assign(knots, multiplicities, basis.getDegree(), FALSE);
    return TRUE;
}

void
_NurbsSurfaceModification::setOrigin(_NurbsSurfaceData& surface, const BOOLEAN inUDirection, const int knotIndex)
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

BOOLEAN
_NurbsSurfaceModification::movePoint(_NurbsSurfaceData& surface, const double uParameter, const double vParameter,
    const Vector3Dd& displacement, const int uFirstPole, const int uLastPole, const int vFirstPole, const int vLastPole,
    int& uFirstModifiedPole, int& uLastModifiedPole, int& vFirstModifiedPole, int& vLastModifiedPole)
{
    const int numberOfUPoles = surface.getNumberOfUPoles();
    const int numberOfVPoles = surface.getNumberOfVPoles();
    if (uFirstPole < 1 || uLastPole > numberOfUPoles || uFirstPole > uLastPole || vFirstPole < 1 ||
        vLastPole > numberOfVPoles || vFirstPole > vLastPole) {
        throw IndexOutOfBoundsException("NurbsSurface::movePoint: Index and #pole mismatch");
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
        return FALSE;
    }
    surface.setPoles(poles);
    return TRUE;
}
