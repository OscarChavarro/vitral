package vsdk.toolkit.mathCore.numericalAnalysis.bspline;

import vsdk.toolkit.common.dataStructures.RangedArray;
import vsdk.toolkit.common.dataStructures.RangedArray2D;
import vsdk.toolkit.common.dataStructures.RangedArray2DOfDoubles;
import vsdk.toolkit.common.dataStructures.RangedArrayOfDoubles;
import vsdk.toolkit.common.dataStructures.RangedArrayOfInts;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.mathCore.numericalAnalysis.polynomial.PolynomialAlgorithms;

/**
 * Algorithms of the B-spline surfaces. It is the `BSplSLib` of OCCT, and provides an implementation of geometric
 * functions for rational and non rational, periodic and non
 * periodic B-spline surface computation.
 *
 * It uses the methods for any number of dimensions of BSplineCurveAlgorithms.
 *
 * The B-spline surface is defined with:
 * . its control points :  RangedArray2D<Vector3Dd> poles
 * . its weights        :  RangedArray2DOfDoubles   weights
 * . its knots and their multiplicity in the two parametric
 * direction U and V: RangedArrayOfDoubles uKnots, vKnots and
 * RangedArrayOfInts uMultiplicities, vMultiplicities.
 * . the degree of the normalized Spline functions:
 * UDegree, VDegree
 *
 * . the Booleans URational, VRational to know if the weights
 * are constant in the U or V direction.
 *
 * . the Booleans UPeriodic, VRational to know if the surface
 * is periodic in the U or V direction.
 *
 * Warnings: The bounds of UKnots and uMultiplicities should be the
 * same, the bounds of VKnots and vMultiplicities should be the same,
 * the bounds of Poles and Weights should be the same.
 *
 * The Control points representation is:
 * poles(Uorigin,Vorigin) ...................poles(Uorigin,Vend)
 * .                                     .
 * .                                     .
 * poles(Uend, Vorigin) .....................poles(Uend, Vend)
 *
 * For the double array the row indice corresponds to the
 * parametric U direction and the columns indice corresponds
 * to the parametric V direction.
 *
 * Note: some functions accept null as array of weights or multiplicities.
 * That means no weights/no multiplicities passed.
 *
 * KeyWords :
 * B-spline surface, Functions, Library
 *
 * References:
 * - [BOHM1984] Bohm, W., Farin, G., Kahmann, J. "A survey of curve and surface
 *   methods in CAGD". Computer Aided Geometric Design 1(1), 1984, pp. 1-60.
 * - [BOEH1988] Boehm, W. "On de Boor-like algorithms and blossoming". Computer
 *   Aided Geometric Design 5(1), 1988, pp. 71-79.
 * - [GOLD1990] Goldman, R. "Blossoming and knot insertion algorithms for B-spline
 *   curves". Computer Aided Geometric Design 7(1-4), 1990, pp. 69-81.
 * - [GIAUnd] Giaume, H. "Modelisation des surfaces en CAO". Peugeot SA, no date.
 * - [FARInd] Farin, G. "Curves and Surfaces for Computer Aided Geometric Design: A
 *   Practical Guide". Academic Press (the original comment gives no edition).
 */
public class BSplineSurfaceAlgorithms
{
    private static final double[] ZERO_COORDINATES = {0.0, 0.0, 0.0};
    /** Maximum supported degree for B-spline surfaces. */
    private static final int MAXIMUM_DEGREE = BSplineCurveAlgorithms.getMaximumDegree();

    /** Form of the local poles prepared by prepareEvaluation. */
    private enum SurfaceValue
    {
        CARTESIAN, // point; constant weights are dropped
        HOMOGENEOUS, // weighted point and weight, always rational when weights exist
        AFFINE // weighted projection onto a direction and weight
    }

    /** Auxiliary structure providing buffers for poles and knots used in evaluation of bspline. */
    private static class BSplineSurfaceDataContainer
    {
        private int weightExponent; // Binary scale of the homogeneous coefficients.
        private final double[] poles;
        private final double[] firstKnots;
        private final double[] secondKnots;
        private final double[] derivatives;

        public BSplineSurfaceDataContainer(int uDegree, int vDegree)
        {
            poles = new double[4 * (Math.max(uDegree, 0) + 1) * (Math.max(vDegree, 0) + 1)];
            firstKnots = new double[2 * MAXIMUM_DEGREE];
            secondKnots = new double[2 * MAXIMUM_DEGREE];
            derivatives = new double[48];
        }

        public int getWeightExponent()
        {
            return weightExponent;
        }

        public void setWeightExponent(int value)
        {
            weightExponent = value;
        }

        public double[] getPoles()
        {
            return poles;
        }

        public double[] getFirstKnots()
        {
            return firstKnots;
        }

        public double[] getSecondKnots()
        {
            return secondKnots;
        }

        public double[] getDerivatives()
        {
            return derivatives;
        }
    }

    /** What is done with each group of count poles that are contiguous in a row, from (row, column). */
    private interface RowVisitor
    {
        void visit(int uPoleIndex, int vPoleIndex, int row, int column, int count);
    }

    /** Stores a coefficient, which is four numbers, of the Taylor expansion. */
    private interface CoefficientStore
    {
        void store(int row, int column, double[] coefficient, int exponent);
    }

    /**
     * The poles that have influence in a span of the surface. In a periodic surface they can straddle the last and
     * first ones.
     */
    private static class ActivePoles
    {
        private final RangedArray2D<Vector3Dd> poles;
        private final int firstRow;
        private final int firstColumn;
        private final int uDegree;
        private final int vDegree;

        public ActivePoles(RangedArray2D<Vector3Dd> poles, int firstRow, int firstColumn, int uDegree, int vDegree)
        {
            this.poles = poles;
            this.firstRow = firstRow;
            this.firstColumn = firstColumn;
            this.uDegree = uDegree;
            this.vDegree = vDegree;
        }

        /** Visits each group of poles that are contiguous in a row. */
        public void visitRows(RowVisitor visitor)
        {
            int column = firstColumn;
            for (int vPoleIndex = 0; vPoleIndex <= vDegree;) {
                int count = Math.min(vDegree + 1 - vPoleIndex, poles.getNumberOfColumns() - column);
                int row = firstRow;
                for (int uPoleIndex = 0; uPoleIndex <= uDegree; ++uPoleIndex) {
                    visitor.visit(uPoleIndex, vPoleIndex, row, column, count);
                    if (++row == poles.getNumberOfRows()) {
                        row = 0;
                    }
                }
                vPoleIndex += count;
                column = 0;
            }
        }

        /** Copies the poles to the evaluation buffer, multiplied by their scaled weights if rational. */
        public void copyTo(SurfaceValue mode, boolean rational, BSplineSurfaceDataContainer evaluationData,
            RangedArray2DOfDoubles weights, boolean isUFirst, Vector3Dd origin, Vector3Dd direction)
        {
            int dimension = (mode == SurfaceValue.AFFINE ? 1 : 3) + (rational ? 1 : 0);
            int uStride = isUFirst ? dimension * (vDegree + 1) : dimension;
            int vStride = isUFirst ? dimension : dimension * (uDegree + 1);
            double[] targets = evaluationData.getPoles();
            visitRows((uPoleIndex, vPoleIndex, row, column, count) -> {
                for (int offset = 0; offset < count; ++offset) {
                    Vector3Dd pole = poles.at(row, column + offset);
                    int target = uPoleIndex * uStride + (vPoleIndex + offset) * vStride;
                    double weight = 1.0;
                    if (rational) {
                        weight = Math.scalb(weights.at(row, column + offset), -evaluationData.getWeightExponent());
                        targets[target + dimension - 1] = weight;
                    }
                    if (mode == SurfaceValue.AFFINE) {
                        targets[target] = pole.subtract(origin).dotProduct(direction) * weight;
                    } else {
                        targets[target] = pole.x() * weight;
                        targets[target + 1] = pole.y() * weight;
                        targets[target + 2] = pole.z() * weight;
                    }
                }
            });
        }
    }

    /** Local knot interval and equivalent parameter for one surface direction. */
    public static class LocalSpan
    {
        private double parameter;
        private int first;
        private int last;
        private final boolean knot;

        public LocalSpan(double parameter, int first, int last, boolean knot)
        {
            this.parameter = parameter;
            this.first = first;
            this.last = last;
            this.knot = knot;
        }

        public double getParameter()
        {
            return parameter;
        }

        public void setParameter(double value)
        {
            parameter = value;
        }

        public int getFirst()
        {
            return first;
        }

        public void setFirst(int value)
        {
            first = value;
        }

        public int getLast()
        {
            return last;
        }

        public void setLast(int value)
        {
            last = value;
        }

        public boolean isKnot()
        {
            return knot;
        }
    }

    /**
     * Select an interior interval from an already located parameter.
     * Periodic seam parameters are mapped to the requested derivative side.
     * Localization, trim tolerance and input validation belong to the caller.
     * @param parameter before local side selection
     * @param side -1 for left, +1 for right, 0 for default
     * @param locatedFirst lower located distinct-knot index
     * @param locatedLast upper located index; equal to first at a knot
     * @param firstKnot first knot index of the active spline domain
     * @param lastKnot last knot index of the active spline domain
     * @param knots distinct knots
     * @param isPeriodic whether this direction is periodic
     * @return selected nonempty interval and whether localization identified a knot
     */
    public static LocalSpan selectLocalSpan(double parameter, int side, int locatedFirst, int locatedLast,
        int firstKnot, int lastKnot, RangedArrayOfDoubles knots, boolean isPeriodic)
    {
        LocalSpan result = new LocalSpan(parameter, locatedFirst, locatedLast, locatedFirst == locatedLast);
        if (result.isKnot() && isPeriodic && (locatedFirst == firstKnot || locatedFirst == lastKnot)) {
            if (side < 0) {
                result.setFirst(lastKnot);
                result.setLast(lastKnot);
                result.setParameter(knots.getValue(lastKnot));
            } else if (side > 0) {
                result.setFirst(firstKnot);
                result.setLast(firstKnot);
                result.setParameter(knots.getValue(firstKnot));
            }
        }
        int[] firstSpan = {result.getFirst()};
        int[] lastSpan = {result.getLast()};
        selectLocalSpan(side, result.getFirst(), result.getLast(), firstSpan, lastSpan, firstKnot, lastKnot);
        result.setFirst(firstSpan[0]);
        result.setLast(lastSpan[0]);
        return result;
    }

    /**
     * this is a one dimensional function
     * typedef  void (*EvaluatorFunction)  (
     * int     // Derivative Request
     * double    *   // StartEnd[2][2]
     * //  [0] = U
     * //  [1] = V
     * //        [0] = start
     * //        [1] = end
     * double        // UParameter
     * double        // VParamerer
     * double    &   // Result
     * int &) ;// Error Code
     * serves to multiply a given vectorial BSpline by a function
     * Computes the derivatives of a ratio of two-variables
     * functions x(u,v) / w(u,v) at orders
     * <N,M>, x(u,v) is a vector in dimension <3>.
     *
     * <ders> is an array containing the values of the
     * input derivatives from 0 to Math.min(<N>,<uDegree>), 0 to
     * Math.min(<M>,<vDegree>). For orders higher than
     * <uDegree,vDegree> the input derivatives are assumed to
     * be 0.
     *
     * The <ders> is a 2d array and the dimension of the
     * lines is always (<vDegree>+1) * (<3>+1), even
     * if <N> is smaller than <uDegree> (the derivatives
     * higher than <N> are not used).
     *
     * Content of <ders>:
     *
     * x(i,j)[k] means: the composant k of x derivated
     * (i) times in u and (j) times in v.
     *
     * ... First line ...
     *
     * x[1],x[2],...,x[3],w
     * x(0,1)[1],...,x(0,1)[3],w(1,0)
     * ...
     * x(0,vDegree)[1],...,x(0,vDegree)[3],w(0,vDegree)
     *
     * ... Then second line ...
     *
     * x(1,0)[1],...,x(1,0)[3],w(1,0)
     * x(1,1)[1],...,x(1,1)[3],w(1,1)
     * ...
     * x(1,vDegree)[1],...,x(1,vDegree)[3],w(1,vDegree)
     *
     * ...
     *
     * ... Last line ...
     *
     * x(uDegree,0)[1],...,x(uDegree,0)[3],w(uDegree,0)
     * x(uDegree,1)[1],...,x(uDegree,1)[3],w(uDegree,1)
     * ...
     * x(uDegree,vDegree)[1],...,x(uDegree,vDegree)[3],w(uDegree,vDegree)
     *
     * If <all> is false, only the derivative at order
     * <N,M> is computed. <rationalDerivatives> is an array of length
     * 3 which will contain the result :
     *
     * x(1)/w , x(2)/w ,  ... derivated <N> <M> times
     *
     * If <all> is true multiples derivatives are
     * computed. all the derivatives (i,j) with 0 <= i+j
     * <= Math.max(N,M) are computed. <rationalDerivatives> is an array of
     * length 3 * (<N>+1) * (<M>+1) which will contains:
     *
     * x(1)/w , x(2)/w ,  ...
     * x(1)/w , x(2)/w ,  ... derivated <0,1> times
     * x(1)/w , x(2)/w ,  ... derivated <0,2> times
     * ...
     * x(1)/w , x(2)/w ,  ... derivated <0,N> times
     *
     * x(1)/w , x(2)/w ,  ... derivated <1,0> times
     * x(1)/w , x(2)/w ,  ... derivated <1,1> times
     * ...
     * x(1)/w , x(2)/w ,  ... derivated <1,N> times
     *
     * x(1)/w , x(2)/w ,  ... derivated <N,0> times
     * ....
     * Warning: <rationalDerivatives> must be dimensioned properly.
     */
    public static void computeRationalDerivative(int uDegree, int vDegree, int uDerivativeOrder, int vDerivativeOrder,
        double[] homogeneousDerivatives, int homogeneousDerivativesOffset, double[] rationalDerivatives,
        int rationalDerivativesOffset, boolean all)
    {
        //
        //  if all is True all derivatives are computed. if Not only
        //  the requested N, M is computed
        //
        //                                           Numerator(u,v)
        //   let f(u,v) be a rational function  = ------------------
        //                                         Denominator(u,v)
        //
        //
        //   Let (N,M) the order of the derivatives we want : then since
        //   we have :
        //
        //         Numerator = f * Denominator
        //
        //   we derive :
        //
        //   (N,M)         1           (         (N M)                  (p q)            (N -p M-q) )
        //  f       =  ------------    (  Numerator   -  SUM SUM  a   * f    * Denominator          )
        //                       (0,0) (                 p<N q<M   p q                              )
        //             Denominator
        //
        //   with :
        //
        //              ( N )  ( M )
        //    a      =  (   )  (   )
        //     p q      ( p )  ( q )
        //
        //
        //   homogeneousDerivatives is an array where derivatives are stored in the following form
        //   Numerator is assumee to have 3 functions that is a vector of dimension
        //   3
        //
        //             (0,0)           (0,0)                       (0, DegV)           (0, DegV)
        //     Numerator     Denominator      ...         Numerator          Denominator
        //
        //             (1,0)           (1,0)                       (1, DegV)           (1, DegV)
        //     Numerator     Denominator      ...         Numerator          Denominator
        //
        //         ...........................................................
        //
        //
        //            (DegU,0)        (DegU,0)                  (DegU, DegV)           (DegU, DegV)
        //     Numerator     Denominator      ...         Numerator          Denominator
        //
        //
        int vOrder;
        int vLowerOrder;
        int lowerOrderIndex;
        int weightIndex;
        int uOrderLimit;
        int vOrderLimit;
        int vectorIndex;
        int weightStoreIndex;

        int vOrderCount = vDerivativeOrder + 1;
        int uOrderCount = uDerivativeOrder + 1;
        int uOrder;
        int vectorStride = (vOrderCount << 1) + vOrderCount;
        int homogeneousStride = (vDegree + 1) << 2;

        int numberOfDerivatives = (uOrderCount * vOrderCount);
        int numberOfCoordinates = all ? 0 : 3 * numberOfDerivatives;
        double[] storedDerivatives = new double[numberOfCoordinates];
        double[] resultArray = all ? rationalDerivatives : storedDerivatives;
        int resultArrayOffset = all ? rationalDerivativesOffset : 0;
        double[] storedWeights = new double[numberOfDerivatives];
        double[] homogeneousArray = homogeneousDerivatives;
        int homogeneousArrayOffset = homogeneousDerivativesOffset;
        double factor;

        double denominator = 1.0e0 / homogeneousArray[homogeneousArrayOffset + 3];
        int vectorRowStart = 0;
        int homogeneousRowStart = 0;
        if (uDegree < uDerivativeOrder) {
            uOrderLimit = uDegree;
        } else {
            uOrderLimit = uDerivativeOrder;
        }
        if (vDegree < vDerivativeOrder) {
            vOrderLimit = vDegree;
        } else {
            vOrderLimit = vDerivativeOrder;
        }
        int uAvailableCount = uOrderLimit + 1;
        int vAvailableCount = vOrderLimit + 1;
        int weightRowStart = -vOrderCount;

        for (uOrder = 0; uOrder < uAvailableCount; uOrder++) {
            weightRowStart += vOrderCount;
            vectorIndex = vectorRowStart;
            int homogeneousIndex = homogeneousRowStart;
            weightStoreIndex = weightRowStart;

            for (vOrder = 0; vOrder < vAvailableCount; vOrder++) {
                resultArray[resultArrayOffset + vectorIndex++] =
                    homogeneousArray[homogeneousArrayOffset + homogeneousIndex++];
                resultArray[resultArrayOffset + vectorIndex++] =
                    homogeneousArray[homogeneousArrayOffset + homogeneousIndex++];
                resultArray[resultArrayOffset + vectorIndex++] =
                    homogeneousArray[homogeneousArrayOffset + homogeneousIndex++];
                storedWeights[weightStoreIndex++] =
                    homogeneousArray[homogeneousArrayOffset + homogeneousIndex++];
            }

            for (vOrder = vAvailableCount; vOrder < vOrderCount; vOrder++) {
                resultArray[resultArrayOffset + vectorIndex++] = 0.;
                resultArray[resultArrayOffset + vectorIndex++] = 0.;
                resultArray[resultArrayOffset + vectorIndex++] = 0.;
                storedWeights[weightStoreIndex++] = 0.;
            }
            homogeneousRowStart += homogeneousStride;
            vectorRowStart += vectorStride;
        }
        vectorIndex = uAvailableCount * vectorStride;
        weightStoreIndex = uAvailableCount * vOrderCount;

        for (uOrder = uAvailableCount; uOrder < uOrderCount; uOrder++) {
            for (vOrder = 0; vOrder < vOrderCount; vOrder++) {
                resultArray[resultArrayOffset + vectorIndex++] = 0.0e0;
                resultArray[resultArrayOffset + vectorIndex++] = 0.0e0;
                resultArray[resultArrayOffset + vectorIndex++] = 0.0e0;
                storedWeights[weightStoreIndex++] = 0.0e0;
            }
        }

        // ---------------  Calculation ----------------
        weightRowStart = -vOrderCount;
        int resultRowStart = -vectorStride;

        for (uOrder = 0; uOrder <= uDerivativeOrder; uOrder++) {
            weightRowStart += vOrderCount;
            resultRowStart += vectorStride;
            int resultIndex = resultRowStart - 3;
            int weightEnd = weightRowStart;

            for (vOrder = 0; vOrder <= vDerivativeOrder; vOrder++) {
                weightEnd++;
                int lowerWeightOffset = -vOrderCount;
                int lowerResultOffset = -vectorStride;
                resultIndex += 3;

                for (int uLowerOrder = 0; uLowerOrder < uOrder; uLowerOrder++) {
                    lowerWeightOffset += vOrderCount;
                    lowerResultOffset += vectorStride;
                    lowerOrderIndex = lowerResultOffset;
                    weightIndex = weightEnd - lowerWeightOffset;
                    double uBinomial = PolynomialAlgorithms.getBinomialCoefficient(uOrder, uLowerOrder);

                    for (vLowerOrder = 0; vLowerOrder <= vOrder; vLowerOrder++) {
                        weightIndex--;
                        factor = uBinomial * PolynomialAlgorithms.getBinomialCoefficient(vOrder,
                            vLowerOrder) * storedWeights[weightIndex];
                        resultArray[resultArrayOffset + resultIndex] -= factor * resultArray[resultArrayOffset +
                            lowerOrderIndex];
                        lowerOrderIndex++;
                        resultIndex++;
                        resultArray[resultArrayOffset + resultIndex] -= factor * resultArray[resultArrayOffset +
                            lowerOrderIndex];
                        lowerOrderIndex++;
                        resultIndex++;
                        resultArray[resultArrayOffset + resultIndex] -= factor * resultArray[resultArrayOffset +
                            lowerOrderIndex];
                        lowerOrderIndex++;
                        resultIndex -= 2;
                    }
                }
                lowerOrderIndex = resultRowStart;
                weightIndex = vOrder + 1;
                double uBinomial = PolynomialAlgorithms.getBinomialCoefficient(uOrder, uOrder);

                for (vLowerOrder = 0; vLowerOrder < vOrder; vLowerOrder++) {
                    weightIndex--;
                    factor = uBinomial * PolynomialAlgorithms.getBinomialCoefficient(vOrder,
                        vLowerOrder) * storedWeights[weightIndex];
                    resultArray[resultArrayOffset + resultIndex] -= factor * resultArray[resultArrayOffset +
                        lowerOrderIndex];
                    lowerOrderIndex++;
                    resultIndex++;
                    resultArray[resultArrayOffset + resultIndex] -= factor * resultArray[resultArrayOffset +
                        lowerOrderIndex];
                    lowerOrderIndex++;
                    resultIndex++;
                    resultArray[resultArrayOffset + resultIndex] -= factor * resultArray[resultArrayOffset +
                        lowerOrderIndex];
                    lowerOrderIndex++;
                    resultIndex -= 2;
                }
                resultArray[resultArrayOffset + resultIndex] *= denominator;
                resultIndex++;
                resultArray[resultArrayOffset + resultIndex] *= denominator;
                resultIndex++;
                resultArray[resultArrayOffset + resultIndex] *= denominator;
                resultIndex -= 2;
            }
        }
        if (!all) {
            resultArray = rationalDerivatives;
            resultArrayOffset = rationalDerivativesOffset;
            lowerOrderIndex = uDerivativeOrder * vOrderCount + vDerivativeOrder;
            lowerOrderIndex = (lowerOrderIndex << 1) + lowerOrderIndex;
            resultArray[resultArrayOffset] = storedDerivatives[lowerOrderIndex];
            lowerOrderIndex++;
            resultArray[resultArrayOffset + 1] = storedDerivatives[lowerOrderIndex];
            lowerOrderIndex++;
            resultArray[resultArrayOffset + 2] = storedDerivatives[lowerOrderIndex];
        }
    }

    public static void computeRationalDerivative(int uDegree, int vDegree, int uDerivativeOrder, int vDerivativeOrder,
        double[] homogeneousDerivatives, int homogeneousDerivativesOffset, double[] rationalDerivatives,
        int rationalDerivativesOffset)
    {
        computeRationalDerivative(uDegree, vDegree, uDerivativeOrder, vDerivativeOrder, homogeneousDerivatives,
            homogeneousDerivativesOffset, rationalDerivatives, rationalDerivativesOffset, true);
    }

    /**
     * Evaluates the affine scalar (S(U,V) - origin) dot direction at the active poles.
     * Subtracting the origin before spline interpolation preserves small residuals.
     * @param uParameter U parameter inside the nonperiodic spline domain
     * @param vParameter V parameter inside the nonperiodic spline domain
     * @param poles surface poles in U and V order
     * @param weights positive weights, or null for a polynomial surface
     * @param uKnots flat U knot sequence
     * @param vKnots flat V knot sequence
     * @param uDegree U degree
     * @param vDegree V degree
     * @param origin origin of the affine equation
     * @param direction direction of its linear part
     * @return The scalar value at the given parameters.
     */
    public static double evaluateAffine(double uParameter, double vParameter, RangedArray2D<Vector3Dd> poles,
        RangedArray2DOfDoubles weights, RangedArrayOfDoubles uKnots, RangedArrayOfDoubles vKnots, int uDegree,
        int vDegree, Vector3Dd origin, Vector3Dd direction)
    {
        BSplineSurfaceDataContainer data = new BSplineSurfaceDataContainer(uDegree, vDegree);
        double[] firstParameter = new double[1];
        double[] secondParameter = new double[1];
        int[] firstDegree = new int[1];
        int[] secondDegree = new int[1];
        boolean[] isRational = new boolean[1];
        prepareEvaluation(SurfaceValue.AFFINE, uParameter, vParameter, uKnots.getLower(), vKnots.getLower(), uDegree,
            vDegree, weights != null, false, false, false, poles, weights, uKnots, vKnots, null, null, firstParameter,
            secondParameter, firstDegree, secondDegree, isRational, data, origin, direction);
        evaluatePrepared(firstParameter[0], secondParameter[0], firstDegree[0], secondDegree[0], isRational[0] ? 2 : 1,
            data);
        return isRational[0] ? data.getPoles()[0] / data.getPoles()[1] : data.getPoles()[0];
    }

    public static Vector3Dd computePoint(double uParameter, double vParameter, int uIndex, int vIndex,
        RangedArray2D<Vector3Dd> poles, RangedArray2DOfDoubles weights, RangedArrayOfDoubles uKnots,
        RangedArrayOfDoubles vKnots, RangedArrayOfInts uMultiplicities, RangedArrayOfInts vMultiplicities, int uDegree,
        int vDegree, boolean uRational, boolean vRational, boolean uPeriodic, boolean vPeriodic)
    {
        Vector3Dd[] point = new Vector3Dd[1];
        evaluateSurfacePoint(SurfaceValue.CARTESIAN, uParameter, vParameter, uIndex, vIndex, poles, weights, uKnots,
            vKnots, uMultiplicities, vMultiplicities, uDegree, vDegree, uRational, vRational, uPeriodic, vPeriodic,
            point);
        return point[0];
    }

    public static Vector3Dd[] computeUpToFirstDerivative(double uParameter, double vParameter, int uIndex, int vIndex,
        RangedArray2D<Vector3Dd> poles, RangedArray2DOfDoubles weights, RangedArrayOfDoubles uKnots,
        RangedArrayOfDoubles vKnots, RangedArrayOfInts uMultiplicities, RangedArrayOfInts vMultiplicities, int uDegree,
        int vDegree, boolean uRational, boolean vRational, boolean uPeriodic, boolean vPeriodic)
    {
        boolean[] rational = new boolean[1];
        int dimension;
        int coordinatesPerRow;
        double[] firstParameter = new double[1];
        double[] secondParameter = new double[1];
        int[] firstDegree = new int[1];
        int[] secondDegree = new int[1];
        double[] pointCoordinates = null;
        int pointCoordinatesOffset = 0;
        double[] firstDerivativeUCoordinates = null;
        int firstDerivativeUCoordinatesOffset = 0;
        double[] firstDerivativeVCoordinates = null;
        int firstDerivativeVCoordinatesOffset = 0;
        BSplineSurfaceDataContainer evaluationData = new BSplineSurfaceDataContainer(uDegree, vDegree);
        if (prepareEvaluation(uParameter, vParameter, uIndex, vIndex, uDegree, vDegree, uRational, vRational, uPeriodic,
            vPeriodic, poles, weights, uKnots, vKnots, uMultiplicities, vMultiplicities, firstParameter,
            secondParameter, firstDegree, secondDegree, rational, evaluationData)) {
            if (rational[0]) {
                dimension = 4;
                coordinatesPerRow = (secondDegree[0] + 1) << 2;
                BSplineCurveAlgorithms.evaluateDerivativesWithBohmAlgorithm(firstParameter[0], firstDegree[0], 1,
                    evaluationData.getFirstKnots(), 0, coordinatesPerRow, evaluationData.getPoles(), 0);
                BSplineCurveAlgorithms.evaluateDerivativesWithBohmAlgorithm(secondParameter[0], secondDegree[0], 1,
                    evaluationData.getSecondKnots(), 0, dimension, evaluationData.getPoles(), 0);
                BSplineCurveAlgorithms.evaluate(secondParameter[0], secondDegree[0], evaluationData.getSecondKnots(),
                    0, dimension, evaluationData.getPoles(), coordinatesPerRow);
                computeRationalDerivative(firstDegree[0], secondDegree[0], 1, 1, evaluationData.getPoles(), 0,
                    evaluationData.getDerivatives(), 0);
                pointCoordinates = evaluationData.getDerivatives();
                pointCoordinatesOffset = 0;
                firstDerivativeUCoordinates = pointCoordinates;
                firstDerivativeUCoordinatesOffset = pointCoordinatesOffset + 6;
                firstDerivativeVCoordinates = pointCoordinates;
                firstDerivativeVCoordinatesOffset = pointCoordinatesOffset + 3;
            } else {
                dimension = 3;
                coordinatesPerRow = secondDegree[0] + 1;
                coordinatesPerRow = (coordinatesPerRow << 1) + coordinatesPerRow;
                BSplineCurveAlgorithms.evaluateDerivativesWithBohmAlgorithm(firstParameter[0], firstDegree[0], 1,
                    evaluationData.getFirstKnots(), 0, coordinatesPerRow, evaluationData.getPoles(), 0);
                BSplineCurveAlgorithms.evaluateDerivativesWithBohmAlgorithm(secondParameter[0], secondDegree[0], 1,
                    evaluationData.getSecondKnots(), 0, dimension, evaluationData.getPoles(), 0);
                BSplineCurveAlgorithms.evaluate(secondParameter[0], secondDegree[0], evaluationData.getSecondKnots(),
                    0, dimension, evaluationData.getPoles(), coordinatesPerRow);
                pointCoordinates = evaluationData.getPoles();
                pointCoordinatesOffset = 0;
                firstDerivativeUCoordinates = pointCoordinates;
                firstDerivativeUCoordinatesOffset = pointCoordinatesOffset + coordinatesPerRow;
                firstDerivativeVCoordinates = pointCoordinates;
                firstDerivativeVCoordinatesOffset = pointCoordinatesOffset + 3;
            }
        } else {
            if (rational[0]) {
                dimension = 4;
                coordinatesPerRow = (secondDegree[0] + 1) << 2;
                BSplineCurveAlgorithms.evaluateDerivativesWithBohmAlgorithm(firstParameter[0], firstDegree[0], 1,
                    evaluationData.getFirstKnots(), 0, coordinatesPerRow, evaluationData.getPoles(), 0);
                BSplineCurveAlgorithms.evaluateDerivativesWithBohmAlgorithm(secondParameter[0], secondDegree[0], 1,
                    evaluationData.getSecondKnots(), 0, dimension, evaluationData.getPoles(), 0);
                BSplineCurveAlgorithms.evaluate(secondParameter[0], secondDegree[0], evaluationData.getSecondKnots(),
                    0, dimension, evaluationData.getPoles(), coordinatesPerRow);
                computeRationalDerivative(firstDegree[0], secondDegree[0], 1, 1, evaluationData.getPoles(), 0,
                    evaluationData.getDerivatives(), 0);
                pointCoordinates = evaluationData.getDerivatives();
                pointCoordinatesOffset = 0;
                firstDerivativeUCoordinates = pointCoordinates;
                firstDerivativeUCoordinatesOffset = pointCoordinatesOffset + 3;
                firstDerivativeVCoordinates = pointCoordinates;
                firstDerivativeVCoordinatesOffset = pointCoordinatesOffset + 6;
            } else {
                dimension = 3;
                coordinatesPerRow = secondDegree[0] + 1;
                coordinatesPerRow = (coordinatesPerRow << 1) + coordinatesPerRow;
                BSplineCurveAlgorithms.evaluateDerivativesWithBohmAlgorithm(firstParameter[0], firstDegree[0], 1,
                    evaluationData.getFirstKnots(), 0, coordinatesPerRow, evaluationData.getPoles(), 0);
                BSplineCurveAlgorithms.evaluateDerivativesWithBohmAlgorithm(secondParameter[0], secondDegree[0], 1,
                    evaluationData.getSecondKnots(), 0, dimension, evaluationData.getPoles(), 0);
                BSplineCurveAlgorithms.evaluate(secondParameter[0], secondDegree[0], evaluationData.getSecondKnots(),
                    0, dimension, evaluationData.getPoles(), coordinatesPerRow);
                pointCoordinates = evaluationData.getPoles();
                pointCoordinatesOffset = 0;
                firstDerivativeUCoordinates = pointCoordinates;
                firstDerivativeUCoordinatesOffset = pointCoordinatesOffset + 3;
                firstDerivativeVCoordinates = pointCoordinates;
                firstDerivativeVCoordinatesOffset = pointCoordinatesOffset + coordinatesPerRow;
            }
        }

        return new Vector3Dd[] {createVector(pointCoordinates, pointCoordinatesOffset),
            createVector(firstDerivativeUCoordinates, firstDerivativeUCoordinatesOffset),
            createVector(firstDerivativeVCoordinates, firstDerivativeVCoordinatesOffset)};
    }

    public static Vector3Dd[] computeUpToSecondDerivative(double uParameter, double vParameter, int uIndex, int vIndex,
        RangedArray2D<Vector3Dd> poles, RangedArray2DOfDoubles weights, RangedArrayOfDoubles uKnots,
        RangedArrayOfDoubles vKnots, RangedArrayOfInts uMultiplicities, RangedArrayOfInts vMultiplicities, int uDegree,
        int vDegree, boolean uRational, boolean vRational, boolean uPeriodic, boolean vPeriodic)
    {
        boolean[] rational = new boolean[1];
        int dimension;
        int coordinatesPerRow;
        double[] firstParameter = new double[1];
        double[] secondParameter = new double[1];
        int[] firstDegree = new int[1];
        int[] secondDegree = new int[1];
        double[] pointCoordinates = null;
        int pointCoordinatesOffset = 0;
        double[] firstDerivativeUCoordinates = null;
        int firstDerivativeUCoordinatesOffset = 0;
        double[] firstDerivativeVCoordinates = null;
        int firstDerivativeVCoordinatesOffset = 0;
        double[] secondDerivativeUCoordinates = null;
        int secondDerivativeUCoordinatesOffset = 0;
        double[] secondDerivativeVCoordinates = null;
        int secondDerivativeVCoordinatesOffset = 0;
        double[] mixedDerivativeUVCoordinates = null;
        int mixedDerivativeUVCoordinatesOffset = 0;
        BSplineSurfaceDataContainer evaluationData = new BSplineSurfaceDataContainer(uDegree, vDegree);
        if (prepareEvaluation(uParameter, vParameter, uIndex, vIndex, uDegree, vDegree, uRational, vRational, uPeriodic,
            vPeriodic, poles, weights, uKnots, vKnots, uMultiplicities, vMultiplicities, firstParameter,
            secondParameter, firstDegree, secondDegree, rational, evaluationData)) {
            if (rational[0]) {
                dimension = 4;
                coordinatesPerRow = (secondDegree[0] + 1) << 2;
                BSplineCurveAlgorithms.evaluateDerivativesWithBohmAlgorithm(firstParameter[0], firstDegree[0], 2,
                    evaluationData.getFirstKnots(), 0, coordinatesPerRow, evaluationData.getPoles(), 0);
                BSplineCurveAlgorithms.evaluateDerivativesWithBohmAlgorithm(secondParameter[0], secondDegree[0], 2,
                    evaluationData.getSecondKnots(), 0, dimension, evaluationData.getPoles(), 0);
                BSplineCurveAlgorithms.evaluateDerivativesWithBohmAlgorithm(secondParameter[0], secondDegree[0], 1,
                    evaluationData.getSecondKnots(), 0, dimension, evaluationData.getPoles(), coordinatesPerRow);
                if (firstDegree[0] > 1) {
                    BSplineCurveAlgorithms.evaluate(secondParameter[0], secondDegree[0],
                        evaluationData.getSecondKnots(), 0, dimension, evaluationData.getPoles(),
                        (coordinatesPerRow << 1));
                }
                computeRationalDerivative(firstDegree[0], secondDegree[0], 2, 2, evaluationData.getPoles(), 0,
                    evaluationData.getDerivatives(), 0);
                pointCoordinates = evaluationData.getDerivatives();
                pointCoordinatesOffset = 0;
                firstDerivativeUCoordinates = pointCoordinates;
                firstDerivativeUCoordinatesOffset = pointCoordinatesOffset + 9;
                firstDerivativeVCoordinates = pointCoordinates;
                firstDerivativeVCoordinatesOffset = pointCoordinatesOffset + 3;
                secondDerivativeUCoordinates = pointCoordinates;
                secondDerivativeUCoordinatesOffset = pointCoordinatesOffset + 18;
                secondDerivativeVCoordinates = pointCoordinates;
                secondDerivativeVCoordinatesOffset = pointCoordinatesOffset + 6;
                mixedDerivativeUVCoordinates = pointCoordinates;
                mixedDerivativeUVCoordinatesOffset = pointCoordinatesOffset + 12;
            } else {
                dimension = 3;
                coordinatesPerRow = secondDegree[0] + 1;
                coordinatesPerRow = (coordinatesPerRow << 1) + coordinatesPerRow;
                BSplineCurveAlgorithms.evaluateDerivativesWithBohmAlgorithm(firstParameter[0], firstDegree[0], 2,
                    evaluationData.getFirstKnots(), 0, coordinatesPerRow, evaluationData.getPoles(), 0);
                BSplineCurveAlgorithms.evaluateDerivativesWithBohmAlgorithm(secondParameter[0], secondDegree[0], 2,
                    evaluationData.getSecondKnots(), 0, dimension, evaluationData.getPoles(), 0);
                BSplineCurveAlgorithms.evaluateDerivativesWithBohmAlgorithm(secondParameter[0], secondDegree[0], 1,
                    evaluationData.getSecondKnots(), 0, dimension, evaluationData.getPoles(), coordinatesPerRow);
                if (firstDegree[0] > 1) {
                    BSplineCurveAlgorithms.evaluate(secondParameter[0], secondDegree[0],
                        evaluationData.getSecondKnots(), 0, dimension, evaluationData.getPoles(),
                        (coordinatesPerRow << 1));
                }
                pointCoordinates = evaluationData.getPoles();
                pointCoordinatesOffset = 0;
                firstDerivativeUCoordinates = pointCoordinates;
                firstDerivativeUCoordinatesOffset = pointCoordinatesOffset + coordinatesPerRow;
                firstDerivativeVCoordinates = pointCoordinates;
                firstDerivativeVCoordinatesOffset = pointCoordinatesOffset + 3;
                if (uDegree <= 1) {
                    secondDerivativeUCoordinates = ZERO_COORDINATES;
                    secondDerivativeUCoordinatesOffset = 0;
                } else {
                    secondDerivativeUCoordinates = pointCoordinates;
                    secondDerivativeUCoordinatesOffset = pointCoordinatesOffset + (coordinatesPerRow << 1);
                }
                if (vDegree <= 1) {
                    secondDerivativeVCoordinates = ZERO_COORDINATES;
                    secondDerivativeVCoordinatesOffset = 0;
                } else {
                    secondDerivativeVCoordinates = pointCoordinates;
                    secondDerivativeVCoordinatesOffset = pointCoordinatesOffset + 6;
                }
                mixedDerivativeUVCoordinates = pointCoordinates;
                mixedDerivativeUVCoordinatesOffset = pointCoordinatesOffset + (secondDegree[0] << 1) + secondDegree[0] +
                    6;
            }
        } else {
            if (rational[0]) {
                dimension = 4;
                coordinatesPerRow = (secondDegree[0] + 1) << 2;
                BSplineCurveAlgorithms.evaluateDerivativesWithBohmAlgorithm(firstParameter[0], firstDegree[0], 2,
                    evaluationData.getFirstKnots(), 0, coordinatesPerRow, evaluationData.getPoles(), 0);
                BSplineCurveAlgorithms.evaluateDerivativesWithBohmAlgorithm(secondParameter[0], secondDegree[0], 2,
                    evaluationData.getSecondKnots(), 0, dimension, evaluationData.getPoles(), 0);
                BSplineCurveAlgorithms.evaluateDerivativesWithBohmAlgorithm(secondParameter[0], secondDegree[0], 1,
                    evaluationData.getSecondKnots(), 0, dimension, evaluationData.getPoles(), coordinatesPerRow);
                if (firstDegree[0] > 1) {
                    BSplineCurveAlgorithms.evaluate(secondParameter[0], secondDegree[0],
                        evaluationData.getSecondKnots(), 0, dimension, evaluationData.getPoles(),
                        (coordinatesPerRow << 1));
                }
                computeRationalDerivative(firstDegree[0], secondDegree[0], 2, 2, evaluationData.getPoles(), 0,
                    evaluationData.getDerivatives(), 0);
                pointCoordinates = evaluationData.getDerivatives();
                pointCoordinatesOffset = 0;
                firstDerivativeUCoordinates = pointCoordinates;
                firstDerivativeUCoordinatesOffset = pointCoordinatesOffset + 3;
                firstDerivativeVCoordinates = pointCoordinates;
                firstDerivativeVCoordinatesOffset = pointCoordinatesOffset + 9;
                secondDerivativeUCoordinates = pointCoordinates;
                secondDerivativeUCoordinatesOffset = pointCoordinatesOffset + 6;
                secondDerivativeVCoordinates = pointCoordinates;
                secondDerivativeVCoordinatesOffset = pointCoordinatesOffset + 18;
                mixedDerivativeUVCoordinates = pointCoordinates;
                mixedDerivativeUVCoordinatesOffset = pointCoordinatesOffset + 12;
            } else {
                dimension = 3;
                coordinatesPerRow = secondDegree[0] + 1;
                coordinatesPerRow = (coordinatesPerRow << 1) + coordinatesPerRow;
                BSplineCurveAlgorithms.evaluateDerivativesWithBohmAlgorithm(firstParameter[0], firstDegree[0], 2,
                    evaluationData.getFirstKnots(), 0, coordinatesPerRow, evaluationData.getPoles(), 0);
                BSplineCurveAlgorithms.evaluateDerivativesWithBohmAlgorithm(secondParameter[0], secondDegree[0], 2,
                    evaluationData.getSecondKnots(), 0, dimension, evaluationData.getPoles(), 0);
                BSplineCurveAlgorithms.evaluateDerivativesWithBohmAlgorithm(secondParameter[0], secondDegree[0], 1,
                    evaluationData.getSecondKnots(), 0, dimension, evaluationData.getPoles(), coordinatesPerRow);
                if (firstDegree[0] > 1) {
                    BSplineCurveAlgorithms.evaluate(secondParameter[0], secondDegree[0],
                        evaluationData.getSecondKnots(), 0, dimension, evaluationData.getPoles(),
                        (coordinatesPerRow << 1));
                }
                pointCoordinates = evaluationData.getPoles();
                pointCoordinatesOffset = 0;
                firstDerivativeUCoordinates = pointCoordinates;
                firstDerivativeUCoordinatesOffset = pointCoordinatesOffset + 3;
                firstDerivativeVCoordinates = pointCoordinates;
                firstDerivativeVCoordinatesOffset = pointCoordinatesOffset + coordinatesPerRow;
                if (uDegree <= 1) {
                    secondDerivativeUCoordinates = ZERO_COORDINATES;
                    secondDerivativeUCoordinatesOffset = 0;
                } else {
                    secondDerivativeUCoordinates = pointCoordinates;
                    secondDerivativeUCoordinatesOffset = pointCoordinatesOffset + 6;
                }
                if (vDegree <= 1) {
                    secondDerivativeVCoordinates = ZERO_COORDINATES;
                    secondDerivativeVCoordinatesOffset = 0;
                } else {
                    secondDerivativeVCoordinates = pointCoordinates;
                    secondDerivativeVCoordinatesOffset = pointCoordinatesOffset + (coordinatesPerRow << 1);
                }
                mixedDerivativeUVCoordinates = pointCoordinates;
                mixedDerivativeUVCoordinatesOffset = pointCoordinatesOffset + (secondDegree[0] << 1) + secondDegree[0] +
                    6;
            }
        }

        return new Vector3Dd[] {createVector(pointCoordinates, pointCoordinatesOffset),
            createVector(firstDerivativeUCoordinates, firstDerivativeUCoordinatesOffset),
            createVector(firstDerivativeVCoordinates, firstDerivativeVCoordinatesOffset),
            createVector(secondDerivativeUCoordinates, secondDerivativeUCoordinatesOffset),
            createVector(secondDerivativeVCoordinates, secondDerivativeVCoordinatesOffset),
            createVector(mixedDerivativeUVCoordinates, mixedDerivativeUVCoordinatesOffset)};
    }

    public static Vector3Dd[] computeUpToThirdDerivative(double uParameter, double vParameter, int uIndex, int vIndex,
        RangedArray2D<Vector3Dd> poles, RangedArray2DOfDoubles weights, RangedArrayOfDoubles uKnots,
        RangedArrayOfDoubles vKnots, RangedArrayOfInts uMultiplicities, RangedArrayOfInts vMultiplicities, int uDegree,
        int vDegree, boolean uRational, boolean vRational, boolean uPeriodic, boolean vPeriodic)
    {
        boolean[] rational = new boolean[1];
        int dimension;
        int coordinatesPerRow;
        double[] firstParameter = new double[1];
        double[] secondParameter = new double[1];
        int[] firstDegree = new int[1];
        int[] secondDegree = new int[1];
        double[] pointCoordinates = null;
        int pointCoordinatesOffset = 0;
        double[] firstDerivativeUCoordinates = null;
        int firstDerivativeUCoordinatesOffset = 0;
        double[] firstDerivativeVCoordinates = null;
        int firstDerivativeVCoordinatesOffset = 0;
        double[] secondDerivativeUCoordinates = null;
        int secondDerivativeUCoordinatesOffset = 0;
        double[] secondDerivativeVCoordinates = null;
        int secondDerivativeVCoordinatesOffset = 0;
        double[] mixedDerivativeUVCoordinates = null;
        int mixedDerivativeUVCoordinatesOffset = 0;
        double[] thirdDerivativeUCoordinates = null;
        int thirdDerivativeUCoordinatesOffset = 0;
        double[] thirdDerivativeVCoordinates = null;
        int thirdDerivativeVCoordinatesOffset = 0;
        double[] thirdDerivativeUUVCoordinates = null;
        int thirdDerivativeUUVCoordinatesOffset = 0;
        double[] thirdDerivativeUVVCoordinates = null;
        int thirdDerivativeUVVCoordinatesOffset = 0;
        BSplineSurfaceDataContainer evaluationData = new BSplineSurfaceDataContainer(uDegree, vDegree);
        if (prepareEvaluation(uParameter, vParameter, uIndex, vIndex, uDegree, vDegree, uRational, vRational, uPeriodic,
            vPeriodic, poles, weights, uKnots, vKnots, uMultiplicities, vMultiplicities, firstParameter,
            secondParameter, firstDegree, secondDegree, rational, evaluationData)) {
            if (rational[0]) {
                dimension = 4;
                coordinatesPerRow = (secondDegree[0] + 1) << 2;
                BSplineCurveAlgorithms.evaluateDerivativesWithBohmAlgorithm(firstParameter[0], firstDegree[0], 3,
                    evaluationData.getFirstKnots(), 0, coordinatesPerRow, evaluationData.getPoles(), 0);
                BSplineCurveAlgorithms.evaluateDerivativesWithBohmAlgorithm(secondParameter[0], secondDegree[0], 3,
                    evaluationData.getSecondKnots(), 0, dimension, evaluationData.getPoles(), 0);
                BSplineCurveAlgorithms.evaluateDerivativesWithBohmAlgorithm(secondParameter[0], secondDegree[0], 2,
                    evaluationData.getSecondKnots(), 0, dimension, evaluationData.getPoles(), coordinatesPerRow);
                if (firstDegree[0] > 1) {
                    BSplineCurveAlgorithms.evaluateDerivativesWithBohmAlgorithm(secondParameter[0], secondDegree[0], 1,
                        evaluationData.getSecondKnots(), 0, dimension, evaluationData.getPoles(),
                        (coordinatesPerRow << 1));
                }
                if (firstDegree[0] > 2) {
                    BSplineCurveAlgorithms.evaluate(secondParameter[0], secondDegree[0],
                        evaluationData.getSecondKnots(), 0, dimension, evaluationData.getPoles(),
                        (coordinatesPerRow << 1) + coordinatesPerRow);
                }
                computeRationalDerivative(firstDegree[0], secondDegree[0], 3, 3, evaluationData.getPoles(), 0,
                    evaluationData.getDerivatives(), 0);
                pointCoordinates = evaluationData.getDerivatives();
                pointCoordinatesOffset = 0;
                firstDerivativeUCoordinates = pointCoordinates;
                firstDerivativeUCoordinatesOffset = pointCoordinatesOffset + 12;
                firstDerivativeVCoordinates = pointCoordinates;
                firstDerivativeVCoordinatesOffset = pointCoordinatesOffset + 3;
                secondDerivativeUCoordinates = pointCoordinates;
                secondDerivativeUCoordinatesOffset = pointCoordinatesOffset + 24;
                secondDerivativeVCoordinates = pointCoordinates;
                secondDerivativeVCoordinatesOffset = pointCoordinatesOffset + 6;
                mixedDerivativeUVCoordinates = pointCoordinates;
                mixedDerivativeUVCoordinatesOffset = pointCoordinatesOffset + 15;
                thirdDerivativeUCoordinates = pointCoordinates;
                thirdDerivativeUCoordinatesOffset = pointCoordinatesOffset + 36;
                thirdDerivativeVCoordinates = pointCoordinates;
                thirdDerivativeVCoordinatesOffset = pointCoordinatesOffset + 9;
                thirdDerivativeUUVCoordinates = pointCoordinates;
                thirdDerivativeUUVCoordinatesOffset = pointCoordinatesOffset + 27;
                thirdDerivativeUVVCoordinates = pointCoordinates;
                thirdDerivativeUVVCoordinatesOffset = pointCoordinatesOffset + 18;
            } else {
                dimension = 3;
                coordinatesPerRow = (secondDegree[0] + 1);
                coordinatesPerRow = (coordinatesPerRow << 1) + coordinatesPerRow;
                BSplineCurveAlgorithms.evaluateDerivativesWithBohmAlgorithm(firstParameter[0], firstDegree[0], 3,
                    evaluationData.getFirstKnots(), 0, coordinatesPerRow, evaluationData.getPoles(), 0);
                BSplineCurveAlgorithms.evaluateDerivativesWithBohmAlgorithm(secondParameter[0], secondDegree[0], 3,
                    evaluationData.getSecondKnots(), 0, dimension, evaluationData.getPoles(), 0);
                BSplineCurveAlgorithms.evaluateDerivativesWithBohmAlgorithm(secondParameter[0], secondDegree[0], 2,
                    evaluationData.getSecondKnots(), 0, dimension, evaluationData.getPoles(), coordinatesPerRow);
                if (firstDegree[0] > 1) {
                    BSplineCurveAlgorithms.evaluateDerivativesWithBohmAlgorithm(secondParameter[0], secondDegree[0], 1,
                        evaluationData.getSecondKnots(), 0, dimension, evaluationData.getPoles(),
                        (coordinatesPerRow << 1));
                }
                if (firstDegree[0] > 2) {
                    BSplineCurveAlgorithms.evaluate(secondParameter[0], secondDegree[0],
                        evaluationData.getSecondKnots(), 0, dimension, evaluationData.getPoles(),
                        (coordinatesPerRow << 1) + coordinatesPerRow);
                }
                pointCoordinates = evaluationData.getPoles();
                pointCoordinatesOffset = 0;
                firstDerivativeUCoordinates = pointCoordinates;
                firstDerivativeUCoordinatesOffset = pointCoordinatesOffset + coordinatesPerRow;
                firstDerivativeVCoordinates = pointCoordinates;
                firstDerivativeVCoordinatesOffset = pointCoordinatesOffset + 3;
                if (uDegree <= 1) {
                    secondDerivativeUCoordinates = ZERO_COORDINATES;
                    secondDerivativeUCoordinatesOffset = 0;
                    thirdDerivativeUUVCoordinates = ZERO_COORDINATES;
                    thirdDerivativeUUVCoordinatesOffset = 0;
                } else {
                    secondDerivativeUCoordinates = pointCoordinates;
                    secondDerivativeUCoordinatesOffset = pointCoordinatesOffset + (coordinatesPerRow << 1);
                    thirdDerivativeUUVCoordinates = pointCoordinates;
                    thirdDerivativeUUVCoordinatesOffset = pointCoordinatesOffset + (coordinatesPerRow << 1) + 3;
                }
                if (vDegree <= 1) {
                    secondDerivativeVCoordinates = ZERO_COORDINATES;
                    secondDerivativeVCoordinatesOffset = 0;
                    thirdDerivativeUVVCoordinates = ZERO_COORDINATES;
                    thirdDerivativeUVVCoordinatesOffset = 0;
                } else {
                    secondDerivativeVCoordinates = pointCoordinates;
                    secondDerivativeVCoordinatesOffset = pointCoordinatesOffset + 6;
                    thirdDerivativeUVVCoordinates = pointCoordinates;
                    thirdDerivativeUVVCoordinatesOffset = pointCoordinatesOffset + coordinatesPerRow + 6;
                }
                mixedDerivativeUVCoordinates = pointCoordinates;
                mixedDerivativeUVCoordinatesOffset = pointCoordinatesOffset + (secondDegree[0] << 1) + secondDegree[0] +
                    6;
                if (uDegree <= 2) {
                    thirdDerivativeUCoordinates = ZERO_COORDINATES;
                    thirdDerivativeUCoordinatesOffset = 0;
                } else {
                    thirdDerivativeUCoordinates = pointCoordinates;
                    thirdDerivativeUCoordinatesOffset = pointCoordinatesOffset + (coordinatesPerRow << 1) +
                        coordinatesPerRow;
                }
                if (vDegree <= 2) {
                    thirdDerivativeVCoordinates = ZERO_COORDINATES;
                    thirdDerivativeVCoordinatesOffset = 0;
                } else {
                    thirdDerivativeVCoordinates = pointCoordinates;
                    thirdDerivativeVCoordinatesOffset = pointCoordinatesOffset + 9;
                }
            }
        } else {
            if (rational[0]) {
                dimension = 4;
                coordinatesPerRow = (secondDegree[0] + 1) << 2;
                BSplineCurveAlgorithms.evaluateDerivativesWithBohmAlgorithm(firstParameter[0], firstDegree[0], 3,
                    evaluationData.getFirstKnots(), 0, coordinatesPerRow, evaluationData.getPoles(), 0);
                BSplineCurveAlgorithms.evaluateDerivativesWithBohmAlgorithm(secondParameter[0], secondDegree[0], 3,
                    evaluationData.getSecondKnots(), 0, dimension, evaluationData.getPoles(), 0);
                BSplineCurveAlgorithms.evaluateDerivativesWithBohmAlgorithm(secondParameter[0], secondDegree[0], 2,
                    evaluationData.getSecondKnots(), 0, dimension, evaluationData.getPoles(), coordinatesPerRow);
                if (firstDegree[0] > 1) {
                    BSplineCurveAlgorithms.evaluateDerivativesWithBohmAlgorithm(secondParameter[0], secondDegree[0], 1,
                        evaluationData.getSecondKnots(), 0, dimension, evaluationData.getPoles(),
                        (coordinatesPerRow << 1));
                }
                if (firstDegree[0] > 2) {
                    BSplineCurveAlgorithms.evaluate(secondParameter[0], secondDegree[0],
                        evaluationData.getSecondKnots(), 0, dimension, evaluationData.getPoles(),
                        (coordinatesPerRow << 1) + coordinatesPerRow);
                }
                computeRationalDerivative(firstDegree[0], secondDegree[0], 3, 3, evaluationData.getPoles(), 0,
                    evaluationData.getDerivatives(), 0);
                pointCoordinates = evaluationData.getDerivatives();
                pointCoordinatesOffset = 0;
                firstDerivativeUCoordinates = pointCoordinates;
                firstDerivativeUCoordinatesOffset = pointCoordinatesOffset + 3;
                firstDerivativeVCoordinates = pointCoordinates;
                firstDerivativeVCoordinatesOffset = pointCoordinatesOffset + 12;
                secondDerivativeUCoordinates = pointCoordinates;
                secondDerivativeUCoordinatesOffset = pointCoordinatesOffset + 6;
                secondDerivativeVCoordinates = pointCoordinates;
                secondDerivativeVCoordinatesOffset = pointCoordinatesOffset + 24;
                mixedDerivativeUVCoordinates = pointCoordinates;
                mixedDerivativeUVCoordinatesOffset = pointCoordinatesOffset + 15;
                thirdDerivativeUCoordinates = pointCoordinates;
                thirdDerivativeUCoordinatesOffset = pointCoordinatesOffset + 9;
                thirdDerivativeVCoordinates = pointCoordinates;
                thirdDerivativeVCoordinatesOffset = pointCoordinatesOffset + 36;
                thirdDerivativeUUVCoordinates = pointCoordinates;
                thirdDerivativeUUVCoordinatesOffset = pointCoordinatesOffset + 18;
                thirdDerivativeUVVCoordinates = pointCoordinates;
                thirdDerivativeUVVCoordinatesOffset = pointCoordinatesOffset + 27;
            } else {
                dimension = 3;
                coordinatesPerRow = (secondDegree[0] + 1);
                coordinatesPerRow = (coordinatesPerRow << 1) + coordinatesPerRow;
                BSplineCurveAlgorithms.evaluateDerivativesWithBohmAlgorithm(firstParameter[0], firstDegree[0], 3,
                    evaluationData.getFirstKnots(), 0, coordinatesPerRow, evaluationData.getPoles(), 0);
                BSplineCurveAlgorithms.evaluateDerivativesWithBohmAlgorithm(secondParameter[0], secondDegree[0], 3,
                    evaluationData.getSecondKnots(), 0, dimension, evaluationData.getPoles(), 0);
                BSplineCurveAlgorithms.evaluateDerivativesWithBohmAlgorithm(secondParameter[0], secondDegree[0], 2,
                    evaluationData.getSecondKnots(), 0, dimension, evaluationData.getPoles(), coordinatesPerRow);
                if (firstDegree[0] > 1) {
                    BSplineCurveAlgorithms.evaluateDerivativesWithBohmAlgorithm(secondParameter[0], secondDegree[0], 1,
                        evaluationData.getSecondKnots(), 0, dimension, evaluationData.getPoles(),
                        (coordinatesPerRow << 1));
                }
                if (firstDegree[0] > 2) {
                    BSplineCurveAlgorithms.evaluate(secondParameter[0], secondDegree[0],
                        evaluationData.getSecondKnots(), 0, dimension, evaluationData.getPoles(),
                        (coordinatesPerRow << 1) + coordinatesPerRow);
                }
                pointCoordinates = evaluationData.getPoles();
                pointCoordinatesOffset = 0;
                firstDerivativeUCoordinates = pointCoordinates;
                firstDerivativeUCoordinatesOffset = pointCoordinatesOffset + 3;
                firstDerivativeVCoordinates = pointCoordinates;
                firstDerivativeVCoordinatesOffset = pointCoordinatesOffset + coordinatesPerRow;
                if (uDegree <= 1) {
                    secondDerivativeUCoordinates = ZERO_COORDINATES;
                    secondDerivativeUCoordinatesOffset = 0;
                    thirdDerivativeUUVCoordinates = ZERO_COORDINATES;
                    thirdDerivativeUUVCoordinatesOffset = 0;
                } else {
                    secondDerivativeUCoordinates = pointCoordinates;
                    secondDerivativeUCoordinatesOffset = pointCoordinatesOffset + 6;
                    thirdDerivativeUUVCoordinates = pointCoordinates;
                    thirdDerivativeUUVCoordinatesOffset = pointCoordinatesOffset + coordinatesPerRow + 6;
                }
                if (vDegree <= 1) {
                    secondDerivativeVCoordinates = ZERO_COORDINATES;
                    secondDerivativeVCoordinatesOffset = 0;
                    thirdDerivativeUVVCoordinates = ZERO_COORDINATES;
                    thirdDerivativeUVVCoordinatesOffset = 0;
                } else {
                    secondDerivativeVCoordinates = pointCoordinates;
                    secondDerivativeVCoordinatesOffset = pointCoordinatesOffset + (coordinatesPerRow << 1);
                    thirdDerivativeUVVCoordinates = pointCoordinates;
                    thirdDerivativeUVVCoordinatesOffset = pointCoordinatesOffset + (coordinatesPerRow << 1) + 3;
                }
                mixedDerivativeUVCoordinates = pointCoordinates;
                mixedDerivativeUVCoordinatesOffset = pointCoordinatesOffset + (secondDegree[0] << 1) + secondDegree[0] +
                    6;
                if (uDegree <= 2) {
                    thirdDerivativeUCoordinates = ZERO_COORDINATES;
                    thirdDerivativeUCoordinatesOffset = 0;
                } else {
                    thirdDerivativeUCoordinates = pointCoordinates;
                    thirdDerivativeUCoordinatesOffset = pointCoordinatesOffset + 9;
                }
                if (vDegree <= 2) {
                    thirdDerivativeVCoordinates = ZERO_COORDINATES;
                    thirdDerivativeVCoordinatesOffset = 0;
                } else {
                    thirdDerivativeVCoordinates = pointCoordinates;
                    thirdDerivativeVCoordinatesOffset = pointCoordinatesOffset + (coordinatesPerRow << 1) +
                        coordinatesPerRow;
                }
            }
        }

        return new Vector3Dd[] {createVector(pointCoordinates, pointCoordinatesOffset),
            createVector(firstDerivativeUCoordinates, firstDerivativeUCoordinatesOffset),
            createVector(firstDerivativeVCoordinates, firstDerivativeVCoordinatesOffset),
            createVector(secondDerivativeUCoordinates, secondDerivativeUCoordinatesOffset),
            createVector(secondDerivativeVCoordinates, secondDerivativeVCoordinatesOffset),
            createVector(mixedDerivativeUVCoordinates, mixedDerivativeUVCoordinatesOffset),
            createVector(thirdDerivativeUCoordinates, thirdDerivativeUCoordinatesOffset),
            createVector(thirdDerivativeVCoordinates, thirdDerivativeVCoordinatesOffset),
            createVector(thirdDerivativeUUVCoordinates, thirdDerivativeUUVCoordinatesOffset),
            createVector(thirdDerivativeUVVCoordinates, thirdDerivativeUVVCoordinatesOffset)};
    }

    public static Vector3Dd computeDerivative(double uParameter, double vParameter, int uDerivativeOrder,
        int vDerivativeOrder, int uIndex, int vIndex, RangedArray2D<Vector3Dd> poles, RangedArray2DOfDoubles weights,
        RangedArrayOfDoubles uKnots, RangedArrayOfDoubles vKnots, RangedArrayOfInts uMultiplicities,
        RangedArrayOfInts vMultiplicities, int uDegree, int vDegree, boolean uRational, boolean vRational,
        boolean uPeriodic, boolean vPeriodic)
    {
        boolean[] rational = new boolean[1];
        double[] firstParameter = new double[1];
        double[] secondParameter = new double[1];
        int[] firstDegree = new int[1];
        int[] secondDegree = new int[1];

        BSplineSurfaceDataContainer evaluationData = new BSplineSurfaceDataContainer(uDegree, vDegree);
        boolean isUFirst = prepareEvaluation(uParameter, vParameter, uIndex, vIndex, uDegree, vDegree, uRational,
            vRational, uPeriodic, vPeriodic, poles, weights, uKnots, vKnots, uMultiplicities, vMultiplicities,
            firstParameter, secondParameter, firstDegree, secondDegree, rational, evaluationData);
        int dimension = rational[0] ? 4 : 3;

        if (!rational[0]) {
            if ((uDerivativeOrder > uDegree) || (vDerivativeOrder > vDegree)) {
                return new Vector3Dd(0., 0., 0.);
            }
        }

        int firstDerivativeOrder = isUFirst ? uDerivativeOrder : vDerivativeOrder;
        int secondDerivativeOrder = isUFirst ? vDerivativeOrder : uDerivativeOrder;

        BSplineCurveAlgorithms.evaluateDerivativesWithBohmAlgorithm(firstParameter[0], firstDegree[0],
            firstDerivativeOrder, evaluationData.getFirstKnots(), 0, dimension * (secondDegree[0] + 1),
            evaluationData.getPoles(), 0);

        for (int rowIndex = 0; rowIndex <= Math.min(firstDerivativeOrder, firstDegree[0]); rowIndex++) {
            BSplineCurveAlgorithms.evaluateDerivativesWithBohmAlgorithm(secondParameter[0], secondDegree[0],
                secondDerivativeOrder, evaluationData.getSecondKnots(), 0, dimension, evaluationData.getPoles(),
                rowIndex * dimension * (secondDegree[0] + 1));
        }

        double[] derivativeCoordinates = null;
        int derivativeCoordinatesOffset = 0;
        if (rational[0]) {
            computeRationalDerivative(firstDegree[0], secondDegree[0], firstDerivativeOrder, secondDerivativeOrder,
                evaluationData.getPoles(), 0, evaluationData.getDerivatives(), 0, false);
            derivativeCoordinates = evaluationData.getDerivatives();
            derivativeCoordinatesOffset = 0; // because all is false above
        } else {
            derivativeCoordinates = evaluationData.getPoles();
            derivativeCoordinatesOffset = (firstDerivativeOrder * (secondDegree[0] + 1) + secondDerivativeOrder) *
                dimension;
        }

        return createVector(derivativeCoordinates, derivativeCoordinatesOffset);
    }

    /**
     * Computes the poles and weights of an isoparametric
     * curve at parameter <param> (UIso if <isConstantU> is True,
     * VIso else).
     */
    public static void computeIsoparametricCurve(double parameter, boolean isConstantU, RangedArray2D<Vector3Dd> poles,
        RangedArray2DOfDoubles weights, RangedArrayOfDoubles knots, RangedArrayOfInts multiplicities, int degree,
        boolean periodic, RangedArray<Vector3Dd> curvePoles, RangedArrayOfDoubles curveWeights)
    {
        int[] index = {0};
        double[] newParameter = {parameter};
        boolean rational = weights != null;
        int dimension = rational ? 4 : 3;

        // compute local knots
        int numberOfKnots = (2 * degree);
        double[] localKnots = new double[numberOfKnots];
        BSplineKnotAlgorithms.locateParameter(degree, knots, multiplicities, newParameter[0], periodic, index,
            newParameter);
        BSplineKnotAlgorithms.buildKnots(degree, index[0], periodic, knots, multiplicities, localKnots,
            0);
        if (multiplicities == null) {
            index[0] -= knots.getLower() + degree;
        } else {
            index[0] = BSplineKnotAlgorithms.getPoleIndex(degree, index[0], periodic, multiplicities);
        }

        // copy the local poles
        int firstPoleIndex;
        int lastPoleIndex;
        int firstCurveIndex;
        int lastCurveIndex;

        if (isConstantU) {
            firstPoleIndex = poles.getLowerRow();
            lastPoleIndex = poles.getUpperRow();
            firstCurveIndex = poles.getLowerCol();
            lastCurveIndex = poles.getUpperCol();
        } else {
            firstPoleIndex = poles.getLowerCol();
            lastPoleIndex = poles.getUpperCol();
            firstCurveIndex = poles.getLowerRow();
            lastCurveIndex = poles.getUpperRow();
        }

        double[] localPoles = new double[(degree + 1) * (lastCurveIndex - firstCurveIndex + 1) * dimension];

        double[] localPole = localPoles;
        int localPoleOffset = 0;
        index[0] += firstPoleIndex;

        for (int functionIndex = 0; functionIndex <= degree; functionIndex++) {
            for (int curveIndex = firstCurveIndex; curveIndex <= lastCurveIndex; curveIndex++) {
                Vector3Dd point = isConstantU ? poles.getValue(index[0], curveIndex) : poles.getValue(curveIndex,
                    index[0]);
                if (rational) {
                    double weight = isConstantU ? weights.getValue(index[0], curveIndex)
                        : weights.getValue(curveIndex, index[0]);
                    localPole[localPoleOffset + 3] = weight;
                    localPole[localPoleOffset] = point.x() * weight;
                    localPole[localPoleOffset + 1] = point.y() * weight;
                    localPole[localPoleOffset + 2] = point.z() * weight;
                } else {
                    localPole[localPoleOffset] = point.x();
                    localPole[localPoleOffset + 1] = point.y();
                    localPole[localPoleOffset + 2] = point.z();
                }
                localPoleOffset += dimension;
            }
            index[0]++;
            if (index[0] > lastPoleIndex) {
                index[0] = firstPoleIndex;
            }
        }

        // compute the iso
        BSplineCurveAlgorithms.evaluate(newParameter[0], degree, localKnots, 0,
            (lastCurveIndex - firstCurveIndex + 1) * dimension, localPoles, 0);

        // get the result
        localPole = localPoles;
        localPoleOffset = 0;

        for (int curvePoleIndex = curvePoles.getLower(); curvePoleIndex <= curvePoles.getUpper(); curvePoleIndex++) {
            if (rational) {
                double poleWeight = localPole[localPoleOffset + 3];
                curveWeights.setValue(curvePoleIndex, poleWeight);
                curvePoles.setValue(curvePoleIndex, new Vector3Dd(localPole[localPoleOffset] / poleWeight,
                    localPole[localPoleOffset + 1] / poleWeight, localPole[localPoleOffset + 2] / poleWeight));
            } else {
                curvePoles.setValue(curvePoleIndex, createVector(localPole, localPoleOffset));
            }
            localPoleOffset += dimension;
        }

        // if the input is not rational but weights are wanted
        if (!rational && (curveWeights != null)) {
            for (int curvePoleIndex = curveWeights.getLower();
                curvePoleIndex <= curveWeights.getUpper(); curvePoleIndex++) {
                curveWeights.setValue(curvePoleIndex, 1.);
            }
        }
    }

    /** Used as argument for a non rational curve. */
    public static RangedArray2DOfDoubles noWeights()
    {
        return null;
    }

    /**
     * Perform the evaluation of the Taylor expansion
     * of the Bspline normalized between 0 and 1.
     * If rational computes the homogeneous Taylor expansion
     * for the numerator and stores it in cachePoles
     */
    public static void buildCache(double uParameter, double vParameter, double uSpanDomain, double vSpanDomain,
        boolean uPeriodic, boolean vPeriodic, int uDegree, int vDegree, int uIndex, int vIndex,
        RangedArrayOfDoubles uFlatKnots, RangedArrayOfDoubles vFlatKnots, RangedArray2D<Vector3Dd> poles,
        RangedArray2DOfDoubles weights, RangedArray2D<Vector3Dd> cachePoles, RangedArray2DOfDoubles cacheWeights)
    {
        buildCacheCoefficients(uParameter, vParameter, uSpanDomain, vSpanDomain, uPeriodic, vPeriodic, uDegree, vDegree,
            uIndex, vIndex, uFlatKnots, vFlatKnots, poles, weights,
            (row, column, coefficient, exponent) -> {
                restoreWeightScale(coefficient, 0, exponent);
                cachePoles.setAt(row, column, createVector(coefficient, 0));
                if (weights != null) {
                    cacheWeights.setAt(row, column, coefficient[3]);
                }
            });
    }

    /**
     * Perform the evaluation of the Taylor expansion
     * of the Bspline normalized between 0 and 1.
     * Stores the coefficients in an array. Rational numerator and denominator
     * coefficients share a binary scale to keep their ratio representable.
     */
    public static void buildCache(double uParameter, double vParameter, double uSpanDomain, double vSpanDomain,
        boolean uPeriodic, boolean vPeriodic, int uDegree, int vDegree, int uIndex, int vIndex,
        RangedArrayOfDoubles uFlatKnots, RangedArrayOfDoubles vFlatKnots, RangedArray2D<Vector3Dd> poles,
        RangedArray2DOfDoubles weights, RangedArray2DOfDoubles cacheArray)
    {
        int stride = weights != null ? 4 : 3;
        double[] target = cacheArray.getData();
        int[] targetPosition = {cacheArray.getPosition(cacheArray.getLowerRow(), cacheArray.getLowerCol())};
        buildCacheCoefficients(uParameter, vParameter, uSpanDomain, vSpanDomain, uPeriodic, vPeriodic, uDegree, vDegree,
            uIndex, vIndex, uFlatKnots, vFlatKnots, poles, weights,
            (row, column, coefficient, exponent) -> {
                System.arraycopy(coefficient, 0, target, targetPosition[0], stride);
                targetPosition[0] += stride;
            });
    }

    /** Evaluate each direction once, with the other direction stored as coordinates. */
    private static void evaluateCache(double uParameter, double vParameter, int uDegree, int vDegree, int dimension,
        BSplineSurfaceDataContainer data)
    {
        int numberOfUPoles = (uDegree + 1);
        int numberOfVPoles = (vDegree + 1);
        BSplineCurveAlgorithms.evaluateDerivativesWithBohmAlgorithm(uParameter, uDegree, uDegree,
            data.getFirstKnots(), 0, (dimension * numberOfVPoles), data.getPoles(), 0);
        int numberOfCoordinates = numberOfUPoles * numberOfVPoles * dimension;
        double[] transposed = new double[numberOfCoordinates];
        for (int uPoleIndex = 0; uPoleIndex < numberOfUPoles; ++uPoleIndex) {
            for (int vPoleIndex = 0; vPoleIndex < numberOfVPoles; ++vPoleIndex) {
                System.arraycopy(data.getPoles(), (uPoleIndex * numberOfVPoles + vPoleIndex) * dimension, transposed,
                    (vPoleIndex * numberOfUPoles + uPoleIndex) * dimension, dimension);
            }
        }
        BSplineCurveAlgorithms.evaluateDerivativesWithBohmAlgorithm(vParameter, vDegree, vDegree,
            data.getSecondKnots(), 0, (dimension * numberOfUPoles), transposed, 0);
        for (int uPoleIndex = 0; uPoleIndex < numberOfUPoles; ++uPoleIndex) {
            for (int vPoleIndex = 0; vPoleIndex < numberOfVPoles; ++vPoleIndex) {
                System.arraycopy(transposed, (vPoleIndex * numberOfUPoles + uPoleIndex) * dimension,
                    data.getPoles(), (uPoleIndex * numberOfVPoles + vPoleIndex) * dimension, dimension);
            }
        }
    }

    /** An explicit domain span selects its polynomial even when uParameter lies outside that span. */
    private static void locateSpan(int degree, RangedArrayOfDoubles knots, RangedArrayOfInts multiplicities,
        boolean periodic, double parameter, int[] index, double[] newParameter)
    {
        boolean isUsable = false;
        if (multiplicities != null) {
            int firstIndex = periodic ? knots.getLower() : BSplineKnotAlgorithms.getFirstUKnotIndex(degree,
                multiplicities);
            int lastIndex = periodic ? knots.getUpper() : BSplineKnotAlgorithms.getLastUKnotIndex(degree,
                multiplicities);
            isUsable = index[0] >= firstIndex && index[0] < lastIndex;
        } else {
            int firstIndex = knots.getLower() + degree;
            int lastIndex = knots.getUpper() - degree;
            if (!periodic && lastIndex - firstIndex == 1) {
                index[0] = firstIndex;
            }
            isUsable = index[0] >= firstIndex && index[0] < lastIndex &&
                knots.getValue(index[0]) < knots.getValue(index[0] + 1);
        }
        if (isUsable) {
            newParameter[0] = parameter;
            return;
        }
        index[0] = knots.getLower() - 1;
        BSplineKnotAlgorithms.locateParameter(degree, knots, multiplicities, parameter, periodic, index, newParameter);
    }

    /**
     * Fill the local knots and the local poles in the order of the smaller degree first.
     * Rational poles are multiplied by weights scaled by 2^-weightExponent.
     * Returns true when U is the first evaluated direction.
     */
    private static boolean prepareEvaluation(SurfaceValue mode, double uParameter, double vParameter, int uIndex,
        int vIndex, int uDegree, int vDegree, boolean uRational, boolean vRational, boolean uPeriodic,
        boolean vPeriodic, RangedArray2D<Vector3Dd> poles, RangedArray2DOfDoubles weights, RangedArrayOfDoubles uKnots,
        RangedArrayOfDoubles vKnots, RangedArrayOfInts uMultiplicities, RangedArrayOfInts vMultiplicities,
        double[] firstParameter, double[] secondParameter, int[] firstDegree, int[] secondDegree, boolean[] rational,
        BSplineSurfaceDataContainer evaluationData, Vector3Dd origin, Vector3Dd direction)
    {
        boolean isUFirst = uDegree <= vDegree;
        firstDegree[0] = isUFirst ? uDegree : vDegree;
        secondDegree[0] = isUFirst ? vDegree : uDegree;

        // Locate the active poles in surface order. Only the evaluation buffers change order.
        int[] uSpan = {uIndex};
        int[] vSpan = {vIndex};
        locateSpan(uDegree, uKnots, uMultiplicities, uPeriodic, uParameter, uSpan, isUFirst ? firstParameter
            : secondParameter);
        locateSpan(vDegree, vKnots, vMultiplicities, vPeriodic, vParameter, vSpan, isUFirst ? secondParameter
            : firstParameter);
        BSplineKnotAlgorithms.buildKnots(uDegree, uSpan[0], uPeriodic, uKnots, uMultiplicities, isUFirst
            ? evaluationData.getFirstKnots() : evaluationData.getSecondKnots(), 0);
        BSplineKnotAlgorithms.buildKnots(vDegree, vSpan[0], vPeriodic, vKnots, vMultiplicities, isUFirst
            ? evaluationData.getSecondKnots() : evaluationData.getFirstKnots(), 0);

        int uOffset = uMultiplicities == null ? uSpan[0] - uKnots.getLower() - uDegree
            : BSplineKnotAlgorithms.getPoleIndex(uDegree, uSpan[0], uPeriodic, uMultiplicities);
        int vOffset = vMultiplicities == null ? vSpan[0] - vKnots.getLower() - vDegree
            : BSplineKnotAlgorithms.getPoleIndex(vDegree, vSpan[0], vPeriodic, vMultiplicities);
        // A periodic span can straddle the last and first poles.
        int firstRow = uOffset < 0 ? poles.getNumberOfRows() - 1 : uOffset;
        int firstColumn = vOffset < 0 ? poles.getNumberOfColumns() - 1 : vOffset;
        ActivePoles activePoles = new ActivePoles(poles, firstRow, firstColumn, uDegree, vDegree);

        evaluationData.setWeightExponent(0);
        rational[0] = false;
        if (mode == SurfaceValue.HOMOGENEOUS ? weights != null : uRational || vRational) {
            double firstWeight = weights.at(firstRow, firstColumn);
            double[] weightRange = {firstWeight, firstWeight};
            activePoles.visitRows((uPoleIndex, vPoleIndex, row, column, count) -> {
                for (int offset = 0; offset < count; ++offset) {
                    double weight = weights.at(row, column + offset);
                    if (weight < weightRange[0]) {
                        weightRange[0] = weight;
                    }
                    if (weight > weightRange[1]) {
                        weightRange[1] = weight;
                    }
                }
            });
            double minimumWeight = weightRange[0];
            double maximumWeight = weightRange[1];
            // Surface weights are positive. Constant weights cancel in the Cartesian result.
            rational[0] = mode == SurfaceValue.HOMOGENEOUS || minimumWeight != maximumWeight;
            if (rational[0]) {
                evaluationData.setWeightExponent(BSplineBasisRecurrence.weightScaleExponent(minimumWeight,
                    maximumWeight));
            }
        }

        activePoles.copyTo(mode, rational[0], evaluationData, weights, isUFirst, origin, direction);
        return isUFirst;
    }

    private static boolean prepareEvaluation(double uParameter, double vParameter, int uIndex, int vIndex, int uDegree,
        int vDegree, boolean uRational, boolean vRational, boolean uPeriodic, boolean vPeriodic,
        RangedArray2D<Vector3Dd> poles, RangedArray2DOfDoubles weights, RangedArrayOfDoubles uKnots,
        RangedArrayOfDoubles vKnots, RangedArrayOfInts uMultiplicities, RangedArrayOfInts vMultiplicities,
        double[] firstParameter, double[] secondParameter, int[] firstDegree, int[] secondDegree, boolean[] rational,
        BSplineSurfaceDataContainer evaluationData)
    {
        return prepareEvaluation(SurfaceValue.CARTESIAN, uParameter, vParameter, uIndex, vIndex, uDegree, vDegree,
            uRational, vRational, uPeriodic, vPeriodic, poles, weights, uKnots, vKnots, uMultiplicities,
            vMultiplicities, firstParameter, secondParameter, firstDegree, secondDegree, rational, evaluationData, null,
            null);
    }

    private static Vector3Dd createVector(double[] coordinates, int coordinatesOffset)
    {
        return new Vector3Dd(coordinates[coordinatesOffset], coordinates[coordinatesOffset + 1],
            coordinates[coordinatesOffset + 2]);
    }

    private static void evaluatePrepared(double uParameter, double vParameter, int uDegree, int vDegree, int dimension,
        BSplineSurfaceDataContainer data)
    {
        BSplineCurveAlgorithms.evaluate(uParameter, uDegree, data.getFirstKnots(), 0, dimension * (vDegree + 1),
            data.getPoles(), 0);
        BSplineCurveAlgorithms.evaluate(vParameter, vDegree, data.getSecondKnots(), 0, dimension, data.getPoles(),
            0);
    }

    /** Restore the input scale of the three numerator coordinates and the denominator. */
    private static void restoreWeightScale(double[] values, int valuesOffset, int exponent)
    {
        if (exponent == 0) {
            return;
        }
        for (int coordinate = 0; coordinate < 4; ++coordinate) {
            values[valuesOffset + coordinate] = Math.scalb(values[valuesOffset + coordinate], exponent);
        }
    }

    private static double evaluateSurfacePoint(SurfaceValue mode, double uParameter, double vParameter, int uIndex,
        int vIndex, RangedArray2D<Vector3Dd> poles, RangedArray2DOfDoubles weights, RangedArrayOfDoubles uKnots,
        RangedArrayOfDoubles vKnots, RangedArrayOfInts uMultiplicities, RangedArrayOfInts vMultiplicities, int uDegree,
        int vDegree, boolean uRational, boolean vRational, boolean uPeriodic, boolean vPeriodic, Vector3Dd[] point)
    {
        boolean[] isRational = new boolean[1];
        double[] firstParameter = new double[1];
        double[] secondParameter = new double[1];
        int[] firstDegree = new int[1];
        int[] secondDegree = new int[1];

        BSplineSurfaceDataContainer data = new BSplineSurfaceDataContainer(uDegree, vDegree);
        prepareEvaluation(mode, uParameter, vParameter, uIndex, vIndex, uDegree, vDegree, uRational, vRational,
            uPeriodic, vPeriodic, poles, weights, uKnots, vKnots, uMultiplicities, vMultiplicities, firstParameter,
            secondParameter, firstDegree, secondDegree, isRational, data, null, null);
        int dimension = isRational[0] ? 4 : 3;
        evaluatePrepared(firstParameter[0], secondParameter[0], firstDegree[0], secondDegree[0], dimension, data);
        if (mode == SurfaceValue.CARTESIAN) {
            double weight = isRational[0] ? data.getPoles()[3] : 1.0;
            point[0] = new Vector3Dd(data.getPoles()[0] / weight, data.getPoles()[1] / weight,
                data.getPoles()[2] / weight);
            return 1.0;
        }
        restoreWeightScale(data.getPoles(), 0, data.getWeightExponent());
        point[0] = createVector(data.getPoles(), 0);
        return isRational[0] ? data.getPoles()[3] : 1.0;
    }

    private static void buildCacheCoefficients(double uParameter, double vParameter, double uSpanDomain,
        double vSpanDomain, boolean uPeriodic, boolean vPeriodic, int uDegree, int vDegree, int uIndex, int vIndex,
        RangedArrayOfDoubles uFlatKnots, RangedArrayOfDoubles vFlatKnots, RangedArray2D<Vector3Dd> poles,
        RangedArray2DOfDoubles weights, CoefficientStore coefficientStore)
    {
        BSplineSurfaceDataContainer data = new BSplineSurfaceDataContainer(uDegree, vDegree);
        double[] firstParameter = new double[1];
        double[] secondParameter = new double[1];
        int[] firstDegree = new int[1];
        int[] secondDegree = new int[1];
        boolean[] isRational = new boolean[1];

        boolean isUFirst = prepareEvaluation(uParameter, vParameter, uIndex, vIndex, uDegree, vDegree, weights != null,
            weights != null, uPeriodic, vPeriodic, poles, weights, uFlatKnots, vFlatKnots, null, null, firstParameter,
            secondParameter, firstDegree, secondDegree, isRational, data);

        int dimension = isRational[0] ? 4 : 3;
        evaluateCache(firstParameter[0], secondParameter[0], firstDegree[0], secondDegree[0], dimension, data);
        double firstSpan = isUFirst ? uSpanDomain : vSpanDomain;
        double secondSpan = isUFirst ? vSpanDomain : uSpanDomain;
        double secondFactor = 1.0;
        for (int secondOrder = 0; secondOrder <= secondDegree[0]; ++secondOrder) {
            double firstFactor = 1.0;
            for (int firstOrder = 0; firstOrder <= firstDegree[0]; ++firstOrder) {
                // Convert derivatives to coefficients in the normalized span parameters.
                double[] derivative = data.getPoles();
                int derivativeOffset = (firstOrder * (secondDegree[0] + 1) + secondOrder) * dimension;
                double factor = firstFactor * secondFactor;
                double[] coefficient = {factor * derivative[derivativeOffset],
                    factor * derivative[derivativeOffset + 1], factor * derivative[derivativeOffset + 2], isRational[0]
                    ? factor * derivative[derivativeOffset + 3] : (firstOrder == 0 && secondOrder == 0 ? 1 : 0)};
                coefficientStore.store(secondOrder, firstOrder, coefficient, data.getWeightExponent());
                firstFactor *= firstSpan / (firstOrder + 1);
            }
            secondFactor *= secondSpan / (secondOrder + 1);
        }
    }

    private static void selectLocalSpan(int side, int first, int last, int[] firstSpan, int[] lastSpan, int firstKnot,
        int lastKnot)
    {
        if (first != last) {
            // not a knot
            if (first < firstKnot) {
                firstSpan[0] = firstKnot;
                lastSpan[0] = firstKnot + 1;
            } else if (last > lastKnot) {
                firstSpan[0] = lastKnot - 1;
                lastSpan[0] = lastKnot;
            } else if (first >= (lastKnot - 1)) {
                firstSpan[0] = lastKnot - 1;
                lastSpan[0] = lastKnot;
            } else if (last <= firstKnot + 1) {
                firstSpan[0] = firstKnot;
                lastSpan[0] = firstKnot + 1;
            } else if (first > last) {
                firstSpan[0] = last - 1;
                lastSpan[0] = last;
            } else {
                firstSpan[0] = first;
                lastSpan[0] = last;
            }
        } else {
            if (first <= firstKnot) {
                firstSpan[0] = firstKnot;
                lastSpan[0] = firstKnot + 1;
            } else if (last >= lastKnot) {
                firstSpan[0] = lastKnot - 1;
                lastSpan[0] = lastKnot;
            } else {
                // last knot
                if (side == -1) {
                    firstSpan[0] = first - 1;
                    lastSpan[0] = last;
                } else {
                    firstSpan[0] = first;
                    lastSpan[0] = last + 1;
                }
            }
        }
    }
}
