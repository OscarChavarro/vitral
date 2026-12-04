import { existsSync } from "node:fs";
import { describe, expect, it } from "vitest";
import { ByteArrayInputStream } from "@vitral/base/java/io/ByteArrayInputStream";
import { ByteArrayOutputStream } from "@vitral/base/java/io/ByteArrayOutputStream";
import { EOFException } from "@vitral/base/java/io/EOFException";
import { FileNotFoundException } from "@vitral/base/java/io/FileNotFoundException";
import { PersistenceStatus } from "@vitral/base/vsdk/toolkit/io/PersistenceStatus";
import { FileInputStream } from "../../../../main/java/io/FileInputStream";
import { FileOutputStream } from "../../../../main/java/io/FileOutputStream";
import { PersistenceElement } from "../../../../main/vsdk/toolkit/io/PersistenceElement";
import { TemporaryFile } from "../../../java/io/TemporaryFile";

describe("PersistenceElementTest", () => {
    // Signed and unsigned values at their limits, in both byte orders

    it("signedAndUnsigned16", () => {
        // 1. Arrange
        const bytes = Uint8Array.of(0xff, 0x7f, 0x00, 0x80, 0xff, 0xff);
        const value = [0];

        // Action
        const firstUnsignedShort = PersistenceElement.byteArray2unsignedShortLE(bytes, 0);
        const secondUnsignedShort = PersistenceElement.byteArray2unsignedShortLE(bytes, 2);
        const thirdUnsignedShort = PersistenceElement.byteArray2unsignedShortLE(bytes, 4);
        const fourthUnsignedShort = PersistenceElement.byteArray2unsignedShortBE(bytes, 0);
        const fifthUnsignedShort = PersistenceElement.byteArray2unsignedShortBE(bytes, 2);

        const is = new ByteArrayInputStream(bytes);
        const firstStatus = PersistenceElement.readInt16LE(is, value);

        // Assert
        expect(firstUnsignedShort).toBe(0x7fff);
        expect(secondUnsignedShort).toBe(0x8000);
        expect(thirdUnsignedShort).toBe(0xffff);
        expect(fourthUnsignedShort).toBe(0xff7f);
        expect(fifthUnsignedShort).toBe(0x0080);
        expect(firstStatus).toBe(PersistenceStatus.PERSISTENCE_OK);
        expect(value[0]).toBe(32767);

        // Action
        const secondStatus = PersistenceElement.readInt16LE(is, value);

        // Assert
        expect(secondStatus).toBe(PersistenceStatus.PERSISTENCE_OK);
        expect(value[0]).toBe(-32768);

        // Action
        const thirdStatus = PersistenceElement.readUnsignedInt16LE(is, value);

        // Assert
        expect(thirdStatus).toBe(PersistenceStatus.PERSISTENCE_OK);
        expect(value[0]).toBe(65535);

        // Action
        const fourthStatus = PersistenceElement.readInt16LE(is, value);

        const be = new ByteArrayInputStream(bytes);

        // Assert
        expect(fourthStatus).toBe(PersistenceStatus.PERSISTENCE_END_OF_STREAM);
        expect(value[0]).toBe(65535);

        // Action
        const fifthStatus = PersistenceElement.readInt16BE(be, value);

        // Assert
        expect(fifthStatus).toBe(PersistenceStatus.PERSISTENCE_OK);
        expect(value[0]).toBe(-129);

        // Action
        const sixthStatus = PersistenceElement.readUnsignedInt16BE(be, value);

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
        const firstSignedInt = PersistenceElement.byteArray2signedIntLE(bytes, 0);
        const secondSignedInt = PersistenceElement.byteArray2signedIntLE(bytes, 4);
        const thirdSignedInt = PersistenceElement.byteArray2signedIntLE(bytes, 8);
        const firstUnsignedInt = PersistenceElement.byteArray2unsignedIntLE(bytes, 8);
        const secondUnsignedInt = PersistenceElement.byteArray2unsignedIntLE(bytes, 4);
        const fourthSignedInt = PersistenceElement.byteArray2signedIntBE(bytes, 0);
        const thirdUnsignedInt = PersistenceElement.byteArray2unsignedIntBE(bytes, 4);

        const is = new ByteArrayInputStream(bytes);
        const firstStatus = PersistenceElement.readInt32LE(is, value);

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
        const secondStatus = PersistenceElement.readInt32LE(is, value);
        const thirdStatus = PersistenceElement.readUnsignedInt32LE(is, bits);

        // Assert
        expect(secondStatus).toBe(PersistenceStatus.PERSISTENCE_OK);
        expect(value[0]).toBe(-2147483647 - 1);
        expect(thirdStatus).toBe(PersistenceStatus.PERSISTENCE_OK);
        expect(bits[0]).toBe(0xffffffff);

        // Action
        const fourthStatus = PersistenceElement.readInt32LE(is, value);

        const be = new ByteArrayInputStream(bytes);
        const fifthStatus = PersistenceElement.readInt32BE(be, value);
        const sixthStatus = PersistenceElement.readUnsignedInt32BE(be, bits);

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
        const signedByte = PersistenceElement.byteArray2signedByte(bytes, 0);
        const unsignedByte = PersistenceElement.byteArray2unsignedByte(bytes, 0);
        const is = new ByteArrayInputStream(bytes);
        const firstStatus = PersistenceElement.readInt8(is, value);

        // Assert
        expect(signedByte).toBe(-128);
        expect(unsignedByte).toBe(128);
        expect(firstStatus).toBe(PersistenceStatus.PERSISTENCE_OK);
        expect(value[0]).toBe(-128);

        // Action
        const secondStatus = PersistenceElement.readUnsignedInt8(is, value);

        // Assert
        expect(secondStatus).toBe(PersistenceStatus.PERSISTENCE_OK);
        expect(value[0]).toBe(127);

        // Action
        const thirdStatus = PersistenceElement.readUnsignedInt8(is, value);
        const fourthStatus = PersistenceElement.readInt8(is, null);

        // Assert
        expect(thirdStatus).toBe(PersistenceStatus.PERSISTENCE_END_OF_STREAM);
        expect(fourthStatus).toBe(PersistenceStatus.PERSISTENCE_INVALID_ARGUMENT);
    });

    // Writers and readers agree

    it("writeThenRead", () => {
        // 1. Arrange
        const os = new ByteArrayOutputStream();
        PersistenceElement.writeInt32LE(os, -2);
        PersistenceElement.writeInt32BE(os, -2);
        PersistenceElement.writeUnsignedInt32LE(os, 0xfedcba98);
        PersistenceElement.writeUnsignedInt32BE(os, 0xfedcba98);
        PersistenceElement.writeUnsignedShortLE(os, 0xbeef);
        PersistenceElement.writeUnsignedShortBE(os, 0xbeef);

        const arr = new Uint8Array(4);

        const is = new ByteArrayInputStream(os.toByteArray());
        const value = [0];
        const bits = [0];

        // Action
        PersistenceElement.signedInt2byteArrayLE(arr, 0, -2);

        // Assert
        expect(os.size()).toBe(20);
        expect(arr[0]).toBe(0xfe);
        expect(arr[3]).toBe(0xff);

        // Action
        PersistenceElement.signedInt2byteArrayBE(arr, 0, -2);
        const firstStatus = PersistenceElement.readInt32LE(is, value);

        // Assert
        expect(arr[0]).toBe(0xff);
        expect(arr[3]).toBe(0xfe);
        expect(firstStatus).toBe(PersistenceStatus.PERSISTENCE_OK);
        expect(value[0]).toBe(-2);

        // Action
        const secondStatus = PersistenceElement.readInt32BE(is, value);
        const thirdStatus = PersistenceElement.readUnsignedInt32LE(is, bits);

        // Assert
        expect(secondStatus).toBe(PersistenceStatus.PERSISTENCE_OK);
        expect(value[0]).toBe(-2);
        expect(thirdStatus).toBe(PersistenceStatus.PERSISTENCE_OK);
        expect(bits[0]).toBe(0xfedcba98);

        // Action
        const fourthStatus = PersistenceElement.readUnsignedInt32BE(is, bits);
        const fifthStatus = PersistenceElement.readUnsignedInt16LE(is, value);

        // Assert
        expect(fourthStatus).toBe(PersistenceStatus.PERSISTENCE_OK);
        expect(bits[0]).toBe(0xfedcba98);
        expect(fifthStatus).toBe(PersistenceStatus.PERSISTENCE_OK);
        expect(value[0]).toBe(0xbeef);

        // Action
        const sixthStatus = PersistenceElement.readUnsignedInt16BE(is, value);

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
        const gotStatus = PersistenceElement.readBytesChecked(is, buffer, 8, got);

        // Assert
        expect(gotStatus).toBe(PersistenceStatus.PERSISTENCE_END_OF_STREAM);
        expect(got[0]).toBe(3);
        expect(buffer[2]).toBe(3);
        expect(buffer[3]).toBe(9);

        // Action
        const secondStatus = PersistenceElement.readBytesChecked(is, null, 1);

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
        const firstStatus = PersistenceElement.readBytesChecked(is, buffer, 4);
        const os = new FileOutputStream(file.name());
        os.close();
        const secondStatus = PersistenceElement.writeBytesChecked(os, buffer, 4);
        const thirdStatus = PersistenceElement.flushChecked(os);
        const fourthStatus = PersistenceElement.closeChecked(os);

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
            status = PersistenceElement.writeBytesChecked(os, buffer, 8192);
        }
        if (status === PersistenceStatus.PERSISTENCE_OK) {
            status = PersistenceElement.flushChecked(os);
        }

        // Action
        PersistenceElement.closeChecked(os);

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
            expect(PersistenceElement.streamLength(is, total)).toBe(PersistenceStatus.PERSISTENCE_OK);
            expect(total[0]).toBe(10);
            expect(PersistenceElement.seek(is, 6)).toBe(PersistenceStatus.PERSISTENCE_OK);
            const value = [0];
            expect(PersistenceElement.readUnsignedInt8(is, value)).toBe(PersistenceStatus.PERSISTENCE_OK);
            expect(value[0]).toBe(6);
            expect(PersistenceElement.tell(is, where)).toBe(PersistenceStatus.PERSISTENCE_OK);
            expect(where[0]).toBe(7);
            expect(PersistenceElement.skipBytes(is, 2)).toBe(PersistenceStatus.PERSISTENCE_OK);
            expect(PersistenceElement.readUnsignedInt8(is, value)).toBe(PersistenceStatus.PERSISTENCE_OK);
            expect(value[0]).toBe(9);
            expect(PersistenceElement.skipBytes(is, 1)).toBe(PersistenceStatus.PERSISTENCE_END_OF_STREAM);
            expect(PersistenceElement.seek(is, 0)).toBe(PersistenceStatus.PERSISTENCE_OK);
            expect(PersistenceElement.readUnsignedInt8(is, value)).toBe(PersistenceStatus.PERSISTENCE_OK);
            expect(value[0]).toBe(0);
            expect(PersistenceElement.seek(is, -1)).toBe(PersistenceStatus.PERSISTENCE_INVALID_ARGUMENT);
        }
    });

    it("outputPosition", () => {
        // 1. Arrange
        const file = new TemporaryFile();
        const os = new FileOutputStream(file.name());
        const where = [-1];
        PersistenceElement.writeInt32LE(os, 7);

        const bos = new ByteArrayOutputStream();

        // Action
        const firstStatus = PersistenceElement.tellOutput(os, where);
        const secondStatus = PersistenceElement.seekOutput(os, 1);
        PersistenceElement.writeByte(os, 9);

        // Assert
        expect(firstStatus).toBe(PersistenceStatus.PERSISTENCE_OK);
        expect(where[0]).toBe(4);

        expect(secondStatus).toBe(PersistenceStatus.PERSISTENCE_OK);

        // Action
        const thirdStatus = PersistenceElement.tellOutput(os, where);
        os.close();

        // Assert
        expect(thirdStatus).toBe(PersistenceStatus.PERSISTENCE_OK);
        expect(where[0]).toBe(2);

        // Action
        const fourthStatus = PersistenceElement.tellOutput(os, where);
        PersistenceElement.writeUnsignedShortLE(bos, 1);
        const fifthStatus = PersistenceElement.tellOutput(bos, where);
        const sixthStatus = PersistenceElement.seekOutput(bos, 0);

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
        const firstStatus = PersistenceElement.readAsciiLineChecked(is, line);

        // Assert
        expect(firstStatus).toBe(PersistenceStatus.PERSISTENCE_OK);
        expect(line[0]).toBe("first");

        // Action
        const secondStatus = PersistenceElement.readAsciiLineChecked(is, line);

        // Assert
        expect(secondStatus).toBe(PersistenceStatus.PERSISTENCE_OK);
        expect(line[0]).toBe("");

        // Action
        const thirdStatus = PersistenceElement.readAsciiLineChecked(is, line);

        // Assert
        expect(thirdStatus).toBe(PersistenceStatus.PERSISTENCE_OK);
        expect(line[0]).toBe("last");

        // Action
        const fourthStatus = PersistenceElement.readAsciiLineChecked(is, line);
        const fifthStatus = PersistenceElement.readAsciiLineChecked(is, null);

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
        const firstText = PersistenceElement.readAsciiFixedSizeString(is, 5);

        // Assert
        expect(firstText).toBe("wheel");
        expect(is.available()).toBe(6);

        // Action
        const secondText = PersistenceElement.readAsciiFixedSizeString(is, 4);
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
        const firstText = PersistenceElement.readAsciiFixedSizeString(is, 0);
        const secondText = PersistenceElement.readAsciiFixedSizeString(is, -1);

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
        expect(() => PersistenceElement.readAsciiFixedSizeString(is, 6)).toThrow(EOFException);

        // Action
        const readValue = is.read();

        // Assert
        expect(readValue).toBe(-1);
    });
});
