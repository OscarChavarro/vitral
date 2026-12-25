// Translation of cpp/base/src/test/vsdk/toolkit/io/music/MusPersistenceTest.cpp
import { MidiEventCommand } from "@vitral/base/vsdk/toolkit/media/music/MidiEventCommand.js";
import { describe, it, type TestContext } from "vitest";
import { ByteArrayOutputStream } from "@vitral/base/java/io/ByteArrayOutputStream";
import { ArrayList } from "@vitral/base/java/util/ArrayList";
import { FilePersistenceElement } from "@vitral/base/vsdk/toolkit/io/FilePersistenceElement";
import { WadArchivePersistence } from "@vitral/base/vsdk/toolkit/io/geometry/doom/wad/WadArchivePersistence";
import { MidiPersistence } from "@vitral/base/vsdk/toolkit/io/music/MidiPersistence";
import { MonitoredPersistenceElement } from "@vitral/base/vsdk/toolkit/io/MonitoredPersistenceElement";
import { PersistenceOperation } from "@vitral/base/vsdk/toolkit/io/PersistenceOperation";
import { MusPersistence } from "@vitral/base/vsdk/toolkit/io/music/doom/MusPersistence";
import { MidiSequence } from "@vitral/base/vsdk/toolkit/media/music/MidiSequence";
import { expectEq, expectGt, expectNe } from "../../../../../../../../base/src/test/vsdk/toolkit/GTestAssertions.js";
import { DoomTestWads } from "../../geometry/doom/wad/DoomTestWads.js";

/**
The tests of MusPersistence, with their helpers. They live in `@vitral/fs`
because one of them reads the WAD files of the tests. The C++ character
literals are their codes.
*/
describe("MusPersistenceTest", () => {
    const c = (character: string): number => character.charCodeAt(0);

    /**
    A MUS lump: the header (the score starts at 16) and the events
    */
    const musOf = (events: number[], length: number): ArrayList<number> => {
        const header = [c("M"), c("U"), c("S"), 0x1a, length & 0xff, 0, 16, 0, 1, 0, 0, 0, 0, 0, 0, 0];
        const bytes = new ArrayList<number>();
        for (let i = 0; i < header.length; i++) {
            bytes.add(header[i]!);
        }
        for (let i = 0; i < length; i++) {
            bytes.add(events[i]!);
        }
        return bytes;
    };

    const read = (reader: MusPersistence, bytes: ArrayList<number>): MidiSequence | null => {
        const input = FilePersistenceElement.ofBytes(Uint8Array.from(bytes));
        const sequence = reader.importMus(input, bytes.size());
        return sequence;
    };

    const expectTrack = (sequence: MidiSequence, expected: number[], length: number): void => {
        expectEq(1, sequence.getTrackCount());
        // The track as the bytes of its chunk in a MIDI file: after the header and the one of the chunk
        const start = 22;
        const bytes = new ByteArrayOutputStream();
        MidiPersistence.exportMidi(sequence, new FilePersistenceElement(bytes));
        const file = bytes.toByteArray();
        expectEq(start + length, file.length);
        for (let i = 0; i < length; i++) {
            expectEq(expected[i], file[start + i]! & 0xff, "byte " + i);
        }
    };

    it("ConvertsTheEventsAndTheDelays", () => {
        // Arrange: a key pressed with a velocity, the key released and 128 ticks, and the end of the score
        const events = [0x10, 0x80 | 60, 100, 0x80, 60, 0x81, 0x00, 0x60];
        const reader = new MusPersistence();

        // Action
        const sequence = read(reader, musOf(events, events.length));

        // Assert: all the notes off at the first use of the channel, then the events, the delay and the end
        expectNe(null, sequence);
        expectEq(MidiSequence.ONE_TRACK, sequence!.getFormat());
        expectEq(MusPersistence.DIVISION, sequence!.getDivision());
        const expected = [
            0x00, 0xb0, 0x7b, 0x00, 0x00, 0x90, 60, 100, 0x00, 0x80, 60, 0x00, 0x81, 0x00, 0xff, 0x2f, 0x00,
        ];
        expectTrack(sequence!, expected, expected.length);
    });

    it("KeepsTheVelocitiesFromOneScoreToTheNext", () => {
        // Arrange: a score that gives a velocity, and one that does not
        const loud = [0x10, 0x80 | 60, 100, 0x60];
        const plain = [0x10, 62, 0x60];
        const reader = new MusPersistence();
        const fresh = new MusPersistence();

        // Action
        const first = read(reader, musOf(loud, loud.length));
        const second = read(reader, musOf(plain, plain.length));
        const alone = read(fresh, musOf(plain, plain.length));

        // Assert: the second score has the velocity of the first; a new reader starts at 127
        expectNe(null, first);
        expectNe(null, second);
        expectNe(null, alone);
        expectEq(100, second!.getTrack(0).getEvent(1).getData(1));
        expectEq(127, alone!.getTrack(0).getEvent(1).getData(1));
    });

    it("RejectsAScoreWithoutItsEndOrWithAnUnknownEvent", () => {
        // Arrange
        const unfinished = [0x10, 60];
        const unknown = [0x50, 0x60];
        const reader = new MusPersistence();

        // Action and assert
        expectEq(null, read(reader, musOf(unfinished, unfinished.length)));
        expectEq(null, read(reader, musOf(unknown, unknown.length)));
    });

    it("RejectsACutHeaderAndAScoreThatStartsAtTheEnd", () => {
        // Arrange
        const events = [0x90, 60, 0x05, 0x60];
        const whole = musOf(events, events.length);
        const cut = new ArrayList<number>();
        for (let i = 0; i < 10; i++) {
            cut.add(whole.get(i));
        }
        const late = new ArrayList<number>(whole);
        late.set(6, whole.size() & 0xff);
        const reader = new MusPersistence();

        // Action
        const fromWhole = read(reader, whole);

        // Assert: the whole score is read, with the delay of 5 before the end
        expectNe(null, fromWhole);
        const expected = [0x00, 0xb0, 0x7b, 0x00, 0x00, 0x90, 60, 127, 0x05, 0xff, 0x2f, 0x00];
        expectTrack(fromWhole!, expected, expected.length);
        expectEq(null, read(reader, cut));
        expectEq(null, read(reader, late));
    });

    it("ReadsTheHeaderAndFindsTheEventsOfTheLump", () => {
        // Arrange: two instruments, and two keys of two channels with a program before
        const data = [
            c("M"),
            c("U"),
            c("S"),
            0x1a,
            11,
            0,
            20,
            0,
            2,
            0,
            1,
            0,
            2,
            0,
            0,
            0,
            30,
            0,
            135,
            0,
            0x40,
            0,
            30,
            0x10,
            40,
            0x9f,
            35,
            0x05,
            0x81,
            40,
            0x03,
            0x60,
        ];

        // Action
        const score = new MusPersistence().importScore(
            FilePersistenceElement.ofBytes(Uint8Array.from(data)),
            data.length,
        )!;

        // Assert: the conversion adds an event at the first use of the channels 0 and 1
        expectEq(11, score.getHeader().getScoreLength());
        expectEq(20, score.getHeader().getScoreStart());
        expectEq(2, score.getHeader().getPrimaryChannels());
        expectEq(1, score.getHeader().getSecondaryChannels());
        expectEq(2, score.getHeader().getInstrumentCount());
        expectEq(135, score.getHeader().getInstrument(1));
        const track = score.getSequence().getTrack(0);
        expectEq(5, score.getEventCount());
        expectEq(7, track.getEventCount());
        expectEq(1, score.getMidiEventOf(0));
        expectEq(MidiEventCommand.PROGRAM_CHANGE, track.getEvent(1).getCommand());
        expectEq(3, score.getMidiEventOf(2));
        expectEq(9, track.getEvent(3).getChannel());
        expectEq(5, score.getMidiEventOf(3));
        expectEq(5, track.getEvent(5).getTick());
        expectEq(8, track.getEvent(6).getTick());
        expectEq(4, score.findEventOf(6));
        expectEq(-1, score.findEventOf(0));
        expectEq(-1, score.findEventOf(4));
    });

    it("LabelsEachEventWithWhatItIs", () => {
        // Arrange
        const events = [0x90, 0x80 | 52, 100, 0x81, 0x00, 0x60];
        const texts: string[] = [];
        const bytes = musOf(events, events.length);
        const input = new MonitoredPersistenceElement(
            FilePersistenceElement.ofBytes(Uint8Array.from(bytes)),
            (event) => {
                if (event.getOperation() === PersistenceOperation.LABEL_END && event.getValue() !== null) {
                    texts.push(event.getLabelName() + ": " + event.getValue()!);
                }
            },
        );

        // Action
        new MusPersistence().importMus(input, bytes.size());

        // Assert
        expectEq(2, texts.length);
        expectEq("event: channel 1: note on E3, velocity 100, then 128 ticks", texts[0]);
        expectEq("event: end of track", texts[1]);
    });

    it("ConvertsTheMusicOfDoom", (context: TestContext) => {
        // Arrange
        const path = DoomTestWads.pathOf("doom.wad");
        const input = DoomTestWads.open(path);
        if (input === null) {
            context.skip(DoomTestWads.notFound("doom.wad"));
        }
        const directory = WadArchivePersistence.importDirectory(input);
        const reader = new MusPersistence();
        let converted = 0;
        let music = 0;

        // Action: every lump of music (D_*)
        for (let i = 0; i < directory.getLumpCount(); i++) {
            const lump = directory.getLump(i);
            if (!lump.getName().startsWith("D_")) {
                continue;
            }
            music++;
            input.seek(lump.getPosition());
            const sequence = reader.importMus(input, lump.getSize());
            if (sequence !== null && sequence.getTrackCount() === 1 && sequence.getTrack(0).getEventCount() > 1) {
                converted++;
            }
        }
        input.close();

        // Assert
        expectGt(music, 0);
        expectEq(music, converted);
    });
});
