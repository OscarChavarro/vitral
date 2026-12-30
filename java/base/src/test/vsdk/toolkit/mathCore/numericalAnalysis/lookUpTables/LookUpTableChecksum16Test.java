package vsdk.toolkit.mathCore.numericalAnalysis.lookUpTables;

import java.nio.charset.StandardCharsets;

import org.junit.jupiter.api.Test;

import static org.assertj.core.api.Assertions.assertThat;

class LookUpTableChecksum16Test
{
    /// CRC-16/ARC polynomial x^16 + x^15 + x^2 + 1 with its bits reversed
    private static final int REVERSED_POLYNOMIAL = 0xA001;

    @Test
    void given_everyByte_when_eval_then_tableEntryIsTheBitwiseRemainder()
    {
        // 1. Arrange
        final LookUpTableChecksum16 table = new LookUpTableChecksum16();

        for ( int value = 0; value < 256; value++ ) {
            int remainder = value;
            for ( int bit = 0; bit < 8; bit++ ) {
                remainder = (remainder & 1) != 0 ?
                    (remainder >>> 1) ^ REVERSED_POLYNOMIAL : remainder >>> 1;
            }

            // Action
            final int entry = table.eval(value);
            final int wrappedEntry = table.eval(value + 256);

            // Assert
            assertThat(entry).as("entry %d", value).isEqualTo(remainder);
            assertThat(wrappedEntry).isEqualTo(remainder);
        }
    }

    /**
    0xBB3D is the published check value of CRC-16/ARC, that is, the checksum
    of the nine digits "123456789".
    */
    @Test
    void given_standardCheckString_when_eval_then_publishedChecksumIsObtained()
    {
        // 1. Arrange
        final LookUpTableChecksum16 table = new LookUpTableChecksum16();
        final byte[] digits = "123456789-ignored".getBytes(StandardCharsets.US_ASCII);

        // Action
        final int checksum = table.eval(digits, 9);
        final int emptyChecksum = table.eval(digits, 0);

        // Assert
        assertThat(checksum).isEqualTo(0xBB3D);
        assertThat(emptyChecksum).isZero();
    }
}
