import type { FileLock } from "./FileLock.js";

/**
TypeScript port of the positioning part and the exclusive lock of
`java.nio.channels.FileChannel`: the channel of a `FileInputStream`, `FileOutputStream` or `RandomAccessFile`
(`getChannel`), which owns it. Changing the channel position changes the
position of its stream, as in Java. The operations throw `IOException` when
the channel is closed or the operation fails. The implementation lives in
`@vitral/fs`, with the file streams.
*/
export abstract class FileChannel {
    public abstract isOpen(): boolean;

    /** Current byte position. */
    public abstract position(): number;
    /**
    Moves to the byte `newPosition` (past the end is allowed, as in Java).
    @throws IllegalArgumentException when `newPosition` is negative
    */
    /// BORROW (return): this object
    public abstract position(newPosition: number): FileChannel;

    /** Current size of the file in bytes. */
    public abstract size(): number;

    /**
    Asks for the exclusive lock of the whole file, without waiting.
    @return the lock, or null when another program has it
    @throws ClosedChannelException when the channel is closed
    @throws OverlappingFileLockException when this program already has the
    lock of the file, with this channel or another one
    @throws IOException when the system can not lock the file
    */
    /// OWN (return): new object, or null
    public abstract tryLock(): FileLock | null;
}
