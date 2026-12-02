import { describe, expect, it } from "vitest";
import { FileNotFoundException } from "@vitral/base/java/io/FileNotFoundException";
import { IOException } from "@vitral/base/java/io/IOException";
import { IllegalArgumentException } from "@vitral/base/java/lang/IllegalArgumentException";
import { RandomAccessFile } from "../../../main/java/io/RandomAccessFile";
import { TemporaryFile } from "./TemporaryFile";

describe("RandomAccessFileTests", () => {
    // The C++ port gives an invalid file; Java and this port throw
    it("missingFileInReadMode", () => {
        expect(() => new RandomAccessFile("/nonexistent/vitral/file", "r")).toThrow(FileNotFoundException);
    });

    it("unknownMode", () => {
        expect(() => new RandomAccessFile("/nonexistent/vitral/file", "w")).toThrow(IllegalArgumentException);
    });

    it("readAtAnyPosition", () => {
        const file = new TemporaryFile();
        file.write(Uint8Array.of(0x50, 0x57, 0x41, 0x44, 2, 0, 0, 0, 16, 0, 0, 0)); // "PWAD"...
        const f = new RandomAccessFile(file.name(), "r");
        expect(f.getFD().valid()).toBe(true);
        expect(f.length()).toBe(12);
        f.seek(8);
        expect(f.read()).toBe(16);
        expect(f.skipBytes(5)).toBe(3);
        expect(f.getFilePointer()).toBe(12);
        expect(f.read()).toBe(-1);
        f.seek(0);
        const id = new Uint8Array(4);
        expect(f.readBytes(id, 0, 4)).toBe(4);
        expect(id[0]).toBe(0x50);
        expect(id[3]).toBe(0x44);
        expect(f.getChannel().position()).toBe(4);
        f.getChannel().position(1);
        expect(f.read()).toBe(0x57);
        expect(() => f.write(1)).toThrow(IOException);
        expect(() => f.seek(-1)).toThrow(IOException);
        f.close();
        expect(f.getFD().valid()).toBe(false);
        expect(f.getChannel().isOpen()).toBe(false);
        expect(() => f.getFilePointer()).toThrow(IOException);
        expect(() => f.read()).toThrow(IOException);
        expect(() => f.length()).toThrow(IOException);
    });

    it("readWriteMode", () => {
        const file = new TemporaryFile();
        let f = new RandomAccessFile(file.name(), "rw");
        expect(f.getFD().valid()).toBe(true);
        f.writeBytes(Uint8Array.of(4, 3, 2, 1, 0xfb, 0xff, 0xff, 0xff), 0, 8);
        f.seek(0);
        expect(f.read()).toBe(4);
        f.write(9); // write right after a read
        expect(f.getFilePointer()).toBe(2);
        expect(f.length()).toBe(8);
        f.close();

        // "rw" does not truncate
        f = new RandomAccessFile(file.name(), "rw");
        expect(f.length()).toBe(8);
        expect(f.read()).toBe(4);
        expect(f.read()).toBe(9);
        f.seek(4);
        expect(f.read()).toBe(0xfb);
        f.setLength(2);
        expect(f.length()).toBe(2);
        expect(f.getFilePointer()).toBe(2);
        f.close();
    });
});
