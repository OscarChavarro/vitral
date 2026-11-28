/*
Deep module specifiers rather than the `@vitral/base` barrel: this module is on
the import path of the raytracing worker thread, and the barrel makes every
worker compile the whole library (measured: 19.7 s versus 1.3 s to boot 72
workers on a 72-core host).
*/
import * as fs from "node:fs";
import { OutputStream } from "@vitral/base/java/io/OutputStream";
import { IndexOutOfBoundsException } from "@vitral/base/java/lang/IndexOutOfBoundsException";
import { FileNotFoundException } from "@vitral/base/java/io/FileNotFoundException";
import { File } from "./File.js";

/** Node-only synchronous local-file output stream. */
export class FileOutputStream extends OutputStream {
    private descriptor: number | undefined;

    public constructor(file: string | File, append = false) {
        super();
        const path = typeof file === "string" ? file : file.getPath().toCString();
        try {
            this.descriptor = fs.openSync(path, append ? "a" : "w");
        } catch (error) {
            throw FileNotFoundException.forNodeError(path, error);
        }
    }

    public override write(value: number): void {
        const byte = new Uint8Array([value & 0xff]);
        fs.writeSync(this.requireOpen(), byte, 0, 1, null);
    }

    public override writeBytes(buffer: Uint8Array, offset = 0, length = buffer.length - offset): void {
        // Java's native FileInputStream/FileOutputStream range check has no message
        if (offset < 0 || length < 0 || offset > buffer.length - length) throw new IndexOutOfBoundsException();
        if (length > 0) fs.writeSync(this.requireOpen(), buffer, offset, length, null);
    }

    public override flush(): void {
        fs.fsyncSync(this.requireOpen());
    }
    public override close(): void {
        if (this.descriptor === undefined) return;
        fs.closeSync(this.descriptor);
        this.descriptor = undefined;
    }

    private requireOpen(): number {
        if (this.descriptor === undefined) throw new Error("Stream closed");
        return this.descriptor;
    }
}
