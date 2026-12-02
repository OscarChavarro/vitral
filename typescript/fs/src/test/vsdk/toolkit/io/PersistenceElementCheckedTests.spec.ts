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

describe("PersistenceElementCheckedTests", () => {
    // Signed and unsigned values at their limits, in both byte orders

    it("signedAndUnsigned16", () => {
        const bytes = Uint8Array.of(0xff, 0x7f, 0x00, 0x80, 0xff, 0xff);
        expect(PersistenceElement.byteArray2unsignedShortLE(bytes, 0)).toBe(0x7fff);
        expect(PersistenceElement.byteArray2unsignedShortLE(bytes, 2)).toBe(0x8000);
        expect(PersistenceElement.byteArray2unsignedShortLE(bytes, 4)).toBe(0xffff);
        expect(PersistenceElement.byteArray2unsignedShortBE(bytes, 0)).toBe(0xff7f);
        expect(PersistenceElement.byteArray2unsignedShortBE(bytes, 2)).toBe(0x0080);

        const is = new ByteArrayInputStream(bytes);
        const value = [0];
        expect(PersistenceElement.readInt16LE(is, value)).toBe(PersistenceStatus.PERSISTENCE_OK);
        expect(value[0]).toBe(32767);
        expect(PersistenceElement.readInt16LE(is, value)).toBe(PersistenceStatus.PERSISTENCE_OK);
        expect(value[0]).toBe(-32768);
        expect(PersistenceElement.readUnsignedInt16LE(is, value)).toBe(PersistenceStatus.PERSISTENCE_OK);
        expect(value[0]).toBe(65535);
        expect(PersistenceElement.readInt16LE(is, value)).toBe(PersistenceStatus.PERSISTENCE_END_OF_STREAM);
        expect(value[0]).toBe(65535);

        const be = new ByteArrayInputStream(bytes);
        expect(PersistenceElement.readInt16BE(be, value)).toBe(PersistenceStatus.PERSISTENCE_OK);
        expect(value[0]).toBe(-129);
        expect(PersistenceElement.readUnsignedInt16BE(be, value)).toBe(PersistenceStatus.PERSISTENCE_OK);
        expect(value[0]).toBe(0x0080);
    });

    it("signedAndUnsigned32", () => {
        const bytes = Uint8Array.of(0xff, 0xff, 0xff, 0x7f, 0x00, 0x00, 0x00, 0x80, 0xff, 0xff, 0xff, 0xff);
        expect(PersistenceElement.byteArray2signedIntLE(bytes, 0)).toBe(2147483647);
        expect(PersistenceElement.byteArray2signedIntLE(bytes, 4)).toBe(-2147483647 - 1);
        expect(PersistenceElement.byteArray2signedIntLE(bytes, 8)).toBe(-1);
        expect(PersistenceElement.byteArray2unsignedIntLE(bytes, 8)).toBe(0xffffffff);
        expect(PersistenceElement.byteArray2unsignedIntLE(bytes, 4)).toBe(0x80000000);
        expect(PersistenceElement.byteArray2signedIntBE(bytes, 0)).toBe(-129);
        expect(PersistenceElement.byteArray2unsignedIntBE(bytes, 4)).toBe(0x00000080);

        const is = new ByteArrayInputStream(bytes);
        const value = [0];
        const bits = [0];
        expect(PersistenceElement.readInt32LE(is, value)).toBe(PersistenceStatus.PERSISTENCE_OK);
        expect(value[0]).toBe(2147483647);
        expect(PersistenceElement.readInt32LE(is, value)).toBe(PersistenceStatus.PERSISTENCE_OK);
        expect(value[0]).toBe(-2147483647 - 1);
        expect(PersistenceElement.readUnsignedInt32LE(is, bits)).toBe(PersistenceStatus.PERSISTENCE_OK);
        expect(bits[0]).toBe(0xffffffff);
        expect(PersistenceElement.readInt32LE(is, value)).toBe(PersistenceStatus.PERSISTENCE_END_OF_STREAM);

        const be = new ByteArrayInputStream(bytes);
        expect(PersistenceElement.readInt32BE(be, value)).toBe(PersistenceStatus.PERSISTENCE_OK);
        expect(value[0]).toBe(-129);
        expect(PersistenceElement.readUnsignedInt32BE(be, bits)).toBe(PersistenceStatus.PERSISTENCE_OK);
        expect(bits[0]).toBe(0x00000080);
    });

    it("bytes", () => {
        const bytes = Uint8Array.of(0x80, 0x7f);
        expect(PersistenceElement.byteArray2signedByte(bytes, 0)).toBe(-128);
        expect(PersistenceElement.byteArray2unsignedByte(bytes, 0)).toBe(128);
        const is = new ByteArrayInputStream(bytes);
        const value = [0];
        expect(PersistenceElement.readInt8(is, value)).toBe(PersistenceStatus.PERSISTENCE_OK);
        expect(value[0]).toBe(-128);
        expect(PersistenceElement.readUnsignedInt8(is, value)).toBe(PersistenceStatus.PERSISTENCE_OK);
        expect(value[0]).toBe(127);
        expect(PersistenceElement.readUnsignedInt8(is, value)).toBe(PersistenceStatus.PERSISTENCE_END_OF_STREAM);
        expect(PersistenceElement.readInt8(is, null)).toBe(PersistenceStatus.PERSISTENCE_INVALID_ARGUMENT);
    });

    // Writers and readers agree

    it("writeThenRead", () => {
        const os = new ByteArrayOutputStream();
        PersistenceElement.writeInt32LE(os, -2);
        PersistenceElement.writeInt32BE(os, -2);
        PersistenceElement.writeUnsignedInt32LE(os, 0xfedcba98);
        PersistenceElement.writeUnsignedInt32BE(os, 0xfedcba98);
        PersistenceElement.writeUnsignedShortLE(os, 0xbeef);
        PersistenceElement.writeUnsignedShortBE(os, 0xbeef);
        expect(os.size()).toBe(20);

        const arr = new Uint8Array(4);
        PersistenceElement.signedInt2byteArrayLE(arr, 0, -2);
        expect(arr[0]).toBe(0xfe);
        expect(arr[3]).toBe(0xff);
        PersistenceElement.signedInt2byteArrayBE(arr, 0, -2);
        expect(arr[0]).toBe(0xff);
        expect(arr[3]).toBe(0xfe);

        const is = new ByteArrayInputStream(os.toByteArray());
        const value = [0];
        const bits = [0];
        expect(PersistenceElement.readInt32LE(is, value)).toBe(PersistenceStatus.PERSISTENCE_OK);
        expect(value[0]).toBe(-2);
        expect(PersistenceElement.readInt32BE(is, value)).toBe(PersistenceStatus.PERSISTENCE_OK);
        expect(value[0]).toBe(-2);
        expect(PersistenceElement.readUnsignedInt32LE(is, bits)).toBe(PersistenceStatus.PERSISTENCE_OK);
        expect(bits[0]).toBe(0xfedcba98);
        expect(PersistenceElement.readUnsignedInt32BE(is, bits)).toBe(PersistenceStatus.PERSISTENCE_OK);
        expect(bits[0]).toBe(0xfedcba98);
        expect(PersistenceElement.readUnsignedInt16LE(is, value)).toBe(PersistenceStatus.PERSISTENCE_OK);
        expect(value[0]).toBe(0xbeef);
        expect(PersistenceElement.readUnsignedInt16BE(is, value)).toBe(PersistenceStatus.PERSISTENCE_OK);
        expect(value[0]).toBe(0xbeef);
    });

    // Short reads are reported, with the number of bytes read

    it("shortRead", () => {
        const bytes = Uint8Array.of(1, 2, 3);
        const is = new ByteArrayInputStream(bytes);
        const buffer = Uint8Array.of(9, 9, 9, 9, 9, 9, 9, 9);
        const got = [-1];
        expect(PersistenceElement.readBytesChecked(is, buffer, 8, got)).toBe(
            PersistenceStatus.PERSISTENCE_END_OF_STREAM,
        );
        expect(got[0]).toBe(3);
        expect(buffer[2]).toBe(3);
        expect(buffer[3]).toBe(9);
        expect(PersistenceElement.readBytesChecked(is, null, 1)).toBe(PersistenceStatus.PERSISTENCE_INVALID_ARGUMENT);
    });

    it("missingFileIsAnError", () => {
        // The C++ port gives streams that are not open; Java and this port throw
        expect(() => new FileInputStream("/nonexistent/vitral/file")).toThrow(FileNotFoundException);
        expect(() => new FileOutputStream("/nonexistent/vitral/file")).toThrow(FileNotFoundException);
        const file = new TemporaryFile();
        const is = new FileInputStream(file.name());
        is.close();
        const buffer = new Uint8Array(4);
        expect(PersistenceElement.readBytesChecked(is, buffer, 4)).toBe(PersistenceStatus.PERSISTENCE_IO_ERROR);
        const os = new FileOutputStream(file.name());
        os.close();
        expect(PersistenceElement.writeBytesChecked(os, buffer, 4)).toBe(PersistenceStatus.PERSISTENCE_IO_ERROR);
        expect(PersistenceElement.flushChecked(os)).toBe(PersistenceStatus.PERSISTENCE_IO_ERROR);
        expect(PersistenceElement.closeChecked(os)).toBe(PersistenceStatus.PERSISTENCE_IO_ERROR);
    });

    // A failed write (full device) is reported, not thrown

    it.skipIf(!existsSync("/dev/full"))("writeErrorIsAnError", () => {
        const os = new FileOutputStream("/dev/full");
        const buffer = new Uint8Array(8192);
        let status: PersistenceStatus = PersistenceStatus.PERSISTENCE_OK;
        for (let i = 0; i < 4 && status === PersistenceStatus.PERSISTENCE_OK; i++) {
            status = PersistenceElement.writeBytesChecked(os, buffer, 8192);
        }
        if (status === PersistenceStatus.PERSISTENCE_OK) {
            status = PersistenceElement.flushChecked(os);
        }
        expect(status).toBe(PersistenceStatus.PERSISTENCE_IO_ERROR);
        PersistenceElement.closeChecked(os);
        expect(os.getFD().valid()).toBe(false);
    });

    // Positioning

    it("seekTellSkipLength", () => {
        const bytes = Uint8Array.of(0, 1, 2, 3, 4, 5, 6, 7, 8, 9);
        const file = new TemporaryFile();
        file.write(bytes);

        const fis = new FileInputStream(file.name());
        const bis = new ByteArrayInputStream(bytes);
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
        const file = new TemporaryFile();
        const os = new FileOutputStream(file.name());
        const where = [-1];
        PersistenceElement.writeInt32LE(os, 7);
        expect(PersistenceElement.tellOutput(os, where)).toBe(PersistenceStatus.PERSISTENCE_OK);
        expect(where[0]).toBe(4);

        expect(PersistenceElement.seekOutput(os, 1)).toBe(PersistenceStatus.PERSISTENCE_OK);
        PersistenceElement.writeByte(os, 9);
        expect(PersistenceElement.tellOutput(os, where)).toBe(PersistenceStatus.PERSISTENCE_OK);
        expect(where[0]).toBe(2);
        os.close();
        expect(PersistenceElement.tellOutput(os, where)).toBe(PersistenceStatus.PERSISTENCE_IO_ERROR);

        const bos = new ByteArrayOutputStream();
        PersistenceElement.writeUnsignedShortLE(bos, 1);
        expect(PersistenceElement.tellOutput(bos, where)).toBe(PersistenceStatus.PERSISTENCE_OK);
        expect(where[0]).toBe(2);
        expect(PersistenceElement.seekOutput(bos, 0)).toBe(PersistenceStatus.PERSISTENCE_NOT_SEEKABLE);
    });

    // Lines: '\r' dropped, an empty line is not the end, the last line may lack
    // its '\n'

    it("asciiLines", () => {
        const is = new ByteArrayInputStream(new TextEncoder().encode("first\r\n\nlast"));
        const line = [""];
        expect(PersistenceElement.readAsciiLineChecked(is, line)).toBe(PersistenceStatus.PERSISTENCE_OK);
        expect(line[0]).toBe("first");
        expect(PersistenceElement.readAsciiLineChecked(is, line)).toBe(PersistenceStatus.PERSISTENCE_OK);
        expect(line[0]).toBe("");
        expect(PersistenceElement.readAsciiLineChecked(is, line)).toBe(PersistenceStatus.PERSISTENCE_OK);
        expect(line[0]).toBe("last");
        expect(PersistenceElement.readAsciiLineChecked(is, line)).toBe(PersistenceStatus.PERSISTENCE_END_OF_STREAM);
        expect(line[0]).toBe("last");
        expect(PersistenceElement.readAsciiLineChecked(is, null)).toBe(PersistenceStatus.PERSISTENCE_INVALID_ARGUMENT);
    });

    // Strings of fixed size: `size` bytes and one more that is skipped

    it("asciiFixedSizeString", () => {
        const is = new ByteArrayInputStream(new TextEncoder().encode("wheel\0ab\0\0\x07*"));
        expect(PersistenceElement.readAsciiFixedSizeString(is, 5)).toBe("wheel");
        expect(is.available()).toBe(6);

        // Padded with null characters
        expect(PersistenceElement.readAsciiFixedSizeString(is, 4)).toBe("ab\0\0");
        expect(is.read()).toBe(42);
    });

    it("asciiFixedSizeStringWithoutSize", () => {
        const is = new ByteArrayInputStream(Uint8Array.of(1, 2));
        expect(PersistenceElement.readAsciiFixedSizeString(is, 0)).toBe("");
        expect(PersistenceElement.readAsciiFixedSizeString(is, -1)).toBe("");
        expect(is.available()).toBe(2);
    });

    // The C++ port reads the bytes after the end of the stream as null
    // characters; Java and this port throw

    it("asciiFixedSizeStringAtTheEndOfTheStream", () => {
        const is = new ByteArrayInputStream(new TextEncoder().encode("abc"));
        expect(() => PersistenceElement.readAsciiFixedSizeString(is, 6)).toThrow(EOFException);
        expect(is.read()).toBe(-1);
    });
});
