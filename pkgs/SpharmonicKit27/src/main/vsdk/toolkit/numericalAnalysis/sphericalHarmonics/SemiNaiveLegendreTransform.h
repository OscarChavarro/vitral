#ifndef __SEMI_NAIVE_LEGENDRE_TRANSFORM__
#define __SEMI_NAIVE_LEGENDRE_TRANSFORM__

#include "vsdk/toolkit/numericalAnalysis/sphericalHarmonics/FastCosineTransform.h"
#include "vsdk/toolkit/numericalAnalysis/sphericalHarmonics/QuadratureWeights.h"

/**
Seminaive associated Legendre transforms of one order m for a given
bandwidth (SpharmonicKit 2.7 seminaive.c, SemiNaiveReduced() and
InvSemiNaiveReduced()): the components of the spherical harmonic transforms
that run after (forward) or before (inverse) the Fourier transforms along
the longitudes.

- forward() projects 2 * bandwidth samples, taken at the Chebyshev nodes,
  on P(m, m), ..., P(m, bandwidth - 1): it weights the samples, takes their
  cosine transform and multiplies it by the forward Legendre cosine table.
- inverse() evaluates a Legendre series of bandwidth - m coefficients at the
  2 * bandwidth Chebyshev nodes, through the transposed table.

The tables come from LegendreCosineTables of the same bandwidth. Immutable
and without shared state: one instance can be used from many threads at the
same time, as long as each passes its own workspace.
*/
class SemiNaiveLegendreTransform {
  private:
    int bandwidth;
    QuadratureWeights weights;
    FastCosineTransform cosineTransform;

  public:
    explicit SemiNaiveLegendreTransform(int bandwidth);

    int getBandwidth() const;
    bool isValid() const;
    int getForwardWorkspaceSize() const;
    int getInverseWorkspaceSize() const;

    void forward(const double *samples, int m, const double *forwardTable,
                 double *coefficients, double *workspace) const;
    void inverse(const double *coefficients, int m,
                 const double *inverseTable, const double *sinValues,
                 double *samples, double *workspace) const;
};

#endif
