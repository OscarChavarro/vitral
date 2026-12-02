import type { InputStream } from "@vitral/base/java/io/InputStream";
import type { OutputStream } from "@vitral/base/java/io/OutputStream";

/**
Emulation of `java.lang.Process`: a child process started by
`ProcessBuilder.start`.
*/
export abstract class Process {
    /**
    @return the standard output of the process (an empty stream when it
    is not redirected to a pipe)
    */
    public abstract getInputStream(): InputStream;

    /**
    @return the standard input of the process (a stream that discards
    its bytes when it is not redirected to a pipe)
    */
    public abstract getOutputStream(): OutputStream;

    /**
    Waits for the process to end.
    @return its exit value
    */
    public abstract waitFor(): number;

    /**
    @return the exit value of the ended process
    @throws IllegalThreadStateException when the process has not ended
    */
    public abstract exitValue(): number;

    /** Kills the process. */
    public abstract destroy(): void;
}
