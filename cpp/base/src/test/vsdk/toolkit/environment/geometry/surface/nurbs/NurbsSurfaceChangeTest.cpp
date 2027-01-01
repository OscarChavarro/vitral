#include "java/lang/IndexOutOfBoundsException.h"
#include "java/util/NoSuchElementException.h"
#include "vsdk/toolkit/environment/geometry/NurbsTestReference.h"
#include "vsdk/toolkit/environment/geometry/curve/nurbs/InvalidNurbsSegmentException.h"
#include "vsdk/toolkit/environment/geometry/surface/nurbs/NurbsSurface.h"
#include "vsdk/toolkit/common/dataStructures/RangedArray.h"
#include "vsdk/toolkit/common/dataStructures/RangedArray2D.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/bspline/InvalidBSplineException.h"

#include <gtest/gtest.h>

#include <memory>

namespace
{
constexpr double TOLERANCE = 1e-9;

const NurbsTestDirection QUADRATIC{2, {0., 1., 3.}, {3, 1, 3}, false};
const NurbsTestDirection CUBIC{3, {0., 1., 2., 3., 4.}, {4, 1, 1, 1, 4}, false};
const NurbsTestDirection PERIODIC_CUBIC{3, {0., 1., 2., 3., 4., 5.}, {1, 1, 1, 1, 1, 1}, true};

struct Bounds
{
  double uFirst, uLast, vFirst, vLast;

  explicit Bounds(const NurbsSurface& surface) { surface.computeBounds(uFirst, uLast, vFirst, vLast); }

  Bounds(const double uFirst, const double uLast, const double vFirst, const double vLast)
      : uFirst(uFirst), uLast(uLast), vFirst(vFirst), vLast(vLast)
  {
  }
};

/** Both surfaces have the same points in a rectangle of the parameters. */
void expectSameShape(const NurbsSurface& expected, const NurbsSurface& surface, const Bounds& bounds)
{
  double greatestDistance = 0.;
  for (int uSample = 0; uSample <= 14; uSample++)
  {
    for (int vSample = 0; vSample <= 14; vSample++)
    {
      const double uParameter = bounds.uFirst + (bounds.uLast - bounds.uFirst) * uSample / 14.;
      const double vParameter = bounds.vFirst + (bounds.vLast - bounds.vFirst) * vSample / 14.;
      const double distance   = surface.evaluatePoint(uParameter, vParameter).distance(expected.evaluatePoint(uParameter, vParameter));
      if (!(distance <= greatestDistance))
      {
        greatestDistance = distance;
      }
    }
  }
  EXPECT_LE(greatestDistance, TOLERANCE);
}

void expectSameShape(const NurbsSurface& expected, const NurbsSurface& surface)
{
  expectSameShape(expected, surface, Bounds(expected));
}

/**
 * Surface with a direction under test, that is the one of u or the one of v, and its operations: each test is the same for both.
 * The other direction is quadratic.
 */
class DirectionSurface : public SampleNurbsSurface
{
public:
  const bool inU;

  DirectionSurface(const NurbsTestDirection& direction, const bool inU, const int rationalMode)
      : SampleNurbsSurface(inU ? direction : QUADRATIC, inU ? QUADRATIC : direction, (rationalMode & 1) != 0, (rationalMode & 2) != 0),
        inU(inU)
  {
  }

  int getDegree() const { return inU ? getUDegree() : getVDegree(); }
  int getNumberOfPoles() const { return inU ? getNumberOfUPoles() : getNumberOfVPoles(); }
  int getNumberOfKnots() const { return inU ? getNumberOfUKnots() : getNumberOfVKnots(); }
  double getKnot(const int index) const { return inU ? getUKnot(index) : getVKnot(index); }
  int getMultiplicity(const int index) const { return inU ? getUMultiplicity(index) : getVMultiplicity(index); }
  const RangedArray<double>& getFlatKnots() const { return inU ? getUKnotSequence() : getVKnotSequence(); }
  bool isPeriodic() const { return inU ? isUPeriodic() : isVPeriodic(); }
  double getFirst() const { return inU ? Bounds(*this).uFirst : Bounds(*this).vFirst; }
  double getLast() const { return inU ? Bounds(*this).uLast : Bounds(*this).vLast; }

  /** The point of a parameter of the direction, and of a fixed one of the other. */
  Vector3Dd evaluate(const double parameter) const { return inU ? evaluatePoint(parameter, 0.7) : evaluatePoint(0.7, parameter); }

  /** The bounds, with another interval in the direction. */
  Bounds getBoundsWith(const double first, const double last) const
  {
    const Bounds bounds(*this);
    return inU ? Bounds(first, last, bounds.vFirst, bounds.vLast) : Bounds(bounds.uFirst, bounds.uLast, first, last);
  }

  void increase(const int degree) { inU ? increaseDegree(degree, 2) : increaseDegree(2, degree); }

  void insert(const double parameter, const int multiplicity, const bool addMultiplicities = true)
  {
    inU ? insertUKnot(parameter, multiplicity, 0., addMultiplicities) : insertVKnot(parameter, multiplicity, 0., addMultiplicities);
  }

  bool remove(const int index, const int multiplicity, const double tolerance)
  {
    return inU ? removeUKnot(index, multiplicity, tolerance) : removeVKnot(index, multiplicity, tolerance);
  }

  void increaseMultiplicities(const int first, const int last, const int multiplicity)
  {
    inU ? increaseUMultiplicity(first, last, multiplicity) : increaseVMultiplicity(first, last, multiplicity);
  }

  void incrementMultiplicities(const int first, const int last, const int step)
  {
    inU ? incrementUMultiplicity(first, last, step) : incrementVMultiplicity(first, last, step);
  }

  void reverse() { inU ? reverseU() : reverseV(); }

  double getReversed(const double parameter) const { return inU ? getUReversedParameter(parameter) : getVReversedParameter(parameter); }

  void cut(const double first, const double last, const bool onlyIfNeeded = false)
  {
    const Bounds bounds = getBoundsWith(first, last);
    onlyIfNeeded ? checkAndSegment(bounds.uFirst, bounds.uLast, bounds.vFirst, bounds.vLast)
                 : segment(bounds.uFirst, bounds.uLast, bounds.vFirst, bounds.vLast);
  }

  void setPeriodic() { inU ? setUPeriodic() : setVPeriodic(); }
  void setNotPeriodic() { inU ? setUNotPeriodic() : setVNotPeriodic(); }
  void setOrigin(const int index) { inU ? setUOrigin(index) : setVOrigin(index); }
  void setKnot(const int index, const double value) { inU ? setUKnot(index, value) : setVKnot(index, value); }
  void setKnot(const int index, const double value, const int multiplicity)
  {
    inU ? setUKnot(index, value, multiplicity) : setVKnot(index, value, multiplicity);
  }
  void setKnots(const RangedArray<double>& values) { inU ? setUKnots(values) : setVKnots(values); }
};

/** Calls a function with the arguments of a DirectionSurface: each direction as u and as v, without weights and with them. */
template <class FunctionType>
void forEachSample(const std::vector<NurbsTestDirection>& directions, FunctionType function)
{
  for (const NurbsTestDirection& direction : directions)
  {
    for (const bool inU : {true, false})
    {
      for (int rationalMode = 0; rationalMode < 4; rationalMode++)
      {
        SCOPED_TRACE(testing::Message() << "degree " << direction.degree << ", periodic " << direction.periodic << ", in "
                                        << (inU ? "u" : "v") << ", rational " << rationalMode);
        function(direction, inU, rationalMode);
      }
    }
  }
}
} // namespace

TEST(NurbsSurfaceChangeTest, IncreaseDegreeKeepsTheShape)
{
  forEachSample({getNurbsTestDirections()[2], CUBIC, PERIODIC_CUBIC}, [](const NurbsTestDirection& direction, const bool inU, const int rationalMode) {
    const DirectionSurface original(direction, inU, rationalMode);
    DirectionSurface       surface(direction, inU, rationalMode);
    surface.increase(5);
    EXPECT_EQ(surface.getDegree(), 5);
    EXPECT_EQ(surface.getNumberOfKnots(), original.getNumberOfKnots());
    EXPECT_EQ(surface.getMultiplicity(2), original.getMultiplicity(2) + 2);
    EXPECT_EQ(surface.isURational(), original.isURational());
    EXPECT_EQ(surface.isVRational(), original.isVRational());
    expectSameShape(original, surface);
    EXPECT_THROW(surface.increase(4), InvalidBSplineException);
    EXPECT_THROW(surface.increase(NurbsSurface::getMaximumDegree() + 1), InvalidBSplineException);
  });
}

TEST(NurbsSurfaceChangeTest, InsertedKnotsCanBeRemoved)
{
  forEachSample(getNurbsTestDirections(), [](const NurbsTestDirection& direction, const bool inU, const int rationalMode) {
    const DirectionSurface original(direction, inU, rationalMode);
    DirectionSurface       surface(direction, inU, rationalMode);
    const double           parameter = surface.getFirst() + 0.37 * (surface.getLast() - surface.getFirst());
    surface.insert(parameter, direction.degree);
    EXPECT_EQ(surface.getNumberOfPoles(), original.getNumberOfPoles() + direction.degree);
    expectSameShape(original, surface);

    int knotIndex = 1;
    while (surface.getKnot(knotIndex) != parameter)
    {
      knotIndex++;
    }
    EXPECT_TRUE(surface.remove(knotIndex, 0, TOLERANCE));
    EXPECT_EQ(surface.getNumberOfKnots(), original.getNumberOfKnots());
    ASSERT_EQ(surface.getNumberOfPoles(), original.getNumberOfPoles());
    expectSameShape(original, surface);
  });
}

TEST(NurbsSurfaceChangeTest, RemoveKnotOnlyChangesTheShapeWithinTheTolerance)
{
  forEachSample({CUBIC}, [](const NurbsTestDirection& direction, const bool inU, const int rationalMode) {
    DirectionSurface surface(direction, inU, rationalMode);
    EXPECT_FALSE(surface.remove(3, 0, 1e-3));
    EXPECT_EQ(surface.getNumberOfKnots(), 5);
    expectSameShape(DirectionSurface(direction, inU, rationalMode), surface);
    EXPECT_TRUE(surface.remove(3, 1, 0.)); // it has that multiplicity already
    EXPECT_TRUE(surface.remove(3, -1, 0.));
    EXPECT_TRUE(surface.remove(3, 0, 1000.));
    EXPECT_EQ(surface.getNumberOfKnots(), 4);
    EXPECT_EQ(surface.getNumberOfPoles(), 6);
    EXPECT_THROW(surface.remove(1, 0, 1000.), java::IndexOutOfBoundsException);
    EXPECT_THROW(surface.remove(4, 0, 1000.), java::IndexOutOfBoundsException);
  });
}

TEST(NurbsSurfaceChangeTest, MultiplicitiesAreAddedOrReached)
{
  forEachSample({CUBIC}, [](const NurbsTestDirection& direction, const bool inU, const int rationalMode) {
    DirectionSurface surface(direction, inU, rationalMode);
    surface.insert(2., 1, false);
    EXPECT_EQ(surface.getMultiplicity(3), 1);
    surface.insert(2., 1, true);
    EXPECT_EQ(surface.getMultiplicity(3), 2);
    surface.incrementMultiplicities(2, 4, 1);
    EXPECT_EQ(surface.getMultiplicity(2), 2);
    EXPECT_EQ(surface.getMultiplicity(3), 3);
    EXPECT_EQ(surface.getMultiplicity(4), 2);
    inU ? surface.increaseUMultiplicity(2, 3) : surface.increaseVMultiplicity(2, 3);
    EXPECT_EQ(surface.getMultiplicity(2), 3);
    surface.increaseMultiplicities(2, 4, 3);
    EXPECT_EQ(inU ? surface.getUKnotDistribution() : surface.getVKnotDistribution(), KNOT_DISTRIBUTION_PIECEWISE_BEZIER);
    expectSameShape(DirectionSurface(direction, inU, rationalMode), surface);
    EXPECT_THROW(surface.insert(-1., 1), InvalidBSplineException);
    EXPECT_THROW(surface.insert(5., 1), InvalidBSplineException);
  });
}

TEST(NurbsSurfaceChangeTest, ReverseGoesThroughTheSamePoints)
{
  forEachSample(getNurbsTestDirections(), [](const NurbsTestDirection& direction, const bool inU, const int rationalMode) {
    const DirectionSurface original(direction, inU, rationalMode);
    DirectionSurface       surface(direction, inU, rationalMode);
    surface.reverse();
    for (const double parameter : getNurbsTestParameters(original.getFlatKnots(), direction.degree))
    {
      EXPECT_LE(surface.evaluate(original.getReversed(parameter)).distance(original.evaluate(parameter)), TOLERANCE) << parameter;
    }
    surface.reverse();
    expectSameShape(original, surface);
  });
}

TEST(NurbsSurfaceChangeTest, ExchangeUVTransposesTheSurface)
{
  const SampleNurbsSurface original(CUBIC, PERIODIC_CUBIC, true, false);
  SampleNurbsSurface       surface(CUBIC, PERIODIC_CUBIC, true, false);
  surface.exchangeUV();
  EXPECT_TRUE(surface.isUPeriodic());
  EXPECT_FALSE(surface.isVPeriodic());
  EXPECT_EQ(surface.isURational(), original.isVRational());
  EXPECT_EQ(surface.isVRational(), original.isURational());
  for (const double uParameter : {0.3, 2., 3.9})
  {
    for (const double vParameter : {0.1, 2.5, 4.8})
    {
      EXPECT_LE(surface.evaluatePoint(vParameter, uParameter).distance(original.evaluatePoint(uParameter, vParameter)), TOLERANCE);
    }
  }
  surface.exchangeUV();
  expectSameShape(original, surface);
}

TEST(NurbsSurfaceChangeTest, SegmentKeepsTheShapeOfTheInterval)
{
  forEachSample(getNurbsTestDirections(), [](const NurbsTestDirection& direction, const bool inU, const int rationalMode) {
    const DirectionSurface original(direction, inU, rationalMode);
    const double           first     = original.getFirst();
    const double           length    = original.getLast() - first;
    const double           ends[][2] = {{0.2, 0.7}, {0., 0.5}, {0.5, 1.}, {0., 1.}};
    for (const double* const interval : ends)
    {
      const double start = first + interval[0] * length;
      const double end   = first + interval[1] * length;
      SCOPED_TRACE(testing::Message() << "from " << start << " to " << end);
      DirectionSurface surface(direction, inU, rationalMode);
      surface.cut(start, end);
      EXPECT_FALSE(surface.isPeriodic());
      EXPECT_NEAR(surface.getFirst(), start, 1e-14);
      EXPECT_NEAR(surface.getLast(), end, 1e-14);
      EXPECT_EQ(surface.getMultiplicity(1), direction.degree + 1);
      expectSameShape(original, surface, original.getBoundsWith(start, end));
    }
  });
}

TEST(NurbsSurfaceChangeTest, SegmentOfAPeriodicDirectionCanCrossTheSeam)
{
  forEachSample({PERIODIC_CUBIC}, [](const NurbsTestDirection& direction, const bool inU, const int rationalMode) {
    const DirectionSurface original(direction, inU, rationalMode);
    DirectionSurface       surface(direction, inU, rationalMode);
    EXPECT_THROW(surface.cut(0., 5.1), InvalidNurbsSegmentException);
    EXPECT_THROW(surface.cut(2., 1.), InvalidNurbsSegmentException);
    expectSameShape(original, surface);

    surface.cut(3.5, 6.5);
    EXPECT_NEAR(surface.getLast() - surface.getFirst(), 3., 1e-14);
    expectSameShape(original, surface, original.getBoundsWith(3.5, 6.5));

    DirectionSurface whole(direction, inU, rationalMode);
    whole.cut(0., 5., true);
    EXPECT_TRUE(whole.isPeriodic()); // it is not cut
    expectSameShape(original, whole);
  });
}

TEST(NurbsSurfaceChangeTest, SegmentOfAPeriodicDirectionKeepsTheParameters)
{
  const double ends[][2] = {{1., 3.}, {5., 7.}, {6., 8.}, {6.3, 9.1}, {7.2, 12.2}, {10., 15.}, {-2., 1.}, {-4.5, -2.5}, {-5., 0.}};
  forEachSample({PERIODIC_CUBIC}, [&](const NurbsTestDirection& direction, const bool inU, const int rationalMode) {
    const DirectionSurface original(direction, inU, rationalMode);
    for (const double* const interval : ends)
    {
      for (const bool onlyIfNeeded : {false, true})
      {
        SCOPED_TRACE(testing::Message() << "from " << interval[0] << " to " << interval[1]);
        DirectionSurface surface(direction, inU, rationalMode);
        surface.cut(interval[0], interval[1], onlyIfNeeded);
        EXPECT_FALSE(surface.isPeriodic());
        EXPECT_NEAR(surface.getFirst(), interval[0], 1e-14);
        EXPECT_NEAR(surface.getLast(), interval[1], 1e-14);
        expectSameShape(original, surface, original.getBoundsWith(interval[0], interval[1]));
      }
    }
  });
}

TEST(NurbsSurfaceChangeTest, SegmentThatStartsAtTheFirstKnotWithinTheToleranceStaysInItsPeriod)
{
  forEachSample({PERIODIC_CUBIC}, [](const NurbsTestDirection& direction, const bool inU, const int rationalMode) {
    const DirectionSurface original(direction, inU, rationalMode);
    for (const double start : {-1e-10, 0., 1e-10})
    {
      SCOPED_TRACE(testing::Message() << "from " << start);
      DirectionSurface surface(direction, inU, rationalMode);
      const Bounds     bounds = original.getBoundsWith(start, 2.5);
      surface.segment(bounds.uFirst, bounds.uLast, bounds.vFirst, bounds.vLast, 1e-9, 1e-9);
      EXPECT_NEAR(surface.getFirst(), 0., 2e-10);
      EXPECT_NEAR(surface.getLast(), 2.5, 2e-10);
      for (const double parameter : {0.1, 1.2, 2.4})
      {
        EXPECT_LE(surface.evaluate(parameter).distance(original.evaluate(parameter)), 1e-8) << parameter;
      }
    }
  });
}

TEST(NurbsSurfaceChangeTest, MultiplicitiesOfKnotsOutOfTheDomainAreRejected)
{
  // the knots of the domain of the third one are the ones from 4 to 7
  for (const NurbsTestDirection& direction : {CUBIC, PERIODIC_CUBIC, getNurbsTestDirections()[3]})
  {
    forEachSample({direction}, [](const NurbsTestDirection& sample, const bool inU, const int rationalMode) {
      DirectionSurface surface(sample, inU, rationalMode);
      const int        first = inU ? surface.getFirstUKnotIndex() : surface.getFirstVKnotIndex();
      const int        last  = inU ? surface.getLastUKnotIndex() : surface.getLastVKnotIndex();
      for (const int index : {-1, 0, first - 1, last + 1, last + 20})
      {
        EXPECT_THROW(inU ? surface.increaseUMultiplicity(index, 2) : surface.increaseVMultiplicity(index, 2), java::IndexOutOfBoundsException);
        EXPECT_THROW(surface.incrementMultiplicities(index, index, 1), java::IndexOutOfBoundsException);
      }
      EXPECT_THROW(surface.increaseMultiplicities(first, last + 1, 2), java::IndexOutOfBoundsException);
      EXPECT_THROW(surface.incrementMultiplicities(first - 1, last, 1), java::IndexOutOfBoundsException);
      expectSameShape(DirectionSurface(sample, inU, rationalMode), surface);
      surface.increaseMultiplicities(first, last, 2);
      EXPECT_EQ(surface.getMultiplicity(first + 1), 2);
      expectSameShape(DirectionSurface(sample, inU, rationalMode), surface);
    });
  }
}

TEST(NurbsSurfaceChangeTest, WeightsOutOfTheGridAreRejected)
{
  for (const bool rational : {false, true})
  {
    const SampleNurbsSurface surface(QUADRATIC, CUBIC, rational, rational); // 4 rows and 7 columns
    EXPECT_NO_THROW(surface.getWeight(4, 7));
    EXPECT_THROW(surface.getWeight(0, 1), java::IndexOutOfBoundsException);
    EXPECT_THROW(surface.getWeight(5, 1), java::IndexOutOfBoundsException);
    EXPECT_THROW(surface.getWeight(1, 0), java::IndexOutOfBoundsException);
    EXPECT_THROW(surface.getWeight(1, 8), java::IndexOutOfBoundsException);
  }
}

TEST(NurbsSurfaceChangeTest, APeriodicDirectionCanBeOpenedAndClosedAgain)
{
  forEachSample({PERIODIC_CUBIC}, [](const NurbsTestDirection& direction, const bool inU, const int rationalMode) {
    const DirectionSurface original(direction, inU, rationalMode);
    DirectionSurface       surface(direction, inU, rationalMode);
    surface.setNotPeriodic();
    EXPECT_FALSE(surface.isPeriodic());
    expectSameShape(original, surface);
    surface.setNotPeriodic();
    expectSameShape(original, surface);
    surface.setPeriodic();
    EXPECT_TRUE(surface.isPeriodic());
    EXPECT_EQ(surface.getNumberOfPoles(), original.getNumberOfPoles());
    expectSameShape(original, surface);
  });
}

TEST(NurbsSurfaceChangeTest, OriginMovesToAnotherKnot)
{
  forEachSample({PERIODIC_CUBIC}, [](const NurbsTestDirection& direction, const bool inU, const int rationalMode) {
    const DirectionSurface original(direction, inU, rationalMode);
    for (int knotIndex = 1; knotIndex <= 6; knotIndex++)
    {
      DirectionSurface surface(direction, inU, rationalMode);
      surface.setOrigin(knotIndex);
      EXPECT_EQ(surface.getFirst(), knotIndex - 1.);
      EXPECT_EQ(surface.getNumberOfPoles(), original.getNumberOfPoles());
      expectSameShape(original, surface, original.getBoundsWith(0., 10.));
    }
    DirectionSurface surface(direction, inU, rationalMode);
    EXPECT_THROW(surface.setOrigin(0), java::IndexOutOfBoundsException);
    EXPECT_THROW(surface.setOrigin(7), java::IndexOutOfBoundsException);
    DirectionSurface open(CUBIC, inU, rationalMode);
    EXPECT_THROW(open.setOrigin(2), java::NoSuchElementException);
  });
}

TEST(NurbsSurfaceChangeTest, KnotsChangeTheParameter)
{
  forEachSample({CUBIC}, [](const NurbsTestDirection& direction, const bool inU, const int rationalMode) {
    const DirectionSurface original(direction, inU, rationalMode);
    DirectionSurface       surface(direction, inU, rationalMode);
    surface.setKnots(NurbsTestDirection::toArray<double>({10., 12., 14., 16., 18.}));
    for (const double parameter : {0., 0.7, 2.2, 4.})
    {
      EXPECT_LE(surface.evaluate(10. + 2. * parameter).distance(original.evaluate(parameter)), TOLERANCE);
    }
    surface.setKnot(2, 13.);
    EXPECT_EQ(surface.getKnot(2), 13.);
    EXPECT_EQ(surface.getFlatKnots()(5), 13.);
    surface.setKnot(2, 11., 3);
    EXPECT_EQ(surface.getKnot(2), 11.);
    EXPECT_EQ(surface.getMultiplicity(2), 3);

    RangedArray<double> someKnots(3, 4);
    someKnots(3) = 13.;
    someKnots(4) = 17.;
    surface.setKnots(someKnots);
    EXPECT_EQ(surface.getKnot(2), 11.);
    EXPECT_EQ(surface.getKnot(3), 13.);
    EXPECT_EQ(surface.getKnot(4), 17.);

    EXPECT_THROW(surface.setKnot(2, 13.), InvalidBSplineException);
    EXPECT_THROW(surface.setKnot(0, 1.), java::IndexOutOfBoundsException);
    EXPECT_THROW(surface.setKnot(6, 20.), java::IndexOutOfBoundsException);
    EXPECT_THROW(surface.setKnots(NurbsTestDirection::toArray<double>({0., 1., 1., 3., 4.})), InvalidBSplineException);
    EXPECT_THROW(surface.setKnots(NurbsTestDirection::toArray<double>({10., 12., 14., 16., 18., 20.})), java::IndexOutOfBoundsException);
    someKnots(3) = 11.; // the one of the knot 2
    EXPECT_THROW(surface.setKnots(someKnots), InvalidBSplineException);
    EXPECT_EQ(surface.getKnot(3), 13.);
  });
}

TEST(NurbsSurfaceChangeTest, KnotsThatDecreaseAreRejected)
{
  SampleNurbsSurface surface(CUBIC, CUBIC, false, false);
  EXPECT_THROW(surface.setUKnots(NurbsTestDirection::toArray<double>({0., 2., 1., 3., 4.})), InvalidBSplineException);
  EXPECT_THROW(surface.setVKnots(NurbsTestDirection::toArray<double>({4., 3., 2., 1., 0.})), InvalidBSplineException);
}

TEST(NurbsSurfaceChangeTest, PolesAndWeightsOfAPoint)
{
  SampleNurbsSurface surface(QUADRATIC, CUBIC, false, false);
  EXPECT_EQ(surface.getWeights(), nullptr);
  surface.setPole(2, 3, Vector3Dd(1., 2., 3.), 4.);
  EXPECT_EQ(surface.getPole(2, 3).z(), 3.);
  EXPECT_EQ(surface.getWeight(2, 3), 4.);
  EXPECT_EQ(surface.getWeight(3, 2), 1.);
  EXPECT_TRUE(surface.isURational());
  EXPECT_TRUE(surface.isVRational());
  EXPECT_LE(surface.evaluatePoint(0.6, 1.3).distance(NurbsTestReference::derivative(surface, 0.6, 1.3, 0, 0)), TOLERANCE);
  surface.setWeight(2, 3, 1.);
  EXPECT_FALSE(surface.isURational());
  EXPECT_FALSE(surface.isVRational());

  EXPECT_THROW(surface.setWeight(0, 1, 2.), java::IndexOutOfBoundsException);
  EXPECT_THROW(surface.setWeight(1, 8, 2.), java::IndexOutOfBoundsException);
  EXPECT_THROW(surface.setWeight(1, 1, 0.), InvalidBSplineException);
  EXPECT_THROW(surface.setWeight(1, 1, -1.), InvalidBSplineException);
}

TEST(NurbsSurfaceChangeTest, SetPoleOutOfTheGridIsRejected)
{
  SampleNurbsSurface surface(QUADRATIC, CUBIC, false, false);
  EXPECT_THROW(surface.setPole(1, 8, Vector3Dd(0., 0., 0.)), java::IndexOutOfBoundsException);
  EXPECT_THROW(surface.setPole(2, 0, Vector3Dd(0., 0., 0.)), java::IndexOutOfBoundsException);
}

TEST(NurbsSurfaceChangeTest, RowsAndColumnsOfPolesAndWeights)
{
  SampleNurbsSurface           surface(QUADRATIC, CUBIC, false, false); // 4 rows and 7 columns
  const RangedArray<Vector3Dd> row    = RangedArray<Vector3Dd>::filled(1, 7, Vector3Dd(1., 1., 1.));
  const RangedArray<Vector3Dd> column = RangedArray<Vector3Dd>::filled(2, 3, Vector3Dd(2., 2., 2.));
  surface.setPoleRow(1, row, RangedArray<double>::filled(1, 7, 2.));
  EXPECT_EQ(surface.getPole(1, 7).x(), 1.);
  EXPECT_EQ(surface.getWeight(1, 7), 2.);
  EXPECT_FALSE(surface.isURational()); // all the weights of each row are equal
  EXPECT_TRUE(surface.isVRational());
  const Vector3Dd kept = surface.getPole(4, 5);
  surface.setPoleColumn(5, column, RangedArray<double>::filled(2, 3, 3.));
  EXPECT_EQ(surface.getPole(1, 5).x(), 1.);
  EXPECT_EQ(surface.getPole(2, 5).x(), 2.);
  EXPECT_EQ(surface.getPole(3, 5).x(), 2.);
  EXPECT_EQ(surface.getPole(4, 5).distance(kept), 0.);
  EXPECT_EQ(surface.getWeight(3, 5), 3.);
  EXPECT_TRUE(surface.isURational());

  EXPECT_THROW(surface.setPoleRow(0, row), java::IndexOutOfBoundsException);
  EXPECT_THROW(surface.setPoleRow(5, row), java::IndexOutOfBoundsException);
  EXPECT_THROW(surface.setPoleColumn(8, column), java::IndexOutOfBoundsException);
  EXPECT_THROW(surface.setPoleColumn(1, row), InvalidBSplineException); // longer than a column
  EXPECT_THROW(surface.setWeightRow(1, RangedArray<double>::filled(1, 7, 0.)), InvalidBSplineException);
  EXPECT_THROW(surface.setWeightColumn(0, RangedArray<double>::filled(1, 4, 2.)), java::IndexOutOfBoundsException);
}

TEST(NurbsSurfaceChangeTest, ConstructorsRejectDataThatDoNotMatch)
{
  const SampleNurbsSurface sample(QUADRATIC, CUBIC, false, false);
  const auto               build = [&](const RangedArray2D<Vector3Dd>& poles, const RangedArray2D<double>& weights) {
    NurbsSurface(poles, weights, QUADRATIC.getKnots(), CUBIC.getKnots(), QUADRATIC.getMultiplicities(), CUBIC.getMultiplicities(), 2, 3);
  };
  RangedArray2D<double> weights = RangedArray2D<double>::filled(1, 4, 1, 7, 2.);
  EXPECT_NO_THROW(build(sample.getPoles(), weights));
  EXPECT_THROW(build(sample.getPoles(), RangedArray2D<double>::filled(1, 3, 1, 7, 2.)), InvalidBSplineException);
  EXPECT_THROW(build(sample.getPoles(), RangedArray2D<double>::filled(1, 4, 1, 6, 2.)), InvalidBSplineException);
  weights(4, 7) = 0.;
  EXPECT_THROW(build(sample.getPoles(), weights), InvalidBSplineException);
  const Vector3Dd origin(0., 0., 0.);
  weights(4, 7) = 2.;
  EXPECT_THROW(build(RangedArray2D<Vector3Dd>::filled(1, 5, 1, 7, origin), weights), InvalidBSplineException);
  EXPECT_THROW(build(RangedArray2D<Vector3Dd>::filled(1, 4, 1, 8, origin), weights), InvalidBSplineException);
}

TEST(NurbsSurfaceChangeTest, TransformMovesEveryPoint)
{
  const Matrix4x4d matrix = Matrix4x4d().translation(1., -2., 3.).multiply(Matrix4x4d().scale(2., 3., -1.));
  forEachSample(getNurbsTestDirections(), [&](const NurbsTestDirection& direction, const bool inU, const int rationalMode) {
    const DirectionSurface original(direction, inU, rationalMode);
    DirectionSurface       surface(direction, inU, rationalMode);
    surface.transform(matrix);
    for (const double parameter : getNurbsTestParameters(original.getFlatKnots(), direction.degree))
    {
      EXPECT_LE(surface.evaluate(parameter).distance(matrix.multiply(original.evaluate(parameter))), TOLERANCE) << parameter;
    }
  });
}

TEST(NurbsSurfaceChangeTest, ACopyIsIndependent)
{
  forEachSample({CUBIC}, [](const NurbsTestDirection& direction, const bool inU, const int rationalMode) {
    DirectionSurface                    surface(direction, inU, rationalMode);
    const std::unique_ptr<NurbsSurface> copy(surface.copy());
    surface.setPole(1, 1, Vector3Dd(50., 50., 50.), 9.);
    surface.increaseDegree(5, 5);
    expectSameShape(DirectionSurface(direction, inU, rationalMode), *copy);
  });
}
