/**
This file was written by Alexander Enzmann.  He wrote the code for
4th-6th order shapes and generously provided us these enhancements.
*/

#include "java/lang/Math.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/polynomial/CubicSolver.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/polynomial/PolynomialSolver.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/polynomial/QuadraticSolver.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/polynomial/QuarticSolver.h"

int
QuarticSolver::hasDifficultCoefficients(int n, const double *coefficientsRef)
{
    double largestCoefficient = 0.0;
    int coefficientIndex;
    for (coefficientIndex = 0; coefficientIndex <= n; coefficientIndex++) {
        if (Math::abs(coefficientsRef[coefficientIndex]) > largestCoefficient) {
            largestCoefficient = Math::abs(coefficientsRef[coefficientIndex]);
        }
    }

    if (largestCoefficient == 0.0) {
        return 0;
    }

    for (coefficientIndex = 0; coefficientIndex <= n; coefficientIndex++) {
        if (coefficientsRef[coefficientIndex] != 0.0) {
            if (largestCoefficient / Math::abs(coefficientsRef[coefficientIndex]) >
                FUDGE_FACTOR1) {
                return 1;
            }
        }
    }

    return 0;
}

int
QuarticSolver::solve(
    const double *coefficientsRef, double *rootsRef, double minValue, double epsilon)
{
    double cubic[4];
    double cubicRoots[3];
    double normalizedY;
    double linearAdjustment;
    double auxiliaryRoot;
    double firstThreshold;
    double secondThreshold;
    double normalizedC1;
    double normalizedC2;
    double normalizedC3;
    double normalizedC4;
    double discriminant;
    double quadraticCoefficient;
    double constantTerm;

    if (QuarticSolver::hasDifficultCoefficients(4, coefficientsRef)) {
        if (Math::abs(coefficientsRef[0]) < COEFFICIENT_LIMIT) {
            if (Math::abs(coefficientsRef[1]) < COEFFICIENT_LIMIT) {
                return QuadraticSolver::solve(&coefficientsRef[2], rootsRef);
            }
            return CubicSolver::solve(&coefficientsRef[1], rootsRef);
        }
        PolynomialSolver polynomialSolver(4, coefficientsRef);
        return polynomialSolver.solve(rootsRef, minValue, epsilon);
    }

    double normalizedC0 = coefficientsRef[0];
    if (Math::abs(normalizedC0) < COEFFICIENT_LIMIT) {
        return CubicSolver::solve(&coefficientsRef[1], rootsRef);
    }
    if (Math::abs(coefficientsRef[4]) < COEFFICIENT_LIMIT) {
        int cubicRootCount = CubicSolver::solve(coefficientsRef, rootsRef);
        rootsRef[cubicRootCount] = 0.0;
        return cubicRootCount + 1;
    }
    if (normalizedC0 != 1.0) {
        normalizedC1 = coefficientsRef[1] / normalizedC0;
        normalizedC2 = coefficientsRef[2] / normalizedC0;
        normalizedC3 = coefficientsRef[3] / normalizedC0;
        normalizedC4 = coefficientsRef[4] / normalizedC0;
    } else {
        normalizedC1 = coefficientsRef[1];
        normalizedC2 = coefficientsRef[2];
        normalizedC3 = coefficientsRef[3];
        normalizedC4 = coefficientsRef[4];
    }

    double leadingCoefficient = 4.0 * normalizedC4;
    cubic[0] = 1.0;
    cubic[1] = -1.0 * normalizedC2;
    cubic[2] = normalizedC1 * normalizedC3 - leadingCoefficient;
    cubic[3] = leadingCoefficient * normalizedC2 - normalizedC1 * normalizedC1 * normalizedC4 -
        normalizedC3 * normalizedC3;
    int rootCount = CubicSolver::solve(&cubic[0], &cubicRoots[0]);
    if (rootCount > 0) {
        normalizedY = cubicRoots[0];
    } else {
        return 0;
    }

    rootCount = 0;
    leadingCoefficient = normalizedC1 / 2.0;
    normalizedY = normalizedY / 2.0;

    firstThreshold = leadingCoefficient * leadingCoefficient - normalizedC2 + (normalizedY * 2.0);
    if (firstThreshold < 0.0) {
        if (firstThreshold > FUDGE_FACTOR2) {
            firstThreshold = 0.0;
        } else {
            return 0;
        }
    }
    if (firstThreshold < FUDGE_FACTOR3) {
        secondThreshold = normalizedY * normalizedY - normalizedC4;
        if (secondThreshold < 0.0) {
            if (secondThreshold > -FUDGE_FACTOR3 * Math::abs(normalizedC4)) {
                // Two double roots, negative only by rounding
                secondThreshold = 0.0;
            } else {
                return 0;
            }
        }
        auxiliaryRoot = 0.0;
        linearAdjustment = Math::sqrt(secondThreshold);
    } else {
        auxiliaryRoot = Math::sqrt(firstThreshold);
        linearAdjustment =
            0.5 * (leadingCoefficient * (normalizedY * 2.0) - normalizedC3) / auxiliaryRoot;
    }

    quadraticCoefficient = -leadingCoefficient - auxiliaryRoot;
    constantTerm = normalizedY + linearAdjustment;
    discriminant = quadraticCoefficient * quadraticCoefficient - 4.0 * constantTerm;
    if (discriminant >= -DOUBLE_ROOT_TOLERANCE * quadraticCoefficient * quadraticCoefficient) {
        discriminant = Math::sqrt(Math::max(0.0, discriminant));
        rootsRef[0] = 0.5 * (quadraticCoefficient + discriminant);
        rootsRef[1] = 0.5 * (quadraticCoefficient - discriminant);
        rootCount = 2;
    }

    quadraticCoefficient = quadraticCoefficient + auxiliaryRoot + auxiliaryRoot;
    constantTerm = normalizedY - linearAdjustment;
    discriminant = quadraticCoefficient * quadraticCoefficient - 4.0 * constantTerm;
    if (discriminant >= -DOUBLE_ROOT_TOLERANCE * quadraticCoefficient * quadraticCoefficient) {
        discriminant = Math::sqrt(Math::max(0.0, discriminant));
        rootsRef[rootCount++] = 0.5 * (quadraticCoefficient + discriminant);
        rootsRef[rootCount++] = 0.5 * (quadraticCoefficient - discriminant);
    }
    return rootCount;
}

const double QuarticSolver::COEFFICIENT_LIMIT = 1.0e-20;
const double QuarticSolver::FUDGE_FACTOR1 = 1.0e11;
const double QuarticSolver::FUDGE_FACTOR2 = -1.0e-5;
const double QuarticSolver::FUDGE_FACTOR3 = 1.0e-7;
const double QuarticSolver::DOUBLE_ROOT_TOLERANCE = 1.0e-13;
