import * as fs from "node:fs";
import * as os from "node:os";
import * as path from "node:path";
import { describe, expect, it } from "vitest";
import { ByteArrayInputStream } from "@vitral/base/java/io/ByteArrayInputStream";
import { ByteArrayOutputStream } from "@vitral/base/java/io/ByteArrayOutputStream";
import { EOFException } from "@vitral/base/java/io/EOFException";
import { IOException } from "@vitral/base/java/io/IOException";
import type { PersistenceElement } from "@vitral/base/vsdk/toolkit/io/PersistenceElement";
import { PersistenceLabel } from "@vitral/base/vsdk/toolkit/io/PersistenceLabel";
import { FilePersistenceElement } from "../../../../main/vsdk/toolkit/io/FilePersistenceElement";

// Port of java/base/src/test/vsdk/toolkit/io/PersistenceElementContractTest.java

const SAMPLE_SIZE = 1 + 2 + 2 + 4 + 4 + 8 + 8 + 4 + 4 + 8 + 8 + 1 + 5 + 8;

function writeSample(out: PersistenceElement): void {
    out.writeInt8(-2);
    out.writeInt16LE(0x1234);
    out.writeInt16BE(0x1234);
    out.writeInt32LE(0x12345678);
    out.writeInt32BE(0x12345678);
    out.writeInt64LE(0x0102030405060708n);
    out.writeInt64BE(0x0102030405060708n);
    out.writeFloat32LE(1.5);
    out.writeFloat32BE(-2.0);
    out.writeFloat64LE(0.1);
    out.writeFloat64BE(-0.25);
    out.writeBoolean(true);
    out.writeAsciiString("name");
    out.writeUtf8Line("ñandú");
}

function expectSample(input: PersistenceElement): void {
    expect(input.readInt8()).toBe(-2);
    expect(input.readUInt16LE()).toBe(0x1234);
    expect(input.readInt16BE()).toBe(0x1234);
    expect(input.readInt32LE()).toBe(0x12345678);
    expect(input.readUInt32BE()).toBe(0x12345678);
    expect(input.readInt64LE()).toBe(0x0102030405060708n);
    expect(input.readInt64BE()).toBe(0x0102030405060708n);
    expect(input.readFloat32LE()).toBe(1.5);
    expect(input.readFloat32BE()).toBe(-2.0);
    expect(input.readFloat64LE()).toBe(0.1);
    expect(input.readFloat64BE()).toBe(-0.25);
    expect(input.readBoolean()).toBe(true);
    expect(input.readAsciiString()).toBe("name");
    expect(input.readUtf8Line()).toBe("ñandú");
}

describe("PersistenceElementContractTest", () => {
    it("given_aFile_when_writingAndReadingTheSample_then_readsItBackAndSeeks", () => {
        // 1. Arrange
        const folder = fs.mkdtempSync(path.join(os.tmpdir(), "vitral-persistence-"));
        const fileName = path.join(folder, "sample.bin");
        try {
            const out = FilePersistenceElement.open(fileName, "write");
            writeSample(out);
            expect(out.position()).toBe(SAMPLE_SIZE);
            out.close();

            // Action
            const input = FilePersistenceElement.open(fileName);

            // Assert
            expect(input.isSeekable()).toBe(true);
            expect(input.length()).toBe(SAMPLE_SIZE);
            expectSample(input);
            expect(input.position()).toBe(SAMPLE_SIZE);
            input.seek(1);
            expect(input.readInt16LE()).toBe(0x1234);
            input.skip(2);
            expect(input.readInt32LE()).toBe(0x12345678);
            expect(input.position()).toBe(9);
            input.close();
        } finally {
            fs.rmSync(folder, { recursive: true, force: true });
        }
    });

    it("given_streams_when_writingAndReadingTheSample_then_countPositions", () => {
        // 1. Arrange
        const bytes = new ByteArrayOutputStream();
        const out = new FilePersistenceElement(bytes);
        writeSample(out);
        out.close();

        // Action
        const input = FilePersistenceElement.ofBytes(bytes.toByteArray());

        // Assert
        expect(input.isSeekable()).toBe(true);
        expect(input.length()).toBe(SAMPLE_SIZE);
        expectSample(input);

        // Action
        const wrapped = new FilePersistenceElement(new ByteArrayInputStream(bytes.toByteArray()));
        wrapped.skip(1);

        // Assert
        expect(wrapped.position()).toBe(1);
        expect(wrapped.readUInt16LE()).toBe(0x1234);
    });

    it("given_shortData_when_readingPastTheirEnd_then_throwEOFException", () => {
        // 1. Arrange
        const input = FilePersistenceElement.ofBytes(Uint8Array.of(1, 2, 3));

        // Action / Assert
        expect(() => input.readInt32LE()).toThrow(EOFException);
        input.seek(2);
        expect(() => input.skip(5)).toThrow(EOFException);
        expect(input.position()).toBe(3);
        expect(() => input.seek(4)).toThrow(EOFException);
        expect(() => new FilePersistenceElement().readInt8()).toThrow(IOException);
    });

    it("given_paddedNames_when_readingFixedSizeStrings_then_dropThePadding", () => {
        // 1. Arrange
        const text = "stand\0\0\0run\r\na,b";
        const input = FilePersistenceElement.ofBytes(Uint8Array.from(text, (c) => c.charCodeAt(0)));

        // Action / Assert
        expect(input.readFixedSizeAsciiString(8)).toBe("stand");
        expect(input.readAsciiLine()).toBe("run");
        expect(input.readAsciiToken(Uint8Array.of(",".charCodeAt(0)))).toBe("a");
        expect(input.position()).toBe(15);
    });

    it("given_theFileElement_when_usingLabels_then_ignoresThem", () => {
        // 1. Arrange
        const input = FilePersistenceElement.ofBytes(new Uint8Array(4));

        // Action
        const label = input.startLabel(Object, "value");
        input.readInt32LE();
        input.endLabel(label);

        // Assert
        expect(label).toBe(PersistenceLabel.NONE);
        expect(input.position()).toBe(4);
    });
});
