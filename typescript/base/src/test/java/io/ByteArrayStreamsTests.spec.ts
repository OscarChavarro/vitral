import { describe, expect, it } from "vitest";
import { ByteArrayInputStream } from "java/io/ByteArrayInputStream.js";
import { ByteArrayOutputStream } from "java/io/ByteArrayOutputStream.js";

describe("ByteArrayStreamsTests", () => {
    it("inputReadsWithoutCopying", () => {
        const bytes = Uint8Array.of(10, 20, 30, 40, 50);
        const is = new ByteArrayInputStream(bytes, 1, 3);
        expect(is.available()).toBe(3);
        expect(is.read()).toBe(20);
        bytes[2] = 31;
        expect(is.read()).toBe(31);
        is.mark(0);
        expect(is.read()).toBe(40);
        expect(is.read()).toBe(-1);
        is.reset();
        expect(is.read()).toBe(40);
        expect(is.skip(5)).toBe(0);
    });

    it("inputBlockReads", () => {
        const is = new ByteArrayInputStream(Uint8Array.of(1, 2, 3));
        const buffer = new Uint8Array(4);
        expect(is.readBytes(buffer, 1, 2)).toBe(2);
        expect(buffer[1]).toBe(1);
        expect(is.readBytes(buffer, 0, 4)).toBe(1);
        expect(buffer[0]).toBe(3);
        expect(is.readBytes(buffer, 0, 4)).toBe(-1);
        // As in Java, closing has no effect
        is.close();
        expect(is.read()).toBe(-1);
    });

    it("outputGrows", () => {
        const os = new ByteArrayOutputStream(1);
        const block = new Uint8Array(100);
        for (let i = 0; i < 100; i++) {
            block[i] = i;
        }
        os.write(7);
        os.writeBytes(block, 10, 90);
        expect(os.size()).toBe(91);
        expect(os.toByteArray()[0]).toBe(7);
        expect(os.toByteArray()[1]).toBe(10);
        expect(os.toByteArray()[90]).toBe(99);
        os.reset();
        expect(os.size()).toBe(0);
    });
});
