import { _ArrivedBytes } from "../io/_ArrivedBytes.js";
import { _ConsoleInputStream } from "../io/_ConsoleInputStream.js";
import { _ConsoleOutputStream } from "../io/_ConsoleOutputStream.js";
import type { InputStream } from "../io/InputStream.js";
import { PrintStream } from "../io/PrintStream.js";
import { platformErrorPrint, platformPrint, platformRead } from "./_PlatformConsole.js";
import { platformGetProperty, platformSetProperty } from "./_PlatformProperties.js";
import { NullPointerException } from "./NullPointerException.js";
import { UnsupportedOperationException } from "./UnsupportedOperationException.js";

type HostProcess = { env?: Record<string, string | undefined>; exit?(status: number): void };

export class System {
    public static readonly out = new PrintStream(new _ConsoleOutputStream(platformPrint), true);
    public static readonly err = new PrintStream(new _ConsoleOutputStream(platformErrorPrint), true);
    /** The standard input, whose reads wait for its bytes. In a browser, which has none, it is always at its end. */
    public static readonly in: InputStream = new _ConsoleInputStream(platformRead, new _ArrivedBytes(0));

    /** Ends the process. A browser has none to end. */
    public static exit(status: number): void {
        const host = (globalThis as { process?: HostProcess }).process;
        if (typeof host?.exit !== "function") {
            throw new UnsupportedOperationException("System.exit");
        }
        host.exit(status);
    }

    /**
    `System.getProperty(String)` and `System.getProperty(String, String)`. No
    property is set when the program starts (see `_PlatformProperties`).
    @return the value, or `defaultValue` when the property is not set
    */
    public static getProperty(name: string): string | null;
    public static getProperty(name: string, defaultValue: string): string;
    public static getProperty(name: string, defaultValue: string | null = null): string | null {
        return platformGetProperty(name) ?? defaultValue;
    }

    /**
    Sets a system property (as `-Dname=value` does in Java).
    @return its previous value, or null if it was not set
    */
    public static setProperty(name: string, value: string): string | null {
        return platformSetProperty(name, value);
    }

    /**
    `System.getenv(String)`. A browser has no environment: no variable is set.
    @return the value of the variable, or null when it is not set
    */
    public static getenv(name: string): string | null {
        if (name === null || name === undefined) {
            throw new NullPointerException();
        }
        /// BORROW: environment of the process; valid in this function
        const environmentRef = (globalThis as { process?: HostProcess }).process?.env;
        return environmentRef !== undefined && Object.hasOwn(environmentRef, name)
            ? (environmentRef[name] ?? null)
            : null;
    }

    /** A monotonic clock, in nanoseconds. */
    public static nanoTime(): number {
        return performance.now() * 1_000_000;
    }
}
