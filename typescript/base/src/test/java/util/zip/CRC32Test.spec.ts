import { describe, expect, it } from "vitest";
import { ArrayIndexOutOfBoundsException } from "../../../../main/java/lang/ArrayIndexOutOfBoundsException.js";
import { CRC32 } from "../../../../main/java/util/zip/CRC32.js";

/* The expected values are the ones that JDK 17 gives. */

describe("CRC32Test", () => {
    it("given_bytes_when_updating_then_theirChecksum", () => {
        // 1. Arrange
        const digits = new TextEncoder().encode("123456789");
        const whole = new CRC32();
        const pieces = new CRC32();

        // Action
        whole.update(digits);
        pieces.update(digits, 0, 4);
        pieces.update(digits, 4, 5);

        // Assert
        expect(whole.getValue()).toBe(0xcbf43926);
        expect(pieces.getValue()).toBe(0xcbf43926);
    });

    it("given_anInt_when_updatingAfterAReset_then_onlyItsLowestByteCounts", () => {
        const checksum = new CRC32();
        checksum.update(7);
        checksum.reset();
        expect(checksum.getValue()).toBe(0);
        checksum.update(0x161);
        expect(checksum.getValue()).toBe(0xe8b7be43);
    });

    it("given_aWrongRange_when_updating_then_theExceptionOfJava", () => {
        const checksum = new CRC32();
        expect(() => checksum.update(new Uint8Array(1), -1, 1)).toThrow(ArrayIndexOutOfBoundsException);
        expect(() => checksum.update(new Uint8Array(1), 0, 2)).toThrow(ArrayIndexOutOfBoundsException);
    });
});
