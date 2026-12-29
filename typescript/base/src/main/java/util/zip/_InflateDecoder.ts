import { _HuffmanTable } from "./_HuffmanTable.js";

/** What `_InflateDecoder` does next */
enum Mode {
    HEADER,
    DICTIONARY_CHECK,
    DICTIONARY,
    BLOCK,
    STORED,
    STORED_BYTES,
    TABLE,
    CODE_LENGTH_LENGTHS,
    CODE_LENGTHS,
    LITERAL,
    LENGTH_EXTRA,
    DISTANCE,
    DISTANCE_EXTRA,
    COPY,
    CHECK,
    DONE,
    BAD,
}

/** How a call of `_InflateDecoder.decode` ended */
export enum _InflateStatus {
    /** The input or the space for the output ran out */
    PAUSED,
    DICTIONARY_NEEDED,
    ENDED,
    DAMAGED,
}

/**
The decoder of DEFLATE (RFC 1951), alone or in the format of zlib (RFC 1950),
that `Inflater` has instead of the library zlib (internal). It follows
`pkgs/zlib/src/main/ZlibInflater.cpp`, with the messages of zlib: a state
machine that stops where the input or the output ends, and goes on in the next
call. It takes from the input only the bytes that it needs.
*/
export class _InflateDecoder {
    private static readonly WINDOW_SIZE = 32768;
    private static readonly ADLER_MODULUS = 65521;
    /** How many bytes can be added before a remainder is needed */
    private static readonly ADLER_RUN = 5552;
    private static readonly LENGTH_BASE = Uint16Array.of(
        ...[3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31, 35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195],
        ...[227, 258],
    );
    private static readonly LENGTH_EXTRA = Uint8Array.of(
        ...[0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0],
    );
    private static readonly DISTANCE_BASE = Uint16Array.of(
        ...[1, 2, 3, 4, 5, 7, 9, 13, 17, 25, 33, 49, 65, 97, 129, 193, 257, 385, 513, 769, 1025, 1537, 2049, 3073],
        ...[4097, 6145, 8193, 12289, 16385, 24577],
    );
    private static readonly DISTANCE_EXTRA = Uint8Array.of(
        ...[0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13],
    );
    private static readonly CODE_LENGTH_ORDER = Uint8Array.of(
        ...[16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15],
    );

    private static readonly NOTHING = new Uint8Array(0);

    private readonly raw: boolean;
    private mode: Mode;
    private message = "";
    private adler: number;
    /** The ADLER-32 of the output, up to `checkedPosition` */
    private check = 1;
    private checkedPosition = 0;
    /** The one of the dictionary, or the one that is after the data */
    private expectedCheck = 0;

    /// BORROW: arrays of the caller, only during `decode`
    private input: Uint8Array = _InflateDecoder.NOTHING;
    private inputPosition = 0;
    private inputEnd = 0;
    private output: Uint8Array = _InflateDecoder.NOTHING;
    private outputStart = 0;
    private outputPosition = 0;
    private outputEnd = 0;

    /** Bits taken from the input and not used yet, from the lowest one: at most 24 */
    private hold = 0;
    private holdCount = 0;

    private lastBlock = false;
    /** How many bytes of a stored block, or of the check, remain to be read */
    private left = 0;
    private literalCount = 0;
    private distanceCount = 0;
    private codeLengthCount = 0;
    private lengthsRead = 0;
    private readonly lengths = new Uint8Array(320);
    private readonly literals = new _HuffmanTable();
    private readonly distances = new _HuffmanTable();
    private readonly codeLengths = new _HuffmanTable();
    /** Which length or distance is waiting for its extra bits */
    private symbol = 0;
    private copyLength = 0;
    private copyDistance = 0;

    /** The last bytes of the calls before this one, as a ring */
    private readonly window = new Uint8Array(_InflateDecoder.WINDOW_SIZE);
    private windowPosition = 0;
    private windowCount = 0;

    /** @param raw true for data alone, without the header and the checksum of zlib */
    public constructor(raw: boolean) {
        this.raw = raw;
        this.mode = raw ? Mode.BLOCK : Mode.HEADER;
        this.adler = raw ? 0 : 1;
    }

    public reset(): void {
        this.mode = this.raw ? Mode.BLOCK : Mode.HEADER;
        this.adler = this.raw ? 0 : 1;
        this.message = "";
        this.check = 1;
        this.hold = 0;
        this.holdCount = 0;
        this.lastBlock = false;
        this.windowPosition = 0;
        this.windowCount = 0;
    }

    /** @returns what is wrong in the data */
    public getMessage(): string {
        return this.message;
    }

    /** @returns the ADLER-32 of the output, or the one of the dictionary that is needed; 0 for data alone */
    public getAdler(): number {
        return this.adler;
    }

    /** @returns the index after the last byte that the last `decode` used */
    public getInputPosition(): number {
        return this.inputPosition;
    }

    /** @returns the index after the last byte that the last `decode` gave */
    public getOutputPosition(): number {
        return this.outputPosition;
    }

    /** @returns false when the dictionary is not the one of the data, or when they need none */
    /// BORROW: `bytes`: valid during the call
    public setDictionary(bytes: Uint8Array): boolean {
        if (!this.raw) {
            if (
                this.mode !== Mode.DICTIONARY ||
                _InflateDecoder.adlerOf(1, bytes, 0, bytes.length) !== this.expectedCheck
            ) {
                return false;
            }
            this.mode = Mode.BLOCK;
        }
        this.keep(bytes, 0, bytes.length);
        return true;
    }

    /// BORROW: `input`, `output`: valid during the call
    public decode(
        input: Uint8Array,
        inputStart: number,
        inputEnd: number,
        output: Uint8Array,
        outputStart: number,
        outputEnd: number,
    ): _InflateStatus {
        this.input = input;
        this.inputPosition = inputStart;
        this.inputEnd = inputEnd;
        this.output = output;
        this.outputStart = outputStart;
        this.outputPosition = outputStart;
        this.outputEnd = outputEnd;
        this.checkedPosition = outputStart;
        while (this.step()) {
            // Each step does what it can
        }
        if (!this.raw) {
            this.updateCheck();
            this.adler = this.mode === Mode.DICTIONARY ? this.expectedCheck : this.check;
        }
        this.keep(output, outputStart, this.outputPosition);
        this.input = _InflateDecoder.NOTHING;
        this.output = _InflateDecoder.NOTHING;
        switch (this.mode) {
            case Mode.DICTIONARY:
                return _InflateStatus.DICTIONARY_NEEDED;
            case Mode.DONE:
                return _InflateStatus.ENDED;
            case Mode.BAD:
                return _InflateStatus.DAMAGED;
            default:
                return _InflateStatus.PAUSED;
        }
    }

    /** @returns true to go on, false when it has to stop */
    private step(): boolean {
        switch (this.mode) {
            case Mode.HEADER:
                return this.readHeader();
            case Mode.DICTIONARY_CHECK:
                if (!this.readCheck()) {
                    return false;
                }
                this.mode = Mode.DICTIONARY;
                return false;
            case Mode.BLOCK:
                return this.readBlock();
            case Mode.STORED:
                return this.readStoredLength();
            case Mode.STORED_BYTES:
                return this.copyStoredBytes();
            case Mode.TABLE:
                return this.readTableSizes();
            case Mode.CODE_LENGTH_LENGTHS:
                return this.readCodeLengthLengths();
            case Mode.CODE_LENGTHS:
                return this.readCodeLengths();
            case Mode.LITERAL:
                return this.readLiterals();
            case Mode.LENGTH_EXTRA:
                return this.readLengthExtra();
            case Mode.DISTANCE:
                return this.readDistance();
            case Mode.DISTANCE_EXTRA:
                return this.readDistanceExtra();
            case Mode.COPY:
                return this.copy();
            case Mode.CHECK:
                if (!this.readCheck()) {
                    return false;
                }
                this.updateCheck();
                if (this.check !== this.expectedCheck) {
                    return this.fail("incorrect data check");
                }
                this.mode = Mode.DONE;
                return false;
            default:
                return false;
        }
    }

    private fail(message: string): boolean {
        this.message = message;
        this.mode = Mode.BAD;
        return false;
    }

    /** @returns true when at least so many bits (16 at most) are held */
    private need(count: number): boolean {
        while (this.holdCount < count) {
            if (this.inputPosition >= this.inputEnd) {
                return false;
            }
            this.hold |= this.input[this.inputPosition]! << this.holdCount;
            this.inputPosition++;
            this.holdCount += 8;
        }
        return true;
    }

    /** Takes bits that are held */
    private take(count: number): number {
        const value = this.hold & ((1 << count) - 1);
        this.hold >>>= count;
        this.holdCount -= count;
        return value;
    }

    /** @returns the entry of the next code, which still is held; 0 when there is no such code, -1 without input */
    private peekCode(table: _HuffmanTable): number {
        for (;;) {
            const entry = table.find(this.hold);
            const length = entry & 15;
            if (length === 0) {
                if (this.holdCount >= table.getLongest()) {
                    return 0;
                }
            } else if (length <= this.holdCount) {
                return entry;
            }
            if (!this.need(this.holdCount + 1)) {
                return -1;
            }
        }
    }

    private readHeader(): boolean {
        if (!this.need(16)) {
            return false;
        }
        const method = this.take(8);
        const flags = this.take(8);
        if ((method * 256 + flags) % 31 !== 0) {
            return this.fail("incorrect header check");
        }
        if ((method & 15) !== 8) {
            return this.fail("unknown compression method");
        }
        if (method >> 4 > 7) {
            return this.fail("invalid window size");
        }
        this.left = 4;
        this.mode = (flags & 0x20) !== 0 ? Mode.DICTIONARY_CHECK : Mode.BLOCK;
        return true;
    }

    /** Reads an ADLER-32, from its highest byte */
    private readCheck(): boolean {
        for (; this.left > 0; this.left--) {
            if (!this.need(8)) {
                return false;
            }
            this.expectedCheck = ((this.expectedCheck << 8) | this.take(8)) >>> 0;
        }
        return true;
    }

    private readBlock(): boolean {
        if (this.lastBlock) {
            this.take(this.holdCount % 8);
            this.left = 4;
            this.mode = this.raw ? Mode.DONE : Mode.CHECK;
            return !this.raw;
        }
        if (!this.need(3)) {
            return false;
        }
        this.lastBlock = this.take(1) !== 0;
        switch (this.take(2)) {
            case 0:
                this.take(this.holdCount % 8);
                this.left = 2;
                this.mode = Mode.STORED;
                return true;
            case 1:
                this.lengths.fill(8, 0, 144).fill(9, 144, 256).fill(7, 256, 280).fill(8, 280, 288);
                this.literals.build(this.lengths, 0, 288, false);
                // The last two have codes, but no meaning
                this.lengths.fill(5, 0, 32);
                this.distances.build(this.lengths, 0, 32, false);
                this.mode = Mode.LITERAL;
                return true;
            case 2:
                this.mode = Mode.TABLE;
                return true;
            default:
                return this.fail("invalid block type");
        }
    }

    private readStoredLength(): boolean {
        for (; this.left > 0; this.left--) {
            if (!this.need(16)) {
                return false;
            }
            this.symbol = this.left === 2 ? this.take(16) : this.symbol ^ this.take(16);
            if (this.left === 2) {
                this.copyLength = this.symbol;
            }
        }
        if (this.symbol !== 0xffff) {
            return this.fail("invalid stored block lengths");
        }
        this.left = this.copyLength;
        this.mode = Mode.STORED_BYTES;
        return true;
    }

    private copyStoredBytes(): boolean {
        const space = this.outputEnd - this.outputPosition;
        const count = globalThis.Math.min(this.left, space, this.inputEnd - this.inputPosition);
        this.output.set(this.input.subarray(this.inputPosition, this.inputPosition + count), this.outputPosition);
        this.inputPosition += count;
        this.outputPosition += count;
        this.left -= count;
        if (this.left > 0) {
            return false;
        }
        this.mode = Mode.BLOCK;
        return true;
    }

    private readTableSizes(): boolean {
        if (!this.need(14)) {
            return false;
        }
        this.literalCount = this.take(5) + 257;
        this.distanceCount = this.take(5) + 1;
        this.codeLengthCount = this.take(4) + 4;
        if (this.literalCount > 286 || this.distanceCount > _InflateDecoder.DISTANCE_BASE.length) {
            return this.fail("too many length or distance symbols");
        }
        this.lengthsRead = 0;
        this.lengths.fill(0, 0, _InflateDecoder.CODE_LENGTH_ORDER.length);
        this.mode = Mode.CODE_LENGTH_LENGTHS;
        return true;
    }

    private readCodeLengthLengths(): boolean {
        for (; this.lengthsRead < this.codeLengthCount; this.lengthsRead++) {
            if (!this.need(3)) {
                return false;
            }
            this.lengths[_InflateDecoder.CODE_LENGTH_ORDER[this.lengthsRead]!] = this.take(3);
        }
        if (!this.codeLengths.build(this.lengths, 0, _InflateDecoder.CODE_LENGTH_ORDER.length, false)) {
            return this.fail("invalid code lengths set");
        }
        this.lengthsRead = 0;
        this.mode = Mode.CODE_LENGTHS;
        return true;
    }

    private readCodeLengths(): boolean {
        const total = this.literalCount + this.distanceCount;
        while (this.lengthsRead < total) {
            const entry = this.peekCode(this.codeLengths);
            if (entry <= 0) {
                return entry === 0 ? this.fail("invalid code lengths set") : false;
            }
            const symbol = entry >> 4;
            const length = entry & 15;
            if (symbol < 16) {
                this.take(length);
                this.lengths[this.lengthsRead] = symbol;
                this.lengthsRead++;
                continue;
            }
            // The previous length, or 0, again and again
            const extra = symbol === 16 ? 2 : symbol === 17 ? 3 : 7;
            if (!this.need(length + extra)) {
                return false;
            }
            this.take(length);
            const count = (symbol === 18 ? 11 : 3) + this.take(extra);
            if ((symbol === 16 && this.lengthsRead === 0) || count > total - this.lengthsRead) {
                return this.fail("invalid bit length repeat");
            }
            const value = symbol === 16 ? this.lengths[this.lengthsRead - 1]! : 0;
            this.lengths.fill(value, this.lengthsRead, this.lengthsRead + count);
            this.lengthsRead += count;
        }
        if (this.lengths[256] === 0) {
            return this.fail("invalid code -- missing end-of-block");
        }
        if (!this.literals.build(this.lengths, 0, this.literalCount, true)) {
            return this.fail("invalid literal/lengths set");
        }
        if (!this.distances.build(this.lengths, this.literalCount, this.distanceCount, true)) {
            return this.fail("invalid distances set");
        }
        this.mode = Mode.LITERAL;
        return true;
    }

    /** Up to a length, or to the end of the block */
    private readLiterals(): boolean {
        for (;;) {
            const entry = this.peekCode(this.literals);
            if (entry <= 0) {
                return entry === 0 ? this.fail("invalid literal/length code") : false;
            }
            const symbol = entry >> 4;
            if (symbol < 256) {
                if (this.outputPosition >= this.outputEnd) {
                    return false;
                }
                this.take(entry & 15);
                this.output[this.outputPosition] = symbol;
                this.outputPosition++;
                continue;
            }
            this.take(entry & 15);
            if (symbol === 256) {
                this.mode = Mode.BLOCK;
                return true;
            }
            this.symbol = symbol - 257;
            if (this.symbol >= _InflateDecoder.LENGTH_BASE.length) {
                return this.fail("invalid literal/length code");
            }
            this.mode = Mode.LENGTH_EXTRA;
            return true;
        }
    }

    private readLengthExtra(): boolean {
        const extra = _InflateDecoder.LENGTH_EXTRA[this.symbol]!;
        if (!this.need(extra)) {
            return false;
        }
        this.copyLength = _InflateDecoder.LENGTH_BASE[this.symbol]! + this.take(extra);
        this.mode = Mode.DISTANCE;
        return true;
    }

    private readDistance(): boolean {
        const entry = this.peekCode(this.distances);
        if (entry < 0) {
            return false;
        }
        this.symbol = entry >> 4;
        if (entry === 0 || this.symbol >= _InflateDecoder.DISTANCE_BASE.length) {
            return this.fail("invalid distance code");
        }
        this.take(entry & 15);
        this.mode = Mode.DISTANCE_EXTRA;
        return true;
    }

    private readDistanceExtra(): boolean {
        const extra = _InflateDecoder.DISTANCE_EXTRA[this.symbol]!;
        if (!this.need(extra)) {
            return false;
        }
        this.copyDistance = _InflateDecoder.DISTANCE_BASE[this.symbol]! + this.take(extra);
        this.mode = Mode.COPY;
        return true;
    }

    /** Repeats bytes of this output, or of the ones of the calls before */
    private copy(): boolean {
        const mask = _InflateDecoder.WINDOW_SIZE - 1;
        if (this.outputPosition >= this.outputEnd) {
            return false;
        }
        // Not before there is space for the output, as zlib does
        if (this.copyDistance > this.windowCount + this.outputPosition - this.outputStart) {
            return this.fail("invalid distance too far back");
        }
        while (this.copyLength > 0) {
            if (this.outputPosition >= this.outputEnd) {
                return false;
            }
            const from = this.outputPosition - this.copyDistance;
            this.output[this.outputPosition] =
                from >= this.outputStart
                    ? this.output[from]!
                    : this.window[(this.windowPosition + from - this.outputStart) & mask]!;
            this.outputPosition++;
            this.copyLength--;
        }
        this.mode = Mode.LITERAL;
        return true;
    }

    /** Puts the last bytes of the range in the window */
    /// BORROW: `bytes`: valid during the call
    private keep(bytes: Uint8Array, start: number, end: number): void {
        const size = _InflateDecoder.WINDOW_SIZE;
        const from = globalThis.Math.max(start, end - size);
        const first = globalThis.Math.min(end - from, size - this.windowPosition);
        this.window.set(bytes.subarray(from, from + first), this.windowPosition);
        this.window.set(bytes.subarray(from + first, end), 0);
        this.windowPosition = (this.windowPosition + end - from) & (size - 1);
        this.windowCount = globalThis.Math.min(size, this.windowCount + end - from);
    }

    private updateCheck(): void {
        this.check = _InflateDecoder.adlerOf(this.check, this.output, this.checkedPosition, this.outputPosition);
        this.checkedPosition = this.outputPosition;
    }

    /// BORROW: `bytes`: valid during the call
    private static adlerOf(before: number, bytes: Uint8Array, start: number, end: number): number {
        let low = before & 0xffff;
        let high = before >>> 16;
        for (let i = start; i < end;) {
            const stop = globalThis.Math.min(end, i + _InflateDecoder.ADLER_RUN);
            for (; i < stop; i++) {
                low += bytes[i]!;
                high += low;
            }
            low %= _InflateDecoder.ADLER_MODULUS;
            high %= _InflateDecoder.ADLER_MODULUS;
        }
        return ((high << 16) | low) >>> 0;
    }
}
