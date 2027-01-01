package vsdk.toolkit.environment.geometry.surface.nurbs;

import vsdk.toolkit.common.dataStructures.RangedArray;
import vsdk.toolkit.common.dataStructures.RangedArrayOfDoubles;
import vsdk.toolkit.environment.geometry.curve.nurbs.NurbsTolerances;
import vsdk.toolkit.environment.geometry.curve.nurbs._NurbsCurveData;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.mathCore.numericalAnalysis.bspline.BSplineBasis;
import vsdk.toolkit.mathCore.numericalAnalysis.bspline.BSplineKnotAlgorithms;
import vsdk.toolkit.mathCore.numericalAnalysis.bspline.BSplineSurfaceAlgorithms;
import vsdk.toolkit.mathCore.numericalAnalysis.bspline.BSplineSurfaceParametricTolerance;
import vsdk.toolkit.mathCore.numericalAnalysis.bspline.InvalidBSplineException;

/**
 * Answers questions about a NURBS surface from its data: points, derivatives and curves of constant parameter. It does
 * not change the data.
 *
 * The functions named `local` use the polynomial of the rectangle between the given knots, also at its sides and
 * outside of it.
 */
public class _NurbsSurfaceEvaluation
{
    /** Interval between two knots for each parameter. */
    public static class KnotRectangle
    {
        private int firstU;
        private int lastU;
        private int firstV;
        private int lastV;

        public KnotRectangle(int firstU, int lastU, int firstV, int lastV)
        {
            this.firstU = firstU;
            this.lastU = lastU;
            this.firstV = firstV;
            this.lastV = lastV;
        }

        public int getFirst(boolean inUDirection)
        {
            return inUDirection ? firstU : firstV;
        }

        public int getLast(boolean inUDirection)
        {
            return inUDirection ? lastU : lastV;
        }
    }

    /** Adds to the parameter the periods that take it inside of the domain; nothing if the basis is not periodic. */
    public static double normalizeParameter(BSplineBasis basis, double parameter)
    {
        if (!basis.isPeriodic()) {
            return parameter;
        }
        double lastParameter = basis.getLastParameter();
        double firstParameter = basis.getFirstParameter();
        double period = lastParameter - firstParameter;
        if (period <= Math.abs(Math.ulp(parameter))) {
            throw new IndexOutOfBoundsException("NurbsSurface::normalizeParameters: parameter is too great number");
        }

        boolean isLess = firstParameter - parameter > 0;
        boolean isGreater = parameter - lastParameter > 0;
        if (isLess || isGreater) {
            double ratio = (isLess ? lastParameter - parameter : firstParameter - parameter) / period;
            double numberOfPeriods = ratio < 0 ? Math.ceil(ratio) : Math.floor(ratio);
            parameter += numberOfPeriods * period;
        }
        return parameter;
    }

    public static Vector3Dd evaluatePoint(_NurbsSurfaceData surface, double uParameter, double vParameter)
    {
        BSplineBasis uBasis = surface.getUBasis();
        BSplineBasis vBasis = surface.getVBasis();
        uParameter = normalizeParameter(uBasis, uParameter);
        vParameter = normalizeParameter(vBasis, vParameter);
        return BSplineSurfaceAlgorithms.computePoint(uParameter, vParameter, 0, 0, surface.getPoles(),
            surface.getWeights(), uBasis.getFlatKnots(), vBasis.getFlatKnots(),
            BSplineKnotAlgorithms.noMultiplicities(), BSplineKnotAlgorithms.noMultiplicities(), uBasis.getDegree(),
            vBasis.getDegree(), surface.isURational(), surface.isVRational(), uBasis.isPeriodic(), vBasis.isPeriodic());
    }

    public static DifferentiableSurface.ValuesUpToFirstDerivative evaluateUpToFirstDerivative(_NurbsSurfaceData surface,
        double uParameter, double vParameter)
    {
        double[] locatedUParameter = {uParameter};
        double[] locatedVParameter = {vParameter};
        BSplineBasis uBasis = surface.getUBasis();
        BSplineBasis vBasis = surface.getVBasis();
        int uSpan = locateSpan(uBasis, locatedUParameter);
        int vSpan = locateSpan(vBasis, locatedVParameter);
        DifferentiableSurface.ValuesUpToFirstDerivative result = new DifferentiableSurface.ValuesUpToFirstDerivative();
        Vector3Dd[] values = BSplineSurfaceAlgorithms.computeUpToFirstDerivative(locatedUParameter[0],
            locatedVParameter[0], uSpan, vSpan, surface.getPoles(), surface.getWeights(), uBasis.getFlatKnots(),
            vBasis.getFlatKnots(), BSplineKnotAlgorithms.noMultiplicities(), BSplineKnotAlgorithms.noMultiplicities(),
            uBasis.getDegree(), vBasis.getDegree(), surface.isURational(), surface.isVRational(), uBasis.isPeriodic(),
            vBasis.isPeriodic());
        result.setPoint(values[0]);
        result.setFirstDerivativeU(values[1]);
        result.setFirstDerivativeV(values[2]);
        return result;
    }

    public static DifferentiableSurface.ValuesUpToSecondDerivative evaluateUpToSecondDerivative(
        _NurbsSurfaceData surface, double uParameter, double vParameter)
    {
        double[] locatedUParameter = {uParameter};
        double[] locatedVParameter = {vParameter};
        BSplineBasis uBasis = surface.getUBasis();
        BSplineBasis vBasis = surface.getVBasis();
        int uSpan = locateSpan(uBasis, locatedUParameter);
        int vSpan = locateSpan(vBasis, locatedVParameter);
        DifferentiableSurface.ValuesUpToSecondDerivative result =
            new DifferentiableSurface.ValuesUpToSecondDerivative();
        Vector3Dd[] values = BSplineSurfaceAlgorithms.computeUpToSecondDerivative(locatedUParameter[0],
            locatedVParameter[0], uSpan, vSpan, surface.getPoles(), surface.getWeights(), uBasis.getFlatKnots(),
            vBasis.getFlatKnots(), BSplineKnotAlgorithms.noMultiplicities(), BSplineKnotAlgorithms.noMultiplicities(),
            uBasis.getDegree(), vBasis.getDegree(), surface.isURational(), surface.isVRational(), uBasis.isPeriodic(),
            vBasis.isPeriodic());
        result.setPoint(values[0]);
        result.setFirstDerivativeU(values[1]);
        result.setFirstDerivativeV(values[2]);
        result.setSecondDerivativeU(values[3]);
        result.setSecondDerivativeV(values[4]);
        result.setMixedDerivativeUV(values[5]);
        return result;
    }

    public static DifferentiableSurface.ValuesUpToThirdDerivative evaluateUpToThirdDerivative(_NurbsSurfaceData surface,
        double uParameter, double vParameter)
    {
        BSplineBasis uBasis = surface.getUBasis();
        BSplineBasis vBasis = surface.getVBasis();
        DifferentiableSurface.ValuesUpToThirdDerivative result = new DifferentiableSurface.ValuesUpToThirdDerivative();
        Vector3Dd[] values = BSplineSurfaceAlgorithms.computeUpToThirdDerivative(uParameter, vParameter, 0, 0,
            surface.getPoles(), surface.getWeights(), uBasis.getFlatKnots(), vBasis.getFlatKnots(),
            BSplineKnotAlgorithms.noMultiplicities(), BSplineKnotAlgorithms.noMultiplicities(), uBasis.getDegree(),
            vBasis.getDegree(), surface.isURational(), surface.isVRational(), uBasis.isPeriodic(), vBasis.isPeriodic());
        result.setPoint(values[0]);
        result.setFirstDerivativeU(values[1]);
        result.setFirstDerivativeV(values[2]);
        result.setSecondDerivativeU(values[3]);
        result.setSecondDerivativeV(values[4]);
        result.setMixedDerivativeUV(values[5]);
        result.setThirdDerivativeU(values[6]);
        result.setThirdDerivativeV(values[7]);
        result.setMixedDerivativeUUV(values[8]);
        result.setMixedDerivativeUVV(values[9]);
        return result;
    }

    /** Derivative of order nu in u and nv in v. */
    public static Vector3Dd evaluateDerivative(_NurbsSurfaceData surface, double uParameter, double vParameter,
        int uDerivativeOrder, int vDerivativeOrder)
    {
        BSplineBasis uBasis = surface.getUBasis();
        BSplineBasis vBasis = surface.getVBasis();
        return BSplineSurfaceAlgorithms.computeDerivative(uParameter, vParameter, uDerivativeOrder,
            vDerivativeOrder, 0, 0, surface.getPoles(), surface.getWeights(), uBasis.getFlatKnots(),
            vBasis.getFlatKnots(), BSplineKnotAlgorithms.noMultiplicities(), BSplineKnotAlgorithms.noMultiplicities(),
            uBasis.getDegree(), vBasis.getDegree(), surface.isURational(), surface.isVRational(), uBasis.isPeriodic(),
            vBasis.isPeriodic());
    }

    public static Vector3Dd evaluateLocalPoint(_NurbsSurfaceData surface, double uParameter, double vParameter,
        KnotRectangle knots)
    {
        double[] locatedUParameter = {uParameter};
        double[] locatedVParameter = {vParameter};
        BSplineBasis uBasis = surface.getUBasis();
        BSplineBasis vBasis = surface.getVBasis();
        int uSpan = locateLocalSpan(surface, true, locatedUParameter, knots);
        int vSpan = locateLocalSpan(surface, false, locatedVParameter, knots);
        return BSplineSurfaceAlgorithms.computePoint(locatedUParameter[0], locatedVParameter[0], uSpan, vSpan,
            surface.getPoles(), surface.getWeights(), uBasis.getKnots(), vBasis.getKnots(), uBasis.getMultiplicities(),
            vBasis.getMultiplicities(), uBasis.getDegree(), vBasis.getDegree(), surface.isURational(),
            surface.isVRational(), uBasis.isPeriodic(), vBasis.isPeriodic());
    }

    public static DifferentiableSurface.ValuesUpToFirstDerivative evaluateLocalUpToFirstDerivative(
        _NurbsSurfaceData surface, double uParameter, double vParameter, KnotRectangle knots)
    {
        double[] locatedUParameter = {uParameter};
        double[] locatedVParameter = {vParameter};
        BSplineBasis uBasis = surface.getUBasis();
        BSplineBasis vBasis = surface.getVBasis();
        int uSpan = locateLocalSpan(surface, true, locatedUParameter, knots);
        int vSpan = locateLocalSpan(surface, false, locatedVParameter, knots);
        DifferentiableSurface.ValuesUpToFirstDerivative result = new DifferentiableSurface.ValuesUpToFirstDerivative();
        Vector3Dd[] values = BSplineSurfaceAlgorithms.computeUpToFirstDerivative(locatedUParameter[0],
            locatedVParameter[0], uSpan, vSpan, surface.getPoles(), surface.getWeights(), uBasis.getKnots(),
            vBasis.getKnots(), uBasis.getMultiplicities(), vBasis.getMultiplicities(), uBasis.getDegree(),
            vBasis.getDegree(), surface.isURational(), surface.isVRational(), uBasis.isPeriodic(), vBasis.isPeriodic());
        result.setPoint(values[0]);
        result.setFirstDerivativeU(values[1]);
        result.setFirstDerivativeV(values[2]);
        return result;
    }

    public static DifferentiableSurface.ValuesUpToSecondDerivative evaluateLocalUpToSecondDerivative(
        _NurbsSurfaceData surface, double uParameter, double vParameter, KnotRectangle knots)
    {
        double[] locatedUParameter = {uParameter};
        double[] locatedVParameter = {vParameter};
        BSplineBasis uBasis = surface.getUBasis();
        BSplineBasis vBasis = surface.getVBasis();
        int uSpan = locateLocalSpan(surface, true, locatedUParameter, knots);
        int vSpan = locateLocalSpan(surface, false, locatedVParameter, knots);
        DifferentiableSurface.ValuesUpToSecondDerivative result =
            new DifferentiableSurface.ValuesUpToSecondDerivative();
        Vector3Dd[] values = BSplineSurfaceAlgorithms.computeUpToSecondDerivative(locatedUParameter[0],
            locatedVParameter[0], uSpan, vSpan, surface.getPoles(), surface.getWeights(), uBasis.getKnots(),
            vBasis.getKnots(), uBasis.getMultiplicities(), vBasis.getMultiplicities(), uBasis.getDegree(),
            vBasis.getDegree(), surface.isURational(), surface.isVRational(), uBasis.isPeriodic(), vBasis.isPeriodic());
        result.setPoint(values[0]);
        result.setFirstDerivativeU(values[1]);
        result.setFirstDerivativeV(values[2]);
        result.setSecondDerivativeU(values[3]);
        result.setSecondDerivativeV(values[4]);
        result.setMixedDerivativeUV(values[5]);
        return result;
    }

    public static DifferentiableSurface.ValuesUpToThirdDerivative evaluateLocalUpToThirdDerivative(
        _NurbsSurfaceData surface, double uParameter, double vParameter, KnotRectangle knots)
    {
        double[] locatedUParameter = {uParameter};
        double[] locatedVParameter = {vParameter};
        BSplineBasis uBasis = surface.getUBasis();
        BSplineBasis vBasis = surface.getVBasis();
        int uSpan = locateLocalSpan(surface, true, locatedUParameter, knots);
        int vSpan = locateLocalSpan(surface, false, locatedVParameter, knots);
        DifferentiableSurface.ValuesUpToThirdDerivative result = new DifferentiableSurface.ValuesUpToThirdDerivative();
        Vector3Dd[] values = BSplineSurfaceAlgorithms.computeUpToThirdDerivative(locatedUParameter[0],
            locatedVParameter[0], uSpan, vSpan, surface.getPoles(), surface.getWeights(), uBasis.getKnots(),
            vBasis.getKnots(), uBasis.getMultiplicities(), vBasis.getMultiplicities(), uBasis.getDegree(),
            vBasis.getDegree(), surface.isURational(), surface.isVRational(), uBasis.isPeriodic(), vBasis.isPeriodic());
        result.setPoint(values[0]);
        result.setFirstDerivativeU(values[1]);
        result.setFirstDerivativeV(values[2]);
        result.setSecondDerivativeU(values[3]);
        result.setSecondDerivativeV(values[4]);
        result.setMixedDerivativeUV(values[5]);
        result.setThirdDerivativeU(values[6]);
        result.setThirdDerivativeV(values[7]);
        result.setMixedDerivativeUUV(values[8]);
        result.setMixedDerivativeUVV(values[9]);
        return result;
    }

    public static Vector3Dd evaluateLocalDerivative(_NurbsSurfaceData surface, double uParameter, double vParameter,
        KnotRectangle knots, int uDerivativeOrder, int vDerivativeOrder)
    {
        double[] locatedUParameter = {uParameter};
        double[] locatedVParameter = {vParameter};
        BSplineBasis uBasis = surface.getUBasis();
        BSplineBasis vBasis = surface.getVBasis();
        int uSpan = locateLocalSpan(surface, true, locatedUParameter, knots);
        int vSpan = locateLocalSpan(surface, false, locatedVParameter, knots);
        return BSplineSurfaceAlgorithms.computeDerivative(locatedUParameter[0], locatedVParameter[0], uDerivativeOrder,
            vDerivativeOrder, uSpan, vSpan, surface.getPoles(), surface.getWeights(), uBasis.getKnots(),
            vBasis.getKnots(), uBasis.getMultiplicities(), vBasis.getMultiplicities(), uBasis.getDegree(),
            vBasis.getDegree(), surface.isURational(), surface.isVRational(), uBasis.isPeriodic(), vBasis.isPeriodic());
    }

    /**
     * The curve of the surface where u, or v, has a value. Its basis is the one of the other parameter.
     * @param checkRational if it is false, the curve of a rational surface is rational also when its weights are equal
     */
    public static _NurbsCurveData extractIsoparametricCurve(_NurbsSurfaceData surface, boolean constantU,
        double parameter, boolean checkRational)
    {
        BSplineBasis basis = surface.getBasis(constantU);
        BSplineBasis curveBasis = surface.getBasis(!constantU);
        int numberOfPoles = surface.getNumberOfPoles(!constantU);
        RangedArray<Vector3Dd> poles = RangedArray.filled(1, numberOfPoles, new Vector3Dd());
        RangedArrayOfDoubles weights = new RangedArrayOfDoubles(1, numberOfPoles);
        BSplineSurfaceAlgorithms.computeIsoparametricCurve(parameter, constantU, surface.getPoles(),
            surface.getWeights(), basis.getFlatKnots(), BSplineKnotAlgorithms.noMultiplicities(), basis.getDegree(),
            basis.isPeriodic(), poles, weights);
        if (surface.isRational()) {
            return new _NurbsCurveData(poles, weights, curveBasis.getKnots(), curveBasis.getMultiplicities(),
                curveBasis.getDegree(), curveBasis.isPeriodic(), checkRational);
        }
        return new _NurbsCurveData(poles, curveBasis.getKnots(), curveBasis.getMultiplicities(), curveBasis.getDegree(),
            curveBasis.isPeriodic());
    }

    /** Tells if the surface has the same curve at the start and at the end of a parameter. */
    public static boolean isClosed(_NurbsSurfaceData surface, boolean inUDirection)
    {
        BSplineBasis basis = surface.getBasis(inUDirection);
        return basis.isPeriodic() || extractIsoparametricCurve(surface, inUDirection, basis.getFirstParameter(),
            true).isEqual(extractIsoparametricCurve(surface, inUDirection, basis.getLastParameter(), true),
            NurbsTolerances.CONFUSION);
    }

    /**
     * Inverse of the maximum length of each derivative: a tolerance in the space, multiplied by it, is one in the
     * parameter.
     */
    public static void computeResolution(_NurbsSurfaceData surface, double[] uResolution, double[] vResolution)
    {
        BSplineBasis uBasis = surface.getUBasis();
        BSplineBasis vBasis = surface.getVBasis();
        BSplineSurfaceParametricTolerance.computeParametricTolerance(surface.getPoles(), surface.getWeights(),
            uBasis.getKnots(), vBasis.getKnots(), uBasis.getMultiplicities(), vBasis.getMultiplicities(),
            uBasis.getDegree(), vBasis.getDegree(), surface.isURational(), surface.isVRational(), uBasis.isPeriodic(),
            vBasis.isPeriodic(), 1., uResolution, vResolution);
    }

    /**
     * Index of the flat knot where the interval of the parameter starts. Takes the parameter inside of the domain. The
     * flat knots select the interval of the correct side near of repeated knots.
     */
    private static int locateSpan(BSplineBasis basis, double[] parameter)
    {
        int[] span = {0};
        double original = parameter[0];
        parameter[0] = normalizeParameter(basis, parameter[0]);
        BSplineKnotAlgorithms.locateParameter(basis.getDegree(), basis.getFlatKnots(),
            BSplineKnotAlgorithms.noMultiplicities(), original, basis.isPeriodic(), span, parameter);
        return span[0];
    }

    /** Index of the knot, inside of the rectangle, where the interval of the parameter starts. */
    private static int locateLocalSpan(_NurbsSurfaceData surface, boolean inUDirection, double[] parameter,
        KnotRectangle knots)
    {
        if (knots.getFirst(inUDirection) == knots.getLast(inUDirection)) {
            throw new InvalidBSplineException("_NurbsSurfaceEvaluation: the interval of knots is empty");
        }
        BSplineBasis basis = surface.getBasis(inUDirection);
        int[] span = {0};
        double original = parameter[0];
        BSplineKnotAlgorithms.locateParameter(basis.getDegree(), basis.getKnots(), basis.getMultiplicities(), original,
            basis.isPeriodic(), knots.getFirst(inUDirection), knots.getLast(inUDirection), span, parameter);
        return span[0];
    }
}
