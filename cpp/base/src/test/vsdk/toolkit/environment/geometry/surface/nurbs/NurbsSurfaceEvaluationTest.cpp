#include "java/lang/IllegalArgumentException.h"
#include "vsdk/toolkit/environment/geometry/NurbsTestReference.h"
#include "vsdk/toolkit/environment/geometry/curve/nurbs/NurbsCurve.h"
#include "vsdk/toolkit/environment/geometry/surface/nurbs/AlternateSurfaceEvaluation.h"
#include "vsdk/toolkit/environment/geometry/surface/nurbs/DifferentiableSurface.h"
#include "vsdk/toolkit/environment/geometry/surface/nurbs/NurbsSurface.h"
#include "vsdk/toolkit/common/dataStructures/RangedArray.h"
#include "vsdk/toolkit/common/dataStructures/RangedArray2D.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/bspline/InvalidBSplineException.h"

#include <gtest/gtest.h>

#include <cmath>
#include <memory>

namespace
{
constexpr double PI = 3.141592653589793;

void expectNear(const Vector3Dd& expected, const Vector3Dd& value, const char* what)
{
  EXPECT_LE(value.distance(expected), 1e-10 * (1. + expected.length())) << what;
}

/** Calls a function with each pair of directions, and with weights that change in none, one and both of them. */
template <class FunctionType>
void forEachSample(FunctionType function)
{
  for (const NurbsTestDirection& uDirection : getNurbsTestDirections())
  {
    for (const NurbsTestDirection& vDirection : getNurbsTestDirections())
    {
      for (int rationalMode = 0; rationalMode < 4; rationalMode++)
      {
        SCOPED_TRACE(testing::Message() << "degrees " << uDirection.degree << ", " << vDirection.degree << ", periodic " << uDirection.periodic
                                        << ", " << vDirection.periodic << ", rational " << rationalMode);
        const SampleNurbsSurface surface(uDirection, vDirection, (rationalMode & 1) != 0, (rationalMode & 2) != 0);
        function(surface);
      }
    }
  }
}

/** Some of the parameters: all the combinations of the two directions would be too many. */
std::vector<double> getSomeParameters(const RangedArray<double>& flatKnots, const int degree)
{
  const std::vector<double> all = getNurbsTestParameters(flatKnots, degree);
  return {all[1], all[all.size() / 2], all[all.size() - 1]};
}

void expectSecondOrder(const Vector3Dd (&expected)[4][4], const DifferentiableSurface::ValuesUpToSecondDerivative& result)
{
  expectNear(expected[0][0], result.getPoint(), "point");
  expectNear(expected[1][0], result.getFirstDerivativeU(), "derivative u");
  expectNear(expected[0][1], result.getFirstDerivativeV(), "derivative v");
  expectNear(expected[2][0], result.getSecondDerivativeU(), "derivative uu");
  expectNear(expected[0][2], result.getSecondDerivativeV(), "derivative vv");
  expectNear(expected[1][1], result.getMixedDerivativeUV(), "derivative uv");
}

void expectThirdOrder(const Vector3Dd (&expected)[4][4], const DifferentiableSurface::ValuesUpToThirdDerivative& result)
{
  expectSecondOrder(expected, DifferentiableSurface::ValuesUpToSecondDerivative(result.getPoint(), result.getFirstDerivativeU(), result.getFirstDerivativeV(),
                                result.getSecondDerivativeU(), result.getSecondDerivativeV(), result.getMixedDerivativeUV()));
  expectNear(expected[3][0], result.getThirdDerivativeU(), "derivative uuu");
  expectNear(expected[0][3], result.getThirdDerivativeV(), "derivative vvv");
  expectNear(expected[2][1], result.getMixedDerivativeUUV(), "derivative uuv");
  expectNear(expected[1][2], result.getMixedDerivativeUVV(), "derivative uvv");
}

/** Bilinear patch of 4 x 3 x 0, for the values that can be computed by hand. */
class RectangleSurface : public NurbsSurface
{
private:
  static RangedArray2D<Vector3Dd> getRectanglePoles()
  {
    RangedArray2D<Vector3Dd> poles(1, 2, 1, 2);
    poles(1, 1) = Vector3Dd(0., 0., 0.);
    poles(2, 1) = Vector3Dd(4., 0., 0.);
    poles(1, 2) = Vector3Dd(0., 3., 0.);
    poles(2, 2) = Vector3Dd(4., 3., 0.);
    return poles;
  }

public:
  RectangleSurface()
      : NurbsSurface(getRectanglePoles(), NurbsTestDirection::toArray<double>({0., 1.}), NurbsTestDirection::toArray<double>({0., 1.}),
                     NurbsTestDirection::toArray<int>({2, 2}), NurbsTestDirection::toArray<int>({2, 2}), 1, 1)
  {
  }
};

/** Torus of radii 3 and 1: the product of two circles of four arcs. */
class TorusSurface : public NurbsSurface
{
private:
  static double getCircleWeight(const int index) { return index % 2 == 0 ? std::sqrt(0.5) : 1.; }

  static double getCircleCosine(const int index)
  {
    return std::cos((index - 1) * PI / 4.) / getCircleWeight(index);
  }

  static double getCircleSine(const int index)
  {
    return std::sin((index - 1) * PI / 4.) / getCircleWeight(index);
  }

  static RangedArray2D<Vector3Dd> getTorusPoles()
  {
    RangedArray2D<Vector3Dd> poles(1, 9, 1, 9);
    for (int row = 1; row <= 9; row++)
    {
      for (int column = 1; column <= 9; column++)
      {
        const double radius = 3. + getCircleCosine(column);
        poles(row, column)  = Vector3Dd(radius * getCircleCosine(row), radius * getCircleSine(row), getCircleSine(column));
      }
    }
    return poles;
  }

  static RangedArray2D<double> getTorusWeights()
  {
    RangedArray2D<double> weights(1, 9, 1, 9);
    for (int row = 1; row <= 9; row++)
    {
      for (int column = 1; column <= 9; column++)
      {
        weights(row, column) = getCircleWeight(row) * getCircleWeight(column);
      }
    }
    return weights;
  }

  static RangedArray<double> getCircleKnots() { return NurbsTestDirection::toArray<double>({0., 1., 2., 3., 4.}); }

  static RangedArray<int> getCircleMultiplicities() { return NurbsTestDirection::toArray<int>({3, 2, 2, 2, 3}); }

public:
  TorusSurface()
      : NurbsSurface(getTorusPoles(), getTorusWeights(), getCircleKnots(), getCircleKnots(), getCircleMultiplicities(),
                     getCircleMultiplicities(), 2, 2)
  {
  }
};

/** Answers with a fixed value the evaluations whose number of derivatives is the given one, and only these. */
class FixedEvaluation : public AlternateSurfaceEvaluation
{
private:
  int answeredOrder;

public:
  bool rejectsTheSurface = false;
  int  validations       = 0;

  explicit FixedEvaluation(const int answeredOrder) : answeredOrder(answeredOrder) {}

  static Vector3Dd getFixed() { return Vector3Dd(100., 200., 300.); }

  bool tryEvaluatePoint(const double, const double, Vector3Dd& result) override
  {
    result = getFixed();
    return answeredOrder == 0;
  }

  bool tryEvaluateUpToFirstDerivative(const double, const double, DifferentiableSurface::ValuesUpToFirstDerivative& result) override
  {
    result.setFirstDerivativeU(getFixed());
    return answeredOrder == 1;
  }

  bool tryEvaluateUpToSecondDerivative(const double, const double, DifferentiableSurface::ValuesUpToSecondDerivative& result) override
  {
    result.setMixedDerivativeUV(getFixed());
    return answeredOrder == 2;
  }

  bool tryEvaluateUpToThirdDerivative(const double, const double, DifferentiableSurface::ValuesUpToThirdDerivative& result) override
  {
    result.setMixedDerivativeUUV(getFixed());
    return answeredOrder == 3;
  }

  bool tryEvaluateDerivative(const double, const double, const int, const int, Vector3Dd& result) override
  {
    result = getFixed();
    return answeredOrder == 4;
  }

  void validate(const DifferentiableSurface*) override
  {
    validations++;
    if (rejectsTheSurface)
    {
      throw java::IllegalArgumentException("FixedEvaluation");
    }
  }
};
} // namespace

TEST(NurbsSurfaceEvaluationTest, PointsAndDerivativesAreTheOnesOfTheDefinition)
{
  forEachSample([](const NurbsSurface& surface) {
    for (const double uParameter : getSomeParameters(surface.getUKnotSequence(), surface.getUDegree()))
    {
      for (const double vParameter : getSomeParameters(surface.getVKnotSequence(), surface.getVDegree()))
      {
        SCOPED_TRACE(testing::Message() << "at " << uParameter << ", " << vParameter);
        Vector3Dd expected[4][4];
        for (int uOrder = 0; uOrder <= 3; uOrder++)
        {
          for (int vOrder = 0; uOrder + vOrder <= 3; vOrder++)
          {
            expected[uOrder][vOrder] = NurbsTestReference::derivative(surface, uParameter, vParameter, uOrder, vOrder);
            if (uOrder + vOrder > 0)
            {
              expectNear(expected[uOrder][vOrder], surface.evaluateDerivative(uParameter, vParameter, uOrder, vOrder), "derivative");
            }
          }
        }
        expectNear(expected[0][0], surface.evaluatePoint(uParameter, vParameter), "point");
        const DifferentiableSurface::ValuesUpToFirstDerivative result = surface.evaluateUpToFirstDerivative(uParameter, vParameter);
        expectNear(expected[0][0], result.getPoint(), "point of D1");
        expectNear(expected[1][0], result.getFirstDerivativeU(), "derivative u of D1");
        expectNear(expected[0][1], result.getFirstDerivativeV(), "derivative v of D1");
        expectSecondOrder(expected, surface.evaluateUpToSecondDerivative(uParameter, vParameter));
        expectThirdOrder(expected, surface.evaluateUpToThirdDerivative(uParameter, vParameter));
      }
    }
  });
}

TEST(NurbsSurfaceEvaluationTest, DerivativesOfHighOrderInBothDirections)
{
  const std::vector<NurbsTestDirection> directions = getNurbsTestDirections();
  for (int rationalMode = 0; rationalMode < 4; rationalMode++)
  {
    const SampleNurbsSurface surface(directions[2], directions[4], (rationalMode & 1) != 0, (rationalMode & 2) != 0);
    for (int uOrder = 0; uOrder <= 4; uOrder++)
    {
      for (int vOrder = uOrder == 0 ? 1 : 0; vOrder <= 4; vOrder++)
      {
        SCOPED_TRACE(testing::Message() << "rational " << rationalMode << ", orders " << uOrder << ", " << vOrder);
        expectNear(NurbsTestReference::derivative(surface, 1.3, 0.1, uOrder, vOrder), surface.evaluateDerivative(1.3, 0.1, uOrder, vOrder),
                   "derivative");
      }
    }
  }
}

TEST(NurbsSurfaceEvaluationTest, AtTheKnotsTheIntervalAtTheRightIsUsed)
{
  forEachSample([](const NurbsSurface& surface) {
    for (int uKnot = surface.getFirstUKnotIndex(); uKnot < surface.getLastUKnotIndex(); uKnot++)
    {
      const double uParameter = surface.getUKnot(uKnot);
      const double vParameter = surface.getVKnot(surface.getLastVKnotIndex() - 1);
      SCOPED_TRACE(testing::Message() << "at " << uParameter << ", " << vParameter);
      const DifferentiableSurface::ValuesUpToFirstDerivative result = surface.evaluateUpToFirstDerivative(uParameter, vParameter);
      expectNear(NurbsTestReference::derivative(surface, uParameter, vParameter, 0, 0), result.getPoint(), "point");
      expectNear(NurbsTestReference::derivative(surface, uParameter, vParameter, 1, 0), result.getFirstDerivativeU(), "derivative u");
      expectNear(NurbsTestReference::derivative(surface, uParameter, vParameter, 0, 1), result.getFirstDerivativeV(), "derivative v");
      expectNear(NurbsTestReference::derivative(surface, uParameter, vParameter, 1, 1), surface.evaluateDerivative(uParameter, vParameter, 1, 1),
                 "derivative uv");
    }
  });
}

TEST(NurbsSurfaceEvaluationTest, LocalEvaluationUsesThePolynomialsOfThePatch)
{
  forEachSample([](const NurbsSurface& surface) {
    const int uFirst = surface.getFirstUKnotIndex();
    const int vLast  = surface.getLastVKnotIndex();
    const int uSpan  = NurbsTestReference::findSpanOfKnot(surface.getUKnotSequence(), surface.getUKnot(uFirst));
    const int vSpan  = NurbsTestReference::findSpanOfKnot(surface.getVKnotSequence(), surface.getVKnot(vLast - 1));
    // The corner at the end of the first interval of u and at the start of the last one of v, and a point inside
    for (const double share : {0., 0.4})
    {
      const double uParameter = surface.getUKnot(uFirst + 1) - share * (surface.getUKnot(uFirst + 1) - surface.getUKnot(uFirst));
      const double vParameter = surface.getVKnot(vLast - 1) + share * (surface.getVKnot(vLast) - surface.getVKnot(vLast - 1));
      SCOPED_TRACE(testing::Message() << "at " << uParameter << ", " << vParameter);
      Vector3Dd expected[4][4];
      for (int uOrder = 0; uOrder <= 3; uOrder++)
      {
        for (int vOrder = 0; uOrder + vOrder <= 3; vOrder++)
        {
          expected[uOrder][vOrder] = NurbsTestReference::derivativeInSpan(surface, uSpan, vSpan, uParameter, vParameter, uOrder, vOrder);
        }
      }
      Vector3Dd point, derivativeU, derivativeV, derivativeUU, derivativeVV, derivativeUV, derivativeUUU, derivativeVVV, derivativeUUV, derivativeUVV;
      expectNear(expected[0][0], surface.evaluateLocalPoint(uParameter, vParameter, uFirst, uFirst + 1, vLast - 1, vLast), "point");
      surface.computeLocalPoint(uParameter, vParameter, uFirst, uFirst + 1, vLast - 1, vLast, point);
      expectNear(expected[0][0], point, "point of D0");
      surface.computeLocalUpToFirstDerivative(uParameter, vParameter, uFirst, uFirst + 1, vLast - 1, vLast, point, derivativeU, derivativeV);
      expectNear(expected[1][0], derivativeU, "derivative u of D1");
      expectNear(expected[0][1], derivativeV, "derivative v of D1");
      surface.computeLocalUpToSecondDerivative(uParameter, vParameter, uFirst, uFirst + 1, vLast - 1, vLast, point, derivativeU, derivativeV,
                                               derivativeUU, derivativeVV, derivativeUV);
      expectSecondOrder(expected, DifferentiableSurface::ValuesUpToSecondDerivative(point, derivativeU, derivativeV, derivativeUU, derivativeVV, derivativeUV));
      surface.computeLocalUpToThirdDerivative(uParameter, vParameter, uFirst, uFirst + 1, vLast - 1, vLast, point, derivativeU, derivativeV,
                                              derivativeUU, derivativeVV, derivativeUV, derivativeUUU, derivativeVVV, derivativeUUV,
                                              derivativeUVV);
      expectSecondOrder(expected, DifferentiableSurface::ValuesUpToSecondDerivative(point, derivativeU, derivativeV, derivativeUU, derivativeVV, derivativeUV));
      expectNear(expected[3][0], derivativeUUU, "derivative uuu");
      expectNear(expected[0][3], derivativeVVV, "derivative vvv");
      expectNear(expected[2][1], derivativeUUV, "derivative uuv");
      expectNear(expected[1][2], derivativeUVV, "derivative uvv");
      expectNear(expected[1][1], surface.evaluateLocalDerivative(uParameter, vParameter, uFirst, uFirst + 1, vLast - 1, vLast, 1, 1),
                 "local derivative");
    }
  });
}

TEST(NurbsSurfaceEvaluationTest, APeriodicDirectionRepeats)
{
  const std::vector<NurbsTestDirection> directions = getNurbsTestDirections();
  const SampleNurbsSurface              surface(directions[6], directions[7], true, true);
  EXPECT_EQ(surface.getUPeriod(), 4.);
  EXPECT_EQ(surface.getVPeriod(), 4.);
  EXPECT_TRUE(surface.isUClosed());
  EXPECT_TRUE(surface.isVClosed());
  Vector3Dd expected[4][4];
  for (int uOrder = 0; uOrder <= 3; uOrder++)
  {
    for (int vOrder = 0; uOrder + vOrder <= 3; vOrder++)
    {
      expected[uOrder][vOrder] = NurbsTestReference::derivative(surface, 2.3, 3.4, uOrder, vOrder);
    }
  }
  for (const int uPeriods : {-2, 0, 1})
  {
    for (const int vPeriods : {-1, 0, 3})
    {
      SCOPED_TRACE(testing::Message() << "periods " << uPeriods << ", " << vPeriods);
      double uParameter = 2.3 + 4. * uPeriods;
      double vParameter = 3.4 + 4. * vPeriods;
      expectNear(expected[0][0], surface.evaluatePoint(uParameter, vParameter), "point");
      expectNear(expected[1][1], surface.evaluateDerivative(uParameter, vParameter, 1, 1), "derivative uv");
      expectSecondOrder(expected, surface.evaluateUpToSecondDerivative(uParameter, vParameter));
      expectThirdOrder(expected, surface.evaluateUpToThirdDerivative(uParameter, vParameter));
      surface.normalizeParameters(uParameter, vParameter);
      EXPECT_NEAR(uParameter, 2.3, 1e-14);
      EXPECT_NEAR(vParameter, 3.4, 1e-14);
    }
  }
}

TEST(NurbsSurfaceEvaluationTest, WrongArgumentsOfTheEvaluationThrow)
{
  const RectangleSurface surface;
  EXPECT_THROW(surface.evaluateDerivative(0.5, 0.5, 0, 0), java::IllegalArgumentException);
  EXPECT_THROW(surface.evaluateDerivative(0.5, 0.5, -1, 2), java::IllegalArgumentException);
  EXPECT_THROW(surface.evaluateDerivative(0.5, 0.5, 2, -1), java::IllegalArgumentException);
  EXPECT_THROW(surface.evaluateLocalPoint(0.5, 0.5, 1, 1, 1, 2), InvalidBSplineException);
  EXPECT_THROW(surface.evaluateLocalPoint(0.5, 0.5, 1, 2, 2, 2), InvalidBSplineException);
  EXPECT_THROW(surface.hasUContinuityOrder(-1), java::IllegalArgumentException);
}

TEST(NurbsSurfaceEvaluationTest, ATorusIsExact)
{
  const TorusSurface torus;
  EXPECT_TRUE(torus.isUClosed());
  EXPECT_TRUE(torus.isVClosed());
  for (int uSample = 0; uSample < 20; uSample++)
  {
    for (int vSample = 0; vSample < 20; vSample++)
    {
      const DifferentiableSurface::ValuesUpToFirstDerivative result = torus.evaluateUpToFirstDerivative(uSample / 5., vSample / 5.);
      const Vector3Dd                    point  = result.getPoint();
      const double                       ringDistance = std::sqrt(point.x() * point.x() + point.y() * point.y()) - 3.;
      EXPECT_NEAR(ringDistance * ringDistance + point.z() * point.z(), 1., 1e-14);
      // The normal goes to the circle of the centers
      const Vector3Dd normal = result.getFirstDerivativeU().crossProduct(result.getFirstDerivativeV()).normalized();
      const double    scale  = 3. / (ringDistance + 3.);
      const Vector3Dd center(point.x() * scale, point.y() * scale, 0.);
      EXPECT_NEAR(normal.dotProduct(point.subtract(center)), 1., 1e-13);
    }
  }
}

TEST(NurbsSurfaceEvaluationTest, ClosedOnlyInTheDirectionWhoseEndsAreEqual)
{
  RectangleSurface surface;
  EXPECT_FALSE(surface.isUClosed());
  EXPECT_FALSE(surface.isVClosed());
  surface.setPole(2, 1, surface.getPole(1, 1));
  surface.setPole(2, 2, surface.getPole(1, 2));
  EXPECT_TRUE(surface.isUClosed());
  EXPECT_FALSE(surface.isVClosed());
}

TEST(NurbsSurfaceEvaluationTest, IsoparametricCurvesAreInTheSurface)
{
  forEachSample([](const NurbsSurface& surface) {
    const double                      uParameter = getNurbsTestParameters(surface.getUKnotSequence(), surface.getUDegree())[1];
    const double                      vParameter = getNurbsTestParameters(surface.getVKnotSequence(), surface.getVDegree())[2];
    const std::unique_ptr<NurbsCurve> curveAtU(surface.getUIsoparametricCurve(uParameter));
    const std::unique_ptr<NurbsCurve> curveAtV(surface.getVIsoparametricCurve(vParameter));
    EXPECT_EQ(curveAtU->getDegree(), surface.getVDegree());
    EXPECT_EQ(curveAtU->isPeriodic(), surface.isVPeriodic());
    EXPECT_EQ(curveAtV->getDegree(), surface.getUDegree());
    EXPECT_EQ(curveAtV->isPeriodic(), surface.isUPeriodic());
    for (const double parameter : getNurbsTestParameters(surface.getVKnotSequence(), surface.getVDegree()))
    {
      expectNear(surface.evaluatePoint(uParameter, parameter), curveAtU->evaluatePoint(parameter), "curve at u");
    }
    for (const double parameter : getNurbsTestParameters(surface.getUKnotSequence(), surface.getUDegree()))
    {
      expectNear(surface.evaluatePoint(parameter, vParameter), curveAtV->evaluatePoint(parameter), "curve at v");
    }
  });
}

TEST(NurbsSurfaceEvaluationTest, ResolutionLimitsTheDistanceBetweenPoints)
{
  forEachSample([](const NurbsSurface& sample) {
    const std::unique_ptr<NurbsSurface> surface(sample.copy());
    double                              uTolerance = 0.;
    double                              vTolerance = 0.;
    surface->computeParametricTolerance(0.01, uTolerance, vTolerance);
    ASSERT_GT(uTolerance, 0.);
    ASSERT_GT(vTolerance, 0.);
    double uSpeed = 0.;
    double vSpeed = 0.;
    for (const double uParameter : getNurbsTestParameters(surface->getUKnotSequence(), surface->getUDegree()))
    {
      for (const double vParameter : getNurbsTestParameters(surface->getVKnotSequence(), surface->getVDegree()))
      {
        const DifferentiableSurface::ValuesUpToFirstDerivative result = surface->evaluateUpToFirstDerivative(uParameter, vParameter);
        uSpeed                                    = std::fmax(uSpeed, result.getFirstDerivativeU().length());
        vSpeed                                    = std::fmax(vSpeed, result.getFirstDerivativeV().length());
      }
    }
    EXPECT_LE(uSpeed * uTolerance, 0.01 * (1. + 1e-12));
    EXPECT_LE(vSpeed * vTolerance, 0.01 * (1. + 1e-12));
  });
}

TEST(NurbsSurfaceEvaluationTest, ResolutionIsExchangedWithTheParameters)
{
  forEachSample([](const NurbsSurface& surface) {
    const std::unique_ptr<NurbsSurface> original(surface.copy());
    const std::unique_ptr<NurbsSurface> exchanged(surface.copy());
    double                              uTolerance, vTolerance, exchangedUTolerance, exchangedVTolerance;
    original->computeParametricTolerance(0.01, uTolerance, vTolerance);
    exchanged->exchangeUV();
    exchanged->computeParametricTolerance(0.01, exchangedUTolerance, exchangedVTolerance);
    EXPECT_NEAR(uTolerance, exchangedVTolerance, 1e-12 * uTolerance);
    EXPECT_NEAR(vTolerance, exchangedUTolerance, 1e-12 * vTolerance);
  });
}

TEST(NurbsSurfaceEvaluationTest, ResolutionIsComputedAgainAfterAChange)
{
  RectangleSurface surface;
  // The distance is shared by both parameters, that can change at the same time in perpendicular directions
  const double     distanceShare = std::sqrt(0.5);
  double           uTolerance, vTolerance;
  surface.computeParametricTolerance(1., uTolerance, vTolerance);
  EXPECT_DOUBLE_EQ(uTolerance, distanceShare / 4.);
  EXPECT_DOUBLE_EQ(vTolerance, distanceShare / 3.);
  surface.exchangeUV();
  surface.computeParametricTolerance(1., uTolerance, vTolerance);
  EXPECT_DOUBLE_EQ(uTolerance, distanceShare / 3.);
  EXPECT_DOUBLE_EQ(vTolerance, distanceShare / 4.);
}

TEST(NurbsSurfaceEvaluationTest, ContinuityIsTheLowestOfBothDirections)
{
  const std::vector<NurbsTestDirection> directions = getNurbsTestDirections();
  const SampleNurbsSurface              surface(directions[2], directions[3], false, false); // C1 and C2
  EXPECT_EQ(surface.getContinuity(), CONTINUITY_C1);
  EXPECT_FALSE(surface.hasUContinuityOrder(2));
  EXPECT_TRUE(surface.hasVContinuityOrder(2));
  EXPECT_EQ(surface.getUKnotDistribution(), KNOT_DISTRIBUTION_NON_UNIFORM);
  EXPECT_EQ(surface.getVKnotDistribution(), KNOT_DISTRIBUTION_UNIFORM);
  double uFirst, uLast, vFirst, vLast;
  surface.computeBounds(uFirst, uLast, vFirst, vLast);
  EXPECT_EQ(uFirst, 0.);
  EXPECT_EQ(uLast, 3.);
  EXPECT_EQ(vFirst, 3.); // without full multiplicity the domain is not the one of the knots
  EXPECT_EQ(vLast, 6.);

  int firstKnot, lastKnot;
  surface.locateUParameter(1.7, 1e-9, firstKnot, lastKnot);
  EXPECT_EQ(firstKnot, 2);
  EXPECT_EQ(lastKnot, 3);
  surface.locateUParameter(1.7, 1e-9, firstKnot, lastKnot, true);
  EXPECT_EQ(firstKnot, 5);
  surface.locateVParameter(5., 1e-9, firstKnot, lastKnot);
  EXPECT_EQ(firstKnot, 6);
  EXPECT_EQ(lastKnot, 6);
}

TEST(NurbsSurfaceEvaluationTest, TheAlternateEvaluationIsAskedFirst)
{
  const std::vector<NurbsTestDirection> directions = getNurbsTestDirections();
  for (int answeredOrder = -1; answeredOrder <= 4; answeredOrder++)
  {
    SampleNurbsSurface surface(directions[2], directions[1], true, false);
    FixedEvaluation    alternate(answeredOrder);
    surface.setAlternateEvaluation(&alternate);
    EXPECT_EQ(alternate.validations, 1);
    const auto expectAnswer = [&](const int order, const int uOrder, const int vOrder, const Vector3Dd& value) {
      expectNear(order == answeredOrder ? FixedEvaluation::getFixed() : NurbsTestReference::derivative(surface, 0.4, 0.3, uOrder, vOrder),
                 value, "value");
    };
    expectAnswer(0, 0, 0, surface.evaluatePoint(0.4, 0.3));
    expectAnswer(1, 1, 0, surface.evaluateUpToFirstDerivative(0.4, 0.3).getFirstDerivativeU());
    expectAnswer(2, 1, 1, surface.evaluateUpToSecondDerivative(0.4, 0.3).getMixedDerivativeUV());
    expectAnswer(3, 2, 1, surface.evaluateUpToThirdDerivative(0.4, 0.3).getMixedDerivativeUUV());
    expectAnswer(4, 2, 2, surface.evaluateDerivative(0.4, 0.3, 2, 2));
  }
}

TEST(NurbsSurfaceEvaluationTest, TheAlternateEvaluationIsForgottenWithTheShape)
{
  RectangleSurface surface;
  FixedEvaluation  alternate(0);
  surface.setAlternateEvaluation(&alternate);
  const std::unique_ptr<NurbsSurface> copy(surface.copy());
  surface.increaseDegree(1, 1); // it changes nothing
  EXPECT_TRUE(surface.hasAlternateEvaluation());
  surface.setPole(1, 1, Vector3Dd(9., 9., 9.));
  EXPECT_FALSE(surface.hasAlternateEvaluation());
  expectNear(Vector3Dd(9., 9., 9.), surface.evaluatePoint(0., 0.), "point");
  EXPECT_EQ(copy->getAlternateEvaluation(), &alternate);
  EXPECT_EQ(copy->getPole(1, 1).x(), 0.);

  alternate.rejectsTheSurface = true;
  EXPECT_THROW(surface.setAlternateEvaluation(&alternate), java::IllegalArgumentException);
  EXPECT_FALSE(surface.hasAlternateEvaluation());
}
