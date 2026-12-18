// Translation of java/base/src/test/vsdk/toolkit/media/music/MidiSequenceTest.java
import { describe, it } from "vitest";
import { expectEq, expectNear, expectTrue } from "../../GTestAssertions.js";
import { ArrayList } from "java/util/ArrayList.js";
import { GeneralMidi } from "vsdk/toolkit/media/music/GeneralMidi.js";
import { MidiEvent } from "vsdk/toolkit/media/music/MidiEvent.js";
import { MidiEventCommand } from "vsdk/toolkit/media/music/MidiEventCommand.js";
import { MidiEventController } from "vsdk/toolkit/media/music/MidiEventController.js";
import { MidiEventMetaType } from "vsdk/toolkit/media/music/MidiEventMetaType.js";
import { MidiNote } from "vsdk/toolkit/media/music/MidiNote.js";
import { MidiSequence } from "vsdk/toolkit/media/music/MidiSequence.js";
import { MidiTempoMap } from "vsdk/toolkit/media/music/MidiTempoMap.js";
import { MidiTrack } from "vsdk/toolkit/media/music/MidiTrack.js";

/**
The tests of MidiSequence, MidiTempoMap, MidiNote and GeneralMidi.
*/
describe("MidiSequenceTest", () => {
    const trackOf = (...events: MidiEvent[]): MidiTrack => {
        const track = new MidiTrack();
        for (let i = 0; i < events.length; i++) {
            track.addEvent(events[i]!);
        }
        return track;
    };

    const sequenceOf = (division: number, ...inTracks: MidiTrack[]): MidiSequence => {
        const tracks = new ArrayList<MidiTrack>();
        for (let i = 0; i < inTracks.length; i++) {
            tracks.add(inTracks[i]!);
        }
        return new MidiSequence(MidiSequence.SIMULTANEOUS_TRACKS, division, tracks);
    };

    const note = (tick: number, channel: number, key: number, velocity: number): MidiEvent => {
        return MidiEvent.ofChannel(tick, MidiEventCommand.NOTE_ON, channel, key, velocity);
    };

    it("PutsTheEventsOfTheTracksInOrder", () => {
        // Arrange
        const sequence = sequenceOf(
            96,
            trackOf(note(0, 0, 60, 1), note(20, 0, 60, 2)),
            trackOf(note(10, 1, 60, 3), note(20, 1, 60, 4), note(30, 1, 60, 5)),
        );

        // Action
        const events = sequence.getEventsInOrder();

        // Assert: at the same tick, the first track goes before
        expectEq(5, events.size());
        const velocities: number[] = [1, 3, 2, 4, 5];
        for (let i = 0; i < velocities.length; i++) {
            expectEq(velocities[i]!, events.get(i).getData(1));
        }
        expectEq(30, sequence.getLastTick());
    });

    it("GivesTheSecondsOfTheTicksWithTheChangesOfTempo", () => {
        // Arrange: a quarter note of half a second, and of a quarter of a second from the tick 200
        const fast: number[] = [0x03, 0xd0, 0x90];
        const map = new MidiTempoMap(sequenceOf(100, trackOf(MidiEvent.ofMeta(200, MidiEventMetaType.TEMPO, fast))));

        // Action and assert
        expectNear(0.5, map.getSeconds(100), 1e-9);
        expectNear(1.0, map.getSeconds(200), 1e-9);
        expectNear(1.25, map.getSeconds(300), 1e-9);
        expectNear(100.0, map.getTick(0.5), 1e-9);
        expectNear(300.0, map.getTick(1.25), 1e-9);
    });

    it("GivesTheSecondsOfASmpteDivision", () => {
        // Arrange: 25 frames in a second, 40 ticks in a frame
        const map = new MidiTempoMap(sequenceOf(((256 - 25) << 8) | 40, trackOf()));

        // Action and assert
        expectNear(1.0, map.getSeconds(1000), 1e-9);
    });

    it("MakesTheNotesOfTheEvents", () => {
        // Arrange: a key released, one pressed again before, one silenced, and one that nothing releases
        const track = trackOf(
            note(0, 0, 60, 100),
            note(5, 0, 62, 90),
            note(10, 0, 60, 0),
            note(15, 0, 62, 80),
            MidiEvent.ofController(20, 0, MidiEventController.ALL_NOTES_OFF, 0),
            note(22, 9, 38, 70),
            MidiEvent.ofMeta(40, MidiEventMetaType.END_OF_TRACK, new Array<number>(0).fill(0)),
        );

        // Action
        const notes = MidiNote.notesOf(track);

        // Assert: channel, key, velocity, start, end and event of each one
        const expected: number[][] = [
            [0, 60, 100, 0, 10, 0],
            [0, 62, 90, 5, 15, 1],
            [0, 62, 80, 15, 20, 3],
            [9, 38, 70, 22, 40, 5],
        ];
        expectEq(expected.length, notes.size());
        for (let i = 0; i < expected.length; i++) {
            const made = notes.get(i);
            expectEq(expected[i]![0]!, made.getChannel());
            expectEq(expected[i]![1]!, made.getKey());
            expectEq(expected[i]![2]!, made.getVelocity());
            expectEq(expected[i]![3]!, made.getStartTick());
            expectEq(expected[i]![4]!, made.getEndTick());
            expectEq(expected[i]![5]!, made.getEventIndex());
        }
    });

    it("NamesWhatGeneralMidiDefines", () => {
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
        expectEq(
            "channel 1: pitch bend -64",
            MidiEvent.ofChannel(0, MidiEventCommand.PITCH_BEND, 0, 0x40, 0x3f).describe(),
        );
    });
});
