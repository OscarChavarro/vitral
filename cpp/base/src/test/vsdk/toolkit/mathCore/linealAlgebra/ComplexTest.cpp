#include <cmath>
#include <complex>
#include <cstring>
#include <memory>
#include <gtest/gtest.h>
#include "java/lang/String.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Complex.h"

namespace {
void expectComplex(const std::complex<double>& expected, const Complex& actual)
{
    EXPECT_NEAR(expected.real(), actual.getR(), 1e-12);
    EXPECT_NEAR(expected.imag(), actual.getI(), 1e-12);
}
}

TEST(ComplexTest, ArithmeticMatchesComplexNumbers)
{
    Complex a(3, -4), b(-2, 5);
    const std::complex<double> x(3, -4), y(-2, 5);
    expectComplex(x + y, a.plus(b));
    expectComplex(x + y, Complex::plus(a, b));
    expectComplex(x - y, a.minus(b));
    expectComplex(x * y, a.times(b));
    expectComplex(x / y, a.divides(b));
    expectComplex(x * 2.0, a.times(2));
    expectComplex(std::conj(x), a.conjugate());
    EXPECT_DOUBLE_EQ(5, a.abs());
    EXPECT_DOUBLE_EQ(std::arg(x), a.phase());
}

TEST(ComplexTest, TranscendentalsMatchIndependentStandardLibrary)
{
    for (double real : {-1.0, 0.0, 0.5}) {
        for (double imaginary : {-0.75, 0.0, 1.0}) {
            Complex z(real, imaginary);
            std::complex<double> reference(real, imaginary);
            expectComplex(std::exp(reference), z.exp());
            expectComplex(std::sin(reference), z.sin());
            expectComplex(std::cos(reference), z.cos());
            expectComplex(std::tan(reference), z.tan());
        }
    }
}

TEST(ComplexTest, ReciprocalAvoidsIntermediateOverflowAndUnderflow)
{
    for (double magnitude : {1e-200, 1e200}) {
        Complex inverse = Complex(magnitude, magnitude).reciprocal();
        ASSERT_TRUE(std::isfinite(inverse.getR()));
        ASSERT_TRUE(std::isfinite(inverse.getI()));
        EXPECT_NEAR(0.5, inverse.getR() * magnitude, 1e-15);
        EXPECT_NEAR(-0.5, inverse.getI() * magnitude, 1e-15);
    }
}

TEST(ComplexTest, TextShowsTheSignOfTheImaginaryPart)
{
    std::unique_ptr<java::String> positive(Complex(1, 2).toString());
    std::unique_ptr<java::String> negative(Complex(1, -2).toString());
    EXPECT_NE(nullptr, std::strstr(positive->c_str(), " + "));
    EXPECT_NE(nullptr, std::strstr(negative->c_str(), " - "));
}

const double EPS = 1.0e-12;

const Complex first = Complex(3.0, 4.0);

const Complex second = Complex(1.0, -2.0);

static void expectComplex(Complex actual, double real, double imaginary)
{
    EXPECT_NEAR(actual.getR(), real, EPS);
    EXPECT_NEAR(actual.getI(), imaginary, EPS);
}

TEST(ComplexTest, given_twoNumbers_when_basicOperations_then_resultsMatchHandComputation) {
    // Action
    const Complex sum = first.plus(second);
    const Complex staticSum = Complex::plus(first, second);
    const Complex difference = first.minus(second);
    const Complex product = first.times(second);
    const Complex scaled = first.times(0.5);
    const Complex quotient = first.divides(second);

    // Assert
    expectComplex(sum, 4.0, 2.0);
    expectComplex(staticSum, 4.0, 2.0);
    expectComplex(difference, 2.0, 6.0);
    // (3 + 4i)(1 - 2i) = 3 - 6i + 4i + 8
    expectComplex(product, 11.0, -2.0);
    expectComplex(scaled, 1.5, 2.0);
    // (3 + 4i)(1 + 2i) / 5 = (-5 + 10i) / 5
    expectComplex(quotient, -1.0, 2.0);
}

TEST(ComplexTest, given_number_when_polarForm_then_modulusAndPhaseRebuildIt) {
    // Action
    const double modulus = first.abs();
    const double phase = first.phase();
    const double phaseOfNegativeReal = Complex(-2.0, 0.0).phase();
    const Complex rebuilt = Complex(0.0, phase).exp().times(modulus);

    // Assert
    EXPECT_NEAR(modulus, 5.0, EPS);
    EXPECT_NEAR(phaseOfNegativeReal, M_PI, EPS);
    expectComplex(rebuilt, first.getR(), first.getI());
}

TEST(ComplexTest, given_number_when_conjugatedAndInverted_then_productsAreReal) {
    // Action
    const Complex squaredModulus = first.times(first.conjugate());
    const Complex unit = first.times(first.reciprocal());

    // Assert
    expectComplex(squaredModulus, 25.0, 0.0);
    expectComplex(unit, 1.0, 0.0);
}

TEST(ComplexTest, given_imaginaryUnitTimesPi_when_exp_then_eulerIdentityHolds) {
    // Action
    const Complex value = Complex(0.0, M_PI).exp();

    // Assert
    expectComplex(value, -1.0, 0.0);
}

/**
Euler: cos z = (e^iz + e^-iz) / 2 and sin z = (e^iz - e^-iz) / 2i.
*/
TEST(ComplexTest, given_number_when_trigonometricFunctions_then_theyFollowTheExponential) {
    // 1. Arrange
    const Complex z = Complex(0.7, -0.4);
    const Complex iz = z.times(Complex(0.0, 1.0));
    const Complex positive = iz.exp();
    const Complex negative = iz.times(-1.0).exp();
    const Complex expectedCosine = positive.plus(negative).times(0.5);
    const Complex expectedSine = positive.minus(negative).divides(Complex(0.0, 2.0));

    // Action
    const Complex sine = z.sin();
    const Complex cosine = z.cos();
    const Complex tangent = z.tan();
    const Complex pythagoras = sine.times(sine).plus(cosine.times(cosine));

    // Assert
    expectComplex(sine, expectedSine.getR(), expectedSine.getI());
    expectComplex(cosine, expectedCosine.getR(), expectedCosine.getI());
    expectComplex(pythagoras, 1.0, 0.0);
    expectComplex(tangent.times(cosine), sine.getR(), sine.getI());
}

TEST(ComplexTest, given_number_when_convertedToText_then_theSignOfTheImaginaryPartIsTheOperator) {
    // 1. Arrange

    // Action
    const std::unique_ptr<java::String> positive(first.toString());
    const std::unique_ptr<java::String> negative(second.toString());

    // Assert
    EXPECT_STREQ(positive->c_str(), "3.00 + 4.00i");
    EXPECT_STREQ(negative->c_str(), "1.00 - 2.00i");
}
