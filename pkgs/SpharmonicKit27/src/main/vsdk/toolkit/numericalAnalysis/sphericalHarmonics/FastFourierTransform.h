#ifndef __FAST_FOURIER_TRANSFORM__
#define __FAST_FOURIER_TRANSFORM__

/**
Complex fast Fourier transform of a power of two number of values, written
as a polynomial division tree over the bit reversed roots of unity
(SpharmonicKit 2.7 FFTcode.c, with the number of coefficients equal to the
number of samples, which is how the spherical transforms use it).

- evaluate() takes size coefficients (lowest degree first) and returns the
  polynomial at the size roots of unity (the inverse DFT, without scaling).
- interpolate() takes size samples and returns the size coefficients, divided
  by size (the forward DFT, normalized).

Immutable and without shared state: one instance can be used from many
threads at the same time, as long as each passes its own workspace.
*/
class FastFourierTransform {
  private:
    int size;
    int log2Size;

    static int computeLog2(int value);
    int getBitReversedIndex(int index) const;
    void bitReverse(double *data, double *workspace) const;

  public:
    static const int MINIMUM_SIZE = 2;
    static const int MAXIMUM_SIZE = 4096;

    explicit FastFourierTransform(int size);

    int getSize() const;
    bool isValid() const;
    int getEvaluateWorkspaceSize() const;
    int getInterpolateWorkspaceSize() const;

    void evaluate(const double *reals, const double *imaginaries,
                  double *realValues, double *imaginaryValues,
                  double *workspace) const;
    void interpolate(const double *reals, const double *imaginaries,
                     double *realCoefficients, double *imaginaryCoefficients,
                     double *workspace) const;
};

#endif
