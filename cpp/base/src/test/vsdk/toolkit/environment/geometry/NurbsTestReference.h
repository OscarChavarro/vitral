#ifndef __NURBS_TEST_REFERENCE__
#define __NURBS_TEST_REFERENCE__

#include "vsdk/toolkit/common/dataStructures/RangedArray.h"
#include "vsdk/toolkit/common/dataStructures/RangedArray2D.h"
#include "vsdk/toolkit/environment/geometry/curve/nurbs/NurbsCurve.h"
#include "vsdk/toolkit/environment/geometry/surface/nurbs/NurbsSurface.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"

#include <vector>

/** Degree and knots of a curve, or of one of the parameters of a surface. */
struct NurbsTestDirection
{
  int                 degree;
  std::vector<double> knotValues;
  std::vector<int>    multiplicityValues;
  bool                periodic;

  int getNumberOfPoles() const
  {
    int total = periodic ? -multiplicityValues.back() : -degree - 1;
    for (const int multiplicity : multiplicityValues)
    {
      total += multiplicity;
    }
    return total;
  }

  RangedArray<double> getKnots() const { return toArray(knotValues); }

  RangedArray<int> getMultiplicities() const { return toArray(multiplicityValues); }

  template <class ItemType>
  static RangedArray<ItemType> toArray(const std::vector<ItemType>& values)
  {
    const int             length = static_cast<int>(values.size());
    RangedArray<ItemType> result(1, length);
    for (int index = 1; index <= length; index++)
    {
      result(index) = values[index - 1];
    }
    return result;
  }
};

/**
 * Points and derivatives of a NURBS curve or surface from their definition: the recursion of Cox and de Boor for the functions of the
 * basis, all of them summed, and the rule of the quotient. It is slow, and only shares the flat knots with the code under test.
 */
class NurbsTestReference
{
private:
  /** Derivative of the homogeneous coordinates. */
  struct Homogeneous
  {
    Vector3Dd numerator;
    double    denominator;
  };

  static double binomial(const int total, const int chosen)
  {
    return chosen == 0 ? 1. : binomial(total, chosen - 1) * (total - chosen + 1) / chosen;
  }

public:
  /** Derivative of a function of the basis. The span is the flat knot where the only function of degree 0 that is not zero starts. */
  static double basis(const RangedArray<double>& flatKnots, const int function, const int degree, const int span,
                      const double parameter, const int order)
  {
    if (span < function || span > function + degree)
    {
      return 0.;
    }
    if (degree == 0)
    {
      return order == 0 ? 1. : 0.;
    }
    const double firstLength  = flatKnots(function + degree) - flatKnots(function);
    const double secondLength = flatKnots(function + degree + 1) - flatKnots(function + 1);
    double       result       = 0.;
    if (firstLength > 0.)
    {
      const double factor = order > 0 ? degree : parameter - flatKnots(function);
      result += factor / firstLength * basis(flatKnots, function, degree - 1, span, parameter, order > 0 ? order - 1 : 0);
    }
    if (secondLength > 0.)
    {
      const double factor = order > 0 ? -degree : flatKnots(function + degree + 1) - parameter;
      result += factor / secondLength * basis(flatKnots, function + 1, degree - 1, span, parameter, order > 0 ? order - 1 : 0);
    }
    return result;
  }

  /** Interval at the right of the parameter, or the last one of the domain. */
  static int findSpan(const RangedArray<double>& flatKnots, const int degree, const double parameter)
  {
    int result = degree + 1;
    for (int index = degree + 1; index < flatKnots.getUpper() - degree; index++)
    {
      if (flatKnots(index) < flatKnots(index + 1) && (flatKnots(index) <= parameter || index == degree + 1))
      {
        result = index;
      }
    }
    return result;
  }

  /** Flat knot where the interval between a knot and the next one starts. */
  static int findSpanOfKnot(const RangedArray<double>& flatKnots, const double knot)
  {
    int result = 0;
    for (int index = flatKnots.getLower(); index < flatKnots.getUpper(); index++)
    {
      if (flatKnots(index) == knot && flatKnots(index + 1) > knot)
      {
        result = index;
      }
    }
    return result;
  }

  static Vector3Dd derivativeInSpan(const NurbsCurve& curve, const int span, const double parameter, const int order)
  {
    const RangedArray<double>& flatKnots = curve.getKnotSequence();
    const int                  degree    = curve.getDegree();
    std::vector<Homogeneous>   homogeneous;
    for (int derivative = 0; derivative <= order; derivative++)
    {
      Homogeneous sum{Vector3Dd(0., 0., 0.), 0.};
      for (int function = span - degree; function <= span; function++)
      {
        const int    poleIndex = (function - 1) % curve.getNumberOfPoles() + 1;
        const double value     = curve.getWeight(poleIndex) * basis(flatKnots, function, degree, span, parameter, derivative);
        sum.numerator          = sum.numerator.add(curve.getPole(poleIndex).multiply(value));
        sum.denominator += value;
      }
      homogeneous.push_back(sum);
    }
    std::vector<Vector3Dd> result;
    for (int derivative = 0; derivative <= order; derivative++)
    {
      Vector3Dd value = homogeneous[derivative].numerator;
      for (int lower = 1; lower <= derivative; lower++)
      {
        value = value.subtract(result[derivative - lower].multiply(binomial(derivative, lower) * homogeneous[lower].denominator));
      }
      result.push_back(value.multiply(1. / homogeneous[0].denominator));
    }
    return result[order];
  }

  static Vector3Dd derivative(const NurbsCurve& curve, const double parameter, const int order)
  {
    return derivativeInSpan(curve, findSpan(curve.getKnotSequence(), curve.getDegree(), parameter), parameter, order);
  }

  static Vector3Dd derivativeInSpan(const NurbsSurface& surface, const int uSpan, const int vSpan, const double uParameter,
                                    const double vParameter, const int uOrder, const int vOrder)
  {
    const int                             uDegree = surface.getUDegree();
    const int                             vDegree = surface.getVDegree();
    std::vector<std::vector<Homogeneous>> homogeneous(uOrder + 1);
    for (int uDerivative = 0; uDerivative <= uOrder; uDerivative++)
    {
      for (int vDerivative = 0; vDerivative <= vOrder; vDerivative++)
      {
        Homogeneous         sum{Vector3Dd(0., 0., 0.), 0.};
        std::vector<double> vValues;
        for (int vFunction = vSpan - vDegree; vFunction <= vSpan; vFunction++)
        {
          vValues.push_back(basis(surface.getVKnotSequence(), vFunction, vDegree, vSpan, vParameter, vDerivative));
        }
        for (int uFunction = uSpan - uDegree; uFunction <= uSpan; uFunction++)
        {
          const double uValue = basis(surface.getUKnotSequence(), uFunction, uDegree, uSpan, uParameter, uDerivative);
          const int    row    = (uFunction - 1) % surface.getNumberOfUPoles() + 1;
          for (int vFunction = vSpan - vDegree; vFunction <= vSpan; vFunction++)
          {
            const int    column = (vFunction - 1) % surface.getNumberOfVPoles() + 1;
            const double value  = surface.getWeight(row, column) * uValue * vValues[vFunction - vSpan + vDegree];
            sum.numerator = sum.numerator.add(surface.getPole(row, column).multiply(value));
            sum.denominator += value;
          }
        }
        homogeneous[uDerivative].push_back(sum);
      }
    }
    std::vector<std::vector<Vector3Dd>> result(uOrder + 1);
    for (int uDerivative = 0; uDerivative <= uOrder; uDerivative++)
    {
      for (int vDerivative = 0; vDerivative <= vOrder; vDerivative++)
      {
        Vector3Dd value = homogeneous[uDerivative][vDerivative].numerator;
        for (int uLower = 0; uLower <= uDerivative; uLower++)
        {
          for (int vLower = uLower == 0 ? 1 : 0; vLower <= vDerivative; vLower++)
          {
            value = value.subtract(result[uDerivative - uLower][vDerivative - vLower].multiply(
              binomial(uDerivative, uLower) * binomial(vDerivative, vLower) * homogeneous[uLower][vLower].denominator));
          }
        }
        result[uDerivative].push_back(value.multiply(1. / homogeneous[0][0].denominator));
      }
    }
    return result[uOrder][vOrder];
  }

  static Vector3Dd derivative(const NurbsSurface& surface, const double uParameter, const double vParameter, const int uOrder,
                              const int vOrder)
  {
    return derivativeInSpan(surface, findSpan(surface.getUKnotSequence(), surface.getUDegree(), uParameter),
                            findSpan(surface.getVKnotSequence(), surface.getVDegree(), vParameter), uParameter, vParameter, uOrder,
                            vOrder);
  }
};

/** Directions of all kinds: one or several intervals, with and without full multiplicity at the ends, periodic, and of high degree. */
inline std::vector<NurbsTestDirection>
getNurbsTestDirections()
{
  return {
    {1, {0., 1., 2., 3.}, {2, 1, 1, 2}, false},
    {2, {0., 1.}, {3, 3}, false},
    {3, {0., 1., 2.5, 3.}, {4, 1, 2, 4}, false},
    {3, {0., 1., 2., 3., 4., 5., 6., 7., 8., 9.}, {1, 1, 1, 1, 1, 1, 1, 1, 1, 1}, false},
    {5, {-1., 0.5, 2.}, {6, 3, 6}, false},
    {8, {0., 2.}, {9, 9}, false},
    {2, {0., 1., 3., 4.}, {1, 1, 1, 1}, true},
    {3, {1., 2., 3., 5.}, {2, 1, 2, 2}, true},
  };
}

/** Parameters inside of the intervals between the knots of the domain, and at their starts. */
inline std::vector<double>
getNurbsTestParameters(const RangedArray<double>& flatKnots, const int degree)
{
  std::vector<double> result;
  for (int index = degree + 1; index < flatKnots.getUpper() - degree; index++)
  {
    const double length = flatKnots(index + 1) - flatKnots(index);
    if (length > 0.)
    {
      for (const double share : {0., 0.3, 0.75})
      {
        result.push_back(flatKnots(index) + share * length);
      }
    }
  }
  return result;
}

/** Curve whose poles are not in a plane. It is a class because a curve is not copied, so a function does not return it. */
class SampleNurbsCurve : public NurbsCurve
{
private:
  static RangedArray<Vector3Dd> getSamplePoles(const int numberOfPoles)
  {
    RangedArray<Vector3Dd> poles(1, numberOfPoles);
    for (int index = 1; index <= numberOfPoles; index++)
    {
      poles(index) = Vector3Dd(1.5 * index, (3 * index * index) % 7, (5 * index) % 4 - 1.);
    }
    return poles;
  }

  static RangedArray<double> getSampleWeights(const int numberOfPoles, const bool rational)
  {
    RangedArray<double> weights(1, numberOfPoles);
    for (int index = 1; index <= numberOfPoles; index++)
    {
      weights(index) = rational ? 1. + 0.25 * ((3 * index) % 5) : 1.;
    }
    return weights;
  }

public:
  SampleNurbsCurve(const NurbsTestDirection& direction, const bool rational)
      : NurbsCurve(getSamplePoles(direction.getNumberOfPoles()), getSampleWeights(direction.getNumberOfPoles(), rational),
                   direction.getKnots(), direction.getMultiplicities(), direction.degree, direction.periodic)
  {
  }
};

/** Surface whose poles are not in a plane. The weights can change in each one of the parameters. */
class SampleNurbsSurface : public NurbsSurface
{
private:
  static RangedArray2D<Vector3Dd> getSamplePoles(const int rows, const int columns)
  {
    RangedArray2D<Vector3Dd> poles(1, rows, 1, columns);
    for (int row = 1; row <= rows; row++)
    {
      for (int column = 1; column <= columns; column++)
      {
        poles(row, column) = Vector3Dd(row + 0.1 * column, 1.5 * column, (row * row + 2 * column) % 5);
      }
    }
    return poles;
  }

  static RangedArray2D<double> getSampleWeights(const int rows, const int columns, const bool changesWithU, const bool changesWithV)
  {
    RangedArray2D<double> weights(1, rows, 1, columns);
    for (int row = 1; row <= rows; row++)
    {
      for (int column = 1; column <= columns; column++)
      {
        weights(row, column) = (changesWithU ? 1. + 0.25 * (row % 3) : 1.) * (changesWithV ? 1. + 0.5 * (column % 2) : 1.);
      }
    }
    return weights;
  }

public:
  SampleNurbsSurface(const NurbsTestDirection& uDirection, const NurbsTestDirection& vDirection, const bool changesWithU,
                     const bool changesWithV)
      : NurbsSurface(getSamplePoles(uDirection.getNumberOfPoles(), vDirection.getNumberOfPoles()),
                     getSampleWeights(uDirection.getNumberOfPoles(), vDirection.getNumberOfPoles(), changesWithU, changesWithV),
                     uDirection.getKnots(), vDirection.getKnots(), uDirection.getMultiplicities(), vDirection.getMultiplicities(),
                     uDirection.degree, vDirection.degree, uDirection.periodic, vDirection.periodic)
  {
  }
};

#endif
