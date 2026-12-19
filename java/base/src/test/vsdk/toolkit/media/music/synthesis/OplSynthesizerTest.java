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

class OplSynthesizerTest
{
    private static final int RATE = 44100;
    /// What the channels without a note give, as the ones of the chip
    private static final double NOISE = 20.0;

    /**
    Instruments of a sine that starts and ends at once: their modulators are silent
    */
    private static OplSynthesizer synthesizerOf(boolean doubleVoice, boolean opl3)
    {
        final FmVoice voice = OplRegisters.voiceOf(OplRegisters.operatorOf(0x21, 0x3F, 0xF0, 0x0F, 0),
            OplRegisters.operatorOf(0x21, 0x00, 0xF0, 0x0F, 0), 0, 0);
        ArrayList<FmInstrument> programs = new ArrayList<FmInstrument>();
        for ( int i = 0; i < GeneralMidi.PROGRAMS; i++ ) {
            programs.add(new FmInstrument("wave", FmInstrument.NO_FIXED_KEY, voice, voice, doubleVoice, 0.0));
        }
        final OplSynthesizer synthesizer =
            new OplSynthesizer(new FmInstrumentBank(programs, new ArrayList<FmInstrument>(), 35), opl3);
        synthesizer.reset(RATE);
        return synthesizer;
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

    private static short[] second(OplSynthesizer synthesizer)
    {
        final short[] samples = new short[2 * RATE];
        synthesizer.render(samples, 0, RATE);
        return samples;
    }

    @Test
    void playsAKeyAtItsFrequency()
    {
        // Arrange
        final OplSynthesizer synthesizer = synthesizerOf(false, true);

        // Action: the A of 440 Hz, and bent two semitones
        final int silence = loudestOf(second(synthesizer), 0);
        synthesizer.processEvent(MidiEvent.ofChannel(0, MidiEventCommand.NOTE_ON, 0, 69, 127));
        final short[] note = second(synthesizer);
        synthesizer.processEvent(MidiEvent.ofChannel(0, MidiEventCommand.PITCH_BEND, 0, 127, 127));
        final short[] bent = second(synthesizer);
        synthesizer.processEvent(MidiEvent.ofChannel(0, MidiEventCommand.NOTE_OFF, 0, 69, 0));
        second(synthesizer);
        final int after = loudestOf(second(synthesizer), 0);

        // Assert
        expectNear(0.0, silence, NOISE);
        expectNear(440.0, crossingsOf(note, 0), 2.0);
        expectGt(loudestOf(note, 0), 1000);
        expectNear(493.9, crossingsOf(bent, 0), 2.0);
        expectNear(0.0, after, NOISE);
    }

    @Test
    void obeysTheControllersOfTheChannel()
    {
        // Arrange
        final OplSynthesizer synthesizer = synthesizerOf(false, true);
        synthesizer.processEvent(MidiEvent.ofChannel(0, MidiEventCommand.NOTE_ON, 2, 60, 127));

        // Action
        final short[] both = second(synthesizer);
        synthesizer.processEvent(MidiEvent.ofController(0, 2, MidiEventController.PAN, 0));
        second(synthesizer);
        final short[] left = second(synthesizer);
        synthesizer.processEvent(MidiEvent.ofController(0, 2, MidiEventController.VOLUME, 50));
        second(synthesizer);
        final int softer = loudestOf(second(synthesizer), 0);
        synthesizer.processEvent(MidiEvent.ofController(0, 2, MidiEventController.VOLUME, 0));
        second(synthesizer);
        final int silent = loudestOf(second(synthesizer), 0);
        synthesizer.processEvent(MidiEvent.ofController(0, 2, MidiEventController.VOLUME, 127));
        synthesizer.setChannelAudible(2, false);
        second(synthesizer);
        final int muted = loudestOf(second(synthesizer), 0);
        synthesizer.setChannelAudible(2, true);

        // Assert: the note goes on while its channel is not heard
        expectNear(loudestOf(both, 0), loudestOf(both, 1), NOISE);
        expectNear(0.0, loudestOf(left, 1), NOISE);
        expectTrue(softer > NOISE && softer < loudestOf(left, 0) / 2);
        expectNear(0.0, silent, NOISE);
        expectNear(0.0, muted, NOISE);
        expectGt(loudestOf(second(synthesizer), 0), 1000);
    }

    @Test
    void theNotesThatDoNotFitTakeTheSecondVoicesFirst()
    {
        // Arrange: nine notes of two voices take the 18 channels
        final OplSynthesizer synthesizer = synthesizerOf(true, true);
        synthesizer.processEvent(MidiEvent.ofChannel(0, MidiEventCommand.NOTE_ON, 0, 69, 127));
        synthesizer.processEvent(MidiEvent.ofController(0, 1, MidiEventController.PAN, 127));
        for ( int i = 0; i < 12; i++ ) {
            synthesizer.processEvent(MidiEvent.ofChannel(0, MidiEventCommand.NOTE_ON, 1, 40 + i, 127));
        }

        // Action: the channel 0 is the only one heard at the left
        final short[] samples = second(synthesizer);

        // Assert: its first note is heard yet
        expectNear(440.0, crossingsOf(samples, 0), 2.0);
        expectGt(loudestOf(samples, 0), 1000);
    }

    @Test
    void theOpl2HasNineChannelsAndOneSide()
    {
        // Arrange
        final OplSynthesizer synthesizer = synthesizerOf(false, false);
        synthesizer.processEvent(MidiEvent.ofController(0, 0, MidiEventController.PAN, 0));
        synthesizer.processEvent(MidiEvent.ofChannel(0, MidiEventCommand.NOTE_ON, 0, 69, 127));

        // Action: a note at the left, then muted, and then nine notes more
        final short[] note = second(synthesizer);
        synthesizer.setChannelAudible(0, false);
        second(synthesizer);
        final int muted = loudestOf(second(synthesizer), 0);
        for ( int i = 0; i < 9; i++ ) {
            synthesizer.processEvent(MidiEvent.ofChannel(0, MidiEventCommand.NOTE_ON, 1, 40 + i, 127));
        }
        for ( int i = 0; i < 9; i++ ) {
            synthesizer.processEvent(MidiEvent.ofChannel(0, MidiEventCommand.NOTE_OFF, 1, 40 + i, 0));
        }
        synthesizer.setChannelAudible(0, true);
        second(synthesizer);

        // Assert: the sides are equal, what is muted has the last level, and the last note took its channel
        expectNear(440.0, crossingsOf(note, 1), 2.0);
        expectEq(loudestOf(note, 0), loudestOf(note, 1));
        expectGt(loudestOf(note, 0), 1000);
        expectTrue(muted < loudestOf(note, 0) / 100);
        expectNear(0.0, loudestOf(second(synthesizer), 0), NOISE);
    }
}
