import * as fs from "node:fs";
import { EOFException } from "@vitral/base/java/io/EOFException";
import type { FileDescriptor } from "@vitral/base/java/io/FileDescriptor";
import { FileNotFoundException } from "@vitral/base/java/io/FileNotFoundException";
import { IOException } from "@vitral/base/java/io/IOException";
import { IllegalArgumentException } from "@vitral/base/java/lang/IllegalArgumentException";
import { IndexOutOfBoundsException } from "@vitral/base/java/lang/IndexOutOfBoundsException";
import type { FileChannel } from "@vitral/base/java/nio/channels/FileChannel";
import { _FileChannelImpl } from "../nio/channels/_FileChannelImpl.js";
import { File } from "./File.js";
import { _FileDescriptorImpl } from "./_FileDescriptorImpl.js";

/**
TypeScript port of `java.io.RandomAccessFile`: a file read and written at any
byte position. Mode `"r"` opens for reading, mode `"rw"` for reading and
writing; as in Java, `"rw"` creates the file when it does not exist and does
not truncate it (use `setLength(0)` for that). Failed operations throw
`IOException`, as in Java; an unknown mode throws `IllegalArgumentException`.

Of the `DataInput`/`DataOutput` methods, only `readFully` is ported:
`vsdk/toolkit/io/FilePersistenceElement` reads and writes the values through the
streams of the file.
*/
export class RandomAccessFile {
    private readonly fd = new _FileDescriptorImpl();
    private readonly channel = new _FileChannelImpl(this.fd);
    private readonly writable: boolean;

    public constructor(file: string | File, mode: string) {
        if (mode !== "r" && mode !== "rw") {
            throw new IllegalArgumentException('Illegal mode "' + mode + '" must be one of "r" or "rw"');
        }
        this.writable = mode === "rw";
        const path = typeof file === "string" ? file : file.getPath().toString();
        let descriptor: number;
        try {
            descriptor = fs.openSync(path, this.writable ? fs.constants.O_RDWR | fs.constants.O_CREAT : "r");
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

    public getFD(): FileDescriptor {
        return this.fd;
    }

    public getChannel(): FileChannel {
        return this.channel;
    }

    public read(): number {
        const byte = new Uint8Array(1);
        return this.fd.read(byte, 0, 1) === 0 ? -1 : byte[0]!;
    }

    public readBytes(buffer: Uint8Array, offset = 0, length = buffer.length - offset): number {
        this.fd.requireOpen();
        if (offset < 0 || length < 0 || offset > buffer.length - length) {
            throw new IndexOutOfBoundsException();
        }
        if (length === 0) {
            return 0;
        }
        const count = this.fd.read(buffer, offset, length);
        return count === 0 ? -1 : count;
    }

    public readFully(buffer: Uint8Array, offset = 0, length = buffer.length - offset): void {
        let n = 0;
        do {
            const count = this.readBytes(buffer, offset + n, length - n);
            if (count < 0) {
                throw new EOFException();
            }
            n += count;
        } while (n < length);
    }

    public skipBytes(count: number): number {
        if (count <= 0) {
            return 0;
        }
        const start = this.getFilePointer();
        const end = this.length();
        let target = start + count;
        if (target > end) {
            target = end;
        }
        this.seek(target);
        return target - start;
    }

    public write(value: number): void {
        this.requireWritable();
        this.fd.write(Uint8Array.of(value & 0xff), 0, 1);
    }

    public writeBytes(buffer: Uint8Array, offset = 0, length = buffer.length - offset): void {
        this.requireWritable();
        if (offset < 0 || length < 0 || offset > buffer.length - length) {
            throw new IndexOutOfBoundsException();
        }
        this.fd.write(buffer, offset, length);
    }

    public getFilePointer(): number {
        return this.channel.position();
    }

    public seek(newPosition: number): void {
        this.fd.requireOpen();
        if (newPosition < 0) {
            throw new IOException("Negative seek offset");
        }
        this.channel.position(newPosition);
    }

    public length(): number {
        return this.channel.size();
    }

    public setLength(newLength: number): void {
        this.requireWritable();
        if (newLength < 0) {
            throw new IOException("Negative length");
        }
        this.fd.truncate(newLength);
        if (this.getFilePointer() > newLength) {
            this.seek(newLength);
        }
    }

    public close(): void {
        this.fd.close();
    }

    private requireWritable(): void {
        this.fd.requireOpen();
        if (!this.writable) {
            throw new IOException("Bad file descriptor");
        }
    }
}
