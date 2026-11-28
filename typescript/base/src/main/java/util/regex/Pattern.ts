import { IllegalArgumentException } from "../../lang/IllegalArgumentException.js";
import { UnsupportedOperationException } from "../../lang/UnsupportedOperationException.js";
import { Matcher } from "./Matcher.js";
import { PatternSyntaxException } from "./PatternSyntaxException.js";
import { JavaRegexTranslator } from "./_JavaRegexTranslator.js";

/**
Java's `java.util.regex.Pattern`. The Java expression is translated into an
ECMAScript expression with the same matching behavior (see
`_JavaRegexTranslator`) and run by the `RegExp` engine with the `v` flag.
*/
export class Pattern {
    public static readonly UNIX_LINES = 0x01;
    public static readonly CASE_INSENSITIVE = 0x02;
    public static readonly COMMENTS = 0x04;
    public static readonly MULTILINE = 0x08;
    public static readonly LITERAL = 0x10;
    public static readonly DOTALL = 0x20;
    public static readonly UNICODE_CASE = 0x40;
    public static readonly CANON_EQ = 0x80;
    public static readonly UNICODE_CHARACTER_CLASS = 0x100;
    private static readonly ALL_FLAGS = 0x1ff;

    private constructor(
        private readonly source: string,
        private readonly flagBits: number,
        private readonly expression: string,
    ) {}

    public static compile(regex: string, flags = 0): Pattern {
        if ((flags & ~Pattern.ALL_FLAGS) !== 0) {
            throw new IllegalArgumentException("Unknown flag 0x" + (flags >>> 0).toString(16));
        }
        if ((flags & (Pattern.CANON_EQ | Pattern.UNICODE_CHARACTER_CLASS)) !== 0) {
            throw new UnsupportedOperationException(
                "CANON_EQ and UNICODE_CHARACTER_CLASS have no ECMAScript counterpart",
            );
        }
        const expression = JavaRegexTranslator.translate(regex, flags);
        try {
            new RegExp(expression, "v");
        } catch (error) {
            throw new PatternSyntaxException(error instanceof Error ? error.message : String(error), regex, -1);
        }
        return new Pattern(regex, flags, expression);
    }

    /** `Pattern.matches(regex, input)`, which is also Java's `String.matches`. */
    public static matches(regex: string, input: string): boolean {
        return Pattern.compile(regex).matcher(input).matches();
    }

    public matcher(input: string): Matcher {
        return new Matcher(this.expression, "v", input);
    }

    public pattern(): string {
        return this.source;
    }

    public flags(): number {
        return this.flagBits;
    }

    public toString(): string {
        return this.source;
    }

    /**
    Java's `Pattern.split`, which is also `String.split(regex, limit)`: a
    zero-width match at the beginning gives no leading empty string, and a
    zero limit drops the trailing empty strings.
    */
    public split(input: string, limit = 0): string[] {
        let index = 0;
        const matchLimited = limit > 0;
        const list: string[] = [];
        const m = this.matcher(input);

        while (m.find()) {
            if (!matchLimited || list.length < limit - 1) {
                if (index === 0 && index === m.start() && m.start() === m.end()) {
                    continue;
                }
                list.push(input.substring(index, m.start()));
                index = m.end();
            } else if (list.length === limit - 1) {
                list.push(input.substring(index, input.length));
                index = m.end();
            }
        }

        // If no match was found, return this
        if (index === 0) return [input];

        // Add remaining segment
        if (!matchLimited || list.length < limit) list.push(input.substring(index, input.length));

        // Construct result
        let resultSize = list.length;
        if (limit === 0) {
            while (resultSize > 0 && list[resultSize - 1] === "") resultSize--;
        }
        return list.slice(0, resultSize);
    }
}
