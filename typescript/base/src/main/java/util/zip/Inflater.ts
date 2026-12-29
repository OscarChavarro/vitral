import { ArrayIndexOutOfBoundsException } from "../../lang/ArrayIndexOutOfBoundsException.js";
import { IllegalArgumentException } from "../../lang/IllegalArgumentException.js";
import { NullPointerException } from "../../lang/NullPointerException.js";
import { ByteBuffer } from "../../nio/ByteBuffer.js";
import { DataFormatException } from "./DataFormatException.js";
import { _InflateDecoder, _InflateStatus } from "./_InflateDecoder.js";

/**
`java.util.zip.Inflater`: decompresses data in the format DEFLATE (RFC 1951),
inside the one of zlib (RFC 1950) or alone. The input is given in pieces of any
size, and the output is taken in pieces of any size too:

    const inflater = new Inflater();
    inflater.setInput(compressed);
    const count = inflater.inflate(result);
    inflater.end();

`inflate` gives 0 bytes when it needs more input (`needsInput`), when it needs
a dictionary (`needsDictionary`) or after the end (`finished`).

TypeScript port note: Java uses the library zlib. Here the decoder is
`_InflateDecoder`, which works at once (not as a promise) in browsers and in
Node. The counts are `number`, not `bigint`.
*/
export class Inflater {
    private static readonly NOTHING = new Uint8Array(0);

    /** Null after `end` */
    private decoder: _InflateDecoder | null;
    /// BORROW: array or buffer of the caller, until it is used
    private inputArray: Uint8Array = Inflater.NOTHING;
    private inputBuffer: ByteBuffer | null = null;
    private inputPosition = 0;
    private inputLimit = 0;
    private ended = false;
    private dictionaryNeeded = false;
    private bytesRead = 0;
    private bytesWritten = 0;

    /**
    @param nowrap true for data without the header and the checksum of zlib, as
    the ones inside the formats GZIP and ZIP
    */
    public constructor(nowrap = false) {
        this.decoder = new _InflateDecoder(nowrap);
    }

    /**
    Gives the next compressed bytes, when `needsInput`: a range of an array, or
    what remains in a buffer, whose position `inflate` advances
    @throws ArrayIndexOutOfBoundsException when the range is out of the array
    */
    /// BORROW: `input`: array or buffer of the caller; must not change until it is used
    public setInput(input: Uint8Array | ByteBuffer, offset = 0, length?: number): void {
        if (input instanceof ByteBuffer) {
            this.inputBuffer = input;
            this.inputArray = Inflater.NOTHING;
            return;
        }
        const count = length ?? input.length - offset;
        Inflater.requireRange(input, offset, count);
        this.inputBuffer = null;
        this.inputArray = input;
        this.inputPosition = offset;
        this.inputLimit = offset + count;
    }

    /**
    Gives the bytes that the compressor had as dictionary, when
    `needsDictionary`; `getAdler` tells which one it is. The position of a
    buffer goes to its limit.
    @throws IllegalArgumentException when it is not that one, or when no
    dictionary is needed
    @throws ArrayIndexOutOfBoundsException when the range is out of the array
    */
    /// BORROW: `dictionary`: valid during the call
    public setDictionary(dictionary: Uint8Array | ByteBuffer, offset = 0, length?: number): void {
        if (dictionary instanceof ByteBuffer) {
            const start = dictionary.arrayOffset() + dictionary.position();
            this.setDictionary(dictionary.array(), start, dictionary.remaining());
            dictionary.position(dictionary.limit());
            return;
        }
        const count = length ?? dictionary.length - offset;
        Inflater.requireRange(dictionary, offset, count);
        if (!this.openDecoder().setDictionary(dictionary.subarray(offset, offset + count))) {
            throw new IllegalArgumentException();
        }
        this.dictionaryNeeded = false;
    }

    /** @returns how many bytes of the input were not used, as the ones after the end of the data */
    public getRemaining(): number {
        return this.inputBuffer === null ? this.inputLimit - this.inputPosition : this.inputBuffer.remaining();
    }

    public needsInput(): boolean {
        return this.getRemaining() === 0;
    }

    public needsDictionary(): boolean {
        return this.dictionaryNeeded;
    }

    /** @returns true after the end of the compressed data */
    public finished(): boolean {
        return this.ended;
    }

    /**
    Fills a range of an array, or what remains in a buffer, whose position
    advances
    @returns the number of bytes given
    @throws DataFormatException when the data are damaged
    @throws ArrayIndexOutOfBoundsException when the range is out of the array
    @throws NullPointerException after `end`
    */
    /// BORROW: `output`: valid during the call
    public inflate(output: Uint8Array | ByteBuffer, offset = 0, length?: number): number {
        if (output instanceof ByteBuffer) {
            const before = this.bytesWritten;
            const start = output.position();
            try {
                return this.inflate(output.array(), output.arrayOffset() + start, output.remaining());
            } finally {
                // Also the bytes before the damaged ones
                output.position(start + this.bytesWritten - before);
            }
        }
        const count = length ?? output.length - offset;
        Inflater.requireRange(output, offset, count);
        const decoder = this.openDecoder();
        const buffer = this.inputBuffer;
        const input = buffer === null ? this.inputArray : buffer.array();
        const start = buffer === null ? this.inputPosition : buffer.arrayOffset() + buffer.position();
        const status = decoder.decode(input, start, start + this.getRemaining(), output, offset, offset + count);
        const read = decoder.getInputPosition() - start;
        const written = decoder.getOutputPosition() - offset;
        // Also of damaged data, as in Java
        if (buffer === null) {
            this.inputPosition += read;
        } else {
            buffer.position(buffer.position() + read);
        }
        this.bytesRead += read;
        this.bytesWritten += written;
        if (status === _InflateStatus.DAMAGED) {
            throw new DataFormatException(decoder.getMessage());
        }
        if (status === _InflateStatus.ENDED) {
            this.ended = true;
        } else if (status === _InflateStatus.DICTIONARY_NEEDED) {
            this.dictionaryNeeded = true;
        }
        return written;
    }

    /**
    @returns the ADLER-32 of the bytes given, or the one of the dictionary that
    is needed, as an `int` of Java
    */
    public getAdler(): number {
        return this.openDecoder().getAdler() | 0;
    }

    /** @returns `getBytesRead` as an `int` of Java, for less than 2 GB */
    public getTotalIn(): number {
        return this.getBytesRead() | 0;
    }

    /** @returns how many compressed bytes were used */
    public getBytesRead(): number {
        this.openDecoder();
        return this.bytesRead;
    }

    /** @returns `getBytesWritten` as an `int` of Java, for less than 2 GB */
    public getTotalOut(): number {
        return this.getBytesWritten() | 0;
    }

    /** @returns how many bytes were given */
    public getBytesWritten(): number {
        this.openDecoder();
        return this.bytesWritten;
    }

    /** To begin with other data */
    public reset(): void {
        this.openDecoder().reset();
        this.forgetInput();
        this.ended = false;
        this.dictionaryNeeded = false;
        this.bytesRead = 0;
        this.bytesWritten = 0;
    }

    /** The object can not be used any more */
    public end(): void {
        this.decoder = null;
        this.forgetInput();
    }

    private forgetInput(): void {
        this.inputArray = Inflater.NOTHING;
        this.inputBuffer = null;
        this.inputPosition = 0;
        this.inputLimit = 0;
    }

    private openDecoder(): _InflateDecoder {
        if (this.decoder === null) {
            throw new NullPointerException("Inflater has been closed");
        }
        return this.decoder;
    }

    /// BORROW: `bytes`: valid during the call
    private static requireRange(bytes: Uint8Array, offset: number, length: number): void {
        if (offset < 0 || length < 0 || offset > bytes.length - length) {
            throw new ArrayIndexOutOfBoundsException();
        }
    }
}
