/**
Browser-safe counterpart of `System.out.print` / `System.out.println` for
diagnostic output in the platform-neutral base package.

Node-like runtimes expose a writable standard output, so `print` preserves the
Java "no line terminator" behavior there. Browsers have no standard output
stream; the text is then sent to `console.log`, which always terminates the
entry.
*/
type WritableStandardOutput = { write(text: string): unknown };

function standardOutput(): WritableStandardOutput | null {
    const runtime = globalThis as { process?: { stdout?: WritableStandardOutput } };
    const stdout = runtime.process?.stdout;
    return stdout !== undefined && typeof stdout.write === "function" ? stdout : null;
}

/** `System.out.print(text)`. */
export function platformPrint(text: string): void {
    const stdout = standardOutput();
    if (stdout !== null) {
        stdout.write(text);
        return;
    }
    console.log(text);
}

/** `System.out.println(text)`. */
export function platformPrintln(text: string): void {
    const stdout = standardOutput();
    if (stdout !== null) {
        stdout.write(text + "\n");
        return;
    }
    console.log(text);
}

function standardError(): WritableStandardOutput | null {
    const runtime = globalThis as { process?: { stderr?: WritableStandardOutput } };
    const stderr = runtime.process?.stderr;
    return stderr !== undefined && typeof stderr.write === "function" ? stderr : null;
}

/** `System.err.print(text)`. */
export function platformErrorPrint(text: string): void {
    const stderr = standardError();
    if (stderr !== null) {
        stderr.write(text);
        return;
    }
    console.error(text);
}

/** `System.err.println(text)`. */
export function platformErrorPrintln(text: string): void {
    const stderr = standardError();
    if (stderr !== null) {
        stderr.write(text + "\n");
        return;
    }
    console.error(text);
}

type FileReader = { readSync(descriptor: number, bytes: Uint8Array): number };
type HostProcess = { getBuiltinModule?(name: string): FileReader | undefined };

/**
`System.in.read(bytes)`: waits until the standard input has some bytes. A
browser has no standard input, so there it is always at its end.
@return the number of bytes, 0 at the end of the input
*/
export function platformRead(bytes: Uint8Array): number {
    const host = (globalThis as { process?: HostProcess }).process;
    const files = host?.getBuiltinModule?.("node:fs");
    if (files === undefined) {
        return 0;
    }
    for (;;) {
        try {
            return files.readSync(0, bytes);
        } catch (error) {
            const code = (error as { code?: string }).code;
            if (code === "EOF") {
                // Windows, at the end of a pipe
                return 0;
            }
            if (code !== "EAGAIN") {
                throw error;
            }
            // The input does not block: other code of Node uses it
            Atomics.wait(new Int32Array(new SharedArrayBuffer(4)), 0, 0, 10);
        }
    }
}
