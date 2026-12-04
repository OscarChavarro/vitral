import { describe, expect, it } from "vitest";
import { FileNotFoundException } from "@vitral/base/java/io/FileNotFoundException";
import { IOException } from "@vitral/base/java/io/IOException";
import { IllegalArgumentException } from "@vitral/base/java/lang/IllegalArgumentException";
import { RandomAccessFile } from "../../../main/java/io/RandomAccessFile";
import { TemporaryFile } from "./TemporaryFile";

describe("RandomAccessFileTest", () => {
    // The C++ port gives an invalid file; Java and this port throw
    it("missingFileInReadMode", () => {
        // Action / Assert
        expect(() => new RandomAccessFile("/nonexistent/vitral/file", "r")).toThrow(FileNotFoundException);
    });

    it("unknownMode", () => {
        // Action / Assert
        expect(() => new RandomAccessFile("/nonexistent/vitral/file", "w")).toThrow(IllegalArgumentException);
    });

    it("readAtAnyPosition", () => {
        // 1. Arrange
        const file = new TemporaryFile();

        // Action
        file.write(Uint8Array.of(0x50, 0x57, 0x41, 0x44, 2, 0, 0, 0, 16, 0, 0, 0)); // "PWAD"...
        const f = new RandomAccessFile(file.name(), "r");

        // Assert
        expect(f.getFD().valid()).toBe(true);
        expect(f.length()).toBe(12);

        // Action
        f.seek(8);
        const firstReadValue = f.read();
        const skipped = f.skipBytes(5);

        // Assert
        expect(firstReadValue).toBe(16);
        expect(skipped).toBe(3);
        expect(f.getFilePointer()).toBe(12);

        // Action
        const secondReadValue = f.read();
        f.seek(0);
        const id = new Uint8Array(4);
        const byteCount = f.readBytes(id, 0, 4);

        // Assert
        expect(secondReadValue).toBe(-1);
        expect(byteCount).toBe(4);
        expect(id[0]).toBe(0x50);
        expect(id[3]).toBe(0x44);
        expect(f.getChannel().position()).toBe(4);

        // Action
        f.getChannel().position(1);
        const thirdReadValue = f.read();

        // Assert
        expect(thirdReadValue).toBe(0x57);

        // Action / Assert
        expect(() => f.write(1)).toThrow(IOException);

        expect(() => f.seek(-1)).toThrow(IOException);

        // Action
        f.close();

        // Assert
        expect(f.getFD().valid()).toBe(false);
        expect(f.getChannel().isOpen()).toBe(false);

        // Action / Assert
        expect(() => f.getFilePointer()).toThrow(IOException);

        expect(() => f.read()).toThrow(IOException);

        expect(() => f.length()).toThrow(IOException);
    });

    it("readWriteMode", () => {
        // 1. Arrange
        const file = new TemporaryFile();

        // Action
        let f = new RandomAccessFile(file.name(), "rw");

        // Assert
        expect(f.getFD().valid()).toBe(true);

        // Action
        f.writeBytes(Uint8Array.of(4, 3, 2, 1, 0xfb, 0xff, 0xff, 0xff), 0, 8);
        f.seek(0);
        const firstReadValue = f.read();
        f.write(9); // write right after a read

        // Assert
        expect(firstReadValue).toBe(4);
        expect(f.getFilePointer()).toBe(2);
        expect(f.length()).toBe(8);

        // Action
        f.close();

        // "rw" does not truncate
        f = new RandomAccessFile(file.name(), "rw");

        // Assert
        expect(f.length()).toBe(8);

        // Action
        const secondReadValue = f.read();
        const thirdReadValue = f.read();
        f.seek(4);
        const fourthReadValue = f.read();
        f.setLength(2);

        // Assert
        expect(secondReadValue).toBe(4);
        expect(thirdReadValue).toBe(9);
        expect(fourthReadValue).toBe(0xfb);
        expect(f.length()).toBe(2);
        expect(f.getFilePointer()).toBe(2);

        // Clean up
        f.close();
    });
});
