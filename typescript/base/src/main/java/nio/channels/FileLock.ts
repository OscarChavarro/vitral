import type { AutoCloseable } from "../../lang/AutoCloseable.js";

/**
TypeScript port of the exclusive locks of `java.nio.channels.FileLock`: the
lock of a whole file, that `FileChannel.tryLock` gives. It is held for the
program, and only stops the programs that ask for it too. The system releases
it when the file is closed or the program ends, in any way. The implementation
lives in `@vitral/fs`, with the file streams.

As in Java, asking for a second lock of a file in the same program throws
`OverlappingFileLockException`.
*/
export abstract class FileLock implements AutoCloseable {
    /** @return false once the lock is released or its channel is closed */
    public abstract isValid(): boolean;

    /**
    Releases the lock, before its file stream is closed. The second time it
    does nothing.
    @throws ClosedChannelException when the channel is closed
    @throws IOException when the system does not release it
    */
    public abstract release(): void;

    /** As `release`. */
    public close(): void {
        this.release();
    }
}
