#include "java/lang/Math.h"
#include "vsdk/toolkit/numericalAnalysis/polynomial/CubicSolver.h"
#include "vsdk/toolkit/numericalAnalysis/polynomial/QuadraticSolver.h"
double
CubicSolver::absoluteValue(double x)
{
    return (x < 0.0) ? (0.0 - x) : x;
}

int
CubicSolver::solve(const double *coefficients, double *roots)
{
    double scaleFactor;
    double angle;
    double firstNormalizedCoefficient;
    double secondNormalizedCoefficient;
    double thirdNormalizedCoefficient;
    double leadingCoefficient = coefficients[0];
    if (leadingCoefficient == 0.0) {
        return QuadraticSolver::solve(&coefficients[1], roots);
    }
    if (leadingCoefficient != 1.0) {
        firstNormalizedCoefficient = coefficients[1] / leadingCoefficient;
        secondNormalizedCoefficient = coefficients[2] / leadingCoefficient;
        thirdNormalizedCoefficient = coefficients[3] / leadingCoefficient;
    } else {
        firstNormalizedCoefficient = coefficients[1];
        secondNormalizedCoefficient = coefficients[2];
        thirdNormalizedCoefficient = coefficients[3];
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
    double offset = firstNormalizedCoefficient / 3.0;
    if (discriminant >= 0.0) {
        if (quadraticTermCubed == 0.0) {
            // Triple root
            roots[0] = -offset;
            roots[1] = -offset;
            roots[2] = -offset;
            return 3;
        }
        discriminant = Math::max(-1.0, Math::min(1.0, cubicTerm / Math::sqrt(quadraticTermCubed)));
        angle = Math::acos(discriminant) / 3.0;
        scaleFactor = -2.0 * Math::sqrt(quadraticTerm);
        roots[0] = scaleFactor * Math::cos(angle) - offset;
        roots[1] = scaleFactor * Math::cos(angle + TWO_PI_3) - offset;
        roots[2] = scaleFactor * Math::cos(angle + TWO_PI_43) - offset;
        return 3;
    }
    scaleFactor = Math::pow(
        Math::sqrt(cubicTermSquared - quadraticTermCubed) +
            CubicSolver::absoluteValue(cubicTerm),
        1.0 / 3.0);
    if (cubicTerm < 0) {
        roots[0] = (scaleFactor + quadraticTerm / scaleFactor) - offset;
    } else {
        roots[0] = -(scaleFactor + quadraticTerm / scaleFactor) - offset;
    }
    if (-discriminant <= DOUBLE_ROOT_TOLERANCE * cubicTermSquared) {
        // Double root, whose discriminant is negative only by rounding
        roots[1] = -0.5 * (roots[0] + offset) - offset;
        roots[2] = roots[1];
        return 3;
    }
    return 1;
}

const double CubicSolver::TWO_PI_3 = 2.0943951023931954923084;
const double CubicSolver::TWO_PI_43 = 4.1887902047863909846168;
const double CubicSolver::DOUBLE_ROOT_TOLERANCE = 1.0e-14;
