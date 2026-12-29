import { EOFException } from "../../io/EOFException.js";
import type { InputStream } from "../../io/InputStream.js";
import { IOException } from "../../io/IOException.js";
import { CRC32 } from "./CRC32.js";
import { Inflater } from "./Inflater.js";
import { InflaterInputStream } from "./InflaterInputStream.js";
import { ZipException } from "./ZipException.js";

/**
`java.util.zip.GZIPInputStream`: gives the bytes compressed in a stream with
the GZIP format (RFC 1952), one member or several ones.
*/
export class GZIPInputStream extends InflaterInputStream {
    public static readonly GZIP_MAGIC = 0x8b1f;

    // The bits of the flags of a header
    private static readonly HEADER_CHECKSUM = 2;
    private static readonly EXTRA_FIELD = 4;
    private static readonly FILE_NAME = 8;
    private static readonly COMMENT = 16;
    /** The trailer of a member, and the smallest header and trailer of another one */
    private static readonly SMALLEST_REST = 26;

    /** Of the bytes given of the current member */
    protected readonly crc = new CRC32();
    /** The end of the last member was found */
    protected eos = false;
    /**
    How many of the last bytes of `buf` go before the ones of the other stream,
    for the trailer of a member and the header of the next one
    */
    private leftover = 0;

    /**
    Reads the header of the first member.
    @param size how many compressed bytes are read each time
    @throws EOFException when the stream ends in it
    @throws ZipException when it is not the one of the GZIP format
    @throws IllegalArgumentException when the size is not positive
    */
    /// BORROW: `input`: stream of the caller; must outlive this one
    public constructor(input: InputStream, size?: number) {
        super(input, new Inflater(true), size);
        this.usesDefaultInflater = true;
        this.readHeader();
    }

    /**
    @throws EOFException when the stream ends inside a member
    @throws ZipException when the data are damaged
    @throws IOException when this stream is closed
    */
    /// BORROW: `buffer`: valid during the call
    public override readBytes(buffer: Uint8Array, offset = 0, length = buffer.length - offset): number {
        this.ensureOpen();
        while (!this.eos) {
            const count = super.readBytes(buffer, offset, length);
            if (count !== -1) {
                this.crc.update(buffer, offset, count);
                return count;
            }
            this.eos = this.readTrailer();
        }
        return -1;
    }

    public override close(): void {
        super.close();
        this.eos = true;
    }

    private nextByte(): number {
        if (this.leftover > 0) {
            const kept = this.buf[this.len - this.leftover]!;
            this.leftover--;
            return kept;
        }
        const value = this.in.read();
        if (value === -1) {
            throw new EOFException();
        }
        return value;
    }

    private nextShort(): number {
        const low = this.nextByte();
        return (this.nextByte() << 8) | low;
    }

    private nextNumber(): number {
        const low = this.nextShort();
        return ((this.nextShort() << 16) | low) >>> 0;
    }

    private nextHeaderByte(): number {
        const value = this.nextByte();
        this.crc.update(value);
        return value;
    }

    private readHeader(): void {
        this.crc.reset();
        const first = this.nextHeaderByte();
        if (((this.nextHeaderByte() << 8) | first) !== GZIPInputStream.GZIP_MAGIC) {
            throw new ZipException("Not in GZIP format");
        }
        if (this.nextHeaderByte() !== 8) {
            throw new ZipException("Unsupported compression method");
        }
        const flags = this.nextHeaderByte();
        // Time, extra flags and operating system
        for (let i = 0; i < 6; i++) {
            this.nextHeaderByte();
        }
        if ((flags & GZIPInputStream.EXTRA_FIELD) !== 0) {
            const low = this.nextHeaderByte();
            const length = (this.nextHeaderByte() << 8) | low;
            for (let i = 0; i < length; i++) {
                this.nextHeaderByte();
            }
        }
        // Both end with a zero
        for (const flag of [GZIPInputStream.FILE_NAME, GZIPInputStream.COMMENT]) {
            while ((flags & flag) !== 0 && this.nextHeaderByte() !== 0) {
                // It is not used
            }
        }
        if ((flags & GZIPInputStream.HEADER_CHECKSUM) !== 0) {
            const expected = this.crc.getValue() & 0xffff;
            if (this.nextShort() !== expected) {
                throw new ZipException("Corrupt GZIP header");
            }
        }
        this.crc.reset();
    }

    /**
    Checks the end of a member.
    @returns true when no other one follows; other bytes are ignored, as in Java
    */
    private readTrailer(): boolean {
        const remaining = this.inf.getRemaining();
        this.leftover = remaining;
        // The checksum and the size, modulo 2^32
        if (this.nextNumber() !== this.crc.getValue() || this.nextNumber() !== this.inf.getBytesWritten() % 2 ** 32) {
            throw new ZipException("Corrupt GZIP trailer");
        }
        if (this.in.available() <= 0 && remaining <= GZIPInputStream.SMALLEST_REST) {
            return true;
        }
        try {
            this.readHeader();
        } catch (caught) {
            if (caught instanceof IOException) {
                return true;
            }
            throw caught;
        }
        this.inf.reset();
        if (this.leftover > 0) {
            this.inf.setInput(this.buf, this.len - this.leftover, this.leftover);
            this.leftover = 0;
        }
        return false;
    }
}
