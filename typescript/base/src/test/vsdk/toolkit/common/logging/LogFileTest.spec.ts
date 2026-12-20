import { describe, expect, it } from "vitest";
import { ByteArrayOutputStream } from "java/io/ByteArrayOutputStream.js";
import { IOException } from "java/io/IOException.js";
import { OutputStream } from "java/io/OutputStream.js";
import { LogFile } from "vsdk/toolkit/common/logging/LogFile.js";

class ClosingStream extends ByteArrayOutputStream {
    public closed = false;
    public override close(): void {
        this.closed = true;
    }
}

class FailingStream extends OutputStream {
    public override write(): void {
        throw new IOException("disk full");
    }
}

describe("LogFileTest", () => {
    it("writes the pieces in order into its stream, in UTF-8, and closes it", () => {
        // 1. Arrange
        const bytes = new ClosingStream();
        const log = new LogFile();

        // Action
        const opened = log.open(bytes);
        log.write("first ");
        log.write("");
        log.write("line\n");
        log.write("árbol\n");
        log.close();
        log.write(" after closing");

        // Assert
        expect(opened).toBe(true);
        expect(log.isOpen()).toBe(false);
        expect(bytes.toString()).toBe("first line\nárbol\n");
        expect(bytes.closed).toBe(true);
    });

    it("can not open a file name, because this runtime has no file system", () => {
        // 1. Arrange
        const log = new LogFile();

        // Action
        const opened = log.open("net.log");
        log.write("lost");

        // Assert
        expect(opened).toBe(false);
        expect(log.isOpen()).toBe(false);
    });

    it("closes itself when a write fails", () => {
        // 1. Arrange
        const log = new LogFile();
        log.open(new FailingStream());

        // Action
        log.write("lost");

        // Assert
        expect(log.isOpen()).toBe(false);
    });

    it("is not open with a null stream", () => {
        // Action / Assert
        expect(new LogFile().open(null)).toBe(false);
    });
});
