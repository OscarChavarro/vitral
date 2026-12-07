#include <gtest/gtest.h>
#include <math.h>
#include <pthread.h>
#include <string.h>
#include "vsdk/toolkit/numericalAnalysis/sphericalHarmonics/EmbeddedLegendreCosineTables.h"
#include "vsdk/toolkit/numericalAnalysis/sphericalHarmonics/LegendreCosineTables.h"
#include "vsdk/toolkit/numericalAnalysis/sphericalHarmonics/SphericalHarmonicTestFunctions.h"
#include "vsdk/toolkit/numericalAnalysis/sphericalHarmonics/SphericalHarmonicTransform.h"

typedef SphericalHarmonicTestFunctions F;

/**
A coefficient f(m, l) or a sample [index] of a reference result.
*/
struct ReferenceValue {
    int first;
    int second;
    double value;
};

// Reference results computed with the original C SpharmonicKit27 library
// (bandwidth 32, embedded tables), which this port reproduces bit by bit

// Real (and imaginary) part of the coefficients of the checkerboard image
static const ReferenceValue CHECKERBOARD_REAL[] = {
    {1, 1, 0.026639741873573087}, {-1, 1, -0.026639741873573087},
    {5, 9, 0.0072660607036217975}, {-5, 9, -0.0072660607036217975},
    {31, 31, 0.015351625417666539}, {-31, 31, -0.015351625417666539},
    {0, 31, 0.034305092914545136}, {-16, 20, 0.0066905167959608325}};
static const ReferenceValue CHECKERBOARD_IMAGINARY[] = {
    {1, 1, -0.033871278343997238}, {-1, 1, -0.033871278343997238},
    {5, 9, -0.0064990151957931798}, {-5, 9, -0.0064990151957931798},
    {31, 31, -0.0001667884549073956}, {-31, 31, -0.0001667884549073956},
    {0, 31, 0.0}, {-16, 20, 0.0}};

// Samples [index] of the inverse transform of the checkerboard coefficients
static const ReferenceValue CHECKERBOARD_INVERSE[] = {
    {0, 0, 0.48787907993418289}, {1, 0, 0.46395123154793788},
    {63, 0, 0.51196444004681407}, {2048, 0, 0.74482003228102434},
    {2100, 0, 0.73846346739451074}, {4095, 0, 0.42447887972041004}};

// Coefficients of the complex function fillIntegerPattern() + i
// fillSecondIntegerPattern(), and samples of their inverse transform
static const ReferenceValue COMPLEX_REAL[] = {
    {1, 1, -1.2670091483817325e-05}, {-1, 1, 1.2994085981996597e-05},
    {5, 9, -0.0021447982457073003}, {-5, 9, 0.0021414334439437245},
    {31, 31, 0.0011997353081207387}, {-31, 31, -0.00075073410985561796},
    {0, 31, -0.00021414960819068858}, {-16, 20, -0.00029337200632612227}};
static const ReferenceValue COMPLEX_IMAGINARY[] = {
    {1, 1, 9.9616095272865639e-07}, {-1, 1, 1.7418218809575455e-06},
    {5, 9, 0.0013596476782626622}, {-5, 9, 0.0013337197137205344},
    {31, 31, -0.0013573925075938617}, {-31, 31, 0.0013045755678466333},
    {0, 31, -1.019380025348747e-05}, {-16, 20, -0.0014634155044790107}};
static const ReferenceValue COMPLEX_INVERSE_REAL[] = {
    {0, 0, 0.49554715172165159}, {1, 0, 0.4955414836416307},
    {63, 0, 0.49555589561396068}, {2048, 0, 0.5061167141233146},
    {2100, 0, 0.64115200400730088}, {4095, 0, 0.50413127665280821}};
static const ReferenceValue COMPLEX_INVERSE_IMAGINARY[] = {
    {0, 0, 0.49572429453740086}, {1, 0, 0.49580326226731564},
    {63, 0, 0.49570673252654146}, {2048, 0, 0.24371621596304599},
    {2100, 0, 0.50198388809567274}, {4095, 0, 0.4926010287377906}};

// Zonal coefficients f(0, l) [l] of fillIntegerPattern()
static const ReferenceValue ZONAL[] = {
    {0, 0, 1.7724352867715327}, {1, 0, 0.00015363894019631517},
    {2, 0, -5.4551977523353448e-05}, {10, 0, 0.00021261274387389441},
    {20, 0, 0.00058760324462793284}, {31, 0, -0.00021414960819068858}};

// Samples [index] of fillIntegerPattern() convolved with fillZonalFilter()
static const ReferenceValue CONVOLUTION[] = {
    {0, 0, 0.11953501084100979}, {1, 0, 0.11953474604378304},
    {63, 0, 0.1195353745507286}, {2048, 0, 0.11957330377019186},
    {2100, 0, 0.11723599493623581}, {4095, 0, 0.11968531841684744}};

/**
The transform of bandwidth 32 with the embedded tables, as the JNI binding
uses it.
*/
class EmbeddedTablesTransform {
  private:
    LegendreCosineTables tables;
    SphericalHarmonicTransform transform;

  public:
    EmbeddedTablesTransform() :
        tables(EmbeddedLegendreCosineTables::BANDWIDTH,
               EmbeddedLegendreCosineTables::getForwardTables(),
               EmbeddedLegendreCosineTables::getInverseTables()),
        transform(tables)
    {
    }

    const SphericalHarmonicTransform &get() const
    {
        return transform;
    }
};

static void
expectCoefficients(const SphericalHarmonicTransform &transform,
                   const ReferenceValue *expected, int count,
                   const double *coefficients)
{
    int i;

    for ( i = 0; i < count; i++ ) {
        const int index = transform.getLayout().getIndex(expected[i].first,
                                                         expected[i].second);
        EXPECT_DOUBLE_EQ(expected[i].value, coefficients[index])
            << "f(" << expected[i].first << ", " << expected[i].second << ")";
    }
}

static void
expectSamples(const ReferenceValue *expected, int count,
              const double *samples)
{
    int i;

    for ( i = 0; i < count; i++ ) {
        EXPECT_DOUBLE_EQ(expected[i].value, samples[expected[i].first])
            << "sample " << expected[i].first;
    }
}

static double
constantFunction(double, double)
{
    return 1.0;
}

static double
cosineOfColatitude(double theta, double)
{
    return cos(theta);
}

static double
realPartOfDegreeOneOrderOne(double theta, double phi)
{
    return sin(theta) * cos(phi);
}

static double
imaginaryPartOfDegreeOneOrderOne(double theta, double phi)
{
    return sin(theta) * sin(phi);
}

TEST(SphericalHarmonicTransformTest, DescribesItsGridAndCoefficients) {
    // Arrange
    const LegendreCosineTables tables(16);

    // Action
    const SphericalHarmonicTransform transform(tables);

    // Assert
    EXPECT_TRUE(transform.isValid());
    EXPECT_EQ(&tables, &transform.getTables());
    EXPECT_EQ(16, transform.getBandwidth());
    EXPECT_EQ(32, transform.getGridSize());
    EXPECT_EQ(1024, transform.getNumberOfSamples());
    EXPECT_EQ(256, transform.getNumberOfCoefficients());
    EXPECT_EQ(16, transform.getLayout().getBandwidth());
}

TEST(SphericalHarmonicTransformTest, InvalidTablesMakeEveryTransformFail) {
    // Arrange
    const LegendreCosineTables tables(24);
    const SphericalHarmonicTransform transform(tables);
    double samples[2304] = {0};
    double imaginarySamples[2304] = {0};
    double coefficients[576];
    double imaginaryCoefficients[576];

    // Action & Assert
    EXPECT_FALSE(transform.isValid());
    EXPECT_FALSE(transform.forward(samples, imaginarySamples, coefficients,
                                   imaginaryCoefficients, true));
    EXPECT_FALSE(transform.inverse(coefficients, imaginaryCoefficients,
                                   samples, imaginarySamples, true));
    EXPECT_FALSE(transform.zonalForward(samples, imaginarySamples,
                                        coefficients, imaginaryCoefficients,
                                        true));
    EXPECT_FALSE(transform.convolve(samples, imaginarySamples, samples,
                                    imaginarySamples, coefficients,
                                    imaginaryCoefficients));
}

TEST(SphericalHarmonicTransformTest, ForwardReproducesTheOriginalOnABinaryImage) {
    // Arrange
    const EmbeddedTablesTransform embedded;
    const SphericalHarmonicTransform &transform = embedded.get();
    DoubleBuffer samples(4096);
    DoubleBuffer zeroes(4096);
    DoubleBuffer real(1024);
    DoubleBuffer imaginary(1024);
    const double *first = F::getCheckerboardRealCoefficients();
    int i;
    F::fillCheckerboard(samples.get());

    // Action
    const bool done = transform.forward(samples.get(), zeroes.get(),
                                        real.get(), imaginary.get(), true);

    // Assert
    ASSERT_TRUE(done);
    for ( i = 0; i < 16; i++ ) {
        EXPECT_DOUBLE_EQ(first[i], real[i]) << "coefficient " << i;
        EXPECT_EQ(0.0, imaginary[i]) << "coefficient " << i;
    }
    expectCoefficients(transform, CHECKERBOARD_REAL, 8, real.get());
    expectCoefficients(transform, CHECKERBOARD_IMAGINARY, 8, imaginary.get());
}

TEST(SphericalHarmonicTransformTest, ForwardReproducesTheOriginalOnComplexData) {
    // Arrange
    const EmbeddedTablesTransform embedded;
    const SphericalHarmonicTransform &transform = embedded.get();
    DoubleBuffer real(4096);
    DoubleBuffer imaginary(4096);
    DoubleBuffer realCoefficients(1024);
    DoubleBuffer imaginaryCoefficients(1024);
    F::fillIntegerPattern(real.get());
    F::fillSecondIntegerPattern(imaginary.get());

    // Action
    const bool done = transform.forward(real.get(), imaginary.get(),
                                        realCoefficients.get(),
                                        imaginaryCoefficients.get(), false);

    // Assert
    ASSERT_TRUE(done);
    expectCoefficients(transform, COMPLEX_REAL, 8, realCoefficients.get());
    expectCoefficients(transform, COMPLEX_IMAGINARY, 8,
                       imaginaryCoefficients.get());
}

TEST(SphericalHarmonicTransformTest, InverseReproducesTheOriginal) {
    // Arrange
    const EmbeddedTablesTransform embedded;
    const SphericalHarmonicTransform &transform = embedded.get();
    DoubleBuffer real(4096);
    DoubleBuffer imaginary(4096);
    DoubleBuffer realCoefficients(1024);
    DoubleBuffer imaginaryCoefficients(1024);
    DoubleBuffer realBack(4096);
    DoubleBuffer imaginaryBack(4096);
    F::fillCheckerboard(real.get());
    transform.forward(real.get(), imaginary.get(), realCoefficients.get(),
                      imaginaryCoefficients.get(), true);

    // Action
    const bool realDone = transform.inverse(realCoefficients.get(),
                                            imaginaryCoefficients.get(),
                                            realBack.get(),
                                            imaginaryBack.get(), true);
    DoubleBuffer complexBack(4096);
    DoubleBuffer complexImaginaryBack(4096);
    F::fillIntegerPattern(real.get());
    F::fillSecondIntegerPattern(imaginary.get());
    transform.forward(real.get(), imaginary.get(), realCoefficients.get(),
                      imaginaryCoefficients.get(), false);
    const bool complexDone = transform.inverse(realCoefficients.get(),
                                               imaginaryCoefficients.get(),
                                               complexBack.get(),
                                               complexImaginaryBack.get(),
                                               false);

    // Assert
    ASSERT_TRUE(realDone);
    ASSERT_TRUE(complexDone);
    expectSamples(CHECKERBOARD_INVERSE, 6, realBack.get());
    expectSamples(COMPLEX_INVERSE_REAL, 6, complexBack.get());
    expectSamples(COMPLEX_INVERSE_IMAGINARY, 6, complexImaginaryBack.get());
}

TEST(SphericalHarmonicTransformTest, ZonalForwardReproducesTheOriginal) {
    // Arrange
    const EmbeddedTablesTransform embedded;
    const SphericalHarmonicTransform &transform = embedded.get();
    DoubleBuffer real(4096);
    DoubleBuffer imaginary(4096);
    DoubleBuffer realCoefficients(32);
    DoubleBuffer imaginaryCoefficients(32);
    F::fillIntegerPattern(real.get());

    // Action
    const bool done = transform.zonalForward(real.get(), imaginary.get(),
                                             realCoefficients.get(),
                                             imaginaryCoefficients.get(),
                                             true);

    // Assert
    ASSERT_TRUE(done);
    expectSamples(ZONAL, 6, realCoefficients.get());
    EXPECT_EQ(0.0, F::maximumAbsolute(imaginaryCoefficients.get(), 32));
}

TEST(SphericalHarmonicTransformTest, ConvolveReproducesTheOriginal) {
    // Arrange
    const EmbeddedTablesTransform embedded;
    const SphericalHarmonicTransform &transform = embedded.get();
    DoubleBuffer data(4096);
    DoubleBuffer filter(4096);
    DoubleBuffer zeroes(4096);
    DoubleBuffer result(4096);
    DoubleBuffer imaginaryResult(4096);
    F::fillIntegerPattern(data.get());
    F::fillZonalFilter(filter.get());

    // Action
    const bool done = transform.convolve(data.get(), zeroes.get(),
                                         filter.get(), zeroes.get(),
                                         result.get(), imaginaryResult.get());

    // Assert
    ASSERT_TRUE(done);
    expectSamples(CONVOLUTION, 6, result.get());
}

// f = 1 = sqrt(4 pi) Y(0, 0)
TEST(SphericalHarmonicTransformTest, ConstantFunctionHasOnlyTheFirstCoefficient) {
    // Arrange
    const EmbeddedTablesTransform embedded;
    const SphericalHarmonicTransform &transform = embedded.get();
    DoubleBuffer samples(4096);
    DoubleBuffer zeroes(4096);
    DoubleBuffer real(1024);
    DoubleBuffer imaginary(1024);
    F::sample(32, constantFunction, samples.get());

    // Action
    transform.forward(samples.get(), zeroes.get(), real.get(), imaginary.get(),
                      true);

    // Assert
    EXPECT_NEAR(2.0 * sqrt(F::PI), real[0], 1.0e-10);
    EXPECT_LT(F::maximumAbsolute(real.get() + 1, 1023), 1.0e-10);
    EXPECT_LT(F::maximumAbsolute(imaginary.get(), 1024), 1.0e-10);
}

// cos(theta) = sqrt(4 pi / 3) Y(0, 1)
TEST(SphericalHarmonicTransformTest, CosineOfColatitudeIsTheFirstZonalHarmonic) {
    // Arrange
    const LegendreCosineTables tables(16);
    const SphericalHarmonicTransform transform(tables);
    DoubleBuffer samples(1024);
    DoubleBuffer zeroes(1024);
    DoubleBuffer real(256);
    DoubleBuffer imaginary(256);
    const int index = transform.getLayout().getIndex(0, 1);
    F::sample(16, cosineOfColatitude, samples.get());

    // Action
    transform.forward(samples.get(), zeroes.get(), real.get(), imaginary.get(),
                      true);

    // Assert
    EXPECT_NEAR(sqrt(4.0 * F::PI / 3.0), real[index], 1.0e-10);
    real[index] = 0.0;
    EXPECT_LT(F::maximumAbsolute(real.get(), 256), 1.0e-10);
    EXPECT_LT(F::maximumAbsolute(imaginary.get(), 256), 1.0e-10);
}

// sin(theta) exp(i phi) = -sqrt(8 pi / 3) Y(1, 1) (Condon-Shortley phase)
TEST(SphericalHarmonicTransformTest, ComplexFunctionsKeepTheirOrder) {
    // Arrange
    const LegendreCosineTables tables(16);
    const SphericalHarmonicTransform transform(tables);
    DoubleBuffer real(1024);
    DoubleBuffer imaginary(1024);
    DoubleBuffer realCoefficients(256);
    DoubleBuffer imaginaryCoefficients(256);
    const int index = transform.getLayout().getIndex(1, 1);
    F::sample(16, realPartOfDegreeOneOrderOne, real.get());
    F::sample(16, imaginaryPartOfDegreeOneOrderOne, imaginary.get());

    // Action
    transform.forward(real.get(), imaginary.get(), realCoefficients.get(),
                      imaginaryCoefficients.get(), false);

    // Assert
    EXPECT_NEAR(-sqrt(8.0 * F::PI / 3.0), realCoefficients[index], 1.0e-10);
    realCoefficients[index] = 0.0;
    EXPECT_LT(F::maximumAbsolute(realCoefficients.get(), 256), 1.0e-10);
    EXPECT_LT(F::maximumAbsolute(imaginaryCoefficients.get(), 256), 1.0e-10);
}

TEST(SphericalHarmonicTransformTest, ForwardInvertsInverseForComplexFunctions) {
    int bandwidth;

    for ( bandwidth = 4; bandwidth <= 64; bandwidth *= 2 ) {
        // Arrange
        const LegendreCosineTables tables(bandwidth);
        const SphericalHarmonicTransform transform(tables);
        const int samples = transform.getNumberOfSamples();
        const int count = transform.getNumberOfCoefficients();
        DoubleBuffer real(count);
        DoubleBuffer imaginary(count);
        DoubleBuffer realSamples(samples);
        DoubleBuffer imaginarySamples(samples);
        DoubleBuffer realBack(count);
        DoubleBuffer imaginaryBack(count);
        F::fillRandomCoefficients(bandwidth, bandwidth, false, real.get(),
                                  imaginary.get());

        // Action
        const bool inverted = transform.inverse(real.get(), imaginary.get(),
                                                realSamples.get(),
                                                imaginarySamples.get(), false);
        const bool transformed = transform.forward(realSamples.get(),
                                                   imaginarySamples.get(),
                                                   realBack.get(),
                                                   imaginaryBack.get(), false);

        // Assert
        ASSERT_TRUE(inverted);
        ASSERT_TRUE(transformed);
        EXPECT_LT(F::maximumDifference(real.get(), realBack.get(), count),
                  1.0e-10) << "bandwidth " << bandwidth;
        EXPECT_LT(F::maximumDifference(imaginary.get(), imaginaryBack.get(),
                                       count), 1.0e-10)
            << "bandwidth " << bandwidth;
    }
}

TEST(SphericalHarmonicTransformTest, ForwardInvertsInverseForRealFunctions) {
    int bandwidth;

    for ( bandwidth = 4; bandwidth <= 64; bandwidth *= 2 ) {
        // Arrange
        const LegendreCosineTables tables(bandwidth);
        const SphericalHarmonicTransform transform(tables);
        const int samples = transform.getNumberOfSamples();
        const int count = transform.getNumberOfCoefficients();
        DoubleBuffer real(count);
        DoubleBuffer imaginary(count);
        DoubleBuffer realSamples(samples);
        DoubleBuffer imaginarySamples(samples);
        DoubleBuffer complexSamples(samples);
        DoubleBuffer complexImaginarySamples(samples);
        DoubleBuffer realBack(count);
        DoubleBuffer imaginaryBack(count);
        F::fillRandomCoefficients(bandwidth, 3 * bandwidth, true, real.get(),
                                  imaginary.get());

        // Action
        transform.inverse(real.get(), imaginary.get(), realSamples.get(),
                          imaginarySamples.get(), true);
        transform.inverse(real.get(), imaginary.get(), complexSamples.get(),
                          complexImaginarySamples.get(), false);
        transform.forward(realSamples.get(), imaginarySamples.get(),
                          realBack.get(), imaginaryBack.get(), true);

        // Assert
        EXPECT_LT(F::maximumAbsolute(imaginarySamples.get(), samples),
                  1.0e-12);
        EXPECT_LT(F::maximumAbsolute(complexImaginarySamples.get(), samples),
                  1.0e-10);
        EXPECT_LT(F::maximumDifference(realSamples.get(),
                                       complexSamples.get(), samples),
                  1.0e-10);
        EXPECT_LT(F::maximumDifference(real.get(), realBack.get(), count),
                  1.0e-10) << "bandwidth " << bandwidth;
        EXPECT_LT(F::maximumDifference(imaginary.get(), imaginaryBack.get(),
                                       count), 1.0e-10)
            << "bandwidth " << bandwidth;
    }
}

TEST(SphericalHarmonicTransformTest, RealDataShortcutMatchesTheComplexPath) {
    // Arrange
    const EmbeddedTablesTransform embedded;
    const SphericalHarmonicTransform &transform = embedded.get();
    DoubleBuffer samples(4096);
    DoubleBuffer zeroes(4096);
    DoubleBuffer real(1024);
    DoubleBuffer imaginary(1024);
    DoubleBuffer complexReal(1024);
    DoubleBuffer complexImaginary(1024);
    F::fillIntegerPattern(samples.get());

    // Action
    transform.forward(samples.get(), zeroes.get(), real.get(), imaginary.get(),
                      true);
    transform.forward(samples.get(), zeroes.get(), complexReal.get(),
                      complexImaginary.get(), false);

    // Assert
    EXPECT_LT(F::maximumDifference(real.get(), complexReal.get(), 1024),
              1.0e-12);
    EXPECT_LT(F::maximumDifference(imaginary.get(), complexImaginary.get(),
                                   1024), 1.0e-12);
}

// For real functions f(l, -m) = (-1)^m conjugate(f(l, m))
TEST(SphericalHarmonicTransformTest, RealFunctionsHaveConjugateSymmetry) {
    // Arrange
    const EmbeddedTablesTransform embedded;
    const SphericalHarmonicTransform &transform = embedded.get();
    const SphericalHarmonicCoefficientLayout &layout = transform.getLayout();
    DoubleBuffer samples(4096);
    DoubleBuffer zeroes(4096);
    DoubleBuffer real(1024);
    DoubleBuffer imaginary(1024);
    int m;
    int l;
    F::fillCheckerboard(samples.get());

    // Action
    transform.forward(samples.get(), zeroes.get(), real.get(), imaginary.get(),
                      true);

    // Assert
    for ( m = 1; m < 32; m++ ) {
        const double sign = (m % 2) == 0 ? 1.0 : -1.0;
        for ( l = m; l < 32; l++ ) {
            EXPECT_EQ(sign * real[layout.getIndex(m, l)],
                      real[layout.getIndex(-m, l)]);
            EXPECT_EQ(-sign * imaginary[layout.getIndex(m, l)],
                      imaginary[layout.getIndex(-m, l)]);
        }
    }
}

TEST(SphericalHarmonicTransformTest, ZonalForwardGivesTheOrderZeroCoefficients) {
    // Arrange
    const EmbeddedTablesTransform embedded;
    const SphericalHarmonicTransform &transform = embedded.get();
    DoubleBuffer real(4096);
    DoubleBuffer imaginary(4096);
    DoubleBuffer realCoefficients(1024);
    DoubleBuffer imaginaryCoefficients(1024);
    DoubleBuffer realZonal(32);
    DoubleBuffer imaginaryZonal(32);
    int l;
    F::fillIntegerPattern(real.get());
    F::fillSecondIntegerPattern(imaginary.get());

    // Action
    transform.forward(real.get(), imaginary.get(), realCoefficients.get(),
                      imaginaryCoefficients.get(), false);
    transform.zonalForward(real.get(), imaginary.get(), realZonal.get(),
                           imaginaryZonal.get(), false);

    // Assert
    for ( l = 0; l < 32; l++ ) {
        const int index = transform.getLayout().getIndex(0, l);
        EXPECT_NEAR(realCoefficients[index], realZonal[l], 1.0e-14);
        EXPECT_NEAR(imaginaryCoefficients[index], imaginaryZonal[l], 1.0e-14);
    }
}

// The original FZT_semi_disk() cleared 2 * bandwidth imaginary values
TEST(SphericalHarmonicTransformTest, ZonalForwardWritesOnlyBandwidthValues) {
    // Arrange
    const EmbeddedTablesTransform embedded;
    const SphericalHarmonicTransform &transform = embedded.get();
    DoubleBuffer real(4096);
    DoubleBuffer imaginary(4096);
    DoubleBuffer realZonal(64);
    DoubleBuffer imaginaryZonal(64);
    int i;
    F::fillIntegerPattern(real.get());
    for ( i = 0; i < 64; i++ ) {
        realZonal[i] = 7.0;
        imaginaryZonal[i] = 7.0;
    }

    // Action
    transform.zonalForward(real.get(), imaginary.get(), realZonal.get(),
                           imaginaryZonal.get(), true);

    // Assert
    for ( i = 0; i < 32; i++ ) {
        EXPECT_EQ(0.0, imaginaryZonal[i]);
    }
    for ( i = 32; i < 64; i++ ) {
        EXPECT_EQ(7.0, realZonal[i]);
        EXPECT_EQ(7.0, imaginaryZonal[i]);
    }
}

TEST(SphericalHarmonicTransformTest, MultiplyByZonalFilterScalesEveryDegree) {
    // Arrange
    const LegendreCosineTables tables(8);
    const SphericalHarmonicTransform transform(tables);
    const SphericalHarmonicCoefficientLayout &layout = transform.getLayout();
    DoubleBuffer real(64);
    DoubleBuffer imaginary(64);
    DoubleBuffer realFilter(8);
    DoubleBuffer imaginaryFilter(8);
    DoubleBuffer realResult(64);
    DoubleBuffer imaginaryResult(64);
    PseudoRandomSequence random(31);
    int m;
    int l;
    random.fill(real.get(), 64);
    random.fill(imaginary.get(), 64);
    random.fill(realFilter.get(), 8);
    random.fill(imaginaryFilter.get(), 8);

    // Action
    transform.multiplyByZonalFilter(real.get(), imaginary.get(),
                                    realFilter.get(), imaginaryFilter.get(),
                                    realResult.get(), imaginaryResult.get());

    // Assert
    for ( m = -7; m < 8; m++ ) {
        for ( l = (m < 0 ? -m : m); l < 8; l++ ) {
            const int i = layout.getIndex(m, l);
            const double scale = sqrt(4.0 * F::PI / (2 * l + 1));
            EXPECT_NEAR(scale * (realFilter[l] * real[i] -
                                 imaginaryFilter[l] * imaginary[i]),
                        realResult[i], 1.0e-15);
            EXPECT_NEAR(scale * (realFilter[l] * imaginary[i] +
                                 imaginaryFilter[l] * real[i]),
                        imaginaryResult[i], 1.0e-15);
        }
    }
}

// The zonal filter with f(0, l) = sqrt((2l + 1) / (4 pi)) is the identity
TEST(SphericalHarmonicTransformTest, IdentityFilterKeepsBandLimitedFunctions) {
    // Arrange
    const int bandwidth = 16;
    const LegendreCosineTables tables(bandwidth);
    const SphericalHarmonicTransform transform(tables);
    const SphericalHarmonicCoefficientLayout &layout = transform.getLayout();
    DoubleBuffer real(256);
    DoubleBuffer imaginary(256);
    DoubleBuffer filterReal(256);
    DoubleBuffer filterImaginary(256);
    DoubleBuffer data(1024);
    DoubleBuffer dataImaginary(1024);
    DoubleBuffer filter(1024);
    DoubleBuffer filterImaginarySamples(1024);
    DoubleBuffer result(1024);
    DoubleBuffer resultImaginary(1024);
    int l;
    F::fillRandomCoefficients(bandwidth, 41, true, real.get(),
                              imaginary.get());
    transform.inverse(real.get(), imaginary.get(), data.get(),
                      dataImaginary.get(), true);
    for ( l = 0; l < bandwidth; l++ ) {
        filterReal[layout.getIndex(0, l)] = sqrt((2 * l + 1) / (4.0 * F::PI));
    }
    transform.inverse(filterReal.get(), filterImaginary.get(), filter.get(),
                      filterImaginarySamples.get(), true);
    memset(dataImaginary.get(), 0, sizeof(double) * 1024);
    memset(filterImaginarySamples.get(), 0, sizeof(double) * 1024);

    // Action
    const bool done = transform.convolve(data.get(), dataImaginary.get(),
                                         filter.get(),
                                         filterImaginarySamples.get(),
                                         result.get(), resultImaginary.get());

    // Assert
    ASSERT_TRUE(done);
    EXPECT_LT(F::maximumDifference(data.get(), result.get(), 1024), 1.0e-9);
    EXPECT_LT(F::maximumAbsolute(resultImaginary.get(), 1024), 1.0e-9);
}

TEST(SphericalHarmonicTransformTest, GeneratedTablesGiveTheSameTransforms) {
    // Arrange
    const EmbeddedTablesTransform embedded;
    const LegendreCosineTables tables(32);
    const SphericalHarmonicTransform generated(tables);
    DoubleBuffer samples(4096);
    DoubleBuffer zeroes(4096);
    DoubleBuffer real(1024);
    DoubleBuffer imaginary(1024);
    DoubleBuffer generatedReal(1024);
    DoubleBuffer generatedImaginary(1024);
    DoubleBuffer back(4096);
    DoubleBuffer backImaginary(4096);
    DoubleBuffer generatedBack(4096);
    DoubleBuffer generatedBackImaginary(4096);
    F::fillCheckerboard(samples.get());

    // Action
    embedded.get().forward(samples.get(), zeroes.get(), real.get(),
                           imaginary.get(), true);
    generated.forward(samples.get(), zeroes.get(), generatedReal.get(),
                      generatedImaginary.get(), true);
    embedded.get().inverse(real.get(), imaginary.get(), back.get(),
                           backImaginary.get(), false);
    generated.inverse(real.get(), imaginary.get(), generatedBack.get(),
                      generatedBackImaginary.get(), false);

    // Assert
    EXPECT_LT(F::maximumDifference(real.get(), generatedReal.get(), 1024),
              1.0e-12);
    EXPECT_LT(F::maximumDifference(imaginary.get(), generatedImaginary.get(),
                                   1024), 1.0e-12);
    EXPECT_LT(F::maximumDifference(back.get(), generatedBack.get(), 4096),
              1.0e-12);
}

TEST(SphericalHarmonicTransformTest, TransformsLeaveTheirInputsUntouched) {
    // Arrange
    const EmbeddedTablesTransform embedded;
    const SphericalHarmonicTransform &transform = embedded.get();
    DoubleBuffer samples(4096);
    DoubleBuffer imaginarySamples(4096);
    DoubleBuffer samplesCopy(4096);
    DoubleBuffer real(1024);
    DoubleBuffer imaginary(1024);
    DoubleBuffer realCopy(1024);
    DoubleBuffer imaginaryCopy(1024);
    DoubleBuffer output(4096);
    DoubleBuffer imaginaryOutput(4096);
    F::fillIntegerPattern(samples.get());
    memcpy(samplesCopy.get(), samples.get(), sizeof(double) * 4096);
    transform.forward(samples.get(), imaginarySamples.get(), real.get(),
                      imaginary.get(), true);
    memcpy(realCopy.get(), real.get(), sizeof(double) * 1024);
    memcpy(imaginaryCopy.get(), imaginary.get(), sizeof(double) * 1024);

    // Action: the original inverse transform rescaled its input
    transform.inverse(real.get(), imaginary.get(), output.get(),
                      imaginaryOutput.get(), true);
    transform.convolve(samples.get(), imaginarySamples.get(), samples.get(),
                       imaginarySamples.get(), output.get(),
                       imaginaryOutput.get());

    // Assert
    EXPECT_TRUE(F::sameBits(realCopy.get(), real.get(), 1024));
    EXPECT_TRUE(F::sameBits(imaginaryCopy.get(), imaginary.get(), 1024));
    EXPECT_TRUE(F::sameBits(samplesCopy.get(), samples.get(), 4096));
    EXPECT_EQ(0.0, F::maximumAbsolute(imaginarySamples.get(), 4096));
}

/**
Arguments and results of one thread of the reentrancy test.
*/
struct ConcurrentForwardJob {
    const SphericalHarmonicTransform *transform;
    const double *samples;
    const double *imaginarySamples;
    double real[1024];
    double imaginary[1024];
    bool done;
};

static void *
runConcurrentForward(void *argument)
{
    ConcurrentForwardJob *job = (ConcurrentForwardJob *)argument;
    int repetition;

    job->done = true;
    for ( repetition = 0; repetition < 20; repetition++ ) {
        job->done = job->done &&
            job->transform->forward(job->samples, job->imaginarySamples,
                                    job->real, job->imaginary, false);
    }
    return NULL;
}

// The original kept the read position of its tables in a global variable
TEST(SphericalHarmonicTransformTest, OneInstanceServesManyThreadsAtOnce) {
    // Arrange
    const EmbeddedTablesTransform embedded;
    const SphericalHarmonicTransform &transform = embedded.get();
    const int numberOfThreads = 8;
    DoubleBuffer samples(4096);
    DoubleBuffer imaginarySamples(4096);
    DoubleBuffer expected(1024);
    DoubleBuffer expectedImaginary(1024);
    ConcurrentForwardJob *jobs = new ConcurrentForwardJob[numberOfThreads];
    pthread_t threads[numberOfThreads];
    int i;
    F::fillIntegerPattern(samples.get());
    F::fillSecondIntegerPattern(imaginarySamples.get());
    transform.forward(samples.get(), imaginarySamples.get(), expected.get(),
                      expectedImaginary.get(), false);

    // Action
    for ( i = 0; i < numberOfThreads; i++ ) {
        jobs[i].transform = &transform;
        jobs[i].samples = samples.get();
        jobs[i].imaginarySamples = imaginarySamples.get();
        jobs[i].done = false;
        ASSERT_EQ(0, pthread_create(&threads[i], NULL, runConcurrentForward,
                                    &jobs[i]));
    }
    for ( i = 0; i < numberOfThreads; i++ ) {
        pthread_join(threads[i], NULL);
    }

    // Assert
    for ( i = 0; i < numberOfThreads; i++ ) {
        EXPECT_TRUE(jobs[i].done);
        EXPECT_TRUE(F::sameBits(expected.get(), jobs[i].real, 1024));
        EXPECT_TRUE(F::sameBits(expectedImaginary.get(), jobs[i].imaginary,
                                1024));
    }
    delete[] jobs;
}
