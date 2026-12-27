type NodeFiles = {
    readonly constants: { readonly O_RDONLY: number; readonly O_NONBLOCK: number; readonly O_NOCTTY: number };
    fstatSync(descriptor: number): { isFile(): boolean };
    openSync(path: string, flags: number): number;
    readSync(descriptor: number, bytes: Uint8Array): number;
    closeSync(descriptor: number): void;
};
type HostProcess = { platform?: string; getBuiltinModule?(name: string): NodeFiles | undefined };

/**
The bytes that have already arrived to a file without positions (a pipe, a
terminal, the standard input), for `available` (internal to
`_ConsoleInputStream` and to the file streams of `@vitral/fs`).

Node can not ask the system how many there are (`FIONREAD` in the JDK), so
they are read and kept here until the stream takes them. To read without
waiting, Linux opens the same pipe or terminal again, only for that. Other
systems and browsers can not do it, and there no byte is known to have arrived
(Java's `available` is an estimate).
*/
export class _ArrivedBytes {
    /** The bytes that are kept at most: a file or a device may have no end */
    private static readonly LIMIT = 65_536;

    private bytes = new Uint8Array(0);
    /** The end was found after the bytes that are kept */
    private ended = false;

    public constructor(private readonly descriptor: number) {}

    /** @return the number of bytes that can be taken without waiting */
    public count(): number {
        while (!this.ended && this.bytes.length < _ArrivedBytes.LIMIT) {
            const chunk = new Uint8Array(_ArrivedBytes.LIMIT - this.bytes.length);
            const count = this.readWithoutWaiting(chunk);
            if (count < 0) break;
            if (count === 0) {
                this.ended = true;
                break;
            }
            const joined = new Uint8Array(this.bytes.length + count);
            joined.set(this.bytes);
            joined.set(chunk.subarray(0, count), this.bytes.length);
            this.bytes = joined;
        }
        return this.bytes.length;
    }

    /**
    Takes bytes that were kept, or their end, which is given only once: a
    terminal may give more after it.
    @return the number of bytes, 0 at the end, or -1 when nothing is kept
    */
    public take(buffer: Uint8Array): number {
        if (this.bytes.length > 0) {
            const count = globalThis.Math.min(buffer.length, this.bytes.length);
            buffer.set(this.bytes.subarray(0, count));
            this.bytes = this.bytes.slice(count);
            return count;
        }
        if (this.ended) {
            this.ended = false;
            return 0;
        }
        return -1;
    }

    /** @return the number of bytes, 0 at the end, or -1 when nothing has arrived */
    private readWithoutWaiting(chunk: Uint8Array): number {
        const host = (globalThis as { process?: HostProcess }).process;
        const files = host?.getBuiltinModule?.("node:fs");
        if (files === undefined) return -1;
        if (files.fstatSync(this.descriptor).isFile()) {
            return files.readSync(this.descriptor, chunk);
        }
        if (host?.platform !== "linux") return -1;
        let again: number;
        try {
            const { O_RDONLY, O_NONBLOCK, O_NOCTTY } = files.constants;
            again = files.openSync("/proc/self/fd/" + this.descriptor, O_RDONLY | O_NONBLOCK | O_NOCTTY);
        } catch {
            // A socket can not be opened again
            return -1;
        }
        try {
            return files.readSync(again, chunk);
        } catch (error) {
            if ((error as { code?: string }).code === "EAGAIN") return -1;
            throw error;
        } finally {
            files.closeSync(again);
        }
    }
}
