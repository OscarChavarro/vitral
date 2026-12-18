// Port of java/base/src/test/vsdk/toolkit/io/sound/WavPersistenceTest.java
import { describe, expect, it } from "vitest";
import { expectEq, expectNe, expectThrow } from "../../GTestAssertions.js";
import { ByteArrayOutputStream } from "java/io/ByteArrayOutputStream.js";
import { IOException } from "java/io/IOException.js";
import { FilePersistenceElement } from "vsdk/toolkit/io/FilePersistenceElement.js";
import { WavPersistence } from "vsdk/toolkit/io/sound/WavPersistence.js";
import { PcmSound } from "vsdk/toolkit/media/sound/PcmSound.js";

/**
The tests of WavPersistence, with their helpers.
*/
describe("WavPersistenceTest", () => {
    const soundOf = (sampleRate: number, channels: number, bitsPerSample: number, ...bytes: number[]): PcmSound => {
        return new PcmSound(sampleRate, channels, bitsPerSample, Uint8Array.from(bytes));
    };

    const exportOf = (sound: PcmSound): Uint8Array => {
        const bytes = new ByteArrayOutputStream();
        const out = new FilePersistenceElement(bytes);
        WavPersistence.exportWav(out, sound);
        return bytes.toByteArray();
    };

    const writeTag = (out: FilePersistenceElement, tag: string): void => {
        const bytes = Uint8Array.from(tag, (c) => c.charCodeAt(0));
        out.writeBytes(bytes, 0, bytes.length);
    };

    /**
    A wave file with a format, a `fmt ` chunk of 18 bytes, a `LIST` chunk of 3 bytes and its padding, a `data`
    chunk of two bytes, and 4 bytes after the RIFF file
    */
    const waveWithOtherChunks = (format: number): Uint8Array => {
        const bytes = new ByteArrayOutputStream();
        const out = new FilePersistenceElement(bytes);
        writeTag(out, "RIFF");
        out.writeInt32LE(4 + 8 + 18 + 8 + 4 + 8 + 2);
        writeTag(out, "WAVE");
        writeTag(out, "fmt ");
        out.writeInt32LE(18);
        out.writeInt16LE(format);
        out.writeInt16LE(1);
        out.writeInt32LE(8000);
        out.writeInt32LE(8000);
        out.writeInt16LE(1);
        out.writeInt16LE(8);
        out.writeInt16LE(0);
        writeTag(out, "LIST");
        out.writeInt32LE(3);
        writeTag(out, "abc");
        out.writeInt8(0);
        writeTag(out, "data");
        out.writeInt32LE(2);
        out.writeInt8(0x10);
        out.writeInt8(0xf0);
        writeTag(out, "junk");
        return bytes.toByteArray();
    };

    const tagOf = (tag: string): number[] => Array.from(tag, (c) => c.charCodeAt(0));

    it("WritesTheHeaderAndTheSamples", () => {
        // Arrange: two frames of stereo samples of 16 bits
        const sound = soundOf(44100, 2, 16, 1, 2, 3, 4, 0xfd, 0xfe, 0xff, 0x80);

        // Action
        const bytes = exportOf(sound);

        // Assert: the RIFF header, the fmt chunk (44100 * 4 bytes per second) and the data chunk
        const expected = [
            tagOf("RIFF"),
            [44, 0, 0, 0],
            tagOf("WAVE"),
            tagOf("fmt "),
            [16, 0, 0, 0, 1, 0, 2, 0, 0x44, 0xac, 0, 0, 0x10, 0xb1, 0x02, 0, 4, 0, 16, 0],
            tagOf("data"),
            [8, 0, 0, 0, 1, 2, 3, 4, 0xfd, 0xfe, 0xff, 0x80],
        ].flat();
        expectEq(expected.length, bytes.length);
        for (let i = 0; i < expected.length; i++) {
            expectEq(expected[i], bytes[i], "byte " + i);
        }
    });

    it("PadsTheDataOfAnOddSize", () => {
        // Arrange: three samples of 8 bits
        const sound = soundOf(11025, 1, 8, 128, 255, 0);

        // Action
        const bytes = exportOf(sound);

        // Assert: the data chunk keeps its size, and the RIFF file counts the padding
        expectEq(44 + 4, bytes.length);
        expectEq(36 + 4, bytes[4]);
        expectEq(11025 & 0xff, bytes[28]);
        expectEq(1, bytes[32]);
        expectEq(8, bytes[34]);
        expectEq(3, bytes[40]);
        expectEq(0, bytes[47]);
    });

    it("ReadsBackWhatItWrites", () => {
        // Arrange: a stereo sound of 16 bits, and a mono one of 8 bits with an odd size
        const stereo = soundOf(44100, 2, 16, 1, 2, 3, 4, 0xfd, 0xfe, 0xff, 0x80);
        const odd = soundOf(11025, 1, 8, 128, 255, 0);
        const stereoFile = exportOf(stereo);
        const oddFile = exportOf(odd);

        // Action
        const stereoInput = FilePersistenceElement.ofBytes(stereoFile);
        const fromStereo = WavPersistence.importWav(stereoInput, stereoFile.length);
        const oddInput = FilePersistenceElement.ofBytes(oddFile);
        const fromOdd = WavPersistence.importWav(oddInput, oddFile.length);

        // Assert
        expectNe(null, fromStereo);
        expectEq(44100, fromStereo!.getSampleRate());
        expectEq(2, fromStereo!.getChannels());
        expectEq(16, fromStereo!.getBitsPerSample());
        expect(fromStereo!.toByteArray()).toEqual(stereo.toByteArray());
        expectEq(stereoFile.length, stereoInput.position());
        expectNe(null, fromOdd);
        expectEq(11025, fromOdd!.getSampleRate());
        expectEq(1, fromOdd!.getChannels());
        expectEq(8, fromOdd!.getBitsPerSample());
        expect(fromOdd!.toByteArray()).toEqual(odd.toByteArray());
        expectEq(oddFile.length, oddInput.position());
    });

    it("SkipsTheChunksItDoesNotKnow", () => {
        // Arrange
        const file = waveWithOtherChunks(WavPersistence.PCM);

        // Action
        const input = FilePersistenceElement.ofBytes(file);
        const sound = WavPersistence.importWav(input, file.length);

        // Assert: the samples of the data chunk, and every byte read
        expectNe(null, sound);
        expectEq(8000, sound!.getSampleRate());
        expectEq(2, sound!.getFrameCount());
        expectEq(0x10, sound!.toByteArray()[0]!);
        expectEq(0xf0, sound!.toByteArray()[1]!);
        expectEq(file.length, input.position());
    });

    it("DoesNotReadWhatIsNotAWaveOfPcm", () => {
        // Arrange: samples of floating point, a file of another form, a cut file and a file without samples
        const floating = waveWithOtherChunks(3);
        const other = waveWithOtherChunks(WavPersistence.PCM);
        other[8] = "A".charCodeAt(0);
        const cut = exportOf(soundOf(11025, 1, 8, 1, 2, 3, 4));
        const empty = waveWithOtherChunks(WavPersistence.PCM);
        empty[50] = "D".charCodeAt(0);

        // Action
        const fromFloating = WavPersistence.importWav(FilePersistenceElement.ofBytes(floating), floating.length);

        // Assert
        expectEq(null, fromFloating);
        expectThrow(IOException, () => WavPersistence.importWav(FilePersistenceElement.ofBytes(other), other.length));
        expectThrow(IOException, () => WavPersistence.importWav(FilePersistenceElement.ofBytes(cut), cut.length - 1));
        expectThrow(IOException, () => WavPersistence.importWav(FilePersistenceElement.ofBytes(empty), empty.length));
    });
});
