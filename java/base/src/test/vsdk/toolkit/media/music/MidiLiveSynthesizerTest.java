package vsdk.toolkit.media.music;

import org.junit.jupiter.api.Test;

import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectFalse;
import static vsdk.toolkit.GTestAssertions.expectNear;
import static vsdk.toolkit.GTestAssertions.expectTrue;

class MidiLiveSynthesizerTest
{
    /**
    Gives the number of each frame while a key is pressed, and silence after it
    */
    private static final class CountingSynthesizer implements MidiSynthesizer
    {
        int frame = 0;
        boolean pressed = false;

        @Override
        public void reset(int sampleRate)
        {
            frame = 0;
            pressed = false;
        }

        @Override
        public void processEvent(MidiEvent event)
        {
            pressed = event.isKeyPress();
        }

        @Override
        public void setChannelAudible(int channel, boolean inAudible)
        {
        }

        @Override
        public void render(short[] samples, int firstFrame, int frames)
        {
            for ( int i = 0; i < frames; i++ ) {
                frame++;
                samples[2 * (firstFrame + i)] = (short)(pressed ? frame : 0);
                samples[2 * (firstFrame + i) + 1] = (short)(pressed ? frame : 0);
            }
        }
    }

    @Test
    void playsTheMessagesAndKeepsTheLastSamples()
    {
        // Arrange
        final CountingSynthesizer synthesizer = new CountingSynthesizer();
        final FakeSoundDevice device = new FakeSoundDevice(true);
        final MidiLiveSynthesizer engine = new MidiLiveSynthesizer(synthesizer, device);
        final double[] wave = new double[4];

        // Action
        final boolean openBefore = device.isOpen();
        engine.processEvent(MidiEvent.ofChannel(0, MidiEventCommand.NOTE_ON, 0, 60, 100));
        device.play(30);
        engine.readWave(wave);

        // Assert: the wave goes around its samples, and ends in the last frame given
        expectFalse(openBefore);
        expectTrue(device.isOpen());
        expectEq(30 * 441, synthesizer.frame);
        for ( int i = 0; i < wave.length; i++ ) {
            expectNear((30 * 441 - 3 + i) / 32768.0, wave[i], 1.0e-9);
        }
        engine.stop();
        engine.readWave(wave);
        expectFalse(device.isOpen());
        expectNear(0.0, wave[3], 1.0e-9);
    }

    @Test
    void isSilentWithoutADevice()
    {
        // Arrange
        final MidiLiveSynthesizer engine = new MidiLiveSynthesizer(new CountingSynthesizer(),
            new FakeSoundDevice(false));
        final double[] wave = new double[2 * MidiLiveSynthesizer.WAVE_FRAMES];

        // Action
        engine.processEvent(MidiEvent.ofChannel(0, MidiEventCommand.NOTE_ON, 0, 60, 100));
        engine.readWave(wave);

        // Assert
        expectNear(0.0, wave[0], 1.0e-9);
        expectNear(0.0, wave[wave.length - 1], 1.0e-9);
    }
}
