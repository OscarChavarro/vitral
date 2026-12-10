// Translation of cpp/base/src/test/vsdk/toolkit/io/music/MidiPersistenceTest.cpp
import { describe, it } from "vitest";
import { expectEq, expectNe, expectThrow } from "../../GTestAssertions.js";
import { ByteArrayOutputStream } from "java/io/ByteArrayOutputStream.js";
import { IOException } from "java/io/IOException.js";
import { ArrayList } from "java/util/ArrayList.js";
import { FilePersistenceElement } from "vsdk/toolkit/io/FilePersistenceElement.js";
import { MidiPersistence } from "vsdk/toolkit/io/music/MidiPersistence.js";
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
        const tracks = new ArrayList<ArrayList<number>>();
        const first = [0x00, 0x90, 0x3c, 0x64, 0x00, 0xff, 0x2f, 0x00];
        const second = [0x00, 0xff, 0x2f, 0x00];
        tracks.add(bytesOf(first, first.length));
        tracks.add(bytesOf(second, second.length));
        const sequence = new MidiSequence(MidiSequence.SIMULTANEOUS_TRACKS, 96, tracks);
        const bytes = new ByteArrayOutputStream();
        const out = new FilePersistenceElement(bytes);

        // Action
        MidiPersistence.exportMidi(sequence, out);
        const written = bytesOf(bytes.toByteArray(), bytes.size());
        const read_ = read(written);

        // Assert: the header and two chunks, and the same sequence back
        expectEq(14 + 8 + 8 + 8 + 4, written.size());
        expectEq(c("M"), written.get(0));
        expectEq(c("d"), written.get(3));
        expectEq(1, written.get(9));
        expectEq(2, written.get(11));
        expectEq(96, written.get(13));
        expectNe(null, read_);
        expectEq(MidiSequence.SIMULTANEOUS_TRACKS, read_!.getFormat());
        expectEq(96, read_!.getDivision());
        expectEq(2, read_!.getTrackCount());
        expectEq(8, read_!.getTrack(0).size());
        expectEq(0x64, read_!.getTrack(0).get(3));
        expectEq(4, read_!.getTrack(1).size());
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
        expectEq(0xff, sequence!.getTrack(0).get(1));
    });

    it("RejectsWhatIsNotAMidiFileAndATrackPastTheEnd", () => {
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
            0x00,
            0xff,
            0x2f,
            0x00,
        ];

        // Action and assert
        expectThrow(IOException, () => read(bytesOf(mus, mus.length)));
        expectThrow(IOException, () => read(bytesOf(cut, cut.length)));
    });
});
