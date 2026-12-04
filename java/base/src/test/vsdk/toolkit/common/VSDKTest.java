package vsdk.toolkit.common;

import java.util.Locale;

import org.junit.jupiter.api.AfterEach;
import org.junit.jupiter.api.BeforeEach;
import org.junit.jupiter.api.Test;
import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.CsvSource;
import org.junit.jupiter.params.provider.ValueSource;

import vsdk.toolkit.common.logging.Logger;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.assertThatCode;
import static org.assertj.core.api.Assertions.assertThatThrownBy;

class VSDKTest
{
    private Locale previousLocale;
    private boolean previousSystemExit;

    @BeforeEach
    void fixGlobalState()
    {
        previousLocale = Locale.getDefault();
        previousSystemExit = Logger.isWithSystemExit();
        Locale.setDefault(Locale.ROOT);
    }

    @AfterEach
    void restoreGlobalState()
    {
        Locale.setDefault(previousLocale);
        VSDK.setWithSystemExit(previousSystemExit);
        VSDK.setWithFatalExceptions(true);
    }

    @ParameterizedTest
    @CsvSource({
        "1.0, 1.0, true",
        "1.0, 1.0000009, true",
        "1.0, 0.9999991, true",
        "1.0, 1.0000011, false",
        "-1.0, 1.0, false",
        "NaN, NaN, false"
    })
    void given_twoNumbers_when_equals_then_theyMatchWithinEpsilon(
        double a, double b, boolean expected)
    {
        // Action
        final boolean forward = VSDK.equals(a, b);
        final boolean backward = VSDK.equals(b, a);

        // Assert
        assertThat(forward).isEqualTo(expected);
        assertThat(backward).isEqualTo(expected);
    }

    @Test
    void given_number_when_square_then_signIsLost()
    {
        // Action
        final double positive = VSDK.square(1.5);
        final double negative = VSDK.square(-1.5);

        // Assert
        assertThat(positive).isEqualTo(2.25);
        assertThat(negative).isEqualTo(2.25);
    }

    @ParameterizedTest
    @CsvSource({
        "7, 3, 007",
        "0, 4, 0000",
        "12345, 3, 12345",
        "-7, 3, -007"
    })
    void given_integer_when_formatNumberWithinZeroes_then_itIsPaddedToTheMinimumWidth(
        long number, int width, String expected)
    {
        // Action
        final String text = VSDK.formatNumberWithinZeroes(number, width);

        // Assert
        assertThat(text).isEqualTo(expected);
    }

    @ParameterizedTest
    @CsvSource({
        "3.14159, 0, 3",
        "3.14159, 1, 3.1",
        "3.14159, 4, 3.1416",
        "-0.5, 3, -0.500",
        "1234567.0, 2, 1234567.00"
    })
    void given_double_when_formatDouble_then_itHasTheRequestedDecimalDigits(
        double number, int digits, String expected)
    {
        // Action
        final String text = VSDK.formatDouble(number, digits);

        // Assert
        assertThat(text).isEqualTo(expected);
    }

    @ParameterizedTest
    @ValueSource(doubles = {0.0, 2.0 / 3.0, -17.126, 1.0e6})
    void given_double_when_formatDoubleWithoutDigits_then_twoDecimalsAreUsed(double number)
    {
        // Action
        final String text = VSDK.formatDouble(number);

        // Assert
        assertThat(text).isEqualTo(String.format(Locale.ROOT, "%.2f", number));
    }

    @Test
    void given_everyByte_when_formattedAsHex_then_itParsesBackToTheSameByte()
    {
        for ( int value = 0; value < 256; value++ ) {
            // Action
            final String text = VSDK.formatByteAsHex((byte)value);

            // Assert
            assertThat(text).hasSize(2).isUpperCase();
            assertThat(Integer.parseInt(text, 16)).isEqualTo(value);
        }
    }

    @ParameterizedTest
    @CsvSource({
        "0, 00000000",
        "305419896, 12345678",
        "-1, FFFFFFFF",
        "-559038737, DEADBEEF",
        "-2147483648, 80000000"
    })
    void given_integer_when_formatIntAsHex_then_allEightNibblesAreWritten(
        int number, String expected)
    {
        // Action
        final String text = VSDK.formatIntAsHex(number);

        // Assert
        assertThat(text).isEqualTo(expected);
    }

    @Test
    void given_everyUnsignedValue_when_convertedToSignedByte_then_theRoundTripIsExact()
    {
        for ( int value = 0; value < 256; value++ ) {
            // Action
            final byte signed = VSDK.unsigned8BitInteger2signedByte(value);
            final int unsigned = VSDK.signedByte2unsignedInteger(signed);

            // Assert
            assertThat(signed).isEqualTo((byte)value);
            assertThat(unsigned).isEqualTo(value);
        }
    }

    @Test
    void given_valuesOutOfRange_when_convertedToSignedByte_then_theySaturate()
    {
        // Action
        final byte above = VSDK.unsigned8BitInteger2signedByte(300);
        final byte below = VSDK.unsigned8BitInteger2signedByte(-5);

        // Assert
        assertThat(VSDK.signedByte2unsignedInteger(above)).isEqualTo(255);
        assertThat(VSDK.signedByte2unsignedInteger(below)).isZero();
    }

    @Test
    void given_fatalErrorSwitches_when_changed_then_theLoggerObeysThem()
    {
        // 1. Arrange
        VSDK.setWithSystemExit(false);
        VSDK.setWithFatalExceptions(false);

        // Action / Assert
        assertThat(Logger.isWithSystemExit()).isFalse();
        assertThatCode(() -> Logger.reportMessage(null, VSDK.FATAL_ERROR, "VSDKTest", "only logged"))
            .doesNotThrowAnyException();

        // 1. Arrange
        VSDK.setWithFatalExceptions(true);

        // Action / Assert
        assertThatThrownBy(
            () -> Logger.reportMessage(null, VSDK.FATAL_ERROR, "VSDKTest", "raised"))
            .isInstanceOf(VSDKFatalException.class);
    }

    @Test
    void given_localeWithDecimalComma_when_formatDouble_then_aPointIsWritten()
    {
        // 1. Arrange
        Locale.setDefault(Locale.GERMANY);

        // Action
        final String text = VSDK.formatDouble(1234.5, 2);

        // Assert
        assertThat(text).isEqualTo("1234.50");
    }
}
