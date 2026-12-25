package vsdk.toolkit.media.music;

import java.util.ArrayList;

import org.junit.jupiter.api.Test;

import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectNear;
import static vsdk.toolkit.GTestAssertions.expectTrue;

/**
The tests of MidiSequence, MidiTempoMap, MidiNote and GeneralMidi.
*/
class MidiSequenceTest
{
    static MidiTrack trackOf(MidiEvent... events)
    {
        MidiTrack track = new MidiTrack();
        for ( int i = 0; i < events.length; i++ ) {
            track.addEvent(events[i]);
        }
        return track;
    }

    static MidiSequence sequenceOf(int division, MidiTrack... inTracks)
    {
        ArrayList<MidiTrack> tracks = new ArrayList<MidiTrack>();
        for ( int i = 0; i < inTracks.length; i++ ) {
            tracks.add(inTracks[i]);
        }
        return new MidiSequence(MidiSequence.SIMULTANEOUS_TRACKS, division, tracks);
    }

    private static MidiEvent note(int tick, int channel, int key, int velocity)
    {
        return MidiEvent.ofChannel(tick, MidiEventCommand.NOTE_ON, channel, key, velocity);
    }

    @Test
    void putsTheEventsOfTheTracksInOrder()
    {
        // Arrange
        final MidiSequence sequence = sequenceOf(96, trackOf(note(0, 0, 60, 1), note(20, 0, 60, 2)),
            trackOf(note(10, 1, 60, 3), note(20, 1, 60, 4), note(30, 1, 60, 5)));

        // Action
        final ArrayList<MidiEvent> events = sequence.getEventsInOrder();

        // Assert: at the same tick, the first track goes before
        expectEq(5, events.size());
        final int[] velocities = { 1, 3, 2, 4, 5 };
        for ( int i = 0; i < velocities.length; i++ ) {
            expectEq(velocities[i], events.get(i).getData(1));
        }
        expectEq(30, sequence.getLastTick());
    }

    @Test
    void givesTheSecondsOfTheTicksWithTheChangesOfTempo()
    {
        // Arrange: a quarter note of half a second, and of a quarter of a second from the tick 200
        final int[] fast = { 0x03, 0xD0, 0x90 };
        final MidiTempoMap map = new MidiTempoMap(sequenceOf(100,
            trackOf(MidiEvent.ofMeta(200, MidiEventMetaType.TEMPO, fast))));

        // Action and assert
        expectNear(0.5, map.getSeconds(100), 1e-9);
        expectNear(1.0, map.getSeconds(200), 1e-9);
        expectNear(1.25, map.getSeconds(300), 1e-9);
        expectNear(100.0, map.getTick(0.5), 1e-9);
        expectNear(300.0, map.getTick(1.25), 1e-9);
    }

    @Test
    void givesTheSecondsOfASmpteDivision()
    {
        // Arrange: 25 frames in a second, 40 ticks in a frame
        final MidiTempoMap map = new MidiTempoMap(sequenceOf(((256 - 25) << 8) | 40, trackOf()));

        // Action and assert
        expectNear(1.0, map.getSeconds(1000), 1e-9);
    }

    @Test
    void makesTheNotesOfTheEvents()
    {
        // Arrange: a key released, one pressed again before, one silenced, and one that nothing releases
        final MidiTrack track = trackOf(note(0, 0, 60, 100), note(5, 0, 62, 90), note(10, 0, 60, 0),
            note(15, 0, 62, 80), MidiEvent.ofController(20, 0, MidiEventController.ALL_NOTES_OFF, 0),
            note(22, 9, 38, 70), MidiEvent.ofMeta(40, MidiEventMetaType.END_OF_TRACK, new int[0]));

        // Action
        final ArrayList<MidiNote> notes = MidiNote.notesOf(track);

        // Assert: channel, key, velocity, start, end and event of each one
        final int[][] expected = { { 0, 60, 100, 0, 10, 0 }, { 0, 62, 90, 5, 15, 1 }, { 0, 62, 80, 15, 20, 3 },
                                   { 9, 38, 70, 22, 40, 5 } };
        expectEq(expected.length, notes.size());
        for ( int i = 0; i < expected.length; i++ ) {
            final MidiNote made = notes.get(i);
            expectEq(expected[i][0], made.getChannel());
            expectEq(expected[i][1], made.getKey());
            expectEq(expected[i][2], made.getVelocity());
            expectEq(expected[i][3], made.getStartTick());
            expectEq(expected[i][4], made.getEndTick());
            expectEq(expected[i][5], made.getEventIndex());
        }
    }

    @Test
    void namesWhatGeneralMidiDefines()
    {
        // Action and assert
        expectEq("Acoustic Grand Piano", GeneralMidi.getProgramName(0));
        expectEq("Gunshot", GeneralMidi.getProgramName(127));
        expectEq("C4", GeneralMidi.getNoteName(60));
        expectEq("C-1", GeneralMidi.getNoteName(0));
        expectEq("Acoustic Bass Drum", GeneralMidi.getKeyName(9, 35));
        expectEq("Open Triangle", GeneralMidi.getKeyName(9, 81));
        expectEq("B1", GeneralMidi.getKeyName(0, 35));
        expectTrue(GeneralMidi.isBlackKey(61));
        expectEq("channel 10: note on Closed Hi-Hat, velocity 90", note(0, 9, 42, 90).describe());
        expectEq("channel 1: pitch bend -64",
            MidiEvent.ofChannel(0, MidiEventCommand.PITCH_BEND, 0, 0x40, 0x3F).describe());
    }

    @Test
    void tellsWhatEachEventIs()
    {
        // Arrange: 500000 microseconds are 0x07A120
        final int[] name = { 'B', 'a', 's' };
        final int[] tempo = { 0x07, 0xA1, 0x20 };

        // Action and assert
        expectEq("track name Bas", MidiEvent.ofMeta(0, MidiEventMetaType.TRACK_NAME, name).describe());
        expectEq("tempo 500000 microseconds per quarter note",
            MidiEvent.ofMeta(0, MidiEventMetaType.TEMPO, tempo).describe());
        expectEq("end of track",
            MidiEvent.ofMeta(0, MidiEventMetaType.END_OF_TRACK, new int[0]).describe());
        expectEq("meta event 1, 3 bytes", MidiEvent.ofMetaNumber(0, 1, name).describe());
        expectEq("system exclusive, 3 bytes",
            MidiEvent.ofSystemExclusive(0, MidiEventCommand.SYSTEM_EXCLUSIVE, name).describe());
        expectEq("channel 1: note on E3, velocity 100", note(0, 0, 52, 100).describe());
        expectEq("channel 3: key pressure E3, 90",
            MidiEvent.ofChannel(0, MidiEventCommand.KEY_PRESSURE, 2, 52, 90).describe());
        expectEq("channel 16: channel pressure 80",
            MidiEvent.ofChannel(0, MidiEventCommand.CHANNEL_PRESSURE, 15, 80, 0).describe());
    }
}
