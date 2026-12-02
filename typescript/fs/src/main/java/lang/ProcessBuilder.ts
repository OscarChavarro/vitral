import { IOException } from "@vitral/base/java/io/IOException";
import type { Process } from "./Process.js";
import { _ShellProcess } from "./_ShellProcess.js";

/**
Emulation of `ProcessBuilder.Redirect`: where a standard stream of the
process goes.
*/
export class Redirect {
    /** A pipe to the `Process` streams (the default) */
    public static readonly PIPE = new Redirect(true);
    /** The same stream as this process */
    public static readonly INHERIT = new Redirect(false);

    private readonly pipe: boolean;

    private constructor(pipe: boolean) {
        this.pipe = pipe;
    }

    public equals(other: Redirect): boolean {
        return this.pipe === other.pipe;
    }
}

/**
Emulation of `java.lang.ProcessBuilder`. Deviation: the command is one
command line, run by `/bin/sh -c` (Java takes the program and its
arguments as separate strings). See `_ShellProcess` about when it runs.
*/
export class ProcessBuilder {
    public static readonly Redirect = Redirect;

    private readonly commandLine: string;
    private inputPipe: boolean;
    private outputPipe: boolean;

    public constructor(command: string) {
        this.commandLine = command;
        this.inputPipe = true;
        this.outputPipe = true;
    }

    /** Sets where the standard input of the process comes from. */
    public redirectInput(source: Redirect): ProcessBuilder {
        this.inputPipe = source.equals(Redirect.PIPE);
        return this;
    }

    /** Sets where the standard output of the process goes. */
    public redirectOutput(destination: Redirect): ProcessBuilder {
        this.outputPipe = destination.equals(Redirect.PIPE);
        return this;
    }

    /**
    Starts the command (its standard error is always inherited).
    @return the new process
    @throws IOException when the process cannot be started
    */
    public start(): Process {
        if (this.commandLine.length === 0) {
            throw new IOException("ProcessBuilder: empty command");
        }
        return new _ShellProcess(this.commandLine, this.inputPipe, this.outputPipe);
    }
}
