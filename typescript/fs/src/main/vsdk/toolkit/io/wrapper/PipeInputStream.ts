import { InputStream } from "@vitral/base/java/io/InputStream";
import { runPipeCommand } from "./_PipeProcess.js";

/**
Java's `PipeInputStream`: the standard output of a shell command. The
command runs to completion when the stream is created (see `_PipeProcess`).
*/
export class PipeInputStream extends InputStream {
    private pipeInput: Uint8Array | null;
    private position: number;

    public constructor(command: string | null) {
        super();
        this.pipeInput = null;
        this.position = 0;
        if (command !== null && command.length !== 0) {
            this.pipeInput = runPipeCommand(command, null);
        }
    }

    public isOpen(): boolean {
        return this.pipeInput !== null;
    }

    public override read(): number {
        if (this.pipeInput === null) {
            return -1;
        }
        return this.position < this.pipeInput.length ? this.pipeInput[this.position++]! : -1;
    }

    public override readBytes(buffer: Uint8Array | null, offset = 0, length = (buffer?.length ?? 0) - offset): number {
        if (this.pipeInput === null) {
            return -1;
        }
        if (buffer === null || offset < 0 || length < 0 || offset + length > buffer.length) {
            return -1;
        }
        if (length === 0) {
            return 0;
        }
        const available = this.pipeInput.length - this.position;
        if (available <= 0) {
            return -1;
        }
        const count = Math.min(length, available);
        buffer.set(this.pipeInput.subarray(this.position, this.position + count), offset);
        this.position += count;
        return count;
    }

    public override close(): void {
        if (this.pipeInput === null) {
            return;
        }
        this.pipeInput = null;
    }

    public override dispose(): void {
        this.close();
    }
}
