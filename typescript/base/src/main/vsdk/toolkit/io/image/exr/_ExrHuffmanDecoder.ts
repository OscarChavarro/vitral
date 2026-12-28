export class _ExrHuffmanDecoder {
    private readonly lengths = new Uint8Array(65537);
    private readonly symbols = new Uint32Array(65537);
    private readonly counts = new Uint32Array(59);
    private readonly starts = new Uint32Array(59);
    private readonly firstCodes = new Float64Array(59);
    private readonly table = new Uint32Array(4096);
    private bytes: Uint8Array = new Uint8Array(0);
    private place = 0;
    private limit = 0;

    private peek(count: number): number {
        const first = this.place >> 3;
        let bits = 0;
        for (let i = 0; i < 4; i++) bits = (bits << 8) | (this.bytes[first + i] ?? 0);
        return (bits << (this.place & 7)) >>> (32 - count);
    }

    private readLengths(first: number, last: number): boolean {
        this.lengths.fill(0);
        let symbol = first;
        while (symbol <= last) {
            const length = this.peek(6);
            this.place += 6;
            if (length >= 59) {
                symbol += length - 57;
                if (length === 63) {
                    symbol += this.peek(8);
                    this.place += 8;
                }
            } else this.lengths[symbol++] = length;
            if (this.place > this.limit || symbol > last + 1) return false;
        }
        this.place = Math.ceil(this.place / 8) * 8;
        return true;
    }

    private makeCodes(): void {
        this.counts.fill(0);
        this.table.fill(0);
        for (const length of this.lengths) this.counts[length]!++;
        this.counts[0] = 0;
        let code = 0;
        for (let i = 58; i > 0; i--) {
            this.firstCodes[i] = code;
            code = Math.floor((code + this.counts[i]!) / 2);
        }
        let start = 0;
        for (let i = 0; i <= 58; i++) {
            this.starts[i] = start;
            start += this.counts[i]!;
        }
        const next = this.starts.slice();
        for (let symbol = 0; symbol < this.lengths.length; symbol++) {
            const length = this.lengths[symbol]!;
            if (!length) continue;
            const symbolCode = this.firstCodes[length]! + next[length]! - this.starts[length]!;
            this.symbols[next[length]!++] = symbol;
            if (length <= 12 && symbolCode < 1 << length) {
                const first = symbolCode << (12 - length);
                this.table.fill((symbol << 6) | length, first, first + (1 << (12 - length)));
            }
        }
    }

    private readSymbol(): number {
        const entry = this.table[this.peek(12)]!;
        if (entry) {
            this.place += entry & 63;
            return entry >>> 6;
        }
        let code = 0;
        for (let length = 1; length <= 58; length++) {
            code = code * 2 + this.peek(1);
            this.place++;
            const offset = code - this.firstCodes[length]!;
            if (offset >= 0 && offset < this.counts[length]!) return this.symbols[this.starts[length]! + offset]!;
            if (code > 65537) return -1;
        }
        return -1;
    }

    public decode(bytes: Uint8Array, values: Uint16Array): boolean {
        if (bytes.length < 20) return bytes.length === 0 && values.length === 0;
        const header = new DataView(bytes.buffer, bytes.byteOffset, bytes.byteLength);
        const first = header.getUint32(0, true),
            last = header.getUint32(4, true),
            codeBits = header.getUint32(12, true);
        if (last < first || last >= 65537) return false;
        this.bytes = bytes.subarray(20);
        this.place = 0;
        this.limit = this.bytes.length * 8;
        if (!this.readLengths(first, last) || this.place + codeBits > this.limit) return false;
        this.limit = this.place + codeBits;
        this.makeCodes();
        let count = 0;
        while (this.place < this.limit) {
            const symbol = this.readSymbol();
            if (symbol === last) {
                const repeated = this.peek(8);
                this.place += 8;
                if (!count || count + repeated > values.length) return false;
                values.fill(values[count - 1]!, count, count + repeated);
                count += repeated;
            } else if (symbol < 0 || count >= values.length) return false;
            else values[count++] = symbol;
        }
        return count === values.length && this.place === this.limit;
    }
}
