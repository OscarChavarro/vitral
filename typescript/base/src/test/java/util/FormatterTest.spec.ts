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

describe("FormatterTest", () => {
    it("ownStringBuilder", () => {
        // 1. Arrange
        const f = new Formatter();

        const g = new Formatter(null);

        // Action
        const formatted = f.format("%d-%s", 1, "a").format("!");

        // Assert
        const out = f.out();
        expect(formatted).toBe(f);
        expect(out).toBeInstanceOf(StringBuilder);
        expect(out.toString()).toBe("1-a!");
        expect(f.toString()).toBe("1-a!");

        // Action
        f.flush();

        // Assert
        expect(f.ioException()).toBeNull();
        expect(g.out()).toBeInstanceOf(StringBuilder);
    });

    it("closed", () => {
        // 1. Arrange
        const f = new Formatter();
        f.close();
        f.close();

        // Action / Assert
        expect(() => f.out()).toThrow(FormatterClosedException);

        expect(() => f.toString()).toThrow(FormatterClosedException);

        expect(() => f.flush()).toThrow(FormatterClosedException);

        expect(() => f.format("x")).toThrow(IllegalStateException);

        // Assert
        expect(f.ioException()).toBeNull();
    });

    it("givenStringBuilder", () => {
        // 1. Arrange
        const sb = new StringBuilder("p");
        const f = new Formatter(sb);

        // Action
        f.format("%d", 5);

        // Assert
        expect(f.out()).toBe(sb);
        expect(f.toString()).toBe("p5");

        // Action
        f.close();

        // Assert
        expect(sb.toString()).toBe("p5");
    });

    it("outputStreamIsBuffered", () => {
        // 1. Arrange
        const log = new LogStream();
        const f = new Formatter(log);

        // Action
        f.format("%s", "abc");
        f.out().append("xyz", 1, 2).append("-");

        // Assert
        expect(log.text.toString()).toBe("");

        // Action
        f.flush();

        // Assert
        expect(log.text.toString()).toBe("abcy-");
        expect(log.flushes).toBe(1);

        // Action
        f.format("d");
        f.close();

        // Assert
        expect(log.text.toString()).toBe("abcy-d");
        expect(log.flushes).toBe(2);
        expect(log.closes).toBe(1);
    });

    it("printStreamIsTheDestination", () => {
        // 1. Arrange
        const log = new LogStream();
        const ps = new PrintStream(log);
        const f = new Formatter(ps);

        // Action
        f.format("%s", "abc");

        // Assert
        expect(f.out()).toBe(ps);
        expect(log.text.toString()).toBe("abc");

        // Action
        f.close();

        // Assert
        expect(log.closes).toBe(1);
    });

    it("exceptionsOfTheDestination", () => {
        // 1. Arrange
        const f = new Formatter(new FailingAppendable());

        // Action
        f.format("x");

        // Assert
        expect(f.ioException()?.getMessage()).toBe("bad");

        // Action
        f.close();

        // Assert
        expect(f.ioException()?.getMessage()).toBe("bad");
    });

    it("appendables", () => {
        // 1. Arrange
        const sb = new StringBuilder();

        const log = new LogStream();
        const ps = new PrintStream(log);

        // Action
        sb.append("abcdef", 2, 4).append("z");

        // Assert
        expect(sb.toString()).toBe("cdz");

        // Action / Assert
        expect(() => sb.append("abc", 2, 1)).toThrow(IndexOutOfBoundsException);

        expect(() => sb.append("abc", 0, 9)).toThrow(IndexOutOfBoundsException);

        // Action
        ps.append("abcdef", 2, 4).append("Q").append("z");

        // Assert
        expect(log.text.toString()).toBe("cdQz");

        // Action / Assert
        expect(() => ps.append("abc", 2, 1)).toThrow(IndexOutOfBoundsException);
    });
});
