package vsdk.toolkit.environment.geometry;

import java.util.ArrayList;
import java.util.List;

import vsdk.toolkit.common.dataStructures.RangedArrayOfDoubles;
import vsdk.toolkit.environment.geometry.curve.nurbs.NurbsCurve;
import vsdk.toolkit.environment.geometry.surface.nurbs.NurbsSurface;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

/**
 * Points and derivatives of a NURBS curve or surface from their definition: the recursion of Cox and de Boor for the
 * functions of the basis, all of them summed, and the rule of the quotient. It is slow, and only shares the flat knots
 * with the code under test.
 */
public final class NurbsTestReference
{
    /** Derivative of the homogeneous coordinates. */
    private record Homogeneous(Vector3Dd numerator, double denominator)
    {
    }

    private NurbsTestReference()
    {
    }

    private static double binomial(int total, int chosen)
    {
        return chosen == 0 ? 1. : binomial(total, chosen - 1) * (total - chosen + 1) / chosen;
    }

    /**
     * Derivative of a function of the basis. The span is the flat knot where the only function of degree 0 that is not
     * zero starts.
     */
    public static double basis(RangedArrayOfDoubles flatKnots, int function, int degree, int span, double parameter,
        int order)
    {
        if (span < function || span > function + degree) {
            return 0.;
        }
        if (degree == 0) {
            return order == 0 ? 1. : 0.;
        }
        double firstLength = flatKnots.getValue(function + degree) - flatKnots.getValue(function);
        double secondLength = flatKnots.getValue(function + degree + 1) - flatKnots.getValue(function + 1);
        int lowerOrder = order > 0 ? order - 1 : 0;
        double result = 0.;
        if (firstLength > 0.) {
            double factor = order > 0 ? degree : parameter - flatKnots.getValue(function);
            result += factor / firstLength * basis(flatKnots, function, degree - 1, span, parameter, lowerOrder);
        }
        if (secondLength > 0.) {
            double factor = order > 0 ? -degree : flatKnots.getValue(function + degree + 1) - parameter;
            result += factor / secondLength * basis(flatKnots, function + 1, degree - 1, span, parameter, lowerOrder);
        }
        return result;
    }

    /** Interval at the right of the parameter, or the last one of the domain. */
    public static int findSpan(RangedArrayOfDoubles flatKnots, int degree, double parameter)
    {
        int result = degree + 1;
        for (int index = degree + 1; index < flatKnots.getUpper() - degree; index++) {
            if (flatKnots.getValue(index) < flatKnots.getValue(index + 1) &&
                (flatKnots.getValue(index) <= parameter || index == degree + 1)) {
                result = index;
            }
        }
        return result;
    }

    /** Flat knot where the interval between a knot and the next one starts. */
    public static int findSpanOfKnot(RangedArrayOfDoubles flatKnots, double knot)
    {
        int result = 0;
        for (int index = flatKnots.getLower(); index < flatKnots.getUpper(); index++) {
            if (flatKnots.getValue(index) == knot && flatKnots.getValue(index + 1) > knot) {
                result = index;
            }
        }
        return result;
    }

    public static Vector3Dd derivativeInSpan(NurbsCurve curve, int span, double parameter, int order)
    {
        RangedArrayOfDoubles flatKnots = curve.getKnotSequence();
        int degree = curve.getDegree();
        List<Homogeneous> homogeneous = new ArrayList<>();
        for (int derivative = 0; derivative <= order; derivative++) {
            Vector3Dd numerator = new Vector3Dd(0., 0., 0.);
            double denominator = 0.;
            for (int function = span - degree; function <= span; function++) {
                int poleIndex = (function - 1) % curve.getNumberOfPoles() + 1;
                double value = curve.getWeight(poleIndex) *
                    basis(flatKnots, function, degree, span, parameter, derivative);
                numerator = numerator.add(curve.getPole(poleIndex).multiply(value));
                denominator += value;
            }
            homogeneous.add(new Homogeneous(numerator, denominator));
        }
        List<Vector3Dd> result = new ArrayList<>();
        for (int derivative = 0; derivative <= order; derivative++) {
            Vector3Dd value = homogeneous.get(derivative).numerator();
            for (int lower = 1; lower <= derivative; lower++) {
                value = value.subtract(result.get(derivative - lower).multiply(
                    binomial(derivative, lower) * homogeneous.get(lower).denominator()));
            }
            result.add(value.multiply(1. / homogeneous.get(0).denominator()));
        }
        return result.get(order);
    }

    public static Vector3Dd derivative(NurbsCurve curve, double parameter, int order)
    {
        return derivativeInSpan(curve, findSpan(curve.getKnotSequence(), curve.getDegree(), parameter), parameter,
            order);
    }

    public static Vector3Dd derivativeInSpan(NurbsSurface surface, int uSpan, int vSpan, double uParameter,
        double vParameter, int uOrder, int vOrder)
    {
        Homogeneous[][] homogeneous = new Homogeneous[uOrder + 1][vOrder + 1];
        for (int uDerivative = 0; uDerivative <= uOrder; uDerivative++) {
            for (int vDerivative = 0; vDerivative <= vOrder; vDerivative++) {
                homogeneous[uDerivative][vDerivative] = homogeneousDerivative(surface, uSpan, vSpan, uParameter,
                    vParameter, uDerivative, vDerivative);
            }
        }
        Vector3Dd[][] result = new Vector3Dd[uOrder + 1][vOrder + 1];
        for (int uDerivative = 0; uDerivative <= uOrder; uDerivative++) {
            for (int vDerivative = 0; vDerivative <= vOrder; vDerivative++) {
                Vector3Dd value = homogeneous[uDerivative][vDerivative].numerator();
                for (int uLower = 0; uLower <= uDerivative; uLower++) {
                    for (int vLower = uLower == 0 ? 1 : 0; vLower <= vDerivative; vLower++) {
                        value = value.subtract(result[uDerivative - uLower][vDerivative - vLower].multiply(
                            binomial(uDerivative, uLower) * binomial(vDerivative, vLower) *
                            homogeneous[uLower][vLower].denominator()));
                    }
                }
                result[uDerivative][vDerivative] = value.multiply(1. / homogeneous[0][0].denominator());
            }
        }
        return result[uOrder][vOrder];
    }

    private static Homogeneous homogeneousDerivative(NurbsSurface surface, int uSpan, int vSpan, double uParameter,
        double vParameter, int uDerivative, int vDerivative)
    {
        int uDegree = surface.getUDegree();
        int vDegree = surface.getVDegree();
        Vector3Dd numerator = new Vector3Dd(0., 0., 0.);
        double denominator = 0.;
        double[] vValues = new double[vDegree + 1];
        for (int vFunction = vSpan - vDegree; vFunction <= vSpan; vFunction++) {
            vValues[vFunction - vSpan + vDegree] = basis(surface.getVKnotSequence(), vFunction, vDegree, vSpan,
                vParameter, vDerivative);
        }
        for (int uFunction = uSpan - uDegree; uFunction <= uSpan; uFunction++) {
            double uValue = basis(surface.getUKnotSequence(), uFunction, uDegree, uSpan, uParameter, uDerivative);
            int row = (uFunction - 1) % surface.getNumberOfUPoles() + 1;
            for (int vFunction = vSpan - vDegree; vFunction <= vSpan; vFunction++) {
                int column = (vFunction - 1) % surface.getNumberOfVPoles() + 1;
                double value = surface.getWeight(row, column) * uValue * vValues[vFunction - vSpan + vDegree];
                numerator = numerator.add(surface.getPole(row, column).multiply(value));
                denominator += value;
            }
        }
        return new Homogeneous(numerator, denominator);
    }

    public static Vector3Dd derivative(NurbsSurface surface, double uParameter, double vParameter, int uOrder,
        int vOrder)
    {
        return derivativeInSpan(surface, findSpan(surface.getUKnotSequence(), surface.getUDegree(), uParameter),
            findSpan(surface.getVKnotSequence(), surface.getVDegree(), vParameter), uParameter, vParameter, uOrder,
            vOrder);
    }

    /**
     * Directions of all kinds: one or several intervals, with and without full multiplicity at the ends, periodic, and
     * of high degree.
     */
    public static List<NurbsTestDirection> getNurbsTestDirections()
    {
        return List.of(
            new NurbsTestDirection(1, new double[] {0., 1., 2., 3.}, new int[] {2, 1, 1, 2}, false),
            new NurbsTestDirection(2, new double[] {0., 1.}, new int[] {3, 3}, false),
            new NurbsTestDirection(3, new double[] {0., 1., 2.5, 3.}, new int[] {4, 1, 2, 4}, false),
            new NurbsTestDirection(3, new double[] {0., 1., 2., 3., 4., 5., 6., 7., 8., 9.},
                new int[] {1, 1, 1, 1, 1, 1, 1, 1, 1, 1}, false),
            new NurbsTestDirection(5, new double[] {-1., 0.5, 2.}, new int[] {6, 3, 6}, false),
            new NurbsTestDirection(8, new double[] {0., 2.}, new int[] {9, 9}, false),
            new NurbsTestDirection(2, new double[] {0., 1., 3., 4.}, new int[] {1, 1, 1, 1}, true),
            new NurbsTestDirection(3, new double[] {1., 2., 3., 5.}, new int[] {2, 1, 2, 2}, true));
    }

    /** Parameters inside of the intervals between the knots of the domain, and at their starts. */
    public static List<Double> getNurbsTestParameters(RangedArrayOfDoubles flatKnots, int degree)
    {
        List<Double> result = new ArrayList<>();
        for (int index = degree + 1; index < flatKnots.getUpper() - degree; index++) {
            double length = flatKnots.getValue(index + 1) - flatKnots.getValue(index);
            if (length > 0.) {
                for (double share : new double[] {0., 0.3, 0.75}) {
                    result.add(flatKnots.getValue(index) + share * length);
                }
            }
        }
        return result;
    }
}
