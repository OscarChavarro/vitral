#include "java/lang/Math.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/polynomial/QuadraticSolver.h"
int
QuadraticSolver::solve(const double *coefficientsRef, double *rootsRef)
{
    double quadraticCoefficient = coefficientsRef[0];
    double linearCoefficient = -coefficientsRef[1];
    double constantCoefficient = coefficientsRef[2];
    if (quadraticCoefficient == 0.0) {
        if (linearCoefficient == 0.0) {
            return 0;
        }
        rootsRef[0] = constantCoefficient / linearCoefficient;
        return 1;
    }
    double discriminant = linearCoefficient * linearCoefficient -
        4.0 * quadraticCoefficient * constantCoefficient;
    if (discriminant < 0.0) {
        return 0;
    }
    if (discriminant == 0.0) {
        rootsRef[0] = 0.5 * linearCoefficient / quadraticCoefficient;
        return 1;
    }
    discriminant = java::Math::sqrt(discriminant);
    // The root whose numerator would subtract similar numbers is obtained
    // from the product of the roots
    if (linearCoefficient >= 0.0) {
        double numerator = linearCoefficient + discriminant;
        rootsRef[0] = numerator / (2.0 * quadraticCoefficient);
        rootsRef[1] = 2.0 * constantCoefficient / numerator;
    } else {
        double numerator = linearCoefficient - discriminant;
        rootsRef[0] = 2.0 * constantCoefficient / numerator;
        rootsRef[1] = numerator / (2.0 * quadraticCoefficient);
    }
    return 2;
}
