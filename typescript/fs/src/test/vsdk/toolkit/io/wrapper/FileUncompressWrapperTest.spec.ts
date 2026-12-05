import * as fs from "node:fs";
import * as os from "node:os";
import * as path from "node:path";
import { afterEach, beforeEach, describe, expect, it } from "vitest";
import type { InputStream } from "@vitral/base/java/io/InputStream";
import type { OutputStream } from "@vitral/base/java/io/OutputStream";
import { FileUncompressWrapper } from "../../../../../main/vsdk/toolkit/io/wrapper/FileUncompressWrapper.js";
import { PipeInputStream } from "../../../../../main/vsdk/toolkit/io/wrapper/PipeInputStream.js";
import { PipeOutputStream } from "../../../../../main/vsdk/toolkit/io/wrapper/PipeOutputStream.js";

// Files written and read through the compression programs, the commands of
// the pipes and directly. The programs are the ones of a POSIX system (gzip
// and bzip2).

const TEXT = "first line\nsecond line\n";

function write(stream: OutputStream | null, text: string): void {
    stream!.writeBytes(new TextEncoder().encode(text));
}

function readAll(stream: InputStream | null): string {
    return new TextDecoder("utf-8").decode(stream!.readAllBytes());
}

describe("FileUncompressWrapperTest", () => {
    let temporary = "";

    beforeEach(() => {
        temporary = fs.mkdtempSync(path.join(os.tmpdir(), "vitral-"));
    });

    afterEach(() => {
        fs.rmSync(temporary, { recursive: true, force: true });
    });

    it("given_compressedFileNames_when_writingAndReadingThem_then_passThroughTheirPrograms", () => {
        // 1. Arrange
        // Names with spaces and quotes are quoted for the shell
        const names = ["plain text's.gz", "text.bz2"];
        const magics = [
            [0x1f, 0x8b],
            [0x42, 0x5a],
        ];

        for (let i = 0; i < names.length; i++) {
            const name = path.join(temporary, names[i]!);
            const writePipe = [-1];
            const readPipe = [-1];

            // Action
            const output = FileUncompressWrapper.openOutputStreamCompressWrapper(name, writePipe);
            write(output, TEXT);
            FileUncompressWrapper.closeOutputStream(output);
            const input = FileUncompressWrapper.openInputStreamCompressWrapper(name, readPipe);
            const read = readAll(input);
            FileUncompressWrapper.closeInputStream(input);

            // Assert
            expect(writePipe[0]).toBe(1);
            expect(readPipe[0]).toBe(1);
            expect([...fs.readFileSync(name).subarray(0, 2)]).toEqual(magics[i]);
            expect(read).toBe(TEXT);
        }
    });

    it("given_plainFileName_when_writingAndReadingIt_then_isNotAPipe", () => {
        // 1. Arrange
        const name = path.join(temporary, "text.txt");
        const writePipe = [-1];
        const readPipe = [-1];

        // Action
        const output = FileUncompressWrapper.openOutputStreamCompressWrapper(name, writePipe);
        write(output, TEXT);
        FileUncompressWrapper.closeOutputStream(output);
        const input = FileUncompressWrapper.openInputStreamCompressWrapper(name, readPipe);
        const read = readAll(input);
        FileUncompressWrapper.closeInputStream(input);

        // Assert
        expect(writePipe[0]).toBe(0);
        expect(readPipe[0]).toBe(0);
        expect(fs.readFileSync(name, "utf-8")).toBe(TEXT);
        expect(read).toBe(TEXT);
    });

    it("given_commandNames_when_writingAndReadingThem_then_passThroughTheCommands", () => {
        // 1. Arrange
        const file = path.join(temporary, "copy.txt");
        const writePipe = [-1];
        const readPipe = [-1];

        // Action
        const output = FileUncompressWrapper.openOutputStreamCompressWrapper("|cat > '" + file + "'", writePipe);
        write(output, TEXT);
        FileUncompressWrapper.closeOutputStream(output);
        const input = FileUncompressWrapper.openInputStreamCompressWrapper("|tr a-z A-Z < '" + file + "'", readPipe);
        const read = readAll(input);
        FileUncompressWrapper.closeInputStream(input);

        // Assert
        expect(writePipe[0]).toBe(1);
        expect(readPipe[0]).toBe(1);
        expect(fs.readFileSync(file, "utf-8")).toBe(TEXT);
        expect(read).toBe("FIRST LINE\nSECOND LINE\n");
    });

    it("given_namesThatCanNotBeOpened_when_openingThem_then_giveNoStream", () => {
        // 1. Arrange
        const names = [null, "", temporary + "/", temporary, path.join(temporary, "missing.txt")];
        const isPipe = [-1];

        for (let i = 0; i < names.length; i++) {
            // Action
            const input = FileUncompressWrapper.openInputStreamCompressWrapper(names[i]!, isPipe);

            // Assert
            expect(input, "reading " + names[i]).toBeNull();
            expect(isPipe[0]).toBe(0);

            // The missing file is created
            if (i < 4) {
                // Action
                const output = FileUncompressWrapper.openOutputStreamCompressWrapper(names[i]!, isPipe);

                // Assert
                expect(output, "writing " + names[i]).toBeNull();
                expect(isPipe[0]).toBe(0);
            }
        }
        FileUncompressWrapper.closeInputStream(null);
        FileUncompressWrapper.closeOutputStream(null);
    });

    it("given_pipesWithoutCommand_when_usingThem_then_areClosedAndIgnoreTheirUse", () => {
        // 1. Arrange
        const input = new PipeInputStream(null);
        const output = new PipeOutputStream("");
        const buffer = new Uint8Array(4);

        // Action
        output.write(1);
        output.writeBytes(buffer, 0, 4);
        output.flush();
        output.dispose();
        const value = input.read();
        const count = input.readBytes(buffer, 0, 4);
        input.dispose();

        // Assert
        expect(input.isOpen()).toBe(false);
        expect(output.isOpen()).toBe(false);
        expect(value).toBe(-1);
        expect(count).toBe(-1);
    });

    it("given_pipes_when_usingThemWithNullBuffersOrNegativeRanges_then_readAndWriteNothing", () => {
        // 1. Arrange
        const file = path.join(temporary, "bytes");
        const output = new PipeOutputStream("cat > '" + file + "'");
        const input = new PipeInputStream("printf abc");
        const buffer = new Uint8Array(4);

        // Action
        output.writeBytes(null, 0, 1);
        output.writeBytes(buffer, -1, 2);
        output.writeBytes(buffer, 0, 0);
        output.write(0x78);
        output.close();
        const nullCount = input.readBytes(null, 0, 1);
        const negativeCount = input.readBytes(buffer, 0, -1);
        const emptyCount = input.readBytes(buffer, 0, 0);
        const first = input.read();
        const count = input.readBytes(buffer, 0, 4);
        input.close();

        // Assert
        expect(fs.readFileSync(file, "utf-8")).toBe("x");
        expect(nullCount).toBe(-1);
        expect(negativeCount).toBe(-1);
        expect(emptyCount).toBe(0);
        expect(first).toBe(0x61);
        expect(count).toBe(2);
        expect([...buffer.subarray(0, 2)]).toEqual([0x62, 0x63]);
    });
});
