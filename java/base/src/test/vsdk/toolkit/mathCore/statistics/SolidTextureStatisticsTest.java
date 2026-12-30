package vsdk.toolkit.mathCore.statistics;

import java.util.Arrays;

import org.junit.jupiter.api.Test;

import static org.assertj.core.api.Assertions.assertThat;

class SolidTextureStatisticsTest
{
    private static SolidTextureStatistics part(long callsToNoise, long callsToDNoise)
    {
        final SolidTextureStatistics part = new SolidTextureStatistics();
        part.setCallsToNoise(callsToNoise);
        part.setCallsToDNoise(callsToDNoise);
        return part;
    }

    @Test
    void given_partsOfSeveralThreads_when_totaled_then_countersAreAdded()
    {
        // Action
        final SolidTextureStatistics total =
            new SolidTextureStatistics(Arrays.asList(part(1, 10), null, part(4, 20)));

        // Assert
        assertThat(total.getCallsToNoise()).isEqualTo(5L);
        assertThat(total.getCallsToDNoise()).isEqualTo(30L);
    }

    @Test
    void given_noPartsOrReset_when_read_then_countersAreZero()
    {
        // 1. Arrange
        final SolidTextureStatistics used = part(3, 4);

        // Action
        final SolidTextureStatistics total = new SolidTextureStatistics(null);
        used.reset();

        // Assert
        assertThat(total.getCallsToNoise() + total.getCallsToDNoise()).isZero();
        assertThat(used.getCallsToNoise() + used.getCallsToDNoise()).isZero();
    }
}
