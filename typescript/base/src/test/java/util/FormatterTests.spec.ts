import { describe, expect, it } from "vitest";
import { IOException } from "java/io/IOException.js";
import { OutputStream } from "java/io/OutputStream.js";
import { PrintStream } from "java/io/PrintStream.js";
import type { Appendable } from "java/lang/Appendable.js";
import { IllegalStateException } from "java/lang/IllegalStateException.js";
import { IndexOutOfBoundsException } from "java/lang/IndexOutOfBoundsException.js";
import { StringBuilder } from "java/lang/StringBuilder.js";
import { Formatter } from "java/util/Formatter.js";
import { FormatterClosedException } from "java/util/FormatterClosedException.js";

// The expected values are the ones of the JDK 17.

class LogStream extends OutputStream {
    public readonly text = new StringBuilder();
    public flushes = 0;
    public closes = 0;

    public override write(value: number): void {
        this.text.append(String.fromCharCode(value));
    }
    public override flush(): void {
        this.flushes++;
    }
    public override close(): void {
        this.closes++;
    }
}

class FailingAppendable implements Appendable {
    public append(): FailingAppendable {
        throw new IOException("bad");
    }
}

describe("FormatterTests", () => {
    it("ownStringBuilder", () => {
        const f = new Formatter();
        expect(f.format("%d-%s", 1, "a").format("!")).toBe(f);
        const out = f.out();
        expect(out).toBeInstanceOf(StringBuilder);
        expect(out.toString()).toBe("1-a!");
        expect(f.toString()).toBe("1-a!");
        f.flush();
        expect(f.ioException()).toBeNull();

        const g = new Formatter(null);
        expect(g.out()).toBeInstanceOf(StringBuilder);
    });

    it("closed", () => {
        const f = new Formatter();
        f.close();
        f.close();
        expect(() => f.out()).toThrow(FormatterClosedException);
        expect(() => f.toString()).toThrow(FormatterClosedException);
        expect(() => f.flush()).toThrow(FormatterClosedException);
        expect(() => f.format("x")).toThrow(IllegalStateException);
        expect(f.ioException()).toBeNull();
    });

    it("givenStringBuilder", () => {
        const sb = new StringBuilder("p");
        const f = new Formatter(sb);
        f.format("%d", 5);
        expect(f.out()).toBe(sb);
        expect(f.toString()).toBe("p5");
        f.close();
        expect(sb.toString()).toBe("p5");
    });

    it("outputStreamIsBuffered", () => {
        const log = new LogStream();
        const f = new Formatter(log);
        f.format("%s", "abc");
        f.out().append("xyz", 1, 2).append("-");
        expect(log.text.toString()).toBe("");
        f.flush();
        expect(log.text.toString()).toBe("abcy-");
        expect(log.flushes).toBe(1);
        f.format("d");
        f.close();
        expect(log.text.toString()).toBe("abcy-d");
        expect(log.flushes).toBe(2);
        expect(log.closes).toBe(1);
    });

    it("printStreamIsTheDestination", () => {
        const log = new LogStream();
        const ps = new PrintStream(log);
        const f = new Formatter(ps);
        f.format("%s", "abc");
        expect(f.out()).toBe(ps);
        expect(log.text.toString()).toBe("abc");
        f.close();
        expect(log.closes).toBe(1);
    });

    it("exceptionsOfTheDestination", () => {
        const f = new Formatter(new FailingAppendable());
        f.format("x");
        expect(f.ioException()?.getMessage()).toBe("bad");
        f.close();
        expect(f.ioException()?.getMessage()).toBe("bad");
    });

    it("appendables", () => {
        const sb = new StringBuilder();
        sb.append("abcdef", 2, 4).append("z");
        expect(sb.toString()).toBe("cdz");
        expect(() => sb.append("abc", 2, 1)).toThrow(IndexOutOfBoundsException);
        expect(() => sb.append("abc", 0, 9)).toThrow(IndexOutOfBoundsException);

        const log = new LogStream();
        const ps = new PrintStream(log);
        ps.append("abcdef", 2, 4).append("Q").append("z");
        expect(log.text.toString()).toBe("cdQz");
        expect(() => ps.append("abc", 2, 1)).toThrow(IndexOutOfBoundsException);
    });
});
