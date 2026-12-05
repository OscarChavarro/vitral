import * as fs from "node:fs";
import { existsSync } from "node:fs";
import * as os from "node:os";
import * as path from "node:path";
import { describe, expect, it } from "vitest";
import { ByteArrayInputStream } from "@vitral/base/java/io/ByteArrayInputStream";
import { ByteArrayOutputStream } from "@vitral/base/java/io/ByteArrayOutputStream";
import { EOFException } from "@vitral/base/java/io/EOFException";
import { FileNotFoundException } from "@vitral/base/java/io/FileNotFoundException";
import { PersistenceStatus } from "@vitral/base/vsdk/toolkit/io/PersistenceStatus";
import { FileInputStream } from "../../../../main/java/io/FileInputStream";
import { File } from "../../../../main/java/io/File";
import { FileOutputStream } from "../../../../main/java/io/FileOutputStream";
import { FilePersistenceElement } from "../../../../main/vsdk/toolkit/io/FilePersistenceElement";
import { TemporaryFile } from "../../../java/io/TemporaryFile";

describe("FilePersistenceElementTest", () => {
    // Signed and unsigned values at their limits, in both byte orders

    it("signedAndUnsigned16", () => {
        // 1. Arrange
        const bytes = Uint8Array.of(0xff, 0x7f, 0x00, 0x80, 0xff, 0xff);
        const value = [0];

        // Action
        const firstUnsignedShort = FilePersistenceElement.byteArray2unsignedShortLE(bytes, 0);
        const secondUnsignedShort = FilePersistenceElement.byteArray2unsignedShortLE(bytes, 2);
        const thirdUnsignedShort = FilePersistenceElement.byteArray2unsignedShortLE(bytes, 4);
        const fourthUnsignedShort = FilePersistenceElement.byteArray2unsignedShortBE(bytes, 0);
        const fifthUnsignedShort = FilePersistenceElement.byteArray2unsignedShortBE(bytes, 2);

        const is = new ByteArrayInputStream(bytes);
        const firstStatus = FilePersistenceElement.readInt16LE(is, value);

        // Assert
        expect(firstUnsignedShort).toBe(0x7fff);
        expect(secondUnsignedShort).toBe(0x8000);
        expect(thirdUnsignedShort).toBe(0xffff);
        expect(fourthUnsignedShort).toBe(0xff7f);
        expect(fifthUnsignedShort).toBe(0x0080);
        expect(firstStatus).toBe(PersistenceStatus.PERSISTENCE_OK);
        expect(value[0]).toBe(32767);

        // Action
        const secondStatus = FilePersistenceElement.readInt16LE(is, value);

        // Assert
        expect(secondStatus).toBe(PersistenceStatus.PERSISTENCE_OK);
        expect(value[0]).toBe(-32768);

        // Action
        const thirdStatus = FilePersistenceElement.readUnsignedInt16LE(is, value);

        // Assert
        expect(thirdStatus).toBe(PersistenceStatus.PERSISTENCE_OK);
        expect(value[0]).toBe(65535);

        // Action
        const fourthStatus = FilePersistenceElement.readInt16LE(is, value);

        const be = new ByteArrayInputStream(bytes);

        // Assert
        expect(fourthStatus).toBe(PersistenceStatus.PERSISTENCE_END_OF_STREAM);
        expect(value[0]).toBe(65535);

        // Action
        const fifthStatus = FilePersistenceElement.readInt16BE(be, value);

        // Assert
        expect(fifthStatus).toBe(PersistenceStatus.PERSISTENCE_OK);
        expect(value[0]).toBe(-129);

        // Action
        const sixthStatus = FilePersistenceElement.readUnsignedInt16BE(be, value);

        // Assert
        expect(sixthStatus).toBe(PersistenceStatus.PERSISTENCE_OK);
        expect(value[0]).toBe(0x0080);
    });

    it("signedAndUnsigned32", () => {
        // 1. Arrange
        const bytes = Uint8Array.of(0xff, 0xff, 0xff, 0x7f, 0x00, 0x00, 0x00, 0x80, 0xff, 0xff, 0xff, 0xff);
        const value = [0];
        const bits = [0];

        // Action
        const firstSignedInt = FilePersistenceElement.byteArray2signedIntLE(bytes, 0);
        const secondSignedInt = FilePersistenceElement.byteArray2signedIntLE(bytes, 4);
        const thirdSignedInt = FilePersistenceElement.byteArray2signedIntLE(bytes, 8);
        const firstUnsignedInt = FilePersistenceElement.byteArray2unsignedIntLE(bytes, 8);
        const secondUnsignedInt = FilePersistenceElement.byteArray2unsignedIntLE(bytes, 4);
        const fourthSignedInt = FilePersistenceElement.byteArray2signedIntBE(bytes, 0);
        const thirdUnsignedInt = FilePersistenceElement.byteArray2unsignedIntBE(bytes, 4);

        const is = new ByteArrayInputStream(bytes);
        const firstStatus = FilePersistenceElement.readInt32LE(is, value);

        // Assert
        expect(firstSignedInt).toBe(2147483647);
        expect(secondSignedInt).toBe(-2147483647 - 1);
        expect(thirdSignedInt).toBe(-1);
        expect(firstUnsignedInt).toBe(0xffffffff);
        expect(secondUnsignedInt).toBe(0x80000000);
        expect(fourthSignedInt).toBe(-129);
        expect(thirdUnsignedInt).toBe(0x00000080);
        expect(firstStatus).toBe(PersistenceStatus.PERSISTENCE_OK);
        expect(value[0]).toBe(2147483647);

        // Action
        const secondStatus = FilePersistenceElement.readInt32LE(is, value);
        const thirdStatus = FilePersistenceElement.readUnsignedInt32LE(is, bits);

        // Assert
        expect(secondStatus).toBe(PersistenceStatus.PERSISTENCE_OK);
        expect(value[0]).toBe(-2147483647 - 1);
        expect(thirdStatus).toBe(PersistenceStatus.PERSISTENCE_OK);
        expect(bits[0]).toBe(0xffffffff);

        // Action
        const fourthStatus = FilePersistenceElement.readInt32LE(is, value);

        const be = new ByteArrayInputStream(bytes);
        const fifthStatus = FilePersistenceElement.readInt32BE(be, value);
        const sixthStatus = FilePersistenceElement.readUnsignedInt32BE(be, bits);

        // Assert
        expect(fourthStatus).toBe(PersistenceStatus.PERSISTENCE_END_OF_STREAM);
        expect(fifthStatus).toBe(PersistenceStatus.PERSISTENCE_OK);
        expect(value[0]).toBe(-129);
        expect(sixthStatus).toBe(PersistenceStatus.PERSISTENCE_OK);
        expect(bits[0]).toBe(0x00000080);
    });

    it("bytes", () => {
        // 1. Arrange
        const bytes = Uint8Array.of(0x80, 0x7f);
        const value = [0];

        // Action
        const signedByte = FilePersistenceElement.byteArray2signedByte(bytes, 0);
        const unsignedByte = FilePersistenceElement.byteArray2unsignedByte(bytes, 0);
        const is = new ByteArrayInputStream(bytes);
        const firstStatus = FilePersistenceElement.readInt8(is, value);

        // Assert
        expect(signedByte).toBe(-128);
        expect(unsignedByte).toBe(128);
        expect(firstStatus).toBe(PersistenceStatus.PERSISTENCE_OK);
        expect(value[0]).toBe(-128);

        // Action
        const secondStatus = FilePersistenceElement.readUnsignedInt8(is, value);

        // Assert
        expect(secondStatus).toBe(PersistenceStatus.PERSISTENCE_OK);
        expect(value[0]).toBe(127);

        // Action
        const thirdStatus = FilePersistenceElement.readUnsignedInt8(is, value);
        const fourthStatus = FilePersistenceElement.readInt8(is, null);

        // Assert
        expect(thirdStatus).toBe(PersistenceStatus.PERSISTENCE_END_OF_STREAM);
        expect(fourthStatus).toBe(PersistenceStatus.PERSISTENCE_INVALID_ARGUMENT);
    });

    // Writers and readers agree

    it("writeThenRead", () => {
        // 1. Arrange
        const os = new ByteArrayOutputStream();
        FilePersistenceElement.writeInt32LE(os, -2);
        FilePersistenceElement.writeInt32BE(os, -2);
        FilePersistenceElement.writeUnsignedInt32LE(os, 0xfedcba98);
        FilePersistenceElement.writeUnsignedInt32BE(os, 0xfedcba98);
        FilePersistenceElement.writeUnsignedShortLE(os, 0xbeef);
        FilePersistenceElement.writeUnsignedShortBE(os, 0xbeef);

        const arr = new Uint8Array(4);

        const is = new ByteArrayInputStream(os.toByteArray());
        const value = [0];
        const bits = [0];

        // Action
        FilePersistenceElement.signedInt2byteArrayLE(arr, 0, -2);

        // Assert
        expect(os.size()).toBe(20);
        expect(arr[0]).toBe(0xfe);
        expect(arr[3]).toBe(0xff);

        // Action
        FilePersistenceElement.signedInt2byteArrayBE(arr, 0, -2);
        const firstStatus = FilePersistenceElement.readInt32LE(is, value);

        // Assert
        expect(arr[0]).toBe(0xff);
        expect(arr[3]).toBe(0xfe);
        expect(firstStatus).toBe(PersistenceStatus.PERSISTENCE_OK);
        expect(value[0]).toBe(-2);

        // Action
        const secondStatus = FilePersistenceElement.readInt32BE(is, value);
        const thirdStatus = FilePersistenceElement.readUnsignedInt32LE(is, bits);

        // Assert
        expect(secondStatus).toBe(PersistenceStatus.PERSISTENCE_OK);
        expect(value[0]).toBe(-2);
        expect(thirdStatus).toBe(PersistenceStatus.PERSISTENCE_OK);
        expect(bits[0]).toBe(0xfedcba98);

        // Action
        const fourthStatus = FilePersistenceElement.readUnsignedInt32BE(is, bits);
        const fifthStatus = FilePersistenceElement.readUnsignedInt16LE(is, value);

        // Assert
        expect(fourthStatus).toBe(PersistenceStatus.PERSISTENCE_OK);
        expect(bits[0]).toBe(0xfedcba98);
        expect(fifthStatus).toBe(PersistenceStatus.PERSISTENCE_OK);
        expect(value[0]).toBe(0xbeef);

        // Action
        const sixthStatus = FilePersistenceElement.readUnsignedInt16BE(is, value);

        // Assert
        expect(sixthStatus).toBe(PersistenceStatus.PERSISTENCE_OK);
        expect(value[0]).toBe(0xbeef);
    });

    // Short reads are reported, with the number of bytes read

    it("shortRead", () => {
        // 1. Arrange
        const bytes = Uint8Array.of(1, 2, 3);
        const is = new ByteArrayInputStream(bytes);
        const buffer = Uint8Array.of(9, 9, 9, 9, 9, 9, 9, 9);
        const got = [-1];

        // Action
        const gotStatus = FilePersistenceElement.readBytesChecked(is, buffer, 8, got);

        // Assert
        expect(gotStatus).toBe(PersistenceStatus.PERSISTENCE_END_OF_STREAM);
        expect(got[0]).toBe(3);
        expect(buffer[2]).toBe(3);
        expect(buffer[3]).toBe(9);

        // Action
        const secondStatus = FilePersistenceElement.readBytesChecked(is, null, 1);

        // Assert
        expect(secondStatus).toBe(PersistenceStatus.PERSISTENCE_INVALID_ARGUMENT);
    });

    it("missingFileIsAnError", () => {
        // Action / Assert
        // The C++ port gives streams that are not open; Java and this port throw
        expect(() => new FileInputStream("/nonexistent/vitral/file")).toThrow(FileNotFoundException);

        expect(() => new FileOutputStream("/nonexistent/vitral/file")).toThrow(FileNotFoundException);

        // 1. Arrange
        const file = new TemporaryFile();
        const is = new FileInputStream(file.name());
        is.close();
        const buffer = new Uint8Array(4);

        // Action
        const firstStatus = FilePersistenceElement.readBytesChecked(is, buffer, 4);
        const os = new FileOutputStream(file.name());
        os.close();
        const secondStatus = FilePersistenceElement.writeBytesChecked(os, buffer, 4);
        const thirdStatus = FilePersistenceElement.flushChecked(os);
        const fourthStatus = FilePersistenceElement.closeChecked(os);

        // Assert
        expect(firstStatus).toBe(PersistenceStatus.PERSISTENCE_IO_ERROR);
        expect(secondStatus).toBe(PersistenceStatus.PERSISTENCE_IO_ERROR);
        expect(thirdStatus).toBe(PersistenceStatus.PERSISTENCE_IO_ERROR);
        expect(fourthStatus).toBe(PersistenceStatus.PERSISTENCE_IO_ERROR);
    });

    // A failed write (full device) is reported, not thrown

    it.skipIf(!existsSync("/dev/full"))("writeErrorIsAnError", () => {
        // 1. Arrange
        const os = new FileOutputStream("/dev/full");
        const buffer = new Uint8Array(8192);
        let status: PersistenceStatus = PersistenceStatus.PERSISTENCE_OK;
        for (let i = 0; i < 4 && status === PersistenceStatus.PERSISTENCE_OK; i++) {
            status = FilePersistenceElement.writeBytesChecked(os, buffer, 8192);
        }
        if (status === PersistenceStatus.PERSISTENCE_OK) {
            status = FilePersistenceElement.flushChecked(os);
        }

        // Action
        FilePersistenceElement.closeChecked(os);

        // Assert
        expect(status).toBe(PersistenceStatus.PERSISTENCE_IO_ERROR);
        expect(os.getFD().valid()).toBe(false);
    });

    // Positioning

    it("seekTellSkipLength", () => {
        // 1. Arrange
        const bytes = Uint8Array.of(0, 1, 2, 3, 4, 5, 6, 7, 8, 9);
        const file = new TemporaryFile();
        file.write(bytes);

        const fis = new FileInputStream(file.name());
        const bis = new ByteArrayInputStream(bytes);

        // Action / Assert
        for (const is of [fis, bis]) {
            const where = [-1];
            const total = [-1];
            expect(FilePersistenceElement.streamLength(is, total)).toBe(PersistenceStatus.PERSISTENCE_OK);
            expect(total[0]).toBe(10);
            expect(FilePersistenceElement.seek(is, 6)).toBe(PersistenceStatus.PERSISTENCE_OK);
            const value = [0];
            expect(FilePersistenceElement.readUnsignedInt8(is, value)).toBe(PersistenceStatus.PERSISTENCE_OK);
            expect(value[0]).toBe(6);
            expect(FilePersistenceElement.tell(is, where)).toBe(PersistenceStatus.PERSISTENCE_OK);
            expect(where[0]).toBe(7);
            expect(FilePersistenceElement.skipBytes(is, 2)).toBe(PersistenceStatus.PERSISTENCE_OK);
            expect(FilePersistenceElement.readUnsignedInt8(is, value)).toBe(PersistenceStatus.PERSISTENCE_OK);
            expect(value[0]).toBe(9);
            expect(FilePersistenceElement.skipBytes(is, 1)).toBe(PersistenceStatus.PERSISTENCE_END_OF_STREAM);
            expect(FilePersistenceElement.seek(is, 0)).toBe(PersistenceStatus.PERSISTENCE_OK);
            expect(FilePersistenceElement.readUnsignedInt8(is, value)).toBe(PersistenceStatus.PERSISTENCE_OK);
            expect(value[0]).toBe(0);
            expect(FilePersistenceElement.seek(is, -1)).toBe(PersistenceStatus.PERSISTENCE_INVALID_ARGUMENT);
        }
    });

    it("outputPosition", () => {
        // 1. Arrange
        const file = new TemporaryFile();
        const os = new FileOutputStream(file.name());
        const where = [-1];
        FilePersistenceElement.writeInt32LE(os, 7);

        const bos = new ByteArrayOutputStream();

        // Action
        const firstStatus = FilePersistenceElement.tellOutput(os, where);
        const secondStatus = FilePersistenceElement.seekOutput(os, 1);
        FilePersistenceElement.writeByte(os, 9);

        // Assert
        expect(firstStatus).toBe(PersistenceStatus.PERSISTENCE_OK);
        expect(where[0]).toBe(4);

        expect(secondStatus).toBe(PersistenceStatus.PERSISTENCE_OK);

        // Action
        const thirdStatus = FilePersistenceElement.tellOutput(os, where);
        os.close();

        // Assert
        expect(thirdStatus).toBe(PersistenceStatus.PERSISTENCE_OK);
        expect(where[0]).toBe(2);

        // Action
        const fourthStatus = FilePersistenceElement.tellOutput(os, where);
        FilePersistenceElement.writeUnsignedShortLE(bos, 1);
        const fifthStatus = FilePersistenceElement.tellOutput(bos, where);
        const sixthStatus = FilePersistenceElement.seekOutput(bos, 0);

        // Assert
        expect(fourthStatus).toBe(PersistenceStatus.PERSISTENCE_IO_ERROR);
        expect(fifthStatus).toBe(PersistenceStatus.PERSISTENCE_OK);
        expect(where[0]).toBe(2);
        expect(sixthStatus).toBe(PersistenceStatus.PERSISTENCE_NOT_SEEKABLE);
    });

    // Lines: '\r' dropped, an empty line is not the end, the last line may lack
    // its '\n'

    it("asciiLines", () => {
        // 1. Arrange
        const is = new ByteArrayInputStream(new TextEncoder().encode("first\r\n\nlast"));
        const line = [""];

        // Action
        const firstStatus = FilePersistenceElement.readAsciiLineChecked(is, line);

        // Assert
        expect(firstStatus).toBe(PersistenceStatus.PERSISTENCE_OK);
        expect(line[0]).toBe("first");

        // Action
        const secondStatus = FilePersistenceElement.readAsciiLineChecked(is, line);

        // Assert
        expect(secondStatus).toBe(PersistenceStatus.PERSISTENCE_OK);
        expect(line[0]).toBe("");

        // Action
        const thirdStatus = FilePersistenceElement.readAsciiLineChecked(is, line);

        // Assert
        expect(thirdStatus).toBe(PersistenceStatus.PERSISTENCE_OK);
        expect(line[0]).toBe("last");

        // Action
        const fourthStatus = FilePersistenceElement.readAsciiLineChecked(is, line);
        const fifthStatus = FilePersistenceElement.readAsciiLineChecked(is, null);

        // Assert
        expect(fourthStatus).toBe(PersistenceStatus.PERSISTENCE_END_OF_STREAM);
        expect(line[0]).toBe("last");
        expect(fifthStatus).toBe(PersistenceStatus.PERSISTENCE_INVALID_ARGUMENT);
    });

    // Strings of fixed size: `size` bytes and one more that is skipped

    it("asciiFixedSizeString", () => {
        // 1. Arrange
        const is = new ByteArrayInputStream(new TextEncoder().encode("wheel\0ab\0\0\x07*"));

        // Action
        const firstText = FilePersistenceElement.readAsciiFixedSizeString(is, 5);

        // Assert
        expect(firstText).toBe("wheel");
        expect(is.available()).toBe(6);

        // Action
        const secondText = FilePersistenceElement.readAsciiFixedSizeString(is, 4);
        const readValue = is.read();

        // Assert
        // Padded with null characters
        expect(secondText).toBe("ab\0\0");
        expect(readValue).toBe(42);
    });

    it("asciiFixedSizeStringWithoutSize", () => {
        // 1. Arrange
        const is = new ByteArrayInputStream(Uint8Array.of(1, 2));

        // Action
        const firstText = FilePersistenceElement.readAsciiFixedSizeString(is, 0);
        const secondText = FilePersistenceElement.readAsciiFixedSizeString(is, -1);

        // Assert
        expect(firstText).toBe("");
        expect(secondText).toBe("");
        expect(is.available()).toBe(2);
    });

    // The C++ port reads the bytes after the end of the stream as null
    // characters; Java and this port throw

    it("asciiFixedSizeStringAtTheEndOfTheStream", () => {
        // 1. Arrange
        const is = new ByteArrayInputStream(new TextEncoder().encode("abc"));

        // Action / Assert
        expect(() => FilePersistenceElement.readAsciiFixedSizeString(is, 6)).toThrow(EOFException);

        // Action
        const readValue = is.read();

        // Assert
        expect(readValue).toBe(-1);
    });

    // Numbers and texts written and read in their binary encodings, and the
    // file system helpers

    function ascii(text: string): number[] {
        return [...text].map((c) => c.charCodeAt(0));
    }

    it("given_numbers_when_writingThemInBothByteOrders_then_haveTheirBytesAndAreReadBack", () => {
        // 1. Arrange
        const os = new ByteArrayOutputStream();

        // Action
        FilePersistenceElement.writeSignedShortLE(os, 0x1234);
        FilePersistenceElement.writeSignedShortBE(os, 0x1234);
        FilePersistenceElement.writeInt32LE(os, 0x12345678);
        FilePersistenceElement.writeLongBE(os, 0x01020304);
        FilePersistenceElement.writeFloatLE(os, 1.5);
        FilePersistenceElement.writeFloatBE(os, -2.0);
        FilePersistenceElement.writeInt64LE(os, 0x0102030405060708n);
        FilePersistenceElement.writeDoubleLE(os, 0.1);
        FilePersistenceElement.writeBool(os, true);
        FilePersistenceElement.writeByte(os, 0x80);

        // Assert
        expect([...os.toByteArray()]).toEqual([
            0x34, 0x12, 0x12, 0x34, 0x78, 0x56, 0x34, 0x12, 0x01, 0x02, 0x03, 0x04, 0x00, 0x00, 0xc0, 0x3f, 0xc0, 0x00,
            0x00, 0x00, 0x08, 0x07, 0x06, 0x05, 0x04, 0x03, 0x02, 0x01, 0x9a, 0x99, 0x99, 0x99, 0x99, 0x99, 0xb9, 0x3f,
            0x01, 0x80,
        ]);

        // Action
        const is = new ByteArrayInputStream(os.toByteArray());

        // Assert
        expect(FilePersistenceElement.readSignedShortLE(is)).toBe(0x1234);
        expect(FilePersistenceElement.readSignedShortBE(is)).toBe(0x1234);
        expect(FilePersistenceElement.readLongLE(is)).toBe(0x12345678);
        expect(FilePersistenceElement.readLongBE(is)).toBe(0x01020304);
        expect(FilePersistenceElement.readFloatLE(is)).toBe(1.5);
        expect(FilePersistenceElement.readFloatBE(is)).toBe(-2.0);
        expect(FilePersistenceElement.readLongLE(is)).toBe(0x05060708);
        expect(FilePersistenceElement.readLongLE(is)).toBe(0x01020304);
        expect(FilePersistenceElement.readDoubleLE(is)).toBe(0.1);
        expect(FilePersistenceElement.readByteUnsignedInt(is)).toBe(1);
        expect(FilePersistenceElement.readByteInt(is)).toBe(-128);
    });

    it("given_bytesOfNumbers_when_convertingThem_then_giveTheNumbersInEachByteOrder", () => {
        // 1. Arrange
        const floatBE = Uint8Array.of(0x3f, 0x80, 0x00, 0x00);
        const floatLE = Uint8Array.of(0x00, 0x00, 0x80, 0x3f);
        const doubleBE = Uint8Array.of(0x3f, 0xf0, 0, 0, 0, 0, 0, 0);
        const doubleLE = Uint8Array.of(0, 0, 0, 0, 0, 0, 0xf0, 0x3f);
        const integers = Uint8Array.of(0x01, 0x02, 0x03, 0x04);
        const written = new Uint8Array(8);

        // Action
        FilePersistenceElement.float2byteArrayBE(written, 0, 1.0);
        FilePersistenceElement.float2byteArrayLE(written, 4, 1.0);

        // Assert
        expect(FilePersistenceElement.byteArray2floatBE(floatBE, 0)).toBe(1.0);
        expect(FilePersistenceElement.byteArray2floatLE(floatLE, 0)).toBe(1.0);
        expect(FilePersistenceElement.byteArray2doubleBE(doubleBE, 0)).toBe(1.0);
        expect(FilePersistenceElement.byteArray2doubleLE(doubleLE, 0)).toBe(1.0);
        expect(FilePersistenceElement.byteArray2longBE(integers, 0)).toBe(0x01020304);
        expect(FilePersistenceElement.byteArray2longLE(integers, 0)).toBe(0x04030201);
        expect(FilePersistenceElement.byteArray2signedShortBE(integers, 1)).toBe(0x0203);
        expect(FilePersistenceElement.byteArray2signedShortLE(integers, 1)).toBe(0x0302);
        expect(FilePersistenceElement.readDoubleBE(new ByteArrayInputStream(doubleBE))).toBe(1.0);
        expect([...written]).toEqual([0x3f, 0x80, 0, 0, 0, 0, 0x80, 0x3f]);

        // Action
        FilePersistenceElement.signedShort2byteArrayBE(written, 0, 0x0102);
        FilePersistenceElement.signedShort2byteArrayLE(written, 2, 0x0102);

        // Assert
        expect([...written.subarray(0, 4)]).toEqual([0x01, 0x02, 0x02, 0x01]);
    });

    it("given_textLines_when_readingThem_then_dropTheirEndsAndKeepTheLastLineWithoutEnd", () => {
        // 1. Arrange
        const is = new ByteArrayInputStream(Uint8Array.from([...ascii("first\r\n\nlast "), 0xe9]));

        // Action
        const first = FilePersistenceElement.readAsciiLine(is);
        const empty = FilePersistenceElement.readAsciiLine(is);
        const last = FilePersistenceElement.readAsciiLine(is);

        // Assert
        expect(first).toBe("first");
        expect(empty).toBe("");
        expect(last).toBe("last \u00e9");
    });

    it("given_streamAtItsEnd_when_readingALine_then_throwsEOFException", () => {
        // 1. Arrange
        const is = new ByteArrayInputStream(new Uint8Array(0));

        // Action + Assert
        expect(() => FilePersistenceElement.readAsciiLine(is)).toThrow(EOFException);
        expect(() => FilePersistenceElement.readUtf8Line(is)).toThrow(EOFException);
    });

    it("given_writtenTexts_when_readingThem_then_haveTheirCharacters", () => {
        // 1. Arrange
        const os = new ByteArrayOutputStream();
        FilePersistenceElement.writeUtf8Line(os, "a\u00f1o 5\u20ac");
        FilePersistenceElement.writeUtf8String(os, "\u00f1and\u00fa");
        FilePersistenceElement.writeAsciiString(os, "abc");
        FilePersistenceElement.writeAsciiLine(os, null);
        FilePersistenceElement.writeUtf8Line(os, null);
        os.writeBytes(Uint8Array.of(0xc3, 0xa9, 0x74, 0xc3, 0xa9));
        const is = new ByteArrayInputStream(os.toByteArray());

        // Action
        const utf8Line = FilePersistenceElement.readUtf8Line(is);
        const utf8String = FilePersistenceElement.readUtf8String(is);
        const asciiString = FilePersistenceElement.readAsciiString(is);
        const emptyAsciiLine = FilePersistenceElement.readAsciiLine(is);
        const emptyUtf8Line = FilePersistenceElement.readUtf8Line(is);
        const lastUtf8Line = FilePersistenceElement.readUtf8Line(is);

        // Assert
        expect(utf8Line).toBe("a\u00f1o 5\u20ac");
        expect(utf8String).toBe("\u00f1and\u00fa");
        expect(asciiString).toBe("abc");
        expect(emptyAsciiLine).toBe("");
        expect(emptyUtf8Line).toBe("");
        expect(lastUtf8Line).toBe("\u00e9t\u00e9");
    });

    it("given_stringWithoutItsNullCharacter_when_readingIt_then_throwsEOFException", () => {
        // 1. Arrange
        const text = Uint8Array.from(ascii("abc"));

        // Action + Assert
        expect(() => FilePersistenceElement.readAsciiString(new ByteArrayInputStream(text))).toThrow(EOFException);
        expect(() => FilePersistenceElement.readUtf8String(new ByteArrayInputStream(text))).toThrow(EOFException);
    });

    it("given_bytePairs_when_buildingUtf8Characters_then_onlyTwoByteEncodingsGiveOne", () => {
        // 1. Arrange
        const enye = Uint8Array.of(0xc3, 0xb1);
        const euroStart = Uint8Array.of(0xe2, 0x82);
        const pair = Uint8Array.from(ascii("ab"));

        // Action
        const fromEnye = FilePersistenceElement.buildUtf8Char(enye);
        const fromEuroStart = FilePersistenceElement.buildUtf8Char(euroStart);
        const fromAscii = FilePersistenceElement.buildUtf8Char(pair);

        // Assert
        expect(fromEnye).toBe("\u00f1");
        expect(fromEuroStart).toBeNull();
        expect(fromAscii).toBeNull();
    });

    it("given_separatedTokens_when_readingThem_then_stopAtEachSeparatorNullCharacterAndEnd", () => {
        // 1. Arrange
        const is = new ByteArrayInputStream(
            Uint8Array.from([...ascii("ab c;"), 0xe9, ...ascii(",,e"), 0, ...ascii("f")]),
        );
        const separators = Uint8Array.from(ascii(" ,;"));

        // Action
        // The ';' is out of the first two separators
        const first = FilePersistenceElement.readAsciiToken(is, separators, 1);
        const second = FilePersistenceElement.readAsciiToken(is, separators, 2);
        const empty = FilePersistenceElement.readAsciiToken(is, separators, 2);
        const beforeNull = FilePersistenceElement.readAsciiToken(is, separators, 2);
        const last = FilePersistenceElement.readAsciiToken(is, separators, 2);

        // Assert
        expect(first).toBe("ab");
        expect(second).toBe("c;\u00e9");
        expect(empty).toBe("");
        expect(beforeNull).toBe("e");
        expect(last).toBe("f");
    });

    it("given_separatedTokens_when_readingThemWithAllSeparators_then_throwsEOFExceptionAtTheEnd", () => {
        // 1. Arrange
        const is = new ByteArrayInputStream(Uint8Array.from([...ascii("gh\t"), 0xe9]));
        const separators = Uint8Array.from(ascii(" \t"));

        // Action
        const first = FilePersistenceElement.readAsciiToken(is, separators);

        // Assert
        expect(first).toBe("gh");
        expect(() => FilePersistenceElement.readAsciiToken(is, separators)).toThrow(EOFException);
    });

    // Strings of fixed size: `size` bytes and one more that is skipped

    it("given_fixedSizeStrings_when_readingThem_then_readTheirSizeAndOneMoreByte", () => {
        // 1. Arrange
        const is = new ByteArrayInputStream(Uint8Array.from([...ascii("wheel"), 0, ...ascii("ab"), 0, 0, 7, 42]));

        // Action
        const wheel = FilePersistenceElement.readAsciiFixedSizeString(is, 5);
        // Padded with null characters
        const padded = FilePersistenceElement.readAsciiFixedSizeString(is, 4);
        const withoutSize = FilePersistenceElement.readAsciiFixedSizeString(is, 0);

        // Assert
        expect(wheel).toBe("wheel");
        expect(padded).toBe("ab\0\0");
        expect(withoutSize).toBe("");
        expect(is.read()).toBe(42);
    });

    it("given_fileNames_when_extractingTheirExtensions_then_giveTheTextAfterTheirLastDot", () => {
        // 1. Arrange
        const archive = new File("dir.d/scene.tar.gz");
        const image = new File("image.PNG");
        const withoutDot = new File("README");

        // Action
        const archiveExtension = FilePersistenceElement.extractExtensionFromFile(archive);
        const imageExtension = FilePersistenceElement.extractExtensionFromFile(image);
        const withoutDotExtension = FilePersistenceElement.extractExtensionFromFile(withoutDot);

        // Assert
        expect(archiveExtension).toBe("gz");
        expect(imageExtension).toBe("PNG");
        expect(withoutDotExtension).toBe("README");
    });

    it("given_directoryNames_when_checkingThem_then_createTheMissingOnesAndRejectFiles", () => {
        // 1. Arrange
        const temporary = fs.mkdtempSync(path.join(os.tmpdir(), "vitral-"));
        const missing = path.join(temporary, "a", "b");
        const file = path.join(temporary, "file");
        fs.writeFileSync(file, "x");

        try {
            // Action
            const missingAccepted = FilePersistenceElement.checkDirectory(missing);
            const existingAccepted = FilePersistenceElement.checkDirectory(temporary);
            const fileAccepted = FilePersistenceElement.checkDirectory(file);
            const emptyAccepted = FilePersistenceElement.checkDirectory("");

            // Assert
            expect(missingAccepted).toBe(true);
            expect(fs.statSync(missing).isDirectory()).toBe(true);
            expect(existingAccepted).toBe(true);
            expect(fileAccepted).toBe(false);
            expect(emptyAccepted).toBe(false);
        } finally {
            fs.rmSync(temporary, { recursive: true, force: true });
        }
    });
});
