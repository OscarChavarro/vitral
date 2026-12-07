/**
FNV-1a 64-bit hash of a stream of values, by their bytes (offset basis
14695981039346656037, prime 1099511628211). The tests of the numerical
analysis classes compare long output streams against hashes of the output of
the implementation before its immutable redesign (RenderPark, 2026), so any
change of a single bit of output fails the test. The output was first shown
identical with an earlier seed (the offset basis missing its last digit); the
hashes were then recomputed with the standard offset basis

Port of the cpp test helper `CharacterizationHash`. cpp hashes the bytes of
each value in memory order on a little-endian machine, so the values are
written little-endian here: a double through its IEEE-754 bit pattern, an
`unsigned` as 4 bytes and an `unsigned long long` as 8. The 64-bit state is
kept as two 32-bit halves for speed (the streams have tens of millions of
bytes); getHash() gives it as a bigint, to compare with the cpp values.
*/
export class CharacterizationHash {
    // Offset basis 14695981039346656037 = 0xcbf29ce484222325, in 32-bit halves
    private high = 0xcbf29ce4;
    private low = 0x84222325;
    private readonly buffer = new ArrayBuffer(8);
    private readonly view = new DataView(this.buffer);
    private readonly bytes = new Uint8Array(this.buffer);

    public addDouble(x: number): void {
        this.view.setFloat64(0, x, true);
        this.addBytes(8);
    }

    /** cpp `unsigned`: x is reduced modulo 2^32 */
    public addUnsigned(x: number): void {
        this.view.setUint32(0, x >>> 0, true);
        this.addBytes(4);
    }

    /** cpp `unsigned long long`: x is reduced modulo 2^64 */
    public addUnsignedLongLong(x: bigint): void {
        this.view.setBigUint64(0, BigInt.asUintN(64, x), true);
        this.addBytes(8);
    }

    public getHash(): bigint {
        return (BigInt(this.high) << 32n) | BigInt(this.low);
    }

    /**
    hash = (hash xor byte) * 1099511628211 mod 2^64, with the FNV prime
    2^40 + 435: hash * 435 + (hash << 40), in 32-bit halves. low * 435 is
    below 2^41, an exact double
    */
    private addBytes(size: number): void {
        let high = this.high;
        let low = this.low;
        for (let i = 0; i < size; i++) {
            low = (low ^ this.bytes[i]!) >>> 0;
            const lowProduct = low * 435;
            const carry = Math.floor(lowProduct / 4294967296);
            high = (Math.imul(high, 435) + carry + (low << 8)) >>> 0;
            low = lowProduct >>> 0;
        }
        this.high = high;
        this.low = low;
    }
}
