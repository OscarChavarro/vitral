import { spawnSync, type SpawnSyncReturns } from "node:child_process";

/**
Java's `processBuilderForCommand` and `ProcessBuilder.start` for the pipe
streams. Node has no synchronous pipe to a running child process, so the
TypeScript streams run the command to completion with `spawnSync`: the
input stream runs it when it is created and reads its whole standard output,
and the output stream collects the written bytes and passes them as the
standard input when it is closed. Java discards the standard error (it is
piped and never read); here it is captured and dropped. The exit status is
ignored, as in Java.
@return the standard output, or null if the shell could not be started
(Java's `IOException` from `start()`)
*/
export function runPipeCommand(command: string, input: Uint8Array | null): Uint8Array | null {
    const windows = process.platform === "win32";
    const shell = windows ? "cmd.exe" : "/bin/sh";
    const args = windows ? ["/c", command] : ["-c", command];
    let result: SpawnSyncReturns<Buffer>;
    try {
        result = spawnSync(shell, args, {
            input: input ?? undefined,
            stdio: [input === null ? "ignore" : "pipe", "pipe", "pipe"],
            maxBuffer: Number.MAX_SAFE_INTEGER,
        });
    } catch {
        return null;
    }
    if (result.error !== undefined) return null;
    return new Uint8Array(result.stdout.buffer, result.stdout.byteOffset, result.stdout.byteLength);
}
