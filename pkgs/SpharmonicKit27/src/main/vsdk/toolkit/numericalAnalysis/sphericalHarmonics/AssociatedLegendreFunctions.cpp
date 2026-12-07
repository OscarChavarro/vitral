#include <math.h>
#include "vsdk/toolkit/numericalAnalysis/sphericalHarmonics/AssociatedLegendreFunctions.h"

/**
The value of pi that the spherical transforms use.
*/
const double AssociatedLegendreFunctions::PI = 3.141592653589793;

/**
The value of pi, truncated to 14 digits, used for the Chebyshev nodes.
*/
const double AssociatedLegendreFunctions::NODES_PI = 3.14159265358979;

/**
Stores in angles the n arguments (arc cosines) of the n Chebyshev nodes:
angles[i] = (2i + 1) * pi / (2n), with pi = NODES_PI.
*/
void
AssociatedLegendreFunctions::computeChebyshevNodeAngles(int n, double *angles)
{
    int i;
    double twoN;

    twoN = (double)(2 * n);

    for ( i = 0; i < n; i++ ) {
        angles[i] = ((2.0 * ((double)i) + 1.0) * NODES_PI) / twoN;
    }
}

/**
Stores in nodes the n Chebyshev nodes: nodes[i] = cos((2i + 1) * pi / (2n)),
with pi = NODES_PI.
*/
void
AssociatedLegendreFunctions::computeChebyshevNodes(int n, double *nodes)
{
    int i;
    double twoN;

    twoN = (double)(2 * n);

    for ( i = 0; i < n; i++ ) {
        nodes[i] = cos(((2.0 * ((double)i) + 1.0) * NODES_PI) / twoN);
    }
}

/**
Coefficient of x * P(m, l) in the recurrence for P(m, l + 1) (the original
L2_an()).
*/
double
AssociatedLegendreFunctions::getRecurrenceA(int m, int l)
{
    return (sqrt((((double)(2 * l + 3)) / ((double)(2 * l + 1))) *
                 (((double)(l - m + 1)) / ((double)(l + m + 1)))) *
            (((double)(2 * l + 1)) / ((double)(l - m + 1))));
}

/**
Coefficient of P(m, l - 1) in the recurrence for P(m, l + 1) (the original
L2_cn()); it is 0 for l = 0.
*/
double
AssociatedLegendreFunctions::getRecurrenceC(int m, int l)
{
    if ( l != 0 ) {
        return (-1.0 *
                sqrt((((double)(2 * l + 3)) / ((double)(2 * l - 1))) *
                     (((double)(l - m + 1)) / ((double)(l + m + 1))) *
                     (((double)(l - m)) / ((double)(l + m)))) *
                (((double)(l + m)) / ((double)(l - m + 1))));
    }
    return 0.0;
}

/**
Evaluates the L2 normed P(m, m) at the n given angles (arc cosines of the
evaluation points) into result. Stable through m = 512 (see Sean Moore's
Ph.D. thesis for the norming constant).
*/
void
AssociatedLegendreFunctions::evaluatePmm(int m, const double *angles, int n,
                                         double *result)
{
    int i;
    double md;
    double id;
    double constant;

    id = (double)0.0;
    md = (double)m;
    constant = sqrt(md + 0.5);

    for ( i = 0; i < m; i++ ) {
        constant *= sqrt((md - (id / 2.0)) / (md - id));
        id += 1.0;
    }
    if ( m != 0 ) {
        constant *= pow(2.0, -md / 2.0);
    }
    if ( (m % 2) != 0 ) {
        constant *= -1.0;
    }

    for ( i = 0; i < n; i++ ) {
        result[i] = constant * pow(sin(angles[i]), ((double)m));
    }
}
