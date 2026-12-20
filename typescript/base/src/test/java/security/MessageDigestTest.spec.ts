import { describe, expect, it } from "vitest";
import { IllegalArgumentException } from "../../../main/java/lang/IllegalArgumentException.js";
import { IndexOutOfBoundsException } from "../../../main/java/lang/IndexOutOfBoundsException.js";
import { DigestException } from "../../../main/java/security/DigestException.js";
import { MessageDigest } from "../../../main/java/security/MessageDigest.js";
import { NoSuchAlgorithmException } from "../../../main/java/security/NoSuchAlgorithmException.js";

/*
Contract tests for `MessageDigest`, the TypeScript emulation of
`java.security.MessageDigest` with SHA-1 (ports of the C++ tests): the hashes
of the test vectors of FIPS 180-4 and of the lengths where the padding takes
another block, the same hash for a message given at once or in pieces, the
reset of `digest` and `reset`, the names of the algorithm, and the checks of
the arguments.
*/

/** The hash of `message` as lowercase hexadecimal text. */
function hashText(digest: MessageDigest, message: Uint8Array, length: number = message.length): string {
    const hash: Uint8Array = new Uint8Array(20);
    digest.update(message, 0, length);
    digest.digest(hash, 0, 20);
    return [...hash].map((value: number) => value.toString(16).padStart(2, "0")).join("");
}

function ascii(text: string): Uint8Array {
    return Uint8Array.from(text, (character: string) => character.charCodeAt(0));
}

describe("MessageDigestTest", () => {
    it("givenTheVectorsOfFips180_whenDigested_thenTheHashesAreTheKnownOnes", () => {
        // 1. Arrange
        const digest: MessageDigest = MessageDigest.getInstance("SHA-1");
        const twoBlocks = "abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq";

        // Action and Assert
        expect(hashText(digest, ascii(""))).toBe("da39a3ee5e6b4b0d3255bfef95601890afd80709");
        expect(hashText(digest, ascii("abc"))).toBe("a9993e364706816aba3e25717850c26c9cd0d89d");
        expect(hashText(digest, ascii(twoBlocks))).toBe("84983e441c3bd26ebaae4aa1f95129e5e54670f1");
    });

    it("givenAMillionBytes_whenGivenInPieces_thenTheHashIsTheKnownOne", () => {
        // 1. Arrange
        const digest: MessageDigest = MessageDigest.getInstance("SHA-1");
        const piece: Uint8Array = new Uint8Array(1000).fill(0x61);

        // Action
        for (let i = 0; i < 999; i++) {
            digest.update(piece, 0, 1000);
        }
        const text: string = hashText(digest, piece);

        // Assert
        expect(text).toBe("34aa973cd4c4daa4f61eeb2bdbad27316534016f");
    });

    it("givenTheLengthsAroundAPaddedBlock_whenDigested_thenTheHashesAreTheKnownOnes", () => {
        // 1. Arrange
        const digest: MessageDigest = MessageDigest.getInstance("SHA-1");
        const message: Uint8Array = Uint8Array.from({ length: 120 }, (_value: unknown, i: number) => i);

        // Action and Assert
        expect(hashText(digest, message, 55)).toBe("8ae2d46729cfe68ff927af5eec9c7d1b66d65ac2");
        expect(hashText(digest, message, 56)).toBe("636e2ec698dac903498e648bd2f3af641d3c88cb");
        expect(hashText(digest, message, 63)).toBe("6d942da0c4392b123528f2905c713a3ce28364bd");
        expect(hashText(digest, message, 64)).toBe("c6138d514ffa2135bfce0ed0b8fac65669917ec7");
        expect(hashText(digest, message, 65)).toBe("69bd728ad6e13cd76ff19751fde427b00e395746");
        expect(hashText(digest, message, 119)).toBe("41c89d06001bab4ab78736b44efe7ce18ce6ae08");
        expect(hashText(digest, message, 120)).toBe("d3dbd653bd8597b7475321b60a36891278e6a04a");
    });

    it("givenAMessageInPieces_whenDigested_thenTheHashIsTheOneOfTheWholeMessage", () => {
        // 1. Arrange
        const digest: MessageDigest = MessageDigest.getInstance("SHA-1");
        const message: Uint8Array = ascii("The quick brown fox jumps over the lazy dog");

        // Action
        digest.update(message, 0, 3);
        digest.update(message[3] ?? 0);
        digest.update(message, 4, 0);
        digest.update(message, 4, 30);
        const text: string = hashText(digest, message.subarray(34), 9);

        // Assert
        expect(text).toBe("2fd4e1c67a2d28fced849ee1bb76e7391b93eb12");

        // Action
        const hash: Uint8Array = digest.digest(message);

        // Assert
        expect(hash.length).toBe(20);
        expect(hash[0]).toBe(0x2f);
        expect(hash[19]).toBe(0x12);
    });

    it("givenBytesGiven_whenReset_thenTheyAreDiscarded", () => {
        // 1. Arrange
        const digest: MessageDigest = MessageDigest.getInstance("SHA-1");
        digest.update(ascii("discarded"));

        // Action
        digest.reset();
        const text: string = hashText(digest, ascii("abc"));

        // Assert
        expect(text).toBe("a9993e364706816aba3e25717850c26c9cd0d89d");
    });

    it("givenTheNamesOfTheJdk_whenAskedFor_thenTheyGiveSha1", () => {
        // 1. Arrange
        const names: string[] = ["SHA-1", "sha-1", "SHA1", "sha"];

        for (const name of names) {
            // Action
            const digest: MessageDigest = MessageDigest.getInstance(name);

            // Assert
            expect(digest.getAlgorithm()).toBe(name);
            expect(digest.getDigestLength()).toBe(20);
        }
        expect(() => MessageDigest.getInstance("MD5")).toThrow(NoSuchAlgorithmException);
        expect(() => MessageDigest.getInstance("SHA-2")).toThrow(NoSuchAlgorithmException);
    });

    it("givenWrongArguments_whenUsed_thenTheyAreRejected", () => {
        // 1. Arrange
        const digest: MessageDigest = MessageDigest.getInstance("SHA-1");
        const bytes: Uint8Array = new Uint8Array(24);

        // Action and Assert
        expect(() => digest.update(bytes, -1, 1)).toThrow(IndexOutOfBoundsException);
        expect(() => digest.update(bytes, 0, -1)).toThrow(IndexOutOfBoundsException);
        expect(() => digest.update(bytes, 20, 5)).toThrow(IllegalArgumentException);
        expect(() => digest.digest(bytes, -1, 20)).toThrow(IllegalArgumentException);
        expect(() => digest.digest(bytes, 10, 20)).toThrow(IllegalArgumentException);
        expect(() => digest.digest(bytes, 0, 19)).toThrow(DigestException);
        expect(digest.digest(bytes, 4, 20)).toBe(20);
        expect(bytes[4]).toBe(0xda);
        expect(bytes[23]).toBe(0x09);
    });
});
