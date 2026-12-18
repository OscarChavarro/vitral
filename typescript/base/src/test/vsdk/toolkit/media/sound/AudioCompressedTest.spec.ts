// Port of java/base/src/test/vsdk/toolkit/media/sound/AudioCompressedTest.java
import { describe, expect, it } from "vitest";
import { IOException } from "java/io/IOException.js";
import { FilePersistenceElement } from "vsdk/toolkit/io/FilePersistenceElement.js";
import { AudioCompressedPersistence } from "vsdk/toolkit/io/sound/AudioCompressedPersistence.js";
import { AudioCompressed } from "vsdk/toolkit/media/sound/AudioCompressed.js";
import type { AudioDecoder } from "vsdk/toolkit/media/sound/AudioDecoder.js";
import { PcmSound } from "vsdk/toolkit/media/sound/PcmSound.js";

const bytesOf = (text: string, ...more: number[]): Uint8Array =>
    Uint8Array.from([...[...text].map((c) => c.charCodeAt(0)), ...more]);

const OGG = bytesOf("OggS", 0, 2);

/** A decoder of Ogg Vorbis that always gives two samples */
const FAKE_DECODER: AudioDecoder = {
    accepts: (compressionFormat) => compressionFormat === AudioCompressed.COMPRESSION_OGG_VORBIS,
    decode: async () => new PcmSound(8000, 1, 8, new Uint8Array(2)),
};

/**
The format of a compressed sound, and how a decoder is asked for its samples.
*/
describe("AudioCompressedTest", () => {
    it("tellsTheFormatFromTheFirstBytes", () => {
        expect(AudioCompressed.formatOf(OGG)).toBe(AudioCompressed.COMPRESSION_OGG_VORBIS);
        expect(AudioCompressed.formatOf(bytesOf("ID3", 4))).toBe(AudioCompressed.COMPRESSION_MP3);
        expect(AudioCompressed.formatOf(bytesOf("", 0xff, 0xfb))).toBe(AudioCompressed.COMPRESSION_MP3);
        expect(AudioCompressed.formatOf(bytesOf("", 0xff, 0xd8))).toBe(AudioCompressed.COMPRESSION_UNKNOWN);
        expect(AudioCompressed.formatOf(bytesOf("RIFF"))).toBe(AudioCompressed.COMPRESSION_UNKNOWN);
        expect(AudioCompressed.formatOf(bytesOf(""))).toBe(AudioCompressed.COMPRESSION_UNKNOWN);
    });

    it("isReadWholeAndDecodedByADecoderOfItsFormat", async () => {
        const audio = AudioCompressedPersistence.importAudio(FilePersistenceElement.ofBytes(OGG), OGG.length);

        expect(audio.getData()).toEqual(OGG);
        expect(audio.getFrameCount()).toBe(0);
        expect(audio.getDuration()).toBe(0);
        expect((await audio.decompress(FAKE_DECODER)).getFrameCount()).toBe(2);
    });

    it("isRejectedWhenNobodyKnowsItsFormat", async () => {
        const wave = bytesOf("RIFF");
        const mp3 = new AudioCompressed(AudioCompressed.COMPRESSION_MP3, 44100, 2, 88200, new Uint8Array(4));

        expect(mp3.getDuration()).toBe(2.0);
        await expect(mp3.decompress(FAKE_DECODER)).rejects.toThrow(IOException);
        expect(() => AudioCompressedPersistence.importAudio(FilePersistenceElement.ofBytes(wave), wave.length)).toThrow(
            IOException,
        );
        expect(() => AudioCompressedPersistence.importAudio(FilePersistenceElement.ofBytes(wave), -1)).toThrow(
            IOException,
        );
    });
});
