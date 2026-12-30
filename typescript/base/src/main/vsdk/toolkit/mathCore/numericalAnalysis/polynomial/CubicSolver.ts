import { Math as JavaMath } from "../../../../../java/lang/Math.js";
import { QuadraticSolver } from "./QuadraticSolver.js";

// Port of cpp `CubicSolver`. cpp passes `&coefficients[k]`; the port passes
// the array and the offset of its first coefficient.
export class CubicSolver {
    private static readonly TWO_PI_3 = 2.0943951023931954923084;
    private static readonly TWO_PI_43 = 4.1887902047863909846168;
    /** Relative to the square of the cubic term of the reduced equation. */
    private static readonly DOUBLE_ROOT_TOLERANCE = 1.0e-14;
    /**
     * Relative to the square and the cube of the second normalized coefficient.
     * Below them one root is thousands of times larger than the other two.
     */
    private static readonly DOMINANT_ROOT_LINEAR_LIMIT = 1.0e-4;
    private static readonly DOMINANT_ROOT_CONSTANT_LIMIT = 1.0e-8;
    private static readonly DOMINANT_ROOT_ITERATIONS = 3;

    private static absoluteValue(x: number): number {
        return x < 0.0 ? 0.0 - x : x;
    }

    /**
     * Solves x^3 + a x^2 + b x + c = 0 when one root, near -a, is much larger than
     * the other two. It is the case of an original equation whose leading coefficient
     * is almost zero. The reduced equation would lose the small roots by rounding, so
     * they are obtained from the quadratic equation which remains after dividing by
     * the large one. The lowest root goes first, as in the general case.
     */
    /// BORROW: `rootsRef`: valid during the call
    private static solveWithDominantRoot(a: number, b: number, c: number, rootsRef: number[]): number {
        // The large root is a * u, so there are no powers of a which can overflow
        const linear = b / a / a;
        const constant = c / a / a / a;
        let u = -1.0;
        for (let i = 0; i < CubicSolver.DOMINANT_ROOT_ITERATIONS; i++) {
            u -= (((u + 1.0) * u + linear) * u + constant) / ((3.0 * u + 2.0) * u + linear);
        }
        const dominantRoot = a * u;
        const quadratic = [0, 0, 0];
        const smallRoots = [0, 0];
        quadratic[0] = 1.0;
        quadratic[2] = -c / dominantRoot;
        quadratic[1] = (quadratic[2] - b) / dominantRoot;
        const smallRootCount = QuadraticSolver.solve(quadratic, smallRoots);
        let rootCount = 0;
        if (dominantRoot < 0.0) {
            rootsRef[rootCount++] = dominantRoot;
        }
        for (let i = smallRootCount - 1; i >= 0; i--) {
            rootsRef[rootCount++] = smallRoots[i]!;
        }
        if (dominantRoot >= 0.0) {
            rootsRef[rootCount++] = dominantRoot;
        }
        return rootCount;
    }

    /// BORROW: `coefficientsRef`, `rootsRef`: valid during the call
    public static solve(coefficientsRef: ArrayLike<number>, rootsRef: number[]): number;
    /// BORROW: `coefficientsRef`, `rootsRef`: valid during the call
    public static solve(coefficientsRef: ArrayLike<number>, offset: number, rootsRef: number[]): number;
    public static solve(
        coefficientsRef: ArrayLike<number>,
        offsetOrRoots: number | number[],
        maybeRoots?: number[],
    ): number {
        let offset: number;
        let roots: number[];
        if (typeof offsetOrRoots === "number") {
            offset = offsetOrRoots;
            roots = maybeRoots as number[];
        } else {
            offset = 0;
            roots = offsetOrRoots;
        }
        let scaleFactor: number;
        let firstNormalizedCoefficient: number;
        let secondNormalizedCoefficient: number;
        let thirdNormalizedCoefficient: number;
        const leadingCoefficient = coefficientsRef[offset]!;
        if (leadingCoefficient === 0.0) {
            return QuadraticSolver.solve(coefficientsRef, offset + 1, roots);
        }
        if (leadingCoefficient !== 1.0) {
            firstNormalizedCoefficient = coefficientsRef[offset + 1]! / leadingCoefficient;
            secondNormalizedCoefficient = coefficientsRef[offset + 2]! / leadingCoefficient;
            thirdNormalizedCoefficient = coefficientsRef[offset + 3]! / leadingCoefficient;
        } else {
            firstNormalizedCoefficient = coefficientsRef[offset + 1]!;
            secondNormalizedCoefficient = coefficientsRef[offset + 2]!;
            thirdNormalizedCoefficient = coefficientsRef[offset + 3]!;
        }
        const magnitude = CubicSolver.absoluteValue(firstNormalizedCoefficient);
        if (
            CubicSolver.absoluteValue(secondNormalizedCoefficient) / magnitude <
                CubicSolver.DOMINANT_ROOT_LINEAR_LIMIT * magnitude &&
            CubicSolver.absoluteValue(thirdNormalizedCoefficient) / magnitude / magnitude <
                CubicSolver.DOMINANT_ROOT_CONSTANT_LIMIT * magnitude
        ) {
            return CubicSolver.solveWithDominantRoot(
                firstNormalizedCoefficient,
                secondNormalizedCoefficient,
                thirdNormalizedCoefficient,
                roots,
            );
        }
        const firstCoefficientSquared = firstNormalizedCoefficient * firstNormalizedCoefficient;
        const quadraticTerm = (firstCoefficientSquared - 3.0 * secondNormalizedCoefficient) / 9.0;
        const cubicTerm =
            (2.0 * firstCoefficientSquared * firstNormalizedCoefficient -
                9.0 * firstNormalizedCoefficient * secondNormalizedCoefficient +
                27.0 * thirdNormalizedCoefficient) /
            54.0;
        const quadraticTermCubed = quadraticTerm * quadraticTerm * quadraticTerm;
        const cubicTermSquared = cubicTerm * cubicTerm;
        let discriminant = quadraticTermCubed - cubicTermSquared;
        const offsetTerm = firstNormalizedCoefficient / 3.0;
        if (discriminant >= 0.0) {
            if (quadraticTermCubed === 0.0) {
                // Triple root
                roots[0] = -offsetTerm;
                roots[1] = -offsetTerm;
                roots[2] = -offsetTerm;
                return 3;
            }
            discriminant = JavaMath.max(-1.0, JavaMath.min(1.0, cubicTerm / JavaMath.sqrt(quadraticTermCubed)));
            const angle = JavaMath.acos(discriminant) / 3.0;
            scaleFactor = -2.0 * JavaMath.sqrt(quadraticTerm);
            roots[0] = scaleFactor * JavaMath.cos(angle) - offsetTerm;
            roots[1] = scaleFactor * JavaMath.cos(angle + CubicSolver.TWO_PI_3) - offsetTerm;
            roots[2] = scaleFactor * JavaMath.cos(angle + CubicSolver.TWO_PI_43) - offsetTerm;
            return 3;
        }
        scaleFactor = JavaMath.pow(
            JavaMath.sqrt(cubicTermSquared - quadraticTermCubed) + CubicSolver.absoluteValue(cubicTerm),
            1.0 / 3.0,
        );
        if (cubicTerm < 0) {
            roots[0] = scaleFactor + quadraticTerm / scaleFactor - offsetTerm;
        } else {
            roots[0] = -(scaleFactor + quadraticTerm / scaleFactor) - offsetTerm;
        }
        if (-discriminant <= CubicSolver.DOUBLE_ROOT_TOLERANCE * cubicTermSquared) {
            // Double root, whose discriminant is negative only by rounding
            roots[1] = -0.5 * (roots[0]! + offsetTerm) - offsetTerm;
            roots[2] = roots[1];
            return 3;
        }
        return 1;
    }
}
