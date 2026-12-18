package vsdk.toolkit.media.sound;

import java.util.ArrayList;

import org.junit.jupiter.api.Test;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.assertThatThrownBy;

/**
The samples of a `PcmSound` in memory, of each number of bits, and its channels.
*/
class PcmSoundTest
{
    private static PcmSound soundOf(int rate, int channels, int bits, int... values)
    {
        final byte[] data = new byte[values.length];
        for ( int i = 0; i < values.length; i++ ) {
            data[i] = (byte)values[i];
        }
        return new PcmSound(rate, channels, bits, data);
    }

    @Test
    void givesTheSamplesFromMinusOneToOneWhateverTheirBits()
    {
        assertThat(soundOf(8000, 1, 8, 0, 128, 192).getChannelSamples(0)).containsExactly(-1.0f, 0.0f, 0.5f);
        assertThat(soundOf(8000, 1, 16, 0, 0x80, 0, 0, 0, 0x40).getChannelSamples(0))
            .containsExactly(-1.0f, 0.0f, 0.5f);
        assertThat(soundOf(8000, 1, 24, 0, 0, 0x80, 0, 0, 0x40).getChannelSamples(0)).containsExactly(-1.0f, 0.5f);
        assertThat(soundOf(8000, 1, 32, 0, 0, 0, 0x80, 0, 0, 0, 0x40).getChannelSamples(0))
            .containsExactly(-1.0f, 0.5f);
    }

    @Test
    void measuresItsFrames()
    {
        PcmSound sound = soundOf(4, 2, 16, 1, 2, 3, 4, 5, 6, 7, 8);

        assertThat(sound.getFrameSize()).isEqualTo(4);
        assertThat(sound.getFrameCount()).isEqualTo(2);
        assertThat(sound.getDuration()).isEqualTo(0.5);
        assertThat(sound.describeFormat()).isEqualTo("4 Hz, 16 bits, stereo");
        assertThat(soundOf(0, 1, 8, 1, 2).getDuration()).isZero();
        assertThat(Audio.nameOfChannels(1)).isEqualTo("mono");
        assertThat(Audio.nameOfChannels(6)).isEqualTo("6 channels");
    }

    @Test
    void joinsMonoSoundsAsTheTracksOfOneAndGivesThemBack()
    {
        ArrayList<PcmSound> tracks = new ArrayList<PcmSound>();
        tracks.add(soundOf(8000, 1, 8, 10, 20, 30));
        tracks.add(soundOf(8000, 1, 8, 40));

        PcmSound joined = PcmSound.ofChannels(tracks);

        assertThat(joined.getChannels()).isEqualTo(2);
        assertThat(joined.getData()).containsExactly(10, 40, 20, 128, 30, 128);
        assertThat(joined.extractChannel(0).getData()).containsExactly(10, 20, 30);
        assertThat(joined.extractChannel(1).getData()).containsExactly(40, 128, 128);
    }

    @Test
    void doesNotJoinSoundsOfDifferentFormats()
    {
        ArrayList<PcmSound> tracks = new ArrayList<PcmSound>();
        assertThatThrownBy(() -> PcmSound.ofChannels(tracks)).isInstanceOf(IllegalArgumentException.class);
        tracks.add(soundOf(8000, 1, 8, 10));
        tracks.add(soundOf(11025, 1, 8, 10));
        assertThatThrownBy(() -> PcmSound.ofChannels(tracks)).isInstanceOf(IllegalArgumentException.class);
    }

    @Test
    void isMadeOfItsSamplesOf16Bits()
    {
        PcmSound sound = PcmSound.ofSamples(8000, 2, new short[] { 1, -2 });

        assertThat(sound.getSampleRate()).isEqualTo(8000);
        assertThat(sound.getChannels()).isEqualTo(2);
        assertThat(sound.getBitsPerSample()).isEqualTo(16);
        assertThat(sound.getFrameCount()).isEqualTo(1);
        assertThat(sound.getData()).containsExactly(1, 0, 0xFE, 0xFF);
    }
}
