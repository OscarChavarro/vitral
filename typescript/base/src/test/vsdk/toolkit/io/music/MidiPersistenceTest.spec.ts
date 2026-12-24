// Translation of cpp/base/src/test/vsdk/toolkit/io/music/MidiPersistenceTest.cpp
import { describe, it } from "vitest";
import { expectEq, expectNe, expectThrow, expectTrue } from "../../GTestAssertions.js";
import { ByteArrayOutputStream } from "java/io/ByteArrayOutputStream.js";
import { IOException } from "java/io/IOException.js";
import { ArrayList } from "java/util/ArrayList.js";
import { FilePersistenceElement } from "vsdk/toolkit/io/FilePersistenceElement.js";
import { MidiPersistence } from "vsdk/toolkit/io/music/MidiPersistence.js";
import { MidiEvent } from "vsdk/toolkit/media/music/MidiEvent.js";
import { MidiEventCommand } from "vsdk/toolkit/media/music/MidiEventCommand.js";
import { MidiEventMetaType } from "vsdk/toolkit/media/music/MidiEventMetaType.js";
import { MidiTrack } from "vsdk/toolkit/media/music/MidiTrack.js";
import { MidiSequence } from "vsdk/toolkit/media/music/MidiSequence.js";

/**
The tests of MidiPersistence, with their helpers. The C++ character literals
are their codes.
*/
describe("MidiPersistenceTest", () => {
    const c = (character: string): number => character.charCodeAt(0);

    const bytesOf = (data: ArrayLike<number>, length: number): ArrayList<number> => {
        const bytes = new ArrayList<number>();
        for (let i = 0; i < length; i++) {
            bytes.add(data[i]!);
        }
        return bytes;
    };

    const read = (bytes: ArrayList<number>): MidiSequence | null => {
        const input = FilePersistenceElement.ofBytes(Uint8Array.from(bytes));
        const sequence = MidiPersistence.importMidi(input, bytes.size());
        return sequence;
    };

    it("WritesAndReadsTheTracks", () => {
        // Arrange
        const tracks = new ArrayList<MidiTrack>();
        const first = new MidiTrack();
        first.addEvent(MidiEvent.ofChannel(0, MidiEventCommand.NOTE_ON, 2, 0x3c, 0x64));
        first.addEvent(MidiEvent.ofMeta(300, MidiEventMetaType.END_OF_TRACK, []));
        const second = new MidiTrack();
        second.addEvent(MidiEvent.ofMeta(0, MidiEventMetaType.END_OF_TRACK, []));
        tracks.add(first);
        tracks.add(second);
        const sequence = new MidiSequence(MidiSequence.SIMULTANEOUS_TRACKS, 96, tracks);
        const bytes = new ByteArrayOutputStream();
        const out = new FilePersistenceElement(bytes);

        // Action
        MidiPersistence.exportMidi(sequence, out);
        const written = bytesOf(bytes.toByteArray(), bytes.size());
        const read_ = read(written);

        // Assert: the header and two chunks, and the same sequence back
        expectEq(14 + 8 + 9 + 8 + 4, written.size());
        expectEq(c("M"), written.get(0));
        expectEq(c("d"), written.get(3));
        expectEq(1, written.get(9));
        expectEq(2, written.get(11));
        expectEq(96, written.get(13));
        expectNe(null, read_);
        expectEq(MidiSequence.SIMULTANEOUS_TRACKS, read_!.getFormat());
        expectEq(96, read_!.getDivision());
        expectEq(2, read_!.getTrackCount());
        expectEq(2, read_!.getTrack(0).getEventCount());
        expectEq(2, read_!.getTrack(0).getEvent(0).getChannel());
        expectEq(0x64, read_!.getTrack(0).getEvent(0).getData(1));
        expectEq(300, read_!.getTrack(0).getLastTick());
        expectEq(1, read_!.getTrack(1).getEventCount());
    });

    it("SkipsALongerHeaderAndTheChunksOfOtherTypes", () => {
        // Arrange: a header of 8 bytes, a chunk of another type, and a track
        const data = [
            c("M"),
            c("T"),
            c("h"),
            c("d"),
            0,
            0,
            0,
            8,
            0,
            0,
            0,
            1,
            0,
            70,
            0xaa,
            0xbb,
            c("X"),
            c("Y"),
            c("Z"),
            c("W"),
            0,
            0,
            0,
            2,
            1,
            2,
            c("M"),
            c("T"),
            c("r"),
            c("k"),
            0,
            0,
            0,
            4,
            0x00,
            0xff,
            0x2f,
            0x00,
        ];

        // Action
        const sequence = read(bytesOf(data, data.length));

        // Assert
        expectNe(null, sequence);
        expectEq(MidiSequence.ONE_TRACK, sequence!.getFormat());
        expectEq(70, sequence!.getDivision());
        expectEq(1, sequence!.getTrackCount());
        expectEq(MidiEventCommand.META, sequence!.getTrack(0).getEvent(0).getCommand());
    });

    it("ReadsTheRunningStatusTheMetaEventsAndTheExclusiveOnes", () => {
        // Arrange: a name, a tempo, an exclusive message, two notes with one status, a program and the end
        const data = [
            ...[..."MThd"].map(c),
            0,
            0,
            0,
            6,
            0,
            0,
            0,
            1,
            0,
            96,
            ...[..."MTrk"].map(c),
            0,
            0,
            0,
            34,
            0,
            0xff,
            0x03,
            2,
            c("H"),
            c("i"),
            0,
            0xff,
            0x51,
            3,
            0x07,
            0xa1,
            0x20,
            0,
            0xf0,
            2,
            0x43,
            0xf7,
            0,
            0x91,
            60,
            100,
            0x60,
            60,
            0,
            0,
            0xc1,
            30,
            0,
            0xff,
            0x2f,
            0,
            9,
            9,
        ];

        // Action
        const track = read(bytesOf(data, data.length))!.getTrack(0);

        // Assert
        expectEq(7, track.getEventCount());
        expectEq("Hi", track.getName());
        expectEq(500000, track.getEvent(1).getTempo());
        expectEq(MidiEventCommand.SYSTEM_EXCLUSIVE, track.getEvent(2).getCommand());
        expectEq(2, track.getEvent(2).getDataCount());
        expectTrue(track.getEvent(3).isKeyPress());
        expectTrue(track.getEvent(4).isKeyRelease());
        expectEq(96, track.getEvent(4).getTick());
        expectEq(1, track.getEvent(5).getDataCount());
        expectEq("channel 2: program 30 Distortion Guitar", track.getEvent(5).describe());
    });

    it("RejectsWhatIsNotAMidiFileAndATrackCutInsideAnEvent", () => {
        // Arrange
        const mus = [c("M"), c("U"), c("S"), 0x1a, 0, 0, 16, 0, 1, 0, 0, 0, 0, 0, 0x60, 0];
        const cut = [
            c("M"),
            c("T"),
            c("h"),
            c("d"),
            0,
            0,
            0,
            6,
            0,
            0,
            0,
            1,
            0,
            70,
            c("M"),
            c("T"),
            c("r"),
            c("k"),
            0,
            0,
            0,
            9,
            0,
            0x91,
            60,
        ];

        // Action and assert
        expectThrow(IOException, () => read(bytesOf(mus, mus.length)));
        expectThrow(IOException, () => read(bytesOf(cut, cut.length)));
    });

    it("TakesATrackWhoseLengthGoesPastTheEndOfTheFile", () => {
        // Arrange: a length of 9 for the 4 bytes of the end event
        const data = [
            c("M"),
            c("T"),
            c("h"),
            c("d"),
            0,
            0,
            0,
            6,
            0,
            0,
            0,
            1,
            0,
            70,
            c("M"),
            c("T"),
            c("r"),
            c("k"),
            0,
            0,
            0,
            9,
            0,
            0xff,
            0x2f,
            0,
        ];

        // Action
        const sequence = read(bytesOf(data, data.length));

        // Assert
        expectNe(null, sequence);
        expectEq(1, sequence!.getTrackCount());
        expectEq(1, sequence!.getTrack(0).getEventCount());
        expectEq(MidiEventCommand.META, sequence!.getTrack(0).getEvent(0).getCommand());
    });

    it("TakesATrackWhoseLengthEndsInsideAnEvent", () => {
        // Arrange: a length of 2 for a note and the end event, and then a second track
        const data = [
            c("M"),
            c("T"),
            c("h"),
            c("d"),
            0,
            0,
            0,
            6,
            0,
            1,
            0,
            2,
            0,
            70,
            c("M"),
            c("T"),
            c("r"),
            c("k"),
            0,
            0,
            0,
            2,
            0,
            0x91,
            60,
            100,
            16,
            0xff,
            0x2f,
            0,
            c("M"),
            c("T"),
            c("r"),
            c("k"),
            0,
            0,
            0,
            4,
            0,
            0xff,
            0x2f,
            0,
        ];

        // Action
        const sequence = read(bytesOf(data, data.length));

        // Assert: the events say where the first track ends
        expectNe(null, sequence);
        expectEq(2, sequence!.getTrackCount());
        expectEq(2, sequence!.getTrack(0).getEventCount());
        expectTrue(sequence!.getTrack(0).getEvent(0).isKeyPress());
        expectEq(16, sequence!.getTrack(0).getLastTick());
        expectEq(1, sequence!.getTrack(1).getEventCount());
    });
});
