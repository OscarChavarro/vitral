import { FileChannel } from "@vitral/base/java/nio/channels/FileChannel";
import { IllegalArgumentException } from "@vitral/base/java/lang/IllegalArgumentException";
import { ClosedChannelException } from "@vitral/base/java/nio/channels/ClosedChannelException";
import type { FileLock } from "@vitral/base/java/nio/channels/FileLock";
import type { _FileDescriptorImpl } from "../../io/_FileDescriptorImpl.js";
import { _FileLockImpl } from "./_FileLockImpl.js";

/** The channel made by a file stream over its descriptor (internal to them). */
export class _FileChannelImpl extends FileChannel {
    private readonly fd: _FileDescriptorImpl;

    public constructor(fd: _FileDescriptorImpl) {
        super();
        this.fd = fd;
    }

    public isOpen(): boolean {
        return this.fd.valid();
    }

    public position(): number;
    public position(newPosition: number): FileChannel;
    public position(newPosition?: number): number | FileChannel {
        this.requireOpen();
        if (newPosition === undefined) {
            return this.fd.position();
        }
        if (newPosition < 0) {
            throw new IllegalArgumentException("Negative position");
        }
        this.fd.seek(newPosition);
        return this;
    }

    public size(): number {
        this.requireOpen();
        return this.fd.size();
    }

    public tryLock(): FileLock | null {
        return _FileLockImpl.tryLock(this.fd);
    }

    private requireOpen(): void {
        if (!this.fd.valid()) {
            throw new ClosedChannelException();
        }
    }
}
