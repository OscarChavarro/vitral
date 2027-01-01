package vsdk.toolkit.mathCore.numericalAnalysis.polynomial;

/**
 * Computes the derivatives of a quotient of functions from the ones of its numerator and its denominator. It is what a
 * rational curve needs after the evaluation of its homogeneous coordinates.
 *
 * It was part of the `PLib` of OCCT.
 */
public class RationalDerivatives
{
    /**
     * Computes derivativeRequest derivatives of a ratio at
     * of a BSpline function of degree <Degree>
     * dimension <dimension>.
     *
     * <polesDerivatives> is an array containing the values
     * of the input derivatives from 0 to <derivativeRequest>
     * For orders higher than <Degree> the input
     * derivatives are assumed to be 0.
     *
     * Content of <PoleasDerivatives> :
     *
     * x(1),x(2),...,x(dimension)
     * x'(1),x'(2),...,x'(dimension)
     * x''(1),x''(2),...,x''(dimension)
     *
     * weightsDerivatives is an array that contains derivatives
     * from 0 to <derivativeRequest>
     * After returning from the routine the array
     * computeRationalDerivatives contains the following
     * x(1)/w , x(2)/w ,  ...
     * x(1)/w , x(2)/w ,  ... derivated once
     * x(1)/w , x(2)/w ,  ... twice
     * x(1)/w , x(2)/w ,  ... derivated <derivativeRequest> times
     *
     * The array computeRationalDerivatives and polesDerivatives
     * can be same since the overwrite is non destructive within
     * the algorithm
     *
     * Warning: <rationalDerivatives> must be dimensioned properly.
     */
    public static void computeRationalDerivatives(int derivativeRequest, int dimension, double[] polesDerivatives,
        int polesDerivativesOffset, double[] weightsDerivatives, int weightsDerivativesOffset,
        double[] rationalDerivatives, int rationalDerivativesOffset)
    {
        //
        // Our purpose is to compute f = (u/v) derivated N times
        //
        //  We Write  u = fv
        //  Let C(N,P) be the binomial
        //
        //        then we have
        //
        //         (q)                             (p)   (q-p)
        //        u    =     SUM          C (q,p) f     v
        //                p = 0 to q
        //
        //
        //        Therefore
        //
        //
        //         (q)         (   (q)                               (p)   (q-p)   )
        //        f    = (1/v) (  u    -     SUM            C (q,p) f     v        )
        //                     (          p = 0 to q-1                             )
        //
        //
        // make arrays for the binomial since computing it each time could
        // raize a performance issue
        //
        double[] polesArray = polesDerivatives;
        int polesArrayOffset = polesDerivativesOffset;
        double[] weightsArray = weightsDerivatives;
        int weightsArrayOffset = weightsDerivativesOffset;
        double[] rationalArray = rationalDerivatives;
        int rationalArrayOffset = rationalDerivativesOffset;
        double factor;

        int derivativeOrder;
        int resultIndex;
        int lowerResultIndex;
        int lowerRowStart;
        int lowerOrder;
        int numberOfOrders = derivativeRequest + 1;

        double[] binomialArray = new double[numberOfOrders];

        for (derivativeOrder = 0; derivativeOrder < numberOfOrders; derivativeOrder++) {
            binomialArray[derivativeOrder] = 1.0e0;
        }
        double inverseWeight = 1.0e0 / weightsArray[weightsArrayOffset];
        if (dimension == 3) {
            resultIndex = 0;
            lowerRowStart = -6;

            for (derivativeOrder = 0; derivativeOrder < numberOfOrders; derivativeOrder++) {
                lowerRowStart += 3;
                lowerResultIndex = lowerRowStart;
                rationalArray[rationalArrayOffset + resultIndex] = polesArray[polesArrayOffset + resultIndex];
                resultIndex++;
                rationalArray[rationalArrayOffset + resultIndex] = polesArray[polesArrayOffset + resultIndex];
                resultIndex++;
                rationalArray[rationalArrayOffset + resultIndex] = polesArray[polesArrayOffset + resultIndex];
                resultIndex -= 2;

                for (lowerOrder = derivativeOrder - 1; lowerOrder >= 0; lowerOrder--) {
                    factor = binomialArray[lowerOrder] * weightsArray[weightsArrayOffset +
                        derivativeOrder - lowerOrder];
                    rationalArray[rationalArrayOffset + resultIndex] -= factor * rationalArray[rationalArrayOffset +
                        lowerResultIndex];
                    resultIndex++;
                    lowerResultIndex++;
                    rationalArray[rationalArrayOffset + resultIndex] -= factor * rationalArray[rationalArrayOffset +
                        lowerResultIndex];
                    resultIndex++;
                    lowerResultIndex++;
                    rationalArray[rationalArrayOffset + resultIndex] -= factor * rationalArray[rationalArrayOffset +
                        lowerResultIndex];
                    resultIndex -= 2;
                    lowerResultIndex -= 5;
                }

                for (lowerOrder = derivativeOrder; lowerOrder >= 1; lowerOrder--) {
                    binomialArray[lowerOrder] += binomialArray[lowerOrder -
                        1];
                }
                rationalArray[rationalArrayOffset + resultIndex] *= inverseWeight;
                resultIndex++;
                rationalArray[rationalArrayOffset + resultIndex] *= inverseWeight;
                resultIndex++;
                rationalArray[rationalArrayOffset + resultIndex] *= inverseWeight;
                resultIndex++;
            }
        } else {
            int coordinate;
            int doubleDimension = dimension << 1;
            resultIndex = 0;
            lowerRowStart = -doubleDimension;

            for (derivativeOrder = 0; derivativeOrder < numberOfOrders; derivativeOrder++) {
                lowerRowStart += dimension;
                lowerResultIndex = lowerRowStart;

                for (coordinate = 0; coordinate < dimension; coordinate++) {
                    rationalArray[rationalArrayOffset + resultIndex] = polesArray[polesArrayOffset + resultIndex];
                    resultIndex++;
                }
                resultIndex -= dimension;

                for (lowerOrder = derivativeOrder - 1; lowerOrder >= 0; lowerOrder--) {
                    factor = binomialArray[lowerOrder] * weightsArray[weightsArrayOffset +
                        derivativeOrder - lowerOrder];

                    for (coordinate = 0; coordinate < dimension; coordinate++) {
                        rationalArray[rationalArrayOffset + resultIndex] -= factor * rationalArray[rationalArrayOffset +
                            lowerResultIndex];
                        resultIndex++;
                        lowerResultIndex++;
                    }
                    resultIndex -= dimension;
                    lowerResultIndex -= doubleDimension;
                }

                for (lowerOrder = derivativeOrder; lowerOrder >= 1; lowerOrder--) {
                    binomialArray[lowerOrder] += binomialArray[lowerOrder -
                        1];
                }

                for (coordinate = 0; coordinate < dimension; coordinate++) {
                    rationalArray[rationalArrayOffset + resultIndex] *= inverseWeight;
                    resultIndex++;
                }
            }
        }
    }

    /**
     * Computes the derivatives of a ratio at order
     * <N> in dimension <dimension>.
     *
     * <ders> is an array containing the values of the
     * input derivatives from 0 to Math.min(<N>,<degree>).
     * For orders higher than <degree> the inputcd /s2d1/BMDL/
     * derivatives are assumed to be 0.
     *
     * Content of <ders>:
     *
     * x(1),x(2),...,x(dimension),w
     * x'(1),x'(2),...,x'(dimension),w'
     * x''(1),x''(2),...,x''(dimension),w''
     *
     * If <all> is false, only the derivative at order
     * <N> is computed. <rationalDerivatives> is an array of length
     * dimension which will contain the result:
     *
     * x(1)/w , x(2)/w ,  ... derivated <N> times
     *
     * If <all> is true all the derivatives up to order
     * <N> are computed. <rationalDerivatives> is an array of length
     * dimension * (N+1) which will contains:
     *
     * x(1)/w , x(2)/w ,  ...
     * x(1)/w , x(2)/w ,  ... derivated <1> times
     * x(1)/w , x(2)/w ,  ... derivated <2> times
     * ...
     * x(1)/w , x(2)/w ,  ... derivated <N> times
     *
     * Warning: <rationalDerivatives> must be dimensioned properly.
     */
    public static void computeRationalDerivative(int degree, int derivativeRequest, int dimension,
        double[] homogeneousDerivatives, int homogeneousDerivativesOffset, double[] rationalDerivatives,
        int rationalDerivativesOffset, boolean all)
    {
        //
        // Our purpose is to compute f = (u/v) derivated N = derivativeRequest times
        //
        //  We Write  u = fv
        //  Let C(N,P) be the binomial
        //
        //        then we have
        //
        //         (q)                             (p)   (q-p)
        //        u    =     SUM          C (q,p) f     v
        //                p = 0 to q
        //
        //
        //        Therefore
        //
        //
        //         (q)         (   (q)                               (p)   (q-p)   )
        //        f    = (1/v) (  u    -     SUM            C (q,p) f     v        )
        //                     (          p = 0 to q-1                             )
        //
        //
        // make arrays for the binomial since computing it each time could raise a performance
        // issue
        // As oppose to the method below the <Der> array is organized in the following
        // fashion :
        //
        //  u (1)     u (2) ....   u  (dimension)     v (1)
        //
        //   (1)       (1)          (1)                (1)
        //  u (1)     u (2) ....   u  (dimension)     v (1)
        //
        //   ............................................
        //
        //   (degree)  (degree)     (degree)           (degree)
        //  u (1)     u (2) ....   u  (dimension)     v (1)
        //
        //
        double inverseWeight;
        double[] polesArray = homogeneousDerivatives;
        int polesArrayOffset = homogeneousDerivativesOffset;
        double[] rationalArray = rationalDerivatives;
        int rationalArrayOffset = rationalDerivativesOffset;
        double factor;
        int derivativeOrder;
        int resultIndex;
        int sourceIndex;
        int lowerResultIndex;
        int lowerRowStart;
        int lowerOrder;
        int numberOfDerivatives = derivativeRequest + 1;
        double[] binomialArray = new double[numberOfDerivatives];
        int numberOfCoordinates = all ? 0 : numberOfDerivatives * dimension;
        double[] derivatives = new double[numberOfCoordinates];
        if (dimension == 3) {
            int numberOfOrders = derivativeRequest + 1;
            int lastNonzeroOrder = derivativeRequest;
            if (lastNonzeroOrder > degree) {
                lastNonzeroOrder = degree;
            }

            for (derivativeOrder = 0; derivativeOrder < numberOfOrders; derivativeOrder++) {
                binomialArray[derivativeOrder] = 1.0e0;
            }
            if (!all) {
                rationalArray = derivatives;
                rationalArrayOffset = 0;
            }

            inverseWeight = 1.0e0 / polesArray[polesArrayOffset + 3];
            resultIndex = 0;
            lowerRowStart = -6;
            sourceIndex = 0;

            for (derivativeOrder = 0; derivativeOrder <= lastNonzeroOrder; derivativeOrder++) {
                lowerRowStart += 3;
                lowerResultIndex = lowerRowStart;
                rationalArray[rationalArrayOffset + resultIndex] = polesArray[polesArrayOffset + sourceIndex];
                resultIndex++;
                sourceIndex++;
                rationalArray[rationalArrayOffset + resultIndex] = polesArray[polesArrayOffset + sourceIndex];
                resultIndex++;
                sourceIndex++;
                rationalArray[rationalArrayOffset + resultIndex] = polesArray[polesArrayOffset + sourceIndex];
                resultIndex -= 2;
                sourceIndex += 2;

                for (lowerOrder = derivativeOrder - 1; lowerOrder >= 0; lowerOrder--) {
                    factor = binomialArray[lowerOrder] * polesArray[polesArrayOffset +
                        ((derivativeOrder - lowerOrder) << 2) + 3];
                    rationalArray[rationalArrayOffset + resultIndex] -= factor * rationalArray[rationalArrayOffset +
                        lowerResultIndex];
                    resultIndex++;
                    lowerResultIndex++;
                    rationalArray[rationalArrayOffset + resultIndex] -= factor * rationalArray[rationalArrayOffset +
                        lowerResultIndex];
                    resultIndex++;
                    lowerResultIndex++;
                    rationalArray[rationalArrayOffset + resultIndex] -= factor * rationalArray[rationalArrayOffset +
                        lowerResultIndex];
                    resultIndex -= 2;
                    lowerResultIndex -= 5;
                }

                for (lowerOrder = derivativeOrder; lowerOrder >= 1; lowerOrder--) {
                    binomialArray[lowerOrder] += binomialArray[lowerOrder -
                        1];
                }
                rationalArray[rationalArrayOffset + resultIndex] *= inverseWeight;
                resultIndex++;
                rationalArray[rationalArrayOffset + resultIndex] *= inverseWeight;
                resultIndex++;
                rationalArray[rationalArrayOffset + resultIndex] *= inverseWeight;
                resultIndex++;
            }

            for (derivativeOrder = lastNonzeroOrder + 1; derivativeOrder <= derivativeRequest; derivativeOrder++) {
                lowerRowStart += 3;
                lowerResultIndex = lowerRowStart;
                rationalArray[rationalArrayOffset + resultIndex] = 0.0e0;
                resultIndex++;
                rationalArray[rationalArrayOffset + resultIndex] = 0.0e0;
                resultIndex++;
                rationalArray[rationalArrayOffset + resultIndex] = 0.0e0;
                resultIndex -= 2;

                for (lowerOrder = derivativeOrder - 1; lowerOrder >= derivativeOrder - lastNonzeroOrder; lowerOrder--) {
                    factor = binomialArray[lowerOrder] * polesArray[polesArrayOffset +
                        ((derivativeOrder - lowerOrder) << 2) + 3];
                    rationalArray[rationalArrayOffset + resultIndex] -= factor * rationalArray[rationalArrayOffset +
                        lowerResultIndex];
                    resultIndex++;
                    lowerResultIndex++;
                    rationalArray[rationalArrayOffset + resultIndex] -= factor * rationalArray[rationalArrayOffset +
                        lowerResultIndex];
                    resultIndex++;
                    lowerResultIndex++;
                    rationalArray[rationalArrayOffset + resultIndex] -= factor * rationalArray[rationalArrayOffset +
                        lowerResultIndex];
                    resultIndex -= 2;
                    lowerResultIndex -= 5;
                }

                for (lowerOrder = derivativeOrder; lowerOrder >= 1; lowerOrder--) {
                    binomialArray[lowerOrder] += binomialArray[lowerOrder -
                        1];
                }
                rationalArray[rationalArrayOffset + resultIndex] *= inverseWeight;
                resultIndex++;
                rationalArray[rationalArrayOffset + resultIndex] *= inverseWeight;
                resultIndex++;
                rationalArray[rationalArrayOffset + resultIndex] *= inverseWeight;
                resultIndex++;
            }

            if (!all) {
                rationalArray = rationalDerivatives;
                rationalArrayOffset = rationalDerivativesOffset;
                int requestedIndex = (derivativeRequest << 1) + derivativeRequest;
                rationalArray[rationalArrayOffset] = derivatives[requestedIndex];
                requestedIndex++;
                rationalArray[rationalArrayOffset + 1] = derivatives[requestedIndex];
                requestedIndex++;
                rationalArray[rationalArrayOffset + 2] = derivatives[requestedIndex];
            }
        } else {
            int coordinate;
            int homogeneousDimension = dimension + 1;
            int doubleDimension = dimension << 1;
            int numberOfOrders = derivativeRequest + 1;
            int lastNonzeroOrder = derivativeRequest;
            if (lastNonzeroOrder > degree) {
                lastNonzeroOrder = degree;
            }

            for (derivativeOrder = 0; derivativeOrder < numberOfOrders; derivativeOrder++) {
                binomialArray[derivativeOrder] = 1.0e0;
            }
            if (!all) {
                rationalArray = derivatives;
                rationalArrayOffset = 0;
            }

            inverseWeight = 1.0e0 / polesArray[polesArrayOffset + dimension];
            resultIndex = 0;
            lowerRowStart = -doubleDimension;
            sourceIndex = 0;

            for (derivativeOrder = 0; derivativeOrder <= lastNonzeroOrder; derivativeOrder++) {
                lowerRowStart += dimension;
                lowerResultIndex = lowerRowStart;

                for (coordinate = 0; coordinate < dimension; coordinate++) {
                    rationalArray[rationalArrayOffset + resultIndex] = polesArray[polesArrayOffset + sourceIndex];
                    resultIndex++;
                    sourceIndex++;
                }
                resultIndex -= dimension;
                ++sourceIndex;

                for (lowerOrder = derivativeOrder - 1; lowerOrder >= 0; lowerOrder--) {
                    factor = binomialArray[lowerOrder] * polesArray[polesArrayOffset +
                        (derivativeOrder - lowerOrder) * homogeneousDimension + dimension];

                    for (coordinate = 0; coordinate < dimension; coordinate++) {
                        rationalArray[rationalArrayOffset + resultIndex] -= factor * rationalArray[rationalArrayOffset +
                            lowerResultIndex];
                        resultIndex++;
                        lowerResultIndex++;
                    }
                    resultIndex -= dimension;
                    lowerResultIndex -= doubleDimension;
                }

                for (lowerOrder = derivativeOrder; lowerOrder >= 1; lowerOrder--) {
                    binomialArray[lowerOrder] += binomialArray[lowerOrder -
                        1];
                }

                for (coordinate = 0; coordinate < dimension; coordinate++) {
                    rationalArray[rationalArrayOffset + resultIndex] *= inverseWeight;
                    resultIndex++;
                }
            }

            for (derivativeOrder = lastNonzeroOrder + 1; derivativeOrder <= derivativeRequest; derivativeOrder++) {
                lowerRowStart += dimension;
                lowerResultIndex = lowerRowStart;

                for (coordinate = 0; coordinate < dimension; coordinate++) {
                    rationalArray[rationalArrayOffset + resultIndex] = 0.0e0;
                    resultIndex++;
                }
                resultIndex -= dimension;

                for (lowerOrder = derivativeOrder - 1; lowerOrder >= derivativeOrder - lastNonzeroOrder; lowerOrder--) {
                    factor = binomialArray[lowerOrder] * polesArray[polesArrayOffset +
                        (derivativeOrder - lowerOrder) * homogeneousDimension + dimension];

                    for (coordinate = 0; coordinate < dimension; coordinate++) {
                        rationalArray[rationalArrayOffset + resultIndex] -= factor * rationalArray[rationalArrayOffset +
                            lowerResultIndex];
                        resultIndex++;
                        lowerResultIndex++;
                    }
                    resultIndex -= dimension;
                    lowerResultIndex -= doubleDimension;
                }

                for (lowerOrder = derivativeOrder; lowerOrder >= 1; lowerOrder--) {
                    binomialArray[lowerOrder] += binomialArray[lowerOrder -
                        1];
                }

                for (coordinate = 0; coordinate < dimension; coordinate++) {
                    rationalArray[rationalArrayOffset + resultIndex] *= inverseWeight;
                    resultIndex++;
                }
            }

            if (!all) {
                rationalArray = rationalDerivatives;
                rationalArrayOffset = rationalDerivativesOffset;
                int requestedIndex = dimension * derivativeRequest;

                for (coordinate = 0; coordinate < dimension; coordinate++) {
                    rationalArray[rationalArrayOffset + coordinate] = derivatives[requestedIndex];
                    requestedIndex++;
                }
            }
        }
    }

    public static void computeRationalDerivative(int degree, int derivativeRequest, int dimension,
        double[] homogeneousDerivatives, int homogeneousDerivativesOffset, double[] rationalDerivatives,
        int rationalDerivativesOffset)
    {
        computeRationalDerivative(degree, derivativeRequest, dimension, homogeneousDerivatives,
            homogeneousDerivativesOffset, rationalDerivatives, rationalDerivativesOffset, true);
    }
}
