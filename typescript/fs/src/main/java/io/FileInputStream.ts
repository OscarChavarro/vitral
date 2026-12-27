/*
Deep module specifiers rather than the `@vitral/base` barrel: this module is on
the import path of the raytracing worker thread, and the barrel makes every
worker compile the whole library (measured: 19.7 s versus 1.3 s to boot 72
workers on a 72-core host).
*/
import * as fs from "node:fs";
import { InputStream } from "@vitral/base/java/io/InputStream";
import { IndexOutOfBoundsException } from "@vitral/base/java/lang/IndexOutOfBoundsException";
import { FileDescriptor } from "@vitral/base/java/io/FileDescriptor";
import { FileNotFoundException } from "@vitral/base/java/io/FileNotFoundException";
import { IOException } from "@vitral/base/java/io/IOException";
import type { FileChannel } from "@vitral/base/java/nio/channels/FileChannel";
import { _FileChannelImpl } from "../nio/channels/_FileChannelImpl.js";
import { File } from "./File.js";
import { _FileDescriptorImpl } from "./_FileDescriptorImpl.js";

/** Node-only synchronous local-file input stream. */
export class FileInputStream extends InputStream {
    private readonly fd: _FileDescriptorImpl;
    private readonly channel: _FileChannelImpl;

    public constructor(file: string | File);
    /**
    Reads a file that is already open, sharing its position with the stream
    that opened it. As in Java, `close` closes it for both.
    @param openFile what `getFD` of a file stream gives
    */
    public constructor(openFile: FileDescriptor);
    public constructor(file: string | File | FileDescriptor) {
        super();
        if (file instanceof FileDescriptor) {
            // The only descriptors are the ones of the file streams
            this.fd = file as _FileDescriptorImpl;
            this.channel = new _FileChannelImpl(this.fd);
            return;
        }
        this.fd = new _FileDescriptorImpl();
        this.channel = new _FileChannelImpl(this.fd);
        const path = typeof file === "string" ? file : file.getPath().toString();
        let descriptor: number;
        try {
            descriptor = fs.openSync(path, "r");
        } catch (error) {
            throw FileNotFoundException.forNodeError(path, error);
        }
        // Node opens a directory for reading; Java's native open refuses it
        if (fs.fstatSync(descriptor).isDirectory()) {
            fs.closeSync(descriptor);
            throw FileNotFoundException.forNodeError(path, { code: "EISDIR" });
        }
        this.fd.set(descriptor);
    }

    public override read(): number {
        const byte = new Uint8Array(1);
        return this.fd.read(byte, 0, 1) === 0 ? -1 : byte[0]!;
    }

    public override readBytes(buffer: Uint8Array, offset = 0, length = buffer.length - offset): number {
        // Java's native FileInputStream/FileOutputStream range check has no message
        if (offset < 0 || length < 0 || offset > buffer.length - length) throw new IndexOutOfBoundsException();
        if (length === 0) return 0;
        const count = this.fd.read(buffer, offset, length);
        return count === 0 ? -1 : count;
    }

    /**
    Java's native `FileInputStream.skip` seeks: it moves the offset by `count`
    (backward when negative, and also past the end of the file) and returns
    `count`.
    @throws IOException when the position would be negative
    */
    public override skip(count: number): number {
        const target = this.fd.position() + count;
        if (target < 0) throw new IOException("Invalid argument");
        this.fd.seek(target);
        return count;
    }

    /**
    Java's native `available`: the bytes between the offset and the end,
    within [0, Integer.MAX_VALUE]. In a pipe or a terminal, the ones that have
    already arrived (see `_ArrivedBytes`).
    */
    public override available(): number {
        const remaining = this.fd.remaining();
        if (remaining > 0x7fffffff) return 0x7fffffff;
        return remaining < 0 ? 0 : remaining;
    }

    public override close(): void {
        this.fd.close();
    }

    public getFD(): FileDescriptor {
        return this.fd;
    }

    /**
    The channel of this stream (owned by it), to know or change the position
    and to know the size of the file.
    */
    public getChannel(): FileChannel {
        return this.channel;
    }
}
