package vsdk.toolkit.media.sound;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.media.music.FakeSoundDevice;

import static org.assertj.core.api.Assertions.assertThat;

/**
The tests of VirtualSoundDevice, heard in a mixer over a device that the test
asks for samples.
*/
class VirtualSoundDeviceTest
{
    private static final int RATE = 44100;
    private static final int PERIOD = 1024;

    /**
    The same value in every sample
    */
    private static SoundSource constant(int value)
    {
        return (samples, frames) -> {
            for ( int i = 0; i < 2 * frames; i++ ) {
                samples[i] = (short)value;
            }
        };
    }

    private static SoundMixer openMixer()
    {
        final SoundMixer mixer = new SoundMixer(new FakeSoundDevice(true));
        assertThat(mixer.open(RATE, PERIOD)).isTrue();
        return mixer;
    }

    /**
    The next sample of both sides of the mixer, which have to be the same
    */
    private static int heardOf(SoundMixer mixer)
    {
        final short[] samples = { 1234, 4321 };
        mixer.fill(samples, 1);
        assertThat(samples[0]).isEqualTo(samples[1]);
        return samples[0];
    }

    @Test
    void isHeardInTheMixerWithItsVolumeUntilItCloses()
    {
        // Arrange
        final SoundMixer mixer = openMixer();
        mixer.setMusic(constant(100));
        final VirtualSoundDevice device = new VirtualSoundDevice(mixer);

        // Action
        final boolean opened = device.open(22050, SoundMixer.STEREO, 64, constant(1000));
        final int whole = heardOf(mixer);
        device.setVolume(SoundMixer.MAX_VOLUME / 2);
        final int half = heardOf(mixer);
        device.close();
        final int closed = heardOf(mixer);

        // Assert: the volume is only the one of the device
        assertThat(opened).isTrue();
        assertThat(whole).isEqualTo(1100);
        assertThat(half).isEqualTo(600);
        assertThat(closed).isEqualTo(100);
        assertThat(device.isOpen()).isFalse();
    }

    @Test
    void hasTheFormatOfTheMixer()
    {
        // Arrange
        final SoundMixer mixer = openMixer();
        final VirtualSoundDevice device = new VirtualSoundDevice(mixer);

        // Action
        device.open(22050, SoundMixer.STEREO, 64, constant(1));

        // Assert
        assertThat(device.isOpen()).isTrue();
        assertThat(device.isLive()).isTrue();
        assertThat(device.getSampleRate()).isEqualTo(mixer.getSampleRate());
        assertThat(device.getFramesPerPeriod()).isEqualTo(mixer.getFramesPerPeriod());
        assertThat(device.getChannels()).isEqualTo(2);
    }

    @Test
    void doesNotOpenOverAClosedMixerNorWithOtherChannels()
    {
        // Arrange
        final SoundMixer mixer = openMixer();
        final VirtualSoundDevice overClosed = new VirtualSoundDevice(new SoundMixer(new FakeSoundDevice(true)));
        final VirtualSoundDevice mono = new VirtualSoundDevice(mixer);

        // Action and assert
        assertThat(overClosed.open(RATE, SoundMixer.STEREO, PERIOD, constant(1))).isFalse();
        assertThat(overClosed.isOpen()).isFalse();
        assertThat(mono.open(RATE, 1, PERIOD, constant(1))).isFalse();
        assertThat(mono.isOpen()).isFalse();
        assertThat(heardOf(mixer)).isZero();
    }

    @Test
    void changesItsSourceWhenItOpensAgain()
    {
        // Arrange
        final SoundMixer mixer = openMixer();
        final VirtualSoundDevice device = new VirtualSoundDevice(mixer);
        device.open(RATE, SoundMixer.STEREO, PERIOD, constant(10));

        // Action
        device.open(RATE, SoundMixer.STEREO, PERIOD, constant(20));

        // Assert
        assertThat(heardOf(mixer)).isEqualTo(20);
    }
}
