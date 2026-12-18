package vsdk.toolkit.media.sound;

import org.junit.jupiter.api.Test;

import static org.assertj.core.api.Assertions.assertThat;

/**
The tests of PcmSoundConverter, with their helpers.
*/
class PcmSoundConverterTest
{
    private static PcmSound soundOf(int rate, int channels, int bits, int... values)
    {
        final byte[] data = new byte[values.length];
        for ( int i = 0; i < values.length; i++ ) {
            data[i] = (byte)values[i];
        }
        return new PcmSound(rate, channels, bits, data);
    }

    private static void expectConverted(PcmSound sound, int rate, int channels, int... expected)
    {
        PcmSound converted = PcmSoundConverter.convert(sound, rate, channels);
        assertThat(converted.getSampleRate()).isEqualTo(rate);
        assertThat(converted.getChannels()).isEqualTo(channels);
        assertThat(converted.getBitsPerSample()).isEqualTo(16);
        final int[] samples = new int[converted.getFrameCount() * channels];
        for ( int i = 0; i < samples.length; i++ ) {
            samples[i] = (int)(converted.getSample(i / channels, i % channels) * 32768.0);
        }
        assertThat(samples).containsExactly(expected);
    }

    @Test
    void interpolatesAMonoSoundInEveryChannel()
    {
        PcmSound sound = soundOf(100, 1, 8, 128, 130, 126);
        expectConverted(sound, 200, 2, 0, 0, 256, 256, 512, 512, 0, 0, -512, -512, -512, -512);
        expectConverted(sound, 100, 1, 0, 512, -512);
        expectConverted(sound, 50, 1, 0);
    }

    @Test
    void fitsTheChannels()
    {
        PcmSound sound = soundOf(100, 2, 8, 130, 134);
        expectConverted(sound, 100, 1, 1024);
        expectConverted(sound, 100, 2, 512, 1536);
        expectConverted(sound, 100, 3, 512, 1536, 0);
    }

    @Test
    void isSilentAfterTheEnd()
    {
        PcmSound sound = soundOf(100, 1, 8, 255);
        assertThat((int)PcmSoundConverter.sampleAt(sound, 0.5, 0, 1)).isEqualTo(127 * 256);
        assertThat((int)PcmSoundConverter.sampleAt(sound, 1.0, 0, 1)).isZero();
    }

    @Test
    void hasNoSamplesWithoutASampleRate()
    {
        expectConverted(soundOf(0, 1, 8, 255, 0), 100, 1);
        expectConverted(soundOf(100, 1, 8, 255, 0), 0, 1);
    }
}
