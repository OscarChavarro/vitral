import { spawnSync, type SpawnSyncReturns } from "node:child_process";
import { constants } from "node:os";
import { InputStream } from "@vitral/base/java/io/InputStream";
import { ByteArrayOutputStream } from "@vitral/base/java/io/ByteArrayOutputStream";
import { OutputStream } from "@vitral/base/java/io/OutputStream";
import { IllegalThreadStateException } from "@vitral/base/java/lang/IllegalThreadStateException";
import { IOException } from "@vitral/base/java/io/IOException";
import { Process } from "./Process.js";

/** The standard output of a child process, or an empty stream. */
class ProcessInputStream extends InputStream {
    private readonly process: _ShellProcess;
    private position = 0;
    private open = true;

    public constructor(process: _ShellProcess) {
        super();
        this.process = process;
    }

    public override read(): number {
        const byte = new Uint8Array(1);
        return this.readBytes(byte, 0, 1) < 0 ? -1 : byte[0]!;
    }

    public override readBytes(buffer: Uint8Array, offset = 0, length = buffer.length - offset): number {
        InputStream.requireRange(buffer, offset, length);
        if (!this.open) {
            return -1;
        }
        if (length === 0) {
            return 0;
        }
        const output = this.process.run();
        const count = Math.min(length, output.length - this.position);
        if (count <= 0) {
            return -1;
        }
        buffer.set(output.subarray(this.position, this.position + count), offset);
        this.position += count;
        return count;
    }

    public override close(): void {
        this.open = false;
    }
}

/** The standard input of a child process, or a stream that discards. */
class ProcessOutputStream extends OutputStream {
    private readonly process: _ShellProcess;
    private readonly bytes = new ByteArrayOutputStream();
    private open: boolean;

    public constructor(process: _ShellProcess, open: boolean) {
        super();
        this.process = process;
        this.open = open;
    }

    public override write(value: number): void {
        if (this.open) {
            this.bytes.write(value);
        }
    }

    public override writeBytes(buffer: Uint8Array, offset = 0, length = buffer.length - offset): void {
        OutputStream.requireRange(buffer, offset, length);
        if (this.open) {
            this.bytes.writeBytes(buffer, offset, length);
        }
    }

    public override close(): void {
        if (this.open) {
            this.process.run();
        }
    }

    /** Ends the stream. @return the bytes written in it */
    public finish(): Uint8Array {
        this.open = false;
        return this.bytes.toByteArray();
    }
}

/**
A child process of the shell (internal to `ProcessBuilder`).

Node has no synchronous pipe to a running child process, so the command runs
to completion with `spawnSync`, once its whole standard input is known: when
the process is started if the input is inherited; otherwise when the output
stream is closed, the input stream is read or the process is waited for. Bytes
written later are discarded, and a command that reads its input only after
its output was read can not be driven.
*/
export class _ShellProcess extends Process {
    private readonly commandLine: string;
    private readonly inputPipe: boolean;
    private readonly outputPipe: boolean;
    private readonly input: ProcessInputStream;
    private readonly output: ProcessOutputStream;
    private standardOutput: Uint8Array = new Uint8Array(0);
    private ended = false;
    private exitCode = -1;

    public constructor(commandLine: string, inputPipe: boolean, outputPipe: boolean) {
        super();
        this.commandLine = commandLine;
        this.inputPipe = inputPipe;
        this.outputPipe = outputPipe;
        this.input = new ProcessInputStream(this);
        this.output = new ProcessOutputStream(this, inputPipe);
        if (!inputPipe) {
            this.run();
        }
    }

    /**
    Runs the command, the first time.
    @return its standard output (empty when it is not redirected to a pipe)
    @throws IOException when the shell can not be started
    */
    public run(): Uint8Array {
        if (this.ended) {
            return this.standardOutput;
        }
        this.ended = true;
        const written = this.output.finish();
        const windows = process.platform === "win32";
        const result: SpawnSyncReturns<Buffer> = spawnSync(
            windows ? "cmd.exe" : "/bin/sh",
            windows ? ["/c", this.commandLine] : ["-c", this.commandLine],
            {
                input: this.inputPipe ? written : undefined,
                stdio: [this.inputPipe ? "pipe" : "inherit", this.outputPipe ? "pipe" : "inherit", "inherit"],
                maxBuffer: Number.MAX_SAFE_INTEGER,
            },
        );
        if (result.status !== null) {
            this.exitCode = result.status;
        } else if (result.signal !== null) {
            this.exitCode = 128 + constants.signals[result.signal];
        } else {
            throw new IOException("ProcessBuilder: cannot start a process");
        }
        if (this.outputPipe) {
            this.standardOutput = result.stdout;
        }
        return this.standardOutput;
    }

    public getInputStream(): InputStream {
        return this.input;
    }

    public getOutputStream(): OutputStream {
        return this.output;
    }

    public waitFor(): number {
        this.run();
        this.input.close();
        return this.exitCode;
    }

    public exitValue(): number {
        if (!this.ended) {
            throw new IllegalThreadStateException("process has not exited");
        }
        return this.exitCode;
    }

    public destroy(): void {
        if (!this.ended) {
            this.ended = true;
            this.output.finish();
            this.exitCode = 128 + constants.signals.SIGTERM;
        }
    }
}
