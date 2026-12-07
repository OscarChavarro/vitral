#ifndef __FAST_COSINE_TRANSFORM__
#define __FAST_COSINE_TRANSFORM__

/**
Fast cosine (Chebyshev) transforms of SpharmonicKit 2.7 (newFCT.c), between
numberOfSamples values at the Chebyshev nodes and the first
numberOfCoefficients coefficients of a Chebyshev series.

- forward() (kFCT) computes the first numberOfCoefficients Chebyshev
  coefficients of numberOfSamples samples, by interpolating polynomials of
  degree 2d - 1 from pairs of polynomials of degree d - 1.
- inverse() (ExpIFCT) evaluates a Chebyshev series of numberOfCoefficients
  terms at numberOfSamples Chebyshev nodes, by dividing it over a tree of
  Chebyshev supermoduli.

Both sizes must be powers of two, with MINIMUM_SIZE <= numberOfCoefficients
<= numberOfSamples <= MAXIMUM_SIZE. Samples go in and out in natural order
(the OUR permutation is applied internally).

Immutable and without shared state: one instance can be used from many
threads at the same time, as long as each passes its own workspace.
*/
class FastCosineTransform {
  private:
    int numberOfSamples;
    int numberOfCoefficients;

    static bool isPowerOfTwo(int value);
    static void reverse(const double *input, double *output, int n);
    static void partitionAdd(const double *data, double *result, int n,
                             int k);
    static void divideChebyshevSeries(const double *dividend, double modulus,
                                      double *remainder, int n);

  public:
    static const int MINIMUM_SIZE = 4;
    static const int MAXIMUM_SIZE = 4096;

    FastCosineTransform(int numberOfSamples, int numberOfCoefficients);

    int getNumberOfSamples() const;
    int getNumberOfCoefficients() const;
    bool isValid() const;
    int getWorkspaceSize() const;

    void forward(const double *samples, double *coefficients,
                 double *workspace) const;
    void inverse(const double *coefficients, double *samples,
                 double *workspace) const;
};

#endif
