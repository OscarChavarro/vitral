import { spawnSync } from "node:child_process";
import { closeSync, openSync, readSync, utimesSync, writeSync } from "node:fs";
import { dirname, join } from "node:path";
import { describe, expect, it } from "vitest";
import { _ArrivedBytes } from "@vitral/base/java/io/_ArrivedBytes";
import { _ConsoleInputStream } from "@vitral/base/java/io/_ConsoleInputStream";
import { IOException } from "@vitral/base/java/io/IOException";
import { File } from "../../../main/java/io/File";
import { FileInputStream } from "../../../main/java/io/FileInputStream";
import { TemporaryFile } from "./TemporaryFile";

const isLinux = process.platform === "linux";

/** A named pipe with both ends open, so that no end waits for the other one. */
function makePipe(): { path: string; writer: number } {
    const path = join(dirname(new TemporaryFile().name()), "pipe");
    expect(spawnSync("mkfifo", [path]).status).toBe(0);
    return { path, writer: openSync(path, "r+") };
}

const text = (bytes: Uint8Array): string => new TextDecoder().decode(bytes);

describe("FileStreamsTest", () => {
    it("lastModifiedIsInMilliseconds", () => {
        // 1. Arrange
        const file = new TemporaryFile();
        utimesSync(file.name(), 1000, 1234567890.9876);

        // Action / Assert
        expect(new File(file.name()).lastModified()).toBe(1234567890987);
        expect(new File("/nonexistent/vitral/file").lastModified()).toBe(0);
        expect(new File("").lastModified()).toBe(0);
    });

    it("availableInAFile", () => {
        // 1. Arrange
        const file = new TemporaryFile();
        file.write(Uint8Array.of(10, 20, 30));
        const input = new FileInputStream(file.name());

        // Action / Assert
        expect(input.available()).toBe(3);
        expect(input.read()).toBe(10);
        expect(input.available()).toBe(2);
        input.close();
        expect(() => input.available()).toThrow(IOException);
    });

    it.runIf(isLinux)("availableInAPipe", () => {
        // 1. Arrange
        const { path, writer } = makePipe();
        const input = new FileInputStream(path);
        const buffer = new Uint8Array(8);

        // Action
        const atStart = input.available();
        writeSync(writer, "hello");
        const arrived = input.available();
        const first = input.read();
        const afterFirst = input.available();
        writeSync(writer, "ab");
        const withMore = input.available();
        const count = input.readBytes(buffer, 1, withMore);
        const afterAll = input.available();
        writeSync(writer, "z");
        const withoutAsking = input.read();
        writeSync(writer, "y");
        closeSync(writer);

        // Assert
        expect(atStart).toBe(0);
        expect(arrived).toBe(5);
        expect(first).toBe("h".charCodeAt(0));
        expect(afterFirst).toBe(4);
        expect(withMore).toBe(6);
        expect(count).toBe(6);
        expect(text(buffer.subarray(1, 7))).toBe("elloab");
        expect(afterAll).toBe(0);
        expect(withoutAsking).toBe("z".charCodeAt(0));
        // At the end of the data
        expect(input.available()).toBe(1);
        expect(input.read()).toBe("y".charCodeAt(0));
        expect(input.available()).toBe(0);
        expect(input.read()).toBe(-1);
        expect(input.read()).toBe(-1);
        input.close();
    });
});

describe("ConsoleInputStreamTest", () => {
    it.runIf(isLinux)("availableInTheStandardInput", () => {
        // 1. Arrange
        const { path, writer } = makePipe();
        const descriptor = openSync(path, "r");
        const input = new _ConsoleInputStream((bytes) => readSync(descriptor, bytes), new _ArrivedBytes(descriptor));
        const buffer = new Uint8Array(8);

        // Action
        const atStart = input.available();
        writeSync(writer, "hello");
        const arrived = input.available();
        const count = input.readBytes(buffer, 0, 2);
        const afterTwo = input.available();
        const rest = input.readBytes(buffer, 2);
        writeSync(writer, "ab");
        const withoutAsking = input.readBytes(buffer, 5);
        closeSync(writer);

        // Assert
        expect(atStart).toBe(0);
        expect(arrived).toBe(5);
        expect(count).toBe(2);
        expect(afterTwo).toBe(3);
        expect(rest).toBe(3);
        expect(withoutAsking).toBe(2);
        expect(text(buffer.subarray(0, 7))).toBe("helloab");
        expect(input.available()).toBe(0);
        expect(input.read()).toBe(-1);
        closeSync(descriptor);
    });
});
