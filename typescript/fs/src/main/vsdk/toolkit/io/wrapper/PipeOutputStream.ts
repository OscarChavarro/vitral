import { OutputStream } from "@vitral/base/java/io/OutputStream";
import { runPipeCommand } from "./_PipeProcess.js";

/**
Java's `PipeOutputStream`: the standard input of a shell command. The
written bytes are collected and the command runs when the stream is closed
(see `_PipeProcess`); `flush` keeps them.
*/
export class PipeOutputStream extends OutputStream {
    private readonly command: string | null;
    private pipeOutput: number[] | null;

    public constructor(command: string | null) {
        super();
        this.command = command;
        this.pipeOutput = null;
        // Java starts the process here: an unavailable shell leaves the stream closed
        if (command !== null && command.length !== 0 && runPipeCommand("exit 0", null) !== null) {
            this.pipeOutput = [];
        }
    }

    public isOpen(): boolean {
        return this.pipeOutput !== null;
    }

    public override write(value: number): void {
        if (this.pipeOutput === null) {
            return;
        }
        this.pipeOutput.push(value & 0xff);
    }

    public override writeBytes(buffer: Uint8Array | null, offset = 0, length = (buffer?.length ?? 0) - offset): void {
        if (
            this.pipeOutput === null ||
            buffer === null ||
            offset < 0 ||
            length < 0 ||
            offset + length > buffer.length
        ) {
            return;
        }
        if (length === 0) {
            return;
        }
        for (let i = 0; i < length; i++) this.pipeOutput.push(buffer[offset + i]!);
    }

    public override flush(): void {
        if (this.pipeOutput === null) {
            return;
        }
    }

    public override close(): void {
        if (this.pipeOutput === null) {
            return;
        }
        const input = Uint8Array.from(this.pipeOutput);
        this.pipeOutput = null;
        runPipeCommand(this.command!, input);
    }

    public override dispose(): void {
        this.close();
    }
}
