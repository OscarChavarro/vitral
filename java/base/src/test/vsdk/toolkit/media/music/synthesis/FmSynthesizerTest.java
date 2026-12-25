package vsdk.toolkit.media.music.synthesis;

import java.util.ArrayList;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.media.music.GeneralMidi;
import vsdk.toolkit.media.music.MidiEvent;
import vsdk.toolkit.media.music.MidiEventCommand;
import vsdk.toolkit.media.music.MidiEventController;

import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectGt;
import static vsdk.toolkit.GTestAssertions.expectNear;
import static vsdk.toolkit.GTestAssertions.expectTrue;

class FmSynthesizerTest
{
    private static final int RATE = 44100;

    /**
    Instruments of one wave that starts and ends at once: their modulators are silent
    */
    private static FmSynthesizer synthesizerOf(int waveform)
    {
        final FmVoice voice = OplRegisters.voiceOf(OplRegisters.operatorOf(0x21, 0x3F, 0xF0, 0x0F, 0),
            OplRegisters.operatorOf(0x21, 0x00, 0xF0, 0x0F, waveform), 0, 0);
        ArrayList<FmInstrument> programs = new ArrayList<FmInstrument>();
        for ( int i = 0; i < GeneralMidi.PROGRAMS; i++ ) {
            programs.add(new FmInstrument("wave", FmInstrument.NO_FIXED_KEY, voice, voice, false, 0.0));
        }
        return new FmSynthesizer(new FmInstrumentBank(programs, new ArrayList<FmInstrument>(), 35));
    }

    private static int crossingsOf(short[] samples, int side)
    {
        int crossings = 0;
        for ( int i = 1; i < samples.length / 2; i++ ) {
            if ( samples[2 * i - 2 + side] < 0 && samples[2 * i + side] >= 0 ) {
                crossings++;
            }
        }
        return crossings;
    }

    private static int loudestOf(short[] samples, int side)
    {
        int loudest = 0;
        for ( int i = side; i < samples.length; i += 2 ) {
            loudest = Math.max(loudest, Math.abs(samples[i]));
        }
        return loudest;
    }

    private static short[] second(FmSynthesizer synthesizer)
    {
        final short[] samples = new short[2 * RATE];
        synthesizer.render(samples, 0, RATE);
        return samples;
    }

    @Test
    void playsAKeyAtItsFrequency()
    {
        // Arrange
        final FmSynthesizer synthesizer = synthesizerOf(0);

        // Action: the A of 440 Hz, and bent two semitones
        final int silence = loudestOf(second(synthesizer), 0);
        synthesizer.processEvent(MidiEvent.ofChannel(0, MidiEventCommand.NOTE_ON, 0, 69, 127));
        final short[] note = second(synthesizer);
        synthesizer.processEvent(MidiEvent.ofChannel(0, MidiEventCommand.PITCH_BEND, 0, 127, 127));
        final short[] bent = second(synthesizer);
        synthesizer.processEvent(MidiEvent.ofChannel(0, MidiEventCommand.NOTE_OFF, 0, 69, 0));
        second(synthesizer);
        final short[] after = second(synthesizer);

        // Assert
        expectEq(0, silence);
        expectNear(440.0, crossingsOf(note, 0), 2.0);
        expectGt(loudestOf(note, 0), 1000);
        expectNear(493.9, crossingsOf(bent, 0), 2.0);
        expectEq(0, loudestOf(after, 0));
    }

    @Test
    void hasTheEightWavesOfTheOpl3()
    {
        for ( int waveform = 0; waveform < 8; waveform++ ) {
            // Arrange
            final FmSynthesizer synthesizer = synthesizerOf(waveform);

            // Action
            synthesizer.processEvent(MidiEvent.ofChannel(0, MidiEventCommand.NOTE_ON, 0, 69, 127));
            final short[] note = second(synthesizer);

            // Assert: the waves 1, 2, 3 and 5 are never under zero
            final boolean signed = waveform == 0 || waveform == 4 || waveform > 5;
            expectEq(waveform, OplRegisters.waveformOf(OplRegisters.operatorOf(0, 0, 0, 0, waveform)));
            expectGt(loudestOf(note, 0), 1000);
            expectNear(signed ? 440.0 : 0.0, crossingsOf(note, 0), 2.0);
        }
    }

    @Test
    void obeysTheControllersOfTheChannel()
    {
        // Arrange
        final FmSynthesizer synthesizer = synthesizerOf(0);
        synthesizer.processEvent(MidiEvent.ofChannel(0, MidiEventCommand.NOTE_ON, 2, 60, 127));
        final int whole = loudestOf(second(synthesizer), 0);

        // Action
        synthesizer.processEvent(MidiEvent.ofController(0, 2, MidiEventController.PAN, 0));
        second(synthesizer);
        final short[] left = second(synthesizer);
        synthesizer.processEvent(MidiEvent.ofController(0, 2, MidiEventController.VOLUME, 50));
        second(synthesizer);
        final int softer = loudestOf(second(synthesizer), 0);
        synthesizer.setChannelAudible(2, false);
        second(synthesizer);
        final int muted = loudestOf(second(synthesizer), 0);

        // Assert
        expectGt(loudestOf(left, 0), whole);
        expectEq(0, loudestOf(left, 1));
        expectTrue(softer > 0 && softer < loudestOf(left, 0) / 2);
        expectEq(0, muted);
    }

    @Test
    void theRegistersOfAnOperatorComeBack()
    {
        // Arrange and action: the factors 11, 13 and 14 of the chip are the ones of 10, 12 and 15
        final FmOperator operator = OplRegisters.operatorOf(0xB7, 0x9C, 0xD4, 0xF6, 2);
        final FmOperator repeated = OplRegisters.operatorOf(0x0B, 0, 0, 0, 0);

        // Assert
        expectTrue(operator.hasTremolo());
        expectTrue(operator.getWaveform() == FmWaveform.ABSOLUTE_SINE);
        expectNear(21.0, operator.getLevel(), 1.0e-9);
        expectEq(0xB7, OplRegisters.flagsOf(operator));
        expectEq(0x9C, OplRegisters.levelsOf(operator));
        expectEq(0xD4, OplRegisters.attackAndDecayOf(operator));
        expectEq(0xF6, OplRegisters.sustainAndReleaseOf(operator));
        expectEq(2, OplRegisters.waveformOf(operator));
        expectEq(0x0A, OplRegisters.flagsOf(repeated));
    }

    @Test
    void stopsOnlyTheNotesOfTheChannel()
    {
        final MidiEventController[] stops = { MidiEventController.ALL_NOTES_OFF, MidiEventController.ALL_SOUNDS_OFF };
        for ( MidiEventController stop : stops ) {
            // Arrange: a key in the channel 0, and another one in the channel 1, at the right only
            final FmSynthesizer synthesizer = synthesizerOf(0);
            synthesizer.processEvent(MidiEvent.ofController(0, 0, MidiEventController.PAN, 0));
            synthesizer.processEvent(MidiEvent.ofController(0, 1, MidiEventController.PAN, 127));
            synthesizer.processEvent(MidiEvent.ofChannel(0, MidiEventCommand.NOTE_ON, 0, 69, 127));
            synthesizer.processEvent(MidiEvent.ofChannel(0, MidiEventCommand.NOTE_ON, 1, 69, 127));
            final short[] before = second(synthesizer);

            // Action
            synthesizer.processEvent(MidiEvent.ofController(0, 0, stop, 0));
            second(synthesizer);
            final short[] after = second(synthesizer);

            // Assert
            expectGt(loudestOf(before, 0), 1000);
            expectEq(0, loudestOf(after, 0));
            expectGt(loudestOf(after, 1), 1000);
        }
    }

    @Test
    void theExpressionLowersTheVolume()
    {
        // Arrange
        final FmSynthesizer synthesizer = synthesizerOf(0);
        synthesizer.processEvent(MidiEvent.ofChannel(0, MidiEventCommand.NOTE_ON, 0, 69, 127));
        final int whole = loudestOf(second(synthesizer), 0);

        // Action
        synthesizer.processEvent(MidiEvent.ofController(0, 0, MidiEventController.EXPRESSION, 64));
        second(synthesizer);
        final int softer = loudestOf(second(synthesizer), 0);
        synthesizer.processEvent(MidiEvent.ofController(0, 0, MidiEventController.EXPRESSION, 0));
        second(synthesizer);
        final int silent = loudestOf(second(synthesizer), 0);

        // Assert: 40 decibels for each factor of 10 are the square of the part, so a half is a quarter
        expectNear(0.25, (double)softer / whole, 0.02);
        expectEq(0, silent);
    }
}
