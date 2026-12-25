#ifndef POLYNOMIAL_GLSL
#define POLYNOMIAL_GLSL

#include "common/real.glsl"

// Real roots of a polynomial inside an interval, as [YUKS2022]: between two
// consecutive critical points a polynomial is monotonic, so it has a root
// there exactly when its ends have different signs. The critical points are
// the roots of the derivative, found in the same way from the quadratic
// derivative on. There are no closed forms of cubics or quartics, whose
// intermediate values lose in single precision the digits of the roots.
//
// [YUKS2022] Yuksel, Cem. "High-Performance Polynomial Root Finding for
//     Graphics", Proceedings of the ACM on Computer Graphics and Interactive
//     Techniques, volume 5, number 3, 2022.

const int POLYNOMIAL_SIZE = 8; // Up to degree 7

// One polynomial per invocation: coefficient i multiplies the power i
real polynomialCoefficients[POLYNOMIAL_SIZE];
// Roots where the polynomial changes its sign, in increasing order
real polynomialRoots[POLYNOMIAL_SIZE];
int polynomialRootCount;
bool polynomialStartsNegative; // At the beginning of the interval

real polynomialDerivative[POLYNOMIAL_SIZE];

real evaluateDerivative(int degree, real x)
{
    real value = polynomialDerivative[degree];
    for ( int i = degree - 1; i >= 0; i-- ) value = value * x + polynomialDerivative[i];
    return value;
}

// The only root between a and b, where the signs are different: Newton steps,
// or halves of the interval where they leave it or converge slowly
real refineRoot(int degree, real a, real b, bool startsNegative, real resolution)
{
    real x = real(0.5) * (a + b);
    real lastStep = b - a;
    for ( int iteration = 0; iteration < 64; iteration++ ) {
        real value = polynomialDerivative[degree];
        real slope = real(0);
        for ( int i = degree - 1; i >= 0; i-- ) {
            slope = slope * x + value;
            value = value * x + polynomialDerivative[i];
        }
        if ( value == real(0) ) return x;
        if ( (value < real(0)) == startsNegative ) a = x;
        else b = x;
        real next = x - value / slope;
        if ( !(next > a && next < b) || !(abs(next - x) < real(0.5) * lastStep) ) next = real(0.5) * (a + b);
        lastStep = abs(next - x);
        x = next;
        if ( lastStep <= max(resolution, real(2.0) * REAL_EPSILON * abs(x)) ) return x;
    }
    return x;
}

// Critical points that the derivative of second degree has between a and b
int findQuadraticRoots(real a, real b)
{
    real c = polynomialDerivative[0];
    real halfLinear = real(0.5) * polynomialDerivative[1];
    real quadratic = polynomialDerivative[2];
    real discriminant = halfLinear * halfLinear - quadratic * c;
    if ( !(discriminant > real(0)) ) return 0;
    // The root that would subtract similar numbers comes from the product
    real q = -(halfLinear + (halfLinear < real(0) ? -sqrt(discriminant) : sqrt(discriminant)));
    real r0 = q / quadratic;
    real r1 = c / q;
    int count = 0;
    real low = min(r0, r1);
    real high = max(r0, r1);
    if ( low > a && low < b ) polynomialRoots[count++] = low;
    if ( high > a && high < b ) polynomialRoots[count++] = high;
    return count;
}

// Fills polynomialRoots[] with the first `wanted` roots (all of them when
// there are less) between a and b.
// resolution: absolute error that a root may have
void findPolynomialRoots(int degree, real a, real b, real resolution, int wanted)
{
    while ( degree > 0 && polynomialCoefficients[degree] == real(0) ) degree--;
    int critical = 0;
    for ( int order = degree > 2 ? degree - 2 : degree > 1 ? 1 : 0; order >= 0; order-- ) {
        // The derivative of this order over its factorial, by powers:
        // binomial(i + order, order) times the coefficient i + order
        int last = degree - order;
        real binomial = real(1.0);
        for ( int i = 0; i <= last; i++ ) {
            if ( i > 0 ) binomial = binomial * real(i + order) / real(i);
            polynomialDerivative[i] = binomial * polynomialCoefficients[i + order];
        }
        if ( last == 2 && order > 0 ) {
            critical = findQuadraticRoots(a, b);
            continue;
        }
        int found = 0;
        real left = a;
        bool leftNegative = evaluateDerivative(last, a) < real(0);
        if ( order == 0 ) polynomialStartsNegative = leftNegative;
        for ( int i = 0; i <= critical && last > 0; i++ ) {
            // Roots replace the critical points already used
            real right = i < critical ? polynomialRoots[i] : b;
            bool rightNegative = evaluateDerivative(last, right) < real(0);
            if ( leftNegative != rightNegative ) {
                polynomialRoots[found++] = refineRoot(last, left, right, leftNegative, resolution);
                if ( order == 0 && found >= wanted ) break;
            }
            left = right;
            leftNegative = rightNegative;
        }
        critical = found;
    }
    polynomialRootCount = critical;
}

// Radius around zero that has all the roots [Fujiwara 1916]
real polynomialRootBound(int degree)
{
    while ( degree > 0 && polynomialCoefficients[degree] == real(0) ) degree--;
    // The magnitude is enough: also in double precision
    float bound = 0.0;
    for ( int k = 1; k <= degree; k++ ) {
        real ratio = min(abs(polynomialCoefficients[degree - k]), real(1.0e30LF) * abs(polynomialCoefficients[degree])) /
            abs(polynomialCoefficients[degree]);
        if ( float(ratio) > 0.0 ) bound = max(bound, pow(float(ratio), 1.0 / float(k)));
    }
    return real(2.02 * bound);
}

#endif
