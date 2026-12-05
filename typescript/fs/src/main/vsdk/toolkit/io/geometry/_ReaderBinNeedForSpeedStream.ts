import { EOFException } from "@vitral/base/java/io/EOFException";
import type { InputStream } from "@vitral/base/java/io/InputStream";
import { PushbackInputStream } from "@vitral/base/java/io/PushbackInputStream";

/**
Port of `vsdk.toolkit.io.geometry._ReaderBinNeedForSpeedStream`: stream of
little endian 32-bit words of a Need for Speed geometry file.

A chunk starts with a word with its size, maybe followed by fill words
(0x11111111) that align its data; `readChunkSize` skips them.
*/
export class _ReaderBinNeedForSpeedStream {
    private static readonly WORD_SIZE = 4;
    private static readonly FILL = 0x11;

    private readonly input: PushbackInputStream;

    public constructor(input: InputStream) {
        this.input = new PushbackInputStream(input, _ReaderBinNeedForSpeedStream.WORD_SIZE);
    }

    public hasMore(): boolean {
        return this.input.available() > 0;
    }

    private readBytes(size: number): Uint8Array {
        const bytes = this.input.readNBytes(size);

        if (bytes.length < size) {
            throw new EOFException("Need for Speed file ends inside a value");
        }
        return bytes;
    }

    /** An unsigned 32-bit word. */
    public readWord(): number {
        const b = this.readBytes(_ReaderBinNeedForSpeedStream.WORD_SIZE);

        return (b[0]! | (b[1]! << 8) | (b[2]! << 16) | (b[3]! << 24)) >>> 0;
    }

    /** An unsigned 16-bit integer. */
    public readShort(): number {
        const b = this.readBytes(2);

        return b[0]! | (b[1]! << 8);
    }

    public readFloat(): number {
        const view = new DataView(new ArrayBuffer(4));
        view.setUint32(0, this.readWord());
        return view.getFloat32(0);
    }

    public skipWords(count: number): void {
        for (let i = 0; i < count; i++) {
            this.readWord();
        }
    }

    /** Skips the words up to the key, included; false when the file ends before the key. */
    public skipUntil(key: number): boolean {
        try {
            while (this.readWord() !== key) {
                // skipped
            }
            return true;
        } catch (e) {
            if (e instanceof EOFException) {
                return false;
            }
            throw e;
        }
    }

    /** The size of the chunk, after which come its data. */
    public readChunkSize(): number {
        const fill = _ReaderBinNeedForSpeedStream.FILL;
        const size = this.readWord();
        let word: Uint8Array;

        do {
            word = this.readBytes(_ReaderBinNeedForSpeedStream.WORD_SIZE);
        } while (word[0] === fill && word[1] === fill && word[2] === fill && word[3] === fill);
        this.input.unread(word);
        return size;
    }

    /** A name in a field of the size, padded with zeros, that a separator byte follows. */
    public readName(size: number): string {
        const field = this.readBytes(size + 1);
        let length = 0;

        while (length < size && field[length] !== 0) {
            length++;
        }
        return new TextDecoder("utf-8").decode(field.subarray(0, length));
    }
}
