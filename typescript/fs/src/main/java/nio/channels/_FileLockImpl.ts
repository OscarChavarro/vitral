import { spawnSync } from "node:child_process";
import * as fs from "node:fs";
import { IOException } from "@vitral/base/java/io/IOException";
import { ClosedChannelException } from "@vitral/base/java/nio/channels/ClosedChannelException";
import { FileLock } from "@vitral/base/java/nio/channels/FileLock";
import { OverlappingFileLockException } from "@vitral/base/java/nio/channels/OverlappingFileLockException";
import type { _FileDescriptorImpl } from "../../io/_FileDescriptorImpl.js";

/** Number of the inherited descriptor in the command `flock`. */
const INHERITED = 3;
/** Exit status of `flock --nonblock` when another one has the lock. */
const REFUSED = 1;

/**
The lock of a file stream over its descriptor (internal to `_FileChannelImpl`).

Node has no `flock`: the command `flock` of the shell makes the call over the
descriptor that it inherits. The lock belongs to the open file, not to the
command, so this program keeps it when the command ends. Where the system
lacks the command (macOS, Windows), the file can not be locked.
*/
export class _FileLockImpl extends FileLock {
    /** The files that this program has locked: the open file of each one, by its device and node. */
    private static readonly holders = new Map<string, _FileDescriptorImpl>();

    private readonly fd: _FileDescriptorImpl;
    private readonly fileKey: string;
    private held = true;

    private constructor(fd: _FileDescriptorImpl, fileKey: string) {
        super();
        this.fd = fd;
        this.fileKey = fileKey;
    }

    /** @see FileChannel.tryLock */
    public static tryLock(fd: _FileDescriptorImpl): FileLock | null {
        if (!fd.valid()) {
            throw new ClosedChannelException();
        }
        const { dev, ino } = fs.fstatSync(fd.requireOpen(), { bigint: true });
        const fileKey = `${dev}:${ino}`;
        // Closing the file released its lock
        if (_FileLockImpl.holders.get(fileKey)?.valid()) {
            throw new OverlappingFileLockException();
        }
        const status = _FileLockImpl.flock(fd, "--exclusive", "--nonblock");
        if (status === 0) {
            _FileLockImpl.holders.set(fileKey, fd);
            return new _FileLockImpl(fd, fileKey);
        }
        if (status === REFUSED) {
            return null;
        }
        throw new IOException("The file can not be locked");
    }

    public isValid(): boolean {
        return this.held && this.fd.valid();
    }

    public release(): void {
        if (!this.fd.valid()) {
            throw new ClosedChannelException();
        }
        if (!this.held) {
            return;
        }
        this.held = false;
        _FileLockImpl.holders.delete(this.fileKey);
        if (_FileLockImpl.flock(this.fd, "--unlock") !== 0) {
            throw new IOException("The file lock was not released");
        }
    }

    /** @return the exit status of the command, or null when it did not run */
    private static flock(fd: _FileDescriptorImpl, ...options: string[]): number | null {
        return spawnSync("flock", [...options, String(INHERITED)], {
            stdio: ["ignore", "ignore", "ignore", fd.requireOpen()],
        }).status;
    }
}
