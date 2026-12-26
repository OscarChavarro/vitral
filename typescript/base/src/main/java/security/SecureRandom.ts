import { IllegalStateException } from "../lang/IllegalStateException.js";

/**
Emulation of `java.security.SecureRandom`: random bytes that can not be
guessed, from the generator of the platform (Web Crypto, in Node and in the
browsers).
*/
export class SecureRandom {
    /** The most bytes that `getRandomValues` gives in a call. */
    private static readonly MAXIMUM_REQUEST = 65536;

    /**
    Fills an array with random bytes.
    @throws IllegalStateException if the platform has no generator
    */
    /// BORROW: `bytesRef`: valid during the call
    public nextBytes(bytesRef: Uint8Array): void {
        const generator = (globalThis as { crypto?: { getRandomValues?(bytes: Uint8Array): unknown } }).crypto;
        if (typeof generator?.getRandomValues !== "function") {
            throw new IllegalStateException("There is no source of random bytes");
        }
        for (let i = 0; i < bytesRef.length; i += SecureRandom.MAXIMUM_REQUEST) {
            generator.getRandomValues(bytesRef.subarray(i, i + SecureRandom.MAXIMUM_REQUEST));
        }
    }
}
