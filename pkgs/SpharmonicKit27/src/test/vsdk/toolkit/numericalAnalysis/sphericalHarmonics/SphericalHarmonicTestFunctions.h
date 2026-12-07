#ifndef __SPHERICAL_HARMONIC_TEST_FUNCTIONS__
#define __SPHERICAL_HARMONIC_TEST_FUNCTIONS__

/**
Zero initialized array of doubles owned by a test.
*/
class DoubleBuffer {
  private:
    double *values;
    int size;

  public:
    explicit DoubleBuffer(int size);
    ~DoubleBuffer();
    DoubleBuffer(const DoubleBuffer &) = delete;
    DoubleBuffer &operator=(const DoubleBuffer &) = delete;

    double *get();
    const double *get() const;
    int getSize() const;
    double &operator[](int index);
    double operator[](int index) const;
};

/**
Deterministic pseudo random values in [-0.5, 0.5), the same on every
platform (a linear congruential generator).
*/
class PseudoRandomSequence {
  private:
    unsigned int state;

  public:
    explicit PseudoRandomSequence(unsigned int seed);
    double next();
    void fill(double *values, int count);
};

/**
Sample grids, reference values and comparisons shared by the spherical
harmonics tests.
*/
class SphericalHarmonicTestFunctions {
  public:
    static const int GOLDEN_BANDWIDTH = 32;
    static const double PI;

    static double getColatitude(int row, int bandwidth);
    static double getLongitude(int column, int bandwidth);
    static void sample(int bandwidth, double (*function)(double, double),
                       double *samples);
    static double maximumDifference(const double *a, const double *b,
                                    int count);
    static double maximumAbsolute(const double *values, int count);
    static bool sameBits(const double *a, const double *b, int count);

    static void fillCheckerboard(double *samples);
    static void fillCheckerboardBytes(signed char *pixels);
    static void fillIntegerPattern(double *samples);
    static void fillSecondIntegerPattern(double *samples);
    static void fillZonalFilter(double *samples);

    static void fillRandomCoefficients(int bandwidth, unsigned int seed,
                                       bool realFunction,
                                       double *realCoefficients,
                                       double *imaginaryCoefficients);

    static const double *getCheckerboardRealCoefficients();
};

#endif
