/**
A Huffman code of DEFLATE (internal to `_InflateDecoder`): the symbol of each
group of bits, as they come in the data.
*/
export class _HuffmanTable {
    private static readonly LONGEST = 15;

    /// Of the next `longest` bits: 16 * symbol + the length of its code, or 0 without a code
    private readonly entries = new Uint16Array(1 << _HuffmanTable.LONGEST);
    private readonly counts = new Uint16Array(_HuffmanTable.LONGEST + 1);
    private readonly nextCodes = new Uint16Array(_HuffmanTable.LONGEST + 1);
    private longest = 1;

    /** @returns the length of the longest code, or 1 without codes */
    public getLongest(): number {
        return this.longest;
    }

    /** @returns 16 * symbol + the length of its code, or 0 without a code */
    public find(bits: number): number {
        return this.entries[bits & ((1 << this.longest) - 1)]!;
    }

    /**
    @param lengths the one of the code of each symbol, 0 without a code
    @param loneCodeAllowed true to accept a single code, of one bit
    @returns false when zlib rejects the set: there are too many codes, or some
    are lacking
    */
    /// BORROW: `lengths`: valid during the call
    public build(lengths: Uint8Array, start: number, count: number, loneCodeAllowed: boolean): boolean {
        this.counts.fill(0);
        for (let i = 0; i < count; i++) {
            const length = lengths[start + i]!;
            this.counts[length] = this.counts[length]! + 1;
        }
        const codes = count - this.counts[0]!;
        this.longest = 1;
        let left = 1;
        let code = 0;
        for (let length = 1; length <= _HuffmanTable.LONGEST; length++) {
            const same = this.counts[length]!;
            this.nextCodes[length] = code;
            code = (code + same) << 1;
            left = left * 2 - same;
            if (left < 0) {
                return false;
            }
            if (same > 0) {
                this.longest = length;
            }
        }
        if (left > 0 && codes > 0 && !(loneCodeAllowed && codes === 1 && this.counts[1] === 1)) {
            return false;
        }
        const size = 1 << this.longest;
        this.entries.fill(0, 0, size);
        for (let symbol = 0; symbol < count; symbol++) {
            const length = lengths[start + symbol]!;
            if (length > 0) {
                const next = this.nextCodes[length]!;
                this.nextCodes[length] = next + 1;
                const entry = (symbol << 4) | length;
                for (let i = _HuffmanTable.reverse(next, length); i < size; i += 1 << length) {
                    this.entries[i] = entry;
                }
            }
        }
        return true;
    }

    /** The codes begin with their highest bit, and the other numbers of the data with the lowest one */
    private static reverse(code: number, length: number): number {
        let reversed = 0;
        for (let i = 0; i < length; i++) {
            reversed |= ((code >> i) & 1) << (length - 1 - i);
        }
        return reversed;
    }
}
