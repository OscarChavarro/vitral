package vsdk.toolkit.mathCore.numericalAnalysis.polynomial;

/**
Java port of cpp `CubicSolver`. cpp passes `&coefficients[k]`; Java passes
the array and the offset of its first coefficient.
*/
public class CubicSolver {
    private static final double TWO_PI_3 = 2.0943951023931954923084;
    private static final double TWO_PI_43 = 4.1887902047863909846168;
    /** Relative to the square of the cubic term of the reduced equation. */
    private static final double DOUBLE_ROOT_TOLERANCE = 1.0e-14;
    /**
    Relative to the square and the cube of the second normalized coefficient.
    Below them one root is thousands of times larger than the other two.
    */
    private static final double DOMINANT_ROOT_LINEAR_LIMIT = 1.0e-4;
    private static final double DOMINANT_ROOT_CONSTANT_LIMIT = 1.0e-8;
    private static final int DOMINANT_ROOT_ITERATIONS = 3;

    private static double absoluteValue(double x)
    {
        return (x < 0.0) ? (0.0 - x) : x;
    }

    /**
    Solves x^3 + a x^2 + b x + c = 0 when one root, near -a, is much larger than
    the other two. It is the case of an original equation whose leading coefficient
    is almost zero. The reduced equation would lose the small roots by rounding, so
    they are obtained from the quadratic equation which remains after dividing by
    the large one. The lowest root goes first, as in the general case.
    */
    /// BORROW: `rootsRef`: valid during the call.
    private static int solveWithDominantRoot(double a, double b, double c, double[] rootsRef)
    {
        // The large root is a * u, so there are no powers of a which can overflow
        double linear = b / a / a;
        double constant = c / a / a / a;
        double u = -1.0;
        for (int i = 0; i < DOMINANT_ROOT_ITERATIONS; i++) {
            u -= (((u + 1.0) * u + linear) * u + constant) / ((3.0 * u + 2.0) * u + linear);
        }
        double dominantRoot = a * u;
        double[] quadratic = new double[3];
        double[] smallRoots = new double[2];
        quadratic[0] = 1.0;
        quadratic[2] = -c / dominantRoot;
        quadratic[1] = (quadratic[2] - b) / dominantRoot;
        int smallRootCount = QuadraticSolver.solve(quadratic, smallRoots);
        int rootCount = 0;
        if (dominantRoot < 0.0) {
            rootsRef[rootCount++] = dominantRoot;
        }
        for (int i = smallRootCount - 1; i >= 0; i--) {
            rootsRef[rootCount++] = smallRoots[i];
        }
        if (dominantRoot >= 0.0) {
            rootsRef[rootCount++] = dominantRoot;
        }
        return rootCount;
    }

    /// BORROW: `coefficientsRef`, `rootsRef`: valid during the call.
    public static int solve(double[] coefficientsRef, double[] rootsRef)
    {
        return solve(coefficientsRef, 0, rootsRef);
    }

    /// BORROW: `coefficientsRef`, `rootsRef`: valid during the call.
    public static int solve(double[] coefficientsRef, int offset, double[] rootsRef)
    {
        double scaleFactor;
        double angle;
        double firstNormalizedCoefficient;
        double secondNormalizedCoefficient;
        double thirdNormalizedCoefficient;
        double leadingCoefficient = coefficientsRef[offset];
        if (leadingCoefficient == 0.0) {
            return QuadraticSolver.solve(coefficientsRef, offset + 1, rootsRef);
        }
        if (leadingCoefficient != 1.0) {
            firstNormalizedCoefficient = coefficientsRef[offset + 1] / leadingCoefficient;
            secondNormalizedCoefficient = coefficientsRef[offset + 2] / leadingCoefficient;
            thirdNormalizedCoefficient = coefficientsRef[offset + 3] / leadingCoefficient;
        } else {
            firstNormalizedCoefficient = coefficientsRef[offset + 1];
            secondNormalizedCoefficient = coefficientsRef[offset + 2];
            thirdNormalizedCoefficient = coefficientsRef[offset + 3];
        }
        double magnitude = CubicSolver.absoluteValue(firstNormalizedCoefficient);
        if (CubicSolver.absoluteValue(secondNormalizedCoefficient) / magnitude <
                DOMINANT_ROOT_LINEAR_LIMIT * magnitude &&
            CubicSolver.absoluteValue(thirdNormalizedCoefficient) / magnitude / magnitude <
                DOMINANT_ROOT_CONSTANT_LIMIT * magnitude) {
            return CubicSolver.solveWithDominantRoot(firstNormalizedCoefficient,
                secondNormalizedCoefficient, thirdNormalizedCoefficient, rootsRef);
        }
        double firstCoefficientSquared = firstNormalizedCoefficient * firstNormalizedCoefficient;
        double quadraticTerm = (firstCoefficientSquared - 3.0 * secondNormalizedCoefficient) / 9.0;
        double cubicTerm = (2.0 * firstCoefficientSquared * firstNormalizedCoefficient -
            9.0 * firstNormalizedCoefficient * secondNormalizedCoefficient +
            27.0 * thirdNormalizedCoefficient) /
            54.0;
        double quadraticTermCubed = quadraticTerm * quadraticTerm * quadraticTerm;
        double cubicTermSquared = cubicTerm * cubicTerm;
        double discriminant = quadraticTermCubed - cubicTermSquared;
        double offsetValue = firstNormalizedCoefficient / 3.0;
        if (discriminant >= 0.0) {
            if (quadraticTermCubed == 0.0) {
                // Triple root
                rootsRef[0] = -offsetValue;
                rootsRef[1] = -offsetValue;
                rootsRef[2] = -offsetValue;
                return 3;
            }
            discriminant = Math.max(-1.0, Math.min(1.0, cubicTerm / Math.sqrt(quadraticTermCubed)));
            angle = Math.acos(discriminant) / 3.0;
            scaleFactor = -2.0 * Math.sqrt(quadraticTerm);
            rootsRef[0] = scaleFactor * Math.cos(angle) - offsetValue;
            rootsRef[1] = scaleFactor * Math.cos(angle + TWO_PI_3) - offsetValue;
            rootsRef[2] = scaleFactor * Math.cos(angle + TWO_PI_43) - offsetValue;
            return 3;
        }
        scaleFactor = Math.pow(
            Math.sqrt(cubicTermSquared - quadraticTermCubed) +
                CubicSolver.absoluteValue(cubicTerm),
            1.0 / 3.0);
        if (cubicTerm < 0) {
            rootsRef[0] = (scaleFactor + quadraticTerm / scaleFactor) - offsetValue;
        } else {
            rootsRef[0] = -(scaleFactor + quadraticTerm / scaleFactor) - offsetValue;
        }
        if (-discriminant <= DOUBLE_ROOT_TOLERANCE * cubicTermSquared) {
            // Double root, whose discriminant is negative only by rounding
            rootsRef[1] = -0.5 * (rootsRef[0] + offsetValue) - offsetValue;
            rootsRef[2] = rootsRef[1];
            return 3;
        }
        return 1;
    }
}
