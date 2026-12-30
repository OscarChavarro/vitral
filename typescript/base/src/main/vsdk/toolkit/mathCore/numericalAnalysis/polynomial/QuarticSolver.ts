import { Math as JavaMath } from "../../../../../java/lang/Math.js";
import { CubicSolver } from "./CubicSolver.js";
import { PolynomialSolver } from "./PolynomialSolver.js";
import { QuadraticSolver } from "./QuadraticSolver.js";

/**
This file was written by Alexander Enzmann.  He wrote the code for
4th-6th order shapes and generously provided us these enhancements.
(Port of cpp `QuarticSolver`.)
*/
export class QuarticSolver {
    private static readonly COEFFICIENT_LIMIT = 1.0e-20;
    private static readonly FUDGE_FACTOR1 = 1.0e11;
    private static readonly FUDGE_FACTOR2 = -1.0e-5;
    private static readonly FUDGE_FACTOR3 = 1.0e-7;
    /** A double root can have a negative discriminant by rounding. */
    private static readonly DOUBLE_ROOT_TOLERANCE = 1.0e-13;

    /// BORROW: `coefficientsRef`: valid during the call
    private static hasDifficultCoefficients(n: number, coefficientsRef: ArrayLike<number>): number {
        let largestCoefficient = 0.0;
        for (let coefficientIndex = 0; coefficientIndex <= n; coefficientIndex++) {
            if (JavaMath.abs(coefficientsRef[coefficientIndex]!) > largestCoefficient) {
                largestCoefficient = JavaMath.abs(coefficientsRef[coefficientIndex]!);
            }
        }

        if (largestCoefficient === 0.0) {
            return 0;
        }

        for (let coefficientIndex = 0; coefficientIndex <= n; coefficientIndex++) {
            if (coefficientsRef[coefficientIndex] !== 0.0) {
                if (
                    largestCoefficient / JavaMath.abs(coefficientsRef[coefficientIndex]!) >
                    QuarticSolver.FUDGE_FACTOR1
                ) {
                    return 1;
                }
            }
        }

        return 0;
    }

    /// BORROW: `coefficientsRef`, `rootsRef`: valid during the call
    public static solve(
        coefficientsRef: ArrayLike<number>,
        rootsRef: number[],
        minValue: number,
        epsilon: number,
    ): number {
        const cubic: number[] = [0, 0, 0, 0];
        const cubicRoots: number[] = [0, 0, 0];
        let normalizedY: number;
        let linearAdjustment: number;
        let auxiliaryRoot: number;
        let firstThreshold: number;
        let secondThreshold: number;
        let normalizedC1: number;
        let normalizedC2: number;
        let normalizedC3: number;
        let normalizedC4: number;
        let discriminant: number;
        let quadraticCoefficient: number;
        let constantTerm: number;

        if (QuarticSolver.hasDifficultCoefficients(4, coefficientsRef) !== 0) {
            if (JavaMath.abs(coefficientsRef[0]!) < QuarticSolver.COEFFICIENT_LIMIT) {
                if (JavaMath.abs(coefficientsRef[1]!) < QuarticSolver.COEFFICIENT_LIMIT) {
                    return QuadraticSolver.solve(coefficientsRef, 2, rootsRef);
                }
                return CubicSolver.solve(coefficientsRef, 1, rootsRef);
            }
            const polynomialSolver = new PolynomialSolver(4, coefficientsRef);
            return polynomialSolver.solve(rootsRef, minValue, epsilon);
        }

        const normalizedC0 = coefficientsRef[0]!;
        if (JavaMath.abs(normalizedC0) < QuarticSolver.COEFFICIENT_LIMIT) {
            return CubicSolver.solve(coefficientsRef, 1, rootsRef);
        }
        if (JavaMath.abs(coefficientsRef[4]!) < QuarticSolver.COEFFICIENT_LIMIT) {
            const cubicRootCount = CubicSolver.solve(coefficientsRef, rootsRef);
            rootsRef[cubicRootCount] = 0.0;
            return cubicRootCount + 1;
        }
        if (normalizedC0 !== 1.0) {
            normalizedC1 = coefficientsRef[1]! / normalizedC0;
            normalizedC2 = coefficientsRef[2]! / normalizedC0;
            normalizedC3 = coefficientsRef[3]! / normalizedC0;
            normalizedC4 = coefficientsRef[4]! / normalizedC0;
        } else {
            normalizedC1 = coefficientsRef[1]!;
            normalizedC2 = coefficientsRef[2]!;
            normalizedC3 = coefficientsRef[3]!;
            normalizedC4 = coefficientsRef[4]!;
        }

        let leadingCoefficient = 4.0 * normalizedC4;
        cubic[0] = 1.0;
        cubic[1] = -1.0 * normalizedC2;
        cubic[2] = normalizedC1 * normalizedC3 - leadingCoefficient;
        cubic[3] =
            leadingCoefficient * normalizedC2 -
            normalizedC1 * normalizedC1 * normalizedC4 -
            normalizedC3 * normalizedC3;
        let rootCount = CubicSolver.solve(cubic, cubicRoots);
        if (rootCount > 0) {
            normalizedY = cubicRoots[0]!;
        } else {
            return 0;
        }

        rootCount = 0;
        leadingCoefficient = normalizedC1 / 2.0;
        normalizedY = normalizedY / 2.0;

        firstThreshold = leadingCoefficient * leadingCoefficient - normalizedC2 + normalizedY * 2.0;
        if (firstThreshold < 0.0) {
            if (firstThreshold > QuarticSolver.FUDGE_FACTOR2) {
                firstThreshold = 0.0;
            } else {
                return 0;
            }
        }
        if (firstThreshold < QuarticSolver.FUDGE_FACTOR3) {
            secondThreshold = normalizedY * normalizedY - normalizedC4;
            if (secondThreshold < 0.0) {
                if (secondThreshold > -QuarticSolver.FUDGE_FACTOR3 * JavaMath.abs(normalizedC4)) {
                    // Two double roots, negative only by rounding
                    secondThreshold = 0.0;
                } else {
                    return 0;
                }
            }
            auxiliaryRoot = 0.0;
            linearAdjustment = JavaMath.sqrt(secondThreshold);
        } else {
            auxiliaryRoot = JavaMath.sqrt(firstThreshold);
            linearAdjustment = (0.5 * (leadingCoefficient * (normalizedY * 2.0) - normalizedC3)) / auxiliaryRoot;
        }

        quadraticCoefficient = -leadingCoefficient - auxiliaryRoot;
        constantTerm = normalizedY + linearAdjustment;
        discriminant = quadraticCoefficient * quadraticCoefficient - 4.0 * constantTerm;
        if (discriminant >= -QuarticSolver.DOUBLE_ROOT_TOLERANCE * quadraticCoefficient * quadraticCoefficient) {
            discriminant = JavaMath.sqrt(JavaMath.max(0.0, discriminant));
            rootsRef[0] = 0.5 * (quadraticCoefficient + discriminant);
            rootsRef[1] = 0.5 * (quadraticCoefficient - discriminant);
            rootCount = 2;
        }

        quadraticCoefficient = quadraticCoefficient + auxiliaryRoot + auxiliaryRoot;
        constantTerm = normalizedY - linearAdjustment;
        discriminant = quadraticCoefficient * quadraticCoefficient - 4.0 * constantTerm;
        if (discriminant >= -QuarticSolver.DOUBLE_ROOT_TOLERANCE * quadraticCoefficient * quadraticCoefficient) {
            discriminant = JavaMath.sqrt(JavaMath.max(0.0, discriminant));
            rootsRef[rootCount++] = 0.5 * (quadraticCoefficient + discriminant);
            rootsRef[rootCount++] = 0.5 * (quadraticCoefficient - discriminant);
        }
        return rootCount;
    }
}
