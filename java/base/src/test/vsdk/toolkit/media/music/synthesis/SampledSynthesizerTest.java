package vsdk.toolkit.media.music.synthesis;

import java.util.ArrayList;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.media.music.GeneralMidi;
import vsdk.toolkit.media.music.MidiEvent;
import vsdk.toolkit.media.music.MidiEventCommand;
import vsdk.toolkit.media.music.MidiEventController;
import vsdk.toolkit.media.music.MidiSequence;
import vsdk.toolkit.media.music.MidiTrack;

import static vsdk.toolkit.GTestAssertions.expectDoubleEq;
import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectGt;
import static vsdk.toolkit.GTestAssertions.expectNear;

/**
The tests of SampledSynthesizer and its instruments, with their helpers.
*/
class SampledSynthesizerTest
{
    private static final int RATE = 44100;
    /// The frames of a wave of the sound of the tests
    private static final int WAVE = 100;

    /**
    Some waves of a sine, at the pitch of the A of 440 Hz
    */
    private static SampledRegion sine(int waves)
    {
        final short[] samples = new short[waves * WAVE];
        for ( int i = 0; i < samples.length; i++ ) {
            samples[i] = (short)(20000.0 * Math.sin(2.0 * Math.PI * i / WAVE));
        }
        return new SampledRegion(samples, 440 * WAVE, 69.0);
    }

    private static SampledInstrumentMap mapOfAll()
    {
        final SampledInstrumentMap map = new SampledInstrumentMap();
        for ( int i = 0; i < GeneralMidi.PROGRAMS; i++ ) {
            map.setProgramFile(i, i == 5 ? "other" : "sine");
        }
        map.setPercussionFile(40, "drum");
        return map;
    }

    private static void addTo(SampledInstrumentBank bank, String file, SampledRegion region)
    {
        final ArrayList<SampledRegion> regions = new ArrayList<SampledRegion>();
        regions.add(region);
        bank.addInstrument(file, new SampledInstrument(file, regions));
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

    private static short[] second(SampledSynthesizer synthesizer)
    {
        final short[] samples = new short[2 * RATE];
        synthesizer.render(samples, 0, RATE);
        return samples;
    }

    @Test
    void playsAKeyAtItsFrequency()
    {
        // Arrange
        final SampledInstrumentBank bank = new SampledInstrumentBank(mapOfAll());
        SampledRegion region = sine(4);
        region.setLoop(WAVE, 3 * WAVE, false);
        addTo(bank, "sine", region);
        final SampledSynthesizer synthesizer = new SampledSynthesizer(bank);

        // Action: an octave over the A of 440 Hz, and bent two semitones
        final int silence = loudestOf(second(synthesizer), 0);
        synthesizer.processEvent(MidiEvent.ofChannel(0, MidiEventCommand.NOTE_ON, 0, 81, 127));
        final short[] note = second(synthesizer);
        synthesizer.processEvent(MidiEvent.ofChannel(0, MidiEventCommand.PITCH_BEND, 0, 127, 127));
        final short[] bent = second(synthesizer);
        synthesizer.processEvent(MidiEvent.ofChannel(0, MidiEventCommand.NOTE_OFF, 0, 81, 0));
        second(synthesizer);
        final short[] after = second(synthesizer);

        // Assert
        expectEq(0, silence);
        expectNear(880.0, crossingsOf(note, 0), 2.0);
        expectNear(987.8, crossingsOf(bent, 0), 2.0);
        expectGt(loudestOf(note, 0), 1000);
        expectEq(0, loudestOf(after, 0));
    }

    @Test
    void playsTheLoopsOfBothWays()
    {
        // Arrange: the half of a wave between its highest and its lowest points, forward and backward, is the whole one
        final SampledInstrumentBank bank = new SampledInstrumentBank(mapOfAll());
        SampledRegion region = sine(2);
        region.setLoop(0.25 * WAVE, 0.75 * WAVE, true);
        addTo(bank, "sine", region);
        final SampledSynthesizer synthesizer = new SampledSynthesizer(bank);

        // Action
        synthesizer.processEvent(MidiEvent.ofChannel(0, MidiEventCommand.NOTE_ON, 0, 69, 127));
        final short[] note = second(synthesizer);

        // Assert
        expectNear(440.0, crossingsOf(note, 0), 2.0);
        expectDoubleEq(WAVE, region.getLoopLength());
        expectEq((int)region.getSamples()[74], region.getPlayedSample(75));
        expectEq((int)region.getSamples()[25], region.getPlayedSample(124));
        expectEq((int)region.getSamples()[25], region.getPlayedSample(125));
    }

    @Test
    void followsTheEnvelope()
    {
        // Arrange: 6 decibels less after the attack, held there, and a release of a tenth of a second
        final double[] levels = {0.0, 6.0206, 6.0206, 96.0, 96.0, 96.0};
        final double[] speeds = {60000.0, 60000.0, 60000.0, 900.0, 900.0, 900.0};
        final SampledInstrumentBank bank = new SampledInstrumentBank(mapOfAll());
        SampledRegion region = sine(4);
        region.setLoop(WAVE, 3 * WAVE, false);
        addTo(bank, "other", region);
        region = sine(4);
        region.setLoop(WAVE, 3 * WAVE, false);
        region.setEnvelope(new SampledEnvelope(levels, speeds, true));
        addTo(bank, "sine", region);
        final SampledSynthesizer synthesizer = new SampledSynthesizer(bank);

        // Action
        synthesizer.processEvent(MidiEvent.ofChannel(0, MidiEventCommand.PROGRAM_CHANGE, 0, 5, 0));
        synthesizer.processEvent(MidiEvent.ofChannel(0, MidiEventCommand.NOTE_ON, 0, 69, 127));
        final int flat = loudestOf(second(synthesizer), 0);
        synthesizer.reset(RATE);
        synthesizer.processEvent(MidiEvent.ofChannel(0, MidiEventCommand.NOTE_ON, 0, 69, 127));
        second(synthesizer);
        final int held = loudestOf(second(synthesizer), 0);
        synthesizer.processEvent(MidiEvent.ofChannel(0, MidiEventCommand.NOTE_OFF, 0, 69, 0));
        second(synthesizer);
        final int released = loudestOf(second(synthesizer), 0);

        // Assert
        expectNear(0.5, (double)held / flat, 0.02);
        expectEq(0, released);
    }

    @Test
    void playsThePercussionUntilItsEnd()
    {
        // Arrange: a sound of one second, whose key is released at once
        final SampledInstrumentBank bank = new SampledInstrumentBank(mapOfAll());
        addTo(bank, "drum", sine(440));
        final SampledSynthesizer synthesizer = new SampledSynthesizer(bank);

        // Action
        synthesizer.processEvent(MidiEvent.ofChannel(0, MidiEventCommand.NOTE_ON, 9, 41, 127));
        final int missing = loudestOf(second(synthesizer), 0);
        synthesizer.processEvent(MidiEvent.ofChannel(0, MidiEventCommand.NOTE_ON, 9, 40, 127));
        synthesizer.processEvent(MidiEvent.ofChannel(0, MidiEventCommand.NOTE_OFF, 9, 40, 0));
        second(synthesizer);
        final int later = loudestOf(second(synthesizer), 0);
        for ( int i = 0; i < 4; i++ ) {
            second(synthesizer);
        }
        final int ended = loudestOf(second(synthesizer), 0);

        // Assert: the key 40 is 29 semitones under the pitch of the sound, so that it lasts more than five seconds
        expectEq(0, missing);
        expectGt(later, 1000);
        expectEq(0, ended);
    }

    @Test
    void placesTheSoundBetweenBothSides()
    {
        // Arrange: a sound at the right, in a channel at the center and then at the left
        final SampledInstrumentBank bank = new SampledInstrumentBank(mapOfAll());
        SampledRegion region = sine(4);
        region.setLoop(WAVE, 3 * WAVE, false);
        region.setBalance(1.0);
        addTo(bank, "sine", region);
        final SampledSynthesizer synthesizer = new SampledSynthesizer(bank);

        // Action
        synthesizer.processEvent(MidiEvent.ofChannel(0, MidiEventCommand.NOTE_ON, 0, 69, 127));
        final short[] right = second(synthesizer);
        synthesizer.processEvent(MidiEvent.ofChannel(0, MidiEventCommand.CONTROL_CHANGE, 0,
            MidiEventController.PAN.getNumber(), 0));
        second(synthesizer);
        final short[] center = second(synthesizer);
        synthesizer.setChannelAudible(0, false);
        second(synthesizer);
        final short[] muted = second(synthesizer);

        // Assert
        expectEq(0, loudestOf(right, 0));
        expectGt(loudestOf(right, 1), 1000);
        expectNear(1.0, (double)loudestOf(center, 0) / loudestOf(center, 1), 0.05);
        expectEq(0, loudestOf(muted, 1));
    }

    @Test
    void choosesTheRegionOfAKey()
    {
        // Arrange
        final ArrayList<SampledRegion> regions = new ArrayList<SampledRegion>();
        SampledRegion low = sine(1);
        low.setPitches(0.0, 60.0);
        SampledRegion high = sine(2);
        high.setPitches(80.0, 90.0);
        regions.add(high);
        regions.add(low);
        final SampledInstrument instrument = new SampledInstrument("two", regions);

        // Action and assert: the key 70 is of none, and both have the same pitch
        expectEq(WAVE, instrument.getRegionOfKey(60).getSamples().length);
        expectEq(2 * WAVE, instrument.getRegionOfKey(80).getSamples().length);
        expectEq(2 * WAVE, instrument.getRegionOfKey(70).getSamples().length);
    }

    @Test
    void namesTheFilesOfAMusic()
    {
        // Arrange
        SampledInstrumentMap map = mapOfAll();
        final MidiTrack track = new MidiTrack();
        track.addEvent(MidiEvent.ofChannel(0, MidiEventCommand.PROGRAM_CHANGE, 1, 5, 0));
        track.addEvent(MidiEvent.ofChannel(0, MidiEventCommand.NOTE_ON, 1, 60, 100));
        track.addEvent(MidiEvent.ofChannel(1, MidiEventCommand.NOTE_ON, 1, 61, 100));
        track.addEvent(MidiEvent.ofChannel(2, MidiEventCommand.NOTE_ON, 9, 40, 100));
        track.addEvent(MidiEvent.ofChannel(2, MidiEventCommand.NOTE_ON, 9, 41, 100));
        final ArrayList<MidiTrack> tracks = new ArrayList<MidiTrack>();
        tracks.add(track);

        // Action
        final ArrayList<String> files = map.getFilesOf(new MidiSequence(0, 70, tracks));

        // Assert
        expectEq(2, files.size());
        expectEq("other", files.get(0));
        expectEq("drum", files.get(1));
        expectEq(3, map.getFiles().size());
    }
}
