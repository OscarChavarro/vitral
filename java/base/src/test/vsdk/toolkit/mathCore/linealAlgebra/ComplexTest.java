package vsdk.toolkit.mathCore.linealAlgebra;

import java.util.Locale;

import org.assertj.core.data.Offset;
import org.junit.jupiter.api.Test;

import static org.assertj.core.api.Assertions.assertThat;

class ComplexTest
{
    private static final Offset<Double> EPS = Offset.offset(1.0e-12);

    private final Complex first = new Complex(3.0, 4.0);
    private final Complex second = new Complex(1.0, -2.0);

    private static void expectComplex(Complex actual, double real, double imaginary)
    {
        assertThat(actual.getR()).isCloseTo(real, EPS);
        assertThat(actual.getI()).isCloseTo(imaginary, EPS);
    }

    @Test
    void given_twoNumbers_when_basicOperations_then_resultsMatchHandComputation()
    {
        // Action
        final Complex sum = first.plus(second);
        final Complex staticSum = Complex.plus(first, second);
        final Complex difference = first.minus(second);
        final Complex product = first.times(second);
        final Complex scaled = first.times(0.5);
        final Complex quotient = first.divides(second);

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

    @Test
    void given_number_when_polarForm_then_modulusAndPhaseRebuildIt()
    {
        // Action
        final double modulus = first.abs();
        final double phase = first.phase();
        final double phaseOfNegativeReal = new Complex(-2.0, 0.0).phase();
        final Complex rebuilt = new Complex(0.0, phase).exp().times(modulus);

        // Assert
        assertThat(modulus).isCloseTo(5.0, EPS);
        assertThat(phaseOfNegativeReal).isCloseTo(Math.PI, EPS);
        expectComplex(rebuilt, first.getR(), first.getI());
    }

    @Test
    void given_number_when_conjugatedAndInverted_then_productsAreReal()
    {
        // Action
        final Complex squaredModulus = first.times(first.conjugate());
        final Complex unit = first.times(first.reciprocal());

        // Assert
        expectComplex(squaredModulus, 25.0, 0.0);
        expectComplex(unit, 1.0, 0.0);
    }

    @Test
    void given_imaginaryUnitTimesPi_when_exp_then_eulerIdentityHolds()
    {
        // Action
        final Complex value = new Complex(0.0, Math.PI).exp();

        // Assert
        expectComplex(value, -1.0, 0.0);
    }

    /**
    Euler: cos z = (e^iz + e^-iz) / 2 and sin z = (e^iz - e^-iz) / 2i.
    */
    @Test
    void given_number_when_trigonometricFunctions_then_theyFollowTheExponential()
    {
        // 1. Arrange
        final Complex z = new Complex(0.7, -0.4);
        final Complex iz = z.times(new Complex(0.0, 1.0));
        final Complex positive = iz.exp();
        final Complex negative = iz.times(-1.0).exp();
        final Complex expectedCosine = positive.plus(negative).times(0.5);
        final Complex expectedSine = positive.minus(negative).divides(new Complex(0.0, 2.0));

        // Action
        final Complex sine = z.sin();
        final Complex cosine = z.cos();
        final Complex tangent = z.tan();
        final Complex pythagoras = sine.times(sine).plus(cosine.times(cosine));

        // Assert
        expectComplex(sine, expectedSine.getR(), expectedSine.getI());
        expectComplex(cosine, expectedCosine.getR(), expectedCosine.getI());
        expectComplex(pythagoras, 1.0, 0.0);
        expectComplex(tangent.times(cosine), sine.getR(), sine.getI());
    }

    @Test
    void given_number_when_convertedToText_then_theSignOfTheImaginaryPartIsTheOperator()
    {
        // 1. Arrange
        final Locale previousLocale = Locale.getDefault();
        Locale.setDefault(Locale.ROOT);

        // Action
        final String positive;
        final String negative;
        try {
            positive = first.toString();
            negative = second.toString();
        }
        finally {
            Locale.setDefault(previousLocale);
        }

        // Assert
        assertThat(positive).isEqualTo("3.00 + 4.00i");
        assertThat(negative).isEqualTo("1.00 - 2.00i");
    }
}
