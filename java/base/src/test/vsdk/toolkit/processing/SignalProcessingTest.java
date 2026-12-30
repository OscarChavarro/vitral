package vsdk.toolkit.processing;

import java.util.Random;

import org.junit.jupiter.api.Test;
import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.ValueSource;

import vsdk.toolkit.mathCore.linealAlgebra.Complex;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.assertThatThrownBy;
import static org.assertj.core.api.Assertions.within;

/**
The transforms and convolutions are compared with their definitions, the sums
of O(N^2) terms.
*/
class SignalProcessingTest
{
    private static final double EPSILON = 1.0e-9;

    private static Complex[] randomSignal(int size, long seed)
    {
        final Random random = new Random(seed);
        final Complex[] signal = new Complex[size];
        for ( int i = 0; i < size; i++ ) {
            signal[i] = new Complex(2 * random.nextDouble() - 1, 2 * random.nextDouble() - 1);
        }
        return signal;
    }

    private static void expectSignal(Complex[] actual, Complex[] expected)
    {
        assertThat(actual).hasSameSizeAs(expected);
        for ( int i = 0; i < expected.length; i++ ) {
            assertThat(actual[i].getR()).isCloseTo(expected[i].getR(), within(EPSILON));
            assertThat(actual[i].getI()).isCloseTo(expected[i].getI(), within(EPSILON));
        }
    }

    @ParameterizedTest
    @ValueSource(ints = {1, 2, 4, 8, 32})
    void given_signal_when_fft_then_itIsTheDiscreteFourierTransform(int size)
    {
        // 1. Arrange
        final Complex[] signal = randomSignal(size, 11L);
        final Complex[] expected = new Complex[size];
        for ( int k = 0; k < size; k++ ) {
            double real = 0;
            double imaginary = 0;
            for ( int n = 0; n < size; n++ ) {
                final double angle = -2 * Math.PI * k * n / size;
                real += signal[n].getR() * Math.cos(angle) - signal[n].getI() * Math.sin(angle);
                imaginary += signal[n].getR() * Math.sin(angle) + signal[n].getI() * Math.cos(angle);
            }
            expected[k] = new Complex(real, imaginary);
        }

        // Action
        final Complex[] transform = SignalProcessing.fft(signal);

        // Assert
        expectSignal(transform, expected);
    }

    @Test
    void given_transform_when_ifft_then_signalIsRestored()
    {
        // 1. Arrange
        final Complex[] signal = randomSignal(64, 12L);

        // Action
        final Complex[] restored = SignalProcessing.ifft(SignalProcessing.fft(signal));

        // Assert
        expectSignal(restored, signal);
    }

    @ParameterizedTest
    @ValueSource(ints = {3, 6, 12})
    void given_sizeThatIsNotAPowerOfTwo_when_fft_then_itIsRejected(int size)
    {
        // 1. Arrange
        final Complex[] signal = randomSignal(size, 13L);

        // Action / Assert
        assertThatThrownBy(() -> SignalProcessing.fft(signal))
            .isInstanceOf(RuntimeException.class)
            .hasMessageContaining("power of 2");
    }

    @Test
    void given_signals_when_convolved_then_productsAreAddedByDelay()
    {
        // 1. Arrange
        final int size = 8;
        final Complex[] first = randomSignal(size, 14L);
        final Complex[] second = randomSignal(size, 15L);
        final Complex[] circular = new Complex[size];
        final Complex[] linear = new Complex[2 * size];
        for ( int i = 0; i < 2 * size; i++ ) {
            linear[i] = new Complex(0, 0);
        }
        for ( int i = 0; i < size; i++ ) {
            for ( int j = 0; j < size; j++ ) {
                linear[i + j] = linear[i + j].plus(first[i].times(second[j]));
            }
        }
        for ( int i = 0; i < size; i++ ) {
            circular[i] = linear[i].plus(linear[i + size]);
        }

        // Action
        final Complex[] circularResult = SignalProcessing.circularConvolve(first, second);
        final Complex[] linearResult = SignalProcessing.linearConvolve(first, second);

        // Assert
        expectSignal(circularResult, circular);
        expectSignal(linearResult, linear);
    }

    @Test
    void given_signalsOfDifferentSize_when_convolved_then_theyAreRejected()
    {
        // 1. Arrange
        final Complex[] first = randomSignal(4, 16L);
        final Complex[] second = randomSignal(8, 17L);

        // Action / Assert
        assertThatThrownBy(() -> SignalProcessing.circularConvolve(first, second))
            .isInstanceOf(RuntimeException.class)
            .hasMessageContaining("Dimensions");
    }

    @Test
    void given_emptySignal_when_fft_then_itIsEmpty()
    {
        // Action
        final Complex[] transform = SignalProcessing.fft(new Complex[0]);

        // Assert
        assertThat(transform).isEmpty();
    }
}
