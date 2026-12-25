import { IllegalArgumentException } from "../lang/IllegalArgumentException.js";
import { IndexOutOfBoundsException } from "../lang/IndexOutOfBoundsException.js";
import { DigestException } from "./DigestException.js";
import { NoSuchAlgorithmException } from "./NoSuchAlgorithmException.js";

/**
Emulation of `java.security.MessageDigest`: the hash of the bytes given to
`update`, made by the algorithm that `getInstance` names. As in Java,
`digest` gives the hash and resets the digest, so that it can be used again,
and each algorithm is a subclass that implements the `engine` methods (those
of Java's `MessageDigestSpi`).

Deviations from Java: the only algorithm is SHA-1 (named `SHA-1`, `SHA1` or
`SHA`, in any case, as in the JDK), without providers or `clone`; the bytes
are those of a `Uint8Array`, and `update` of a number takes its 8 low bits.
A negative offset or length throws `IndexOutOfBoundsException` (Java throws
its subclass `ArrayIndexOutOfBoundsException`).

TypeScript port note: `_Sha1MessageDigest` is in this module, after
`MessageDigest`. In a module of its own it would import this one to extend
`MessageDigest` while this one imports it for `getInstance`, and that cycle
would evaluate it before `MessageDigest` exists.
*/
export abstract class MessageDigest {
    private readonly algorithm: string;

    protected constructor(algorithm: string) {
        this.algorithm = algorithm;
    }

    /**
    @param algorithm the name of the algorithm
    @return a new digest
    @throws NoSuchAlgorithmException if no algorithm has that name
    */
    /// OWN (return): new object; the caller owns it
    public static getInstance(algorithm: string): MessageDigest {
        const name: string = algorithm.toUpperCase();
        if (name === "SHA-1" || name === "SHA1" || name === "SHA") {
            return new _Sha1MessageDigest(algorithm);
        }
        throw new NoSuchAlgorithmException(`${algorithm} MessageDigest not available`);
    }

    protected abstract engineGetDigestLength(): number;

    protected abstract engineUpdate(input: number): void;
    /// BORROW: `inputRef`: valid during the call
    protected abstract engineUpdate(inputRef: Uint8Array, offset: number, length: number): void;

    /**
    Writes the hash and resets the digest.
    @return the number of bytes written
    @throws DigestException if `length` is shorter than the hash
    */
    /// BORROW: `outputRef`: valid during the call
    protected abstract engineDigest(outputRef: Uint8Array, offset: number, length: number): number;

    protected abstract engineReset(): void;

    /**
    @return the name given to `getInstance`
    */
    public getAlgorithm(): string {
        return this.algorithm;
    }

    /**
    @return the length of the hash, in bytes
    */
    public getDigestLength(): number {
        return this.engineGetDigestLength();
    }

    public update(input: number): void;
    /**
    Adds the bytes from `offset` to `offset + length - 1` of `inputRef`, all of
    them by default.
    @throws IndexOutOfBoundsException if `offset` or `length` is negative
    @throws IllegalArgumentException if the range is not inside `inputRef`
    */
    /// BORROW: `inputRef`: valid during the call
    public update(inputRef: Uint8Array, offset?: number, length?: number): void;
    public update(input: number | Uint8Array, offset = 0, length?: number): void {
        if (typeof input === "number") {
            this.engineUpdate(input & 0xff);
            return;
        }
        const count: number = length ?? input.length - offset;
        if (offset < 0 || count < 0) {
            throw new IndexOutOfBoundsException("offset or length is negative");
        }
        if (input.length - offset < count) {
            throw new IllegalArgumentException("Input buffer too short");
        }
        this.engineUpdate(input, offset, count);
    }

    /**
    @return the hash of the bytes given since the last reset, after it resets
    the digest
    */
    public digest(): Uint8Array;
    /**
    @return the hash of the bytes given since the last reset and of `input`,
    after it resets the digest
    */
    public digest(input: Uint8Array): Uint8Array;
    /**
    Writes the hash of the bytes given since the last reset in `outputRef`, from
    `offset`, and resets the digest.
    @param length the space for the hash in `outputRef`
    @return the length of the hash
    @throws IllegalArgumentException if `offset` or `length` is negative, or
    the range is not inside `outputRef`
    @throws DigestException if `length` is shorter than the hash
    */
    /// BORROW: `outputRef`: valid during the call
    public digest(outputRef: Uint8Array, offset: number, length: number): number;
    public digest(bytes?: Uint8Array, offset?: number, length?: number): Uint8Array | number {
        if (bytes === undefined || offset === undefined || length === undefined) {
            if (bytes !== undefined) {
                this.update(bytes);
            }
            const hash: Uint8Array = new Uint8Array(this.engineGetDigestLength());
            this.engineDigest(hash, 0, hash.length);
            return hash;
        }
        if (offset < 0 || length < 0) {
            throw new IllegalArgumentException("offset or len is less than 0");
        }
        if (bytes.length - offset < length) {
            throw new IllegalArgumentException("Output buffer too small for specified offset and length");
        }
        return this.engineDigest(bytes, offset, length);
    }

    /**
    Discards the bytes given since the last reset.
    */
    public reset(): void {
        this.engineReset();
    }
}

/**
The SHA-1 of FIPS 180-4, a hash of 160 bits (internal to `MessageDigest`, as
`sun.security.provider.SHA` of the JDK): the message, padded to a whole
number of blocks of 64 bytes, changes the five words of the hash one block at
a time.
*/
class _Sha1MessageDigest extends MessageDigest {
    public static readonly DIGEST_LENGTH = 20;

    // The five words of the hash of the blocks processed
    private readonly state: Uint32Array = new Uint32Array(5);
    // The bytes of the block that is not complete yet
    private readonly block: Uint8Array = new Uint8Array(64);
    private blockLength = 0;
    // The number of bytes given since the last reset, in two words
    private byteCountLow = 0;
    private byteCountHigh = 0;
    // The message schedule of the block that is processed
    private readonly schedule: Uint32Array = new Uint32Array(80);

    public constructor(algorithm: string) {
        super(algorithm);
        this.engineReset();
    }

    private static rotateLeft(value: number, distance: number): number {
        return ((value << distance) | (value >>> (32 - distance))) >>> 0;
    }

    private static putWord(bytes: Uint8Array, offset: number, value: number): void {
        bytes[offset] = (value >>> 24) & 0xff;
        bytes[offset + 1] = (value >>> 16) & 0xff;
        bytes[offset + 2] = (value >>> 8) & 0xff;
        bytes[offset + 3] = value & 0xff;
    }

    protected engineGetDigestLength(): number {
        return _Sha1MessageDigest.DIGEST_LENGTH;
    }

    private appendToBlock(value: number): void {
        this.block[this.blockLength] = value;
        this.blockLength++;
        if (this.blockLength === 64) {
            this.processBlock(this.block, 0);
            this.blockLength = 0;
        }
    }

    /// BORROW: `bytesRef`: valid during the call
    private processBlock(bytesRef: Uint8Array, offset: number): void {
        const schedule: Uint32Array = this.schedule;
        for (let t = 0; t < 16; t++) {
            const index: number = offset + 4 * t;
            schedule[t] =
                ((bytesRef[index] ?? 0) << 24) |
                ((bytesRef[index + 1] ?? 0) << 16) |
                ((bytesRef[index + 2] ?? 0) << 8) |
                (bytesRef[index + 3] ?? 0);
        }
        for (let t = 16; t < 80; t++) {
            schedule[t] = _Sha1MessageDigest.rotateLeft(
                (schedule[t - 3] ?? 0) ^ (schedule[t - 8] ?? 0) ^ (schedule[t - 14] ?? 0) ^ (schedule[t - 16] ?? 0),
                1,
            );
        }

        const state: Uint32Array = this.state;
        let a: number = state[0] ?? 0;
        let b: number = state[1] ?? 0;
        let c: number = state[2] ?? 0;
        let d: number = state[3] ?? 0;
        let e: number = state[4] ?? 0;
        for (let t = 0; t < 80; t++) {
            let f: number;
            let k: number;
            if (t < 20) {
                f = (b & c) | (~b & d);
                k = 0x5a827999;
            } else if (t < 40) {
                f = b ^ c ^ d;
                k = 0x6ed9eba1;
            } else if (t < 60) {
                f = (b & c) | (b & d) | (c & d);
                k = 0x8f1bbcdc;
            } else {
                f = b ^ c ^ d;
                k = 0xca62c1d6;
            }
            const temporary: number = (_Sha1MessageDigest.rotateLeft(a, 5) + f + e + k + (schedule[t] ?? 0)) >>> 0;
            e = d;
            d = c;
            c = _Sha1MessageDigest.rotateLeft(b, 30);
            b = a;
            a = temporary;
        }
        state[0] = (state[0] ?? 0) + a;
        state[1] = (state[1] ?? 0) + b;
        state[2] = (state[2] ?? 0) + c;
        state[3] = (state[3] ?? 0) + d;
        state[4] = (state[4] ?? 0) + e;
    }

    protected engineUpdate(input: number): void;
    /// BORROW: `inputRef`: valid during the call
    protected engineUpdate(inputRef: Uint8Array, offset: number, length: number): void;
    protected engineUpdate(input: number | Uint8Array, offset = 0, length = 1): void {
        if (typeof input === "number") {
            this.engineUpdate(Uint8Array.of(input), 0, 1);
            return;
        }
        const previousLow: number = this.byteCountLow;
        this.byteCountLow = (this.byteCountLow + length) >>> 0;
        if (this.byteCountLow < previousLow) {
            this.byteCountHigh = (this.byteCountHigh + 1) >>> 0;
        }

        let index: number = offset;
        const end: number = offset + length;
        while (index < end) {
            if (this.blockLength === 0 && end - index >= 64) {
                this.processBlock(input, index);
                index += 64;
            } else {
                this.appendToBlock(input[index] ?? 0);
                index++;
            }
        }
    }

    /// BORROW: `outputRef`: valid during the call
    protected engineDigest(outputRef: Uint8Array, offset: number, length: number): number {
        if (length < _Sha1MessageDigest.DIGEST_LENGTH) {
            throw new DigestException("Length must be at least 20 for SHA-1 digests");
        }

        const bitCountHigh: number = ((this.byteCountHigh << 3) | (this.byteCountLow >>> 29)) >>> 0;
        const bitCountLow: number = (this.byteCountLow << 3) >>> 0;
        this.appendToBlock(0x80);
        while (this.blockLength !== 56) {
            this.appendToBlock(0);
        }
        _Sha1MessageDigest.putWord(this.block, 56, bitCountHigh);
        _Sha1MessageDigest.putWord(this.block, 60, bitCountLow);
        this.processBlock(this.block, 0);

        for (let i = 0; i < 5; i++) {
            _Sha1MessageDigest.putWord(outputRef, offset + 4 * i, this.state[i] ?? 0);
        }
        this.engineReset();
        return _Sha1MessageDigest.DIGEST_LENGTH;
    }

    protected engineReset(): void {
        this.state[0] = 0x67452301;
        this.state[1] = 0xefcdab89;
        this.state[2] = 0x98badcfe;
        this.state[3] = 0x10325476;
        this.state[4] = 0xc3d2e1f0;
        this.blockLength = 0;
        this.byteCountLow = 0;
        this.byteCountHigh = 0;
    }
}
