package vsdk.toolkit.media.sound;

import org.junit.jupiter.api.Test;

import static org.assertj.core.api.Assertions.assertThat;

/**
The samples that `StreamedPcmSoundOutput` gives to a device of each format, and its clock, over a device without a
thread that the test asks for samples.
*/
class StreamedPcmSoundOutputTest
{
    /**
    A device of a fixed format, 0 to take the one asked for
    */
    private static final class FakeSoundDevice implements SoundDevice
    {
        private final int fixedRate;
        private final int fixedChannels;
        private int sampleRate;
        private int channels;
        private int framesPerPeriod;
        private SoundSource source;

        private FakeSoundDevice(int inFixedRate, int inFixedChannels)
        {
            fixedRate = inFixedRate;
            fixedChannels = inFixedChannels;
        }

        private short[] ask(int frames)
        {
            final short[] samples = new short[frames * channels];
            source.fill(samples, frames);
            return samples;
        }

        @Override
        public boolean open(int inSampleRate, int inChannels, int inFramesPerPeriod, SoundSource inSource)
        {
            sampleRate = fixedRate > 0 ? fixedRate : inSampleRate;
            channels = fixedChannels > 0 ? fixedChannels : inChannels;
            framesPerPeriod = inFramesPerPeriod;
            source = inSource;
            return true;
        }

        @Override
        public void close()
        {
            source = null;
        }

        @Override
        public boolean isOpen()
        {
            return source != null;
        }

        @Override
        public int getSampleRate()
        {
            return sampleRate;
        }

        @Override
        public int getChannels()
        {
            return channels;
        }

        @Override
        public int getFramesPerPeriod()
        {
            return framesPerPeriod;
        }
    }

    private static PcmSound soundOf(int rate, int channels, int... values)
    {
        final byte[] data = new byte[values.length];
        for ( int i = 0; i < values.length; i++ ) {
            data[i] = (byte)values[i];
        }
        return new PcmSound(rate, channels, 8, data);
    }

    @Test
    void givesTheSamplesOfTheSoundAndThenSilence()
    {
        FakeSoundDevice device = new FakeSoundDevice(0, 0);
        StreamedPcmSoundOutput output = new StreamedPcmSoundOutput(soundOf(100, 1, 0, 128, 255), device);

        assertThat(output.start(0.0)).isTrue();

        assertThat(device.getSampleRate()).isEqualTo(100);
        assertThat(device.getFramesPerPeriod()).isEqualTo(100 / StreamedPcmSoundOutput.PERIODS_PER_SECOND);
        assertThat(device.ask(5)).containsExactly(-32768, 0, 127 * 256, 0, 0);
    }

    @Test
    void keepsTheSamplesOf16Bits()
    {
        FakeSoundDevice device = new FakeSoundDevice(0, 0);
        final byte[] data = {(byte)0x34, (byte)0x12, (byte)0xFF, (byte)0x7F, (byte)0xFF, (byte)0xFF};
        StreamedPcmSoundOutput output = new StreamedPcmSoundOutput(new PcmSound(100, 1, 16, data), device);

        output.start(0.0);

        assertThat(device.ask(3)).containsExactly(0x1234, 0x7FFF, -1);
    }

    @Test
    void startsFromAPosition()
    {
        FakeSoundDevice device = new FakeSoundDevice(0, 0);
        StreamedPcmSoundOutput output = new StreamedPcmSoundOutput(soundOf(100, 1, 0, 128, 255), device);

        output.start(0.01);

        assertThat(device.ask(2)).containsExactly(0, 127 * 256);
    }

    @Test
    void interpolatesWhenTheDeviceHasAnotherSampleRate()
    {
        FakeSoundDevice device = new FakeSoundDevice(200, 0);
        StreamedPcmSoundOutput output = new StreamedPcmSoundOutput(soundOf(100, 1, 128, 192, 128), device);

        output.start(0.0);

        assertThat(device.ask(6)).containsExactly(0, 8192, 16384, 8192, 0, 0);
    }

    @Test
    void placesTheChannelsOfTheSoundInTheOnesOfTheDevice()
    {
        FakeSoundDevice stereo = new FakeSoundDevice(0, 2);
        FakeSoundDevice mono = new FakeSoundDevice(0, 1);
        FakeSoundDevice wide = new FakeSoundDevice(0, 3);
        PcmSound twoChannels = soundOf(100, 2, 192, 128);

        new StreamedPcmSoundOutput(soundOf(100, 1, 192), stereo).start(0.0);
        new StreamedPcmSoundOutput(twoChannels, mono).start(0.0);
        new StreamedPcmSoundOutput(twoChannels, wide).start(0.0);

        assertThat(stereo.ask(1)).containsExactly(16384, 16384);
        assertThat(mono.ask(1)).containsExactly(8192);
        assertThat(wide.ask(1)).containsExactly(16384, 0, 0);
    }

    @Test
    void countsWhatIsHeardAndEndsAfterTheSilenceThatLetsTheBuffersPlay()
    {
        FakeSoundDevice device = new FakeSoundDevice(0, 0);
        StreamedPcmSoundOutput output = new StreamedPcmSoundOutput(new PcmSound(100, 1, 8, new byte[10]), device);

        assertThat(output.isPlaying()).isFalse();
        output.start(0.02);
        device.ask(4);
        assertThat(output.getPosition()).isEqualTo(0.02);
        device.ask(5);
        assertThat(output.getPosition()).isEqualTo(0.07);
        device.ask(12);
        assertThat(output.isPlaying()).isTrue();
        device.ask(2);
        assertThat(output.isPlaying()).isFalse();
        output.stop();
        assertThat(device.isOpen()).isFalse();
    }
}
