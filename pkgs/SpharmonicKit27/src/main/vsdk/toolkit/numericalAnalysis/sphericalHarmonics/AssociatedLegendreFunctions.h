#ifndef __ASSOCIATED_LEGENDRE_FUNCTIONS__
#define __ASSOCIATED_LEGENDRE_FUNCTIONS__

/**
Primitive operations on the L2 normed associated Legendre functions P(m, l)
of order m and degree l, and on the Chebyshev nodes where the spherical
transforms sample them (SpharmonicKit 2.7 primitive.c).

The L2 normed functions follow the three term recurrence

    P(m, l + 1)(x) = getRecurrenceA(m, l) * x * P(m, l)(x)
                   + getRecurrenceC(m, l) * P(m, l - 1)(x)

starting from evaluatePmm(). All the operations are pure functions.

The Chebyshev nodes are computed with NODES_PI, the 14 digit value of pi
that the original primitive.c used (and the embedded tables were built
with), while the transforms use the full PI: both are kept so the results
match the original library bit by bit.
*/
class AssociatedLegendreFunctions {
  public:
    static const double PI;
    static const double NODES_PI;

    static void computeChebyshevNodeAngles(int n, double *angles);
    static void computeChebyshevNodes(int n, double *nodes);
    static double getRecurrenceA(int m, int l);
    static double getRecurrenceC(int m, int l);
    static void evaluatePmm(int m, const double *angles, int n,
                            double *result);
};

#endif
