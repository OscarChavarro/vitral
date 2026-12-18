package vsdk.toolkit.media.sound;

import org.junit.jupiter.api.Test;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.assertThatThrownBy;

/**
The tests of SoundMixer, with a device and the sources that it mixes.
*/
class SoundMixerTest
{
    private static final int RATE = 44100;

    /**
    A device that only remembers what it is asked: the tests call fill
    */
    private static final class QuietDevice implements SoundDevice
    {
        private final boolean present;
        private final int channels;
        private int opens;
        private int closes;
        private int sampleRate;
        private int askedChannels;
        private int framesPerPeriod;

        private QuietDevice(boolean inPresent, int inChannels)
        {
            present = inPresent;
            channels = inChannels;
        }

        @Override
        public boolean open(int inSampleRate, int inChannels, int inFramesPerPeriod, SoundSource source)
        {
            if ( !present ) {
                return false;
            }
            opens++;
            sampleRate = inSampleRate;
            askedChannels = inChannels;
            framesPerPeriod = inFramesPerPeriod;
            return true;
        }

        @Override
        public void close()
        {
            closes++;
        }

        @Override
        public boolean isOpen()
        {
            return opens > closes;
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

    /**
    The same value in every sample
    */
    private static SoundSource constant(int value)
    {
        return (samples, frames) -> {
            for ( int i = 0; i < frames * 2; i++ ) {
                samples[i] = (short)value;
            }
        };
    }

    private static PcmSound soundOf(int channels, int... values)
    {
        final short[] samples = new short[values.length];
        for ( int i = 0; i < values.length; i++ ) {
            samples[i] = (short)values[i];
        }
        return PcmSound.ofSamples(RATE, channels, samples);
    }

    private static SoundMixer openMixer(SoundDevice device)
    {
        final SoundMixer mixer = new SoundMixer(device);
        assertThat(mixer.open(RATE, 1024)).isTrue();
        return mixer;
    }

    /**
    What the next frames of the device are; it had other samples before
    */
    private static void expect(SoundMixer mixer, int channels, int... expected)
    {
        final short[] samples = new short[expected.length];
        java.util.Arrays.fill(samples, (short)1234);
        mixer.fill(samples, expected.length / channels);
        for ( int i = 0; i < expected.length; i++ ) {
            assertThat((int)samples[i]).as("sample " + i).isEqualTo(expected[i]);
        }
    }

    /**
    The values that SDL_mixer 2.0.4 gives: the panning multiplies in floating
    point and truncates
    */
    @Test
    void pansAChannelAsSdlMixer()
    {
        SoundMixer mixer = openMixer(new QuietDevice(true, 2));

        mixer.playChannel(0, soundOf(2, 10000, 10000, 10000, 10000, -10000, -10000));
        mixer.setPanning(0, 100, 200);
        expect(mixer, 2, 3921, 7843);
        mixer.setPanning(0, 254, 255);
        expect(mixer, 2, 9960, 10000, -9960, -10000);
        assertThat(mixer.isPlaying(0)).isFalse();
    }

    @Test
    void forgetsThePanningOfAChannelThatStops()
    {
        PcmSound tens = soundOf(2, 10000, 10000, 10000, 10000);
        SoundMixer mixer = openMixer(new QuietDevice(true, 2));

        mixer.playChannel(0, tens);
        mixer.setPanning(0, 0, 0);
        mixer.playChannel(0, tens);
        expect(mixer, 2, 10000, 10000);
        mixer.setPanning(0, 0, 0);
        expect(mixer, 2, 0, 0, 0, 0);
        mixer.playChannel(0, tens);
        expect(mixer, 2, 10000, 10000);
        mixer.haltChannel(0);
        assertThat(mixer.isPlaying(0)).isFalse();
        expect(mixer, 2, 0, 0);
    }

    @Test
    void addsTheChannelsWithSaturation()
    {
        PcmSound loud = soundOf(2, 30000, -30000);
        SoundMixer mixer = openMixer(new QuietDevice(true, 2));

        mixer.playChannel(0, loud);
        mixer.playChannel(1, loud);
        expect(mixer, 2, 32767, -32768, 0, 0);
        assertThat(mixer.isPlaying(0)).isFalse();
        assertThat(mixer.isPlaying(1)).isFalse();
    }

    @Test
    void playsAMonoSoundAtBothSides()
    {
        SoundMixer mixer = openMixer(new QuietDevice(true, 2));

        mixer.playChannel(15, soundOf(1, 100, -200));
        expect(mixer, 2, 100, 100, -200, -200, 0, 0);
    }

    @Test
    void takesOnlySoundsOf16BitsOfOneOrTwoChannels()
    {
        SoundMixer mixer = new SoundMixer(new QuietDevice(true, 2));
        PcmSound bytes = new PcmSound(RATE, 1, 8, new byte[] { (byte)128, (byte)255 });
        PcmSound three = soundOf(3, 1, 2, 3);

        assertThatThrownBy(() -> mixer.playChannel(0, bytes)).isInstanceOf(IllegalArgumentException.class);
        assertThatThrownBy(() -> mixer.playChannel(0, three)).isInstanceOf(IllegalArgumentException.class);
        mixer.playChannel(0, soundOf(2));
        assertThat(mixer.isPlaying(0)).isFalse();
    }

    @Test
    void mixesTheMusicTheChannelsAndTheEffectsUntilTheLastClose()
    {
        QuietDevice device = new QuietDevice(true, 2);
        SoundSource loud = constant(32000);
        SoundMixer mixer = openMixer(device);
        assertThat(mixer.open(22050, 512)).isTrue();
        assertThat(device.opens).isEqualTo(1);
        assertThat(device.askedChannels).isEqualTo(2);
        assertThat(device.framesPerPeriod).isEqualTo(1024);
        assertThat(mixer.getSampleRate()).isEqualTo(RATE);

        mixer.setMusic(constant(5));
        mixer.addEffect(constant(7));
        mixer.playChannel(3, soundOf(2, 10000, 10000, 10000, 10000, 10000, 10000));
        expect(mixer, 2, 10012, 10012);
        mixer.addEffect(loud);
        expect(mixer, 2, 32767, 32767);
        mixer.removeEffect(loud);
        expect(mixer, 2, 10012, 10012, 12, 12);

        mixer.close();
        assertThat(mixer.isOpen()).isTrue();
        assertThat(device.closes).isZero();
        mixer.close();
        assertThat(mixer.isOpen()).isFalse();
        assertThat(mixer.getSampleRate()).isZero();
        assertThat(device.closes).isEqualTo(1);
        mixer.close();
        assertThat(device.closes).isEqualTo(1);
        expect(mixer, 2, 0, 0);
    }

    @Test
    void fitsTheTwoSidesInTheChannelsOfTheDevice()
    {
        PcmSound sides = soundOf(2, 100, 300, 100, 300);
        SoundMixer mono = openMixer(new QuietDevice(true, 1));
        mono.playChannel(0, sides);
        expect(mono, 1, 200, 200, 0);

        SoundMixer surround = openMixer(new QuietDevice(true, 4));
        surround.playChannel(0, sides);
        expect(surround, 4, 100, 300, 0, 0, 100, 300, 0, 0);
    }

    @Test
    void isNotOpenWithoutADevice()
    {
        SoundMixer missing = new SoundMixer(new QuietDevice(false, 2));
        assertThat(missing.isLive()).isTrue();
        assertThat(missing.open(RATE, 1024)).isFalse();
        assertThat(missing.isOpen()).isFalse();
    }

    @Test
    void waitsForWhoHasItsLock() throws InterruptedException
    {
        SoundMixer mixer = openMixer(new QuietDevice(true, 2));
        java.util.concurrent.atomic.AtomicLong filled = new java.util.concurrent.atomic.AtomicLong(0);
        Thread device = new Thread(() -> {
            mixer.fill(new short[2], 1);
            filled.set(1);
        });

        mixer.lock();
        device.start();
        Thread.sleep(20);
        assertThat(filled.get()).isZero();
        mixer.unlock();
        device.join();
        assertThat(filled.get()).isEqualTo(1);
    }

    @Test
    void givesThePeriodsAndTheVolumes()
    {
        assertThat(SoundMixer.framesOfPeriod(44100, 28)).isEqualTo(1024);
        assertThat(SoundMixer.framesOfPeriod(44100, 70)).isEqualTo(2048);
        assertThat(SoundMixer.framesOfPeriod(44100, 100)).isEqualTo(4096);
        assertThat(SoundMixer.framesOfPeriod(1024, 1000)).isEqualTo(1024);
        assertThat(SoundMixer.framesOfPeriod(8000, 0)).isEqualTo(1);

        final short[] samples = { 100, -101, 32767 };
        SoundMixer.scale(samples, 3, SoundMixer.MAX_VOLUME);
        assertThat(samples).containsExactly(100, -101, 32767);
        SoundMixer.scale(samples, 3, 64);
        assertThat(samples).containsExactly(50, -50, 16383);
        SoundMixer.silence(samples, 2);
        assertThat(samples).containsExactly(0, 0, 16383);
    }
}
