/*
Deep module specifiers rather than the `@vitral/base` barrel: this module is on
the import path of the raytracing worker thread, and the barrel makes every
worker compile the whole library (measured: 19.7 s versus 1.3 s to boot 72
workers on a 72-core host).
*/
import * as fs from "node:fs";
import { InputStream } from "@vitral/base/java/io/InputStream";
import { IndexOutOfBoundsException } from "@vitral/base/java/lang/IndexOutOfBoundsException";
import { FileNotFoundException } from "@vitral/base/java/io/FileNotFoundException";
import { File } from "./File.js";

/** Node-only synchronous local-file input stream. */
export class FileInputStream extends InputStream {
    private descriptor: number | undefined;
    /** The file offset, kept here because Node cannot query a descriptor's position. */
    private position = 0;

    public constructor(file: string | File) {
        super();
        const path = typeof file === "string" ? file : file.getPath().toCString();
        try {
            this.descriptor = fs.openSync(path, "r");
        } catch (error) {
            throw FileNotFoundException.forNodeError(path, error);
        }
        // Node opens a directory for reading; Java's native open refuses it
        if (fs.fstatSync(this.descriptor).isDirectory()) {
            fs.closeSync(this.descriptor);
            this.descriptor = undefined;
            throw FileNotFoundException.forNodeError(path, { code: "EISDIR" });
        }
    }

    public override read(): number {
        const byte = new Uint8Array(1);
        if (fs.readSync(this.requireOpen(), byte, 0, 1, this.position) === 0) return -1;
        this.position++;
        return byte[0] ?? -1;
    }

    public override readBytes(buffer: Uint8Array, offset = 0, length = buffer.length - offset): number {
        // Java's native FileInputStream/FileOutputStream range check has no message
        if (offset < 0 || length < 0 || offset > buffer.length - length) throw new IndexOutOfBoundsException();
        if (length === 0) return 0;
        const count = fs.readSync(this.requireOpen(), buffer, offset, length, this.position);
        if (count === 0) return -1;
        this.position += count;
        return count;
    }

    /**
    Java's native `FileInputStream.skip` seeks: it moves the offset by `count`
    (also past the end of the file) and returns the distance moved.
    */
    public override skip(count: number): number {
        this.requireOpen();
        const target = globalThis.Math.max(0, this.position + count);
        const moved = target - this.position;
        this.position = target;
        return moved;
    }

    /** Java's native `available`: the bytes between the offset and the end, within [0, Integer.MAX_VALUE]. */
    public override available(): number {
        const remaining = fs.fstatSync(this.requireOpen()).size - this.position;
        if (remaining > 0x7fffffff) return 0x7fffffff;
        return remaining < 0 ? 0 : remaining;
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
