import { UnsupportedOperationException } from "../../lang/UnsupportedOperationException.js";
import { PatternSyntaxException } from "./PatternSyntaxException.js";

/**
Translates a `java.util.regex` pattern into an ECMAScript pattern for the `v`
flag, so that the `RegExp` engine matches what Java's engine matches.

The constructs whose meaning differs between the dialects are emitted
explicitly: `.`, `^`, `$`, `\A`, `\z`, `\Z`, `\b`, `\B`, `\s`, `\S`, `\h`,
`\v`, `\R`, `\Q...\E`, octal, `\x{...}`, `\e`, `\a` and `\c` escapes, the
POSIX and Unicode `\p{...}` classes, nested classes with union and `&&`
intersection, inline flags with Java scoping (until the end of the enclosing
group), comments mode, `LITERAL`, `UNIX_LINES`, and ASCII-only
case-insensitive matching (Java's default without `UNICODE_CASE`).

Java constructs with no ECMAScript counterpart (possessive quantifiers,
atomic groups, `\G`, `\X`, `\N{...}`, Unicode blocks (`\p{InX}`), the
`java*` properties without a Unicode property equivalent, `CANON_EQ`,
`UNICODE_CHARACTER_CLASS`, and case-insensitive back references) throw
`UnsupportedOperationException`; they do not occur in Vitral's Java sources.
Remaining documented differences: Java tries zero-width matches between the
two halves of a surrogate pair and ECMAScript does not; Java accepts a
repetition after a repetition (`x{2}{3}`); `\b` ignores Java's special case
for non-spacing marks after a word character; `UNICODE_CASE` on non-ASCII
letters uses ECMAScript case folding; and ECMAScript accepts unbounded
look-behind that Java rejects.
*/

const UNIX_LINES = 0x01;
const CASE_INSENSITIVE = 0x02;
const COMMENTS = 0x04;
const MULTILINE = 0x08;
const LITERAL = 0x10;
const DOTALL = 0x20;
const UNICODE_CASE = 0x40;

const ANY = "[\\s\\S]";
const BEGIN = "(?:(?<![\\s\\S]))";
const END = "(?:(?![\\s\\S]))";
const WORD = "[\\p{L}\\p{Nd}_]";
const SPACE = "[\\u{20}\\u{9}\\u{a}\\u{b}\\u{c}\\u{d}]";
const HORIZONTAL = "[\\u{20}\\u{9}\\u{a0}\\u{1680}\\u{180e}\\u{2000}-\\u{200a}\\u{202f}\\u{205f}\\u{3000}]";
const VERTICAL = "[\\u{a}-\\u{d}\\u{85}\\u{2028}\\u{2029}]";

const POSIX: Record<string, string> = {
    Lower: "\\u{61}-\\u{7a}",
    Upper: "\\u{41}-\\u{5a}",
    ASCII: "\\u{0}-\\u{7f}",
    Alpha: "\\u{41}-\\u{5a}\\u{61}-\\u{7a}",
    Digit: "\\u{30}-\\u{39}",
    Alnum: "\\u{30}-\\u{39}\\u{41}-\\u{5a}\\u{61}-\\u{7a}",
    Punct: "\\u{21}-\\u{2f}\\u{3a}-\\u{40}\\u{5b}-\\u{60}\\u{7b}-\\u{7e}",
    Graph: "\\u{21}-\\u{7e}",
    Print: "\\u{20}-\\u{7e}",
    Blank: "\\u{20}\\u{9}",
    Cntrl: "\\u{0}-\\u{1f}\\u{7f}",
    XDigit: "\\u{30}-\\u{39}\\u{41}-\\u{46}\\u{61}-\\u{66}",
    Space: "\\u{20}\\u{9}-\\u{d}",
};

const BINARY_PROPERTIES: Record<string, string> = {
    ALPHABETIC: "Alphabetic",
    IDEOGRAPHIC: "Ideographic",
    LETTER: "L",
    LOWERCASE: "Lowercase",
    UPPERCASE: "Uppercase",
    TITLECASE: "Lt",
    PUNCTUATION: "P",
    CONTROL: "Cc",
    WHITE_SPACE: "White_Space",
    WHITESPACE: "White_Space",
    DIGIT: "Nd",
    HEX_DIGIT: "Hex_Digit",
    HEXDIGIT: "Hex_Digit",
    JOIN_CONTROL: "Join_Control",
    JOINCONTROL: "Join_Control",
    NONCHARACTER_CODE_POINT: "Noncharacter_Code_Point",
    NONCHARACTERCODEPOINT: "Noncharacter_Code_Point",
    ASSIGNED: "Assigned",
    EMOJI: "Emoji",
};

/** `Character.toUpperCase(int)` / `toLowerCase(int)`: the simple (single code point) mapping. */
function simpleCase(codePoint: number, upper: boolean): number {
    const character = String.fromCodePoint(codePoint);
    const mapped = upper ? character.toUpperCase() : character.toLowerCase();
    return mapped.length === character.length || [...mapped].length === 1 ? mapped.codePointAt(0)! : codePoint;
}

/** The `java*` properties, as class bodies: the `Character.isX` methods. */
const JAVA_PROPERTIES: Record<string, string> = {
    javaLowerCase: "\\p{Lowercase}",
    javaUpperCase: "\\p{Uppercase}",
    javaAlphabetic: "\\p{Alphabetic}",
    javaIdeographic: "\\p{Ideographic}",
    javaTitleCase: "\\p{Lt}",
    javaDigit: "\\p{Nd}",
    javaLetter: "\\p{L}",
    javaLetterOrDigit: "\\p{L}\\p{Nd}",
    javaDefined: "\\P{Cn}",
    javaISOControl: "\\u{0}-\\u{1f}\\u{7f}-\\u{9f}",
    javaSpaceChar: "\\p{Zs}\\p{Zl}\\p{Zp}",
    javaWhitespace: "[[\\p{Zs}\\p{Zl}\\p{Zp}]--[\\u{a0}\\u{2007}\\u{202f}]]\\u{9}-\\u{d}\\u{1c}-\\u{1f}",
    javaMirrored: "\\p{Bidi_Mirrored}",
};

function hex(codePoint: number): string {
    return "\\u{" + codePoint.toString(16) + "}";
}

function isAsciiSpace(c: number): boolean {
    return c === 0x20 || (c >= 0x09 && c <= 0x0d);
}

function isDigit(c: number): boolean {
    return c >= 0x30 && c <= 0x39;
}

function isAsciiLetter(c: number): boolean {
    return (c >= 0x41 && c <= 0x5a) || (c >= 0x61 && c <= 0x7a);
}

function propertyIsValid(property: string): boolean {
    try {
        new RegExp(property, "v");
        return true;
    } catch {
        return false;
    }
}

/** A translated character class body item. */
interface ClassItem {
    text: string;
    /** Literal ranges, so that ASCII case-insensitive matching can add the other case */
    ranges: [number, number][];
}

export class JavaRegexTranslator {
    private index = 0;
    private groupsOpened = 0;

    private constructor(
        private readonly source: string,
        private readonly initialFlags: number,
    ) {}

    /**
    @param regex Java pattern
    @param flags `java.util.regex.Pattern` flag bits
    @return ECMAScript source for a `RegExp` with the `v` flag
    */
    public static translate(regex: string, flags: number): string {
        /// OWN: released at the end of this function
        const translator = new JavaRegexTranslator(regex, flags);
        return translator.translatePattern();
    }

    private translatePattern(): string {
        if ((this.initialFlags & LITERAL) !== 0) {
            let out = "";
            for (const character of this.source) {
                out += this.literal(character.codePointAt(0)!, this.initialFlags);
            }
            return out;
        }
        const out = this.body(this.initialFlags);
        if (this.index < this.source.length) throw this.error("Unmatched closing ')'", this.index - 1);
        return out;
    }

    /// OWN (return): new object; the caller owns it
    private error(description: string, index: number): PatternSyntaxException {
        return new PatternSyntaxException(description, this.source, index);
    }

    /// OWN (return): new object; the caller owns it
    private unsupported(construct: string): UnsupportedOperationException {
        return new UnsupportedOperationException(
            "Java regex construct without ECMAScript counterpart: " + construct + " in " + this.source,
        );
    }

    private peek(): number {
        return this.index < this.source.length ? this.source.codePointAt(this.index)! : -1;
    }

    private next(): number {
        const c = this.peek();
        if (c >= 0) this.index += c > 0xffff ? 2 : 1;
        return c;
    }

    private skipComments(flags: number): void {
        if ((flags & COMMENTS) === 0) return;
        for (;;) {
            const c = this.peek();
            if (c >= 0 && isAsciiSpace(c)) {
                this.index++;
            } else if (c === 0x23 /* # */) {
                while (this.index < this.source.length && !this.isLineSeparator(this.peek(), flags)) this.index++;
            } else {
                return;
            }
        }
    }

    private isLineSeparator(c: number, flags: number): boolean {
        if ((flags & UNIX_LINES) !== 0) return c === 0x0a;
        return c === 0x0a || c === 0x0d || c === 0x85 || c === 0x2028 || c === 0x2029;
    }

    /** Alternatives up to the closing parenthesis of the group (not consumed). */
    private body(startFlags: number): string {
        let flags = startFlags;
        let out = "";
        for (;;) {
            this.skipComments(flags);
            const c = this.peek();
            if (c < 0 || c === 0x29 /* ) */) return out;
            if (c === 0x7c /* | */) {
                this.index++;
                out += "|";
                continue;
            }
            if (c === 0x28 /* ( */) {
                const inline = this.inlineFlags(flags);
                if (inline !== null) {
                    flags = inline;
                    continue;
                }
            }
            const atom = this.atom(flags);
            out += atom + this.quantifier(flags);
        }
    }

    /**
    Parses `(?flags)` at the current position.
    @return the new flags, or null if the group is not a bare flag group
    */
    private inlineFlags(flags: number): number | null {
        const match = /^\(\?([idmsuxU]*)(?:-([idmsuxU]*))?\)/.exec(this.source.substring(this.index));
        if (match === null || match[0] === "(?)") return null;
        this.index += match[0].length;
        return this.applyFlags(flags, match[1] ?? "", match[2] ?? "");
    }

    private applyFlags(flags: number, on: string, off: string): number {
        const bit = (letter: string): number => {
            switch (letter) {
                case "i":
                    return CASE_INSENSITIVE;
                case "d":
                    return UNIX_LINES;
                case "m":
                    return MULTILINE;
                case "s":
                    return DOTALL;
                case "u":
                    return UNICODE_CASE;
                case "x":
                    return COMMENTS;
                default:
                    throw this.unsupported("(?U)");
            }
        };
        for (const letter of on) flags |= bit(letter);
        for (const letter of off) flags &= ~bit(letter);
        return flags;
    }

    private atom(flags: number): string {
        const start = this.index;
        const c = this.next();
        switch (c) {
            case 0x28: // (
                return this.group(flags, start);
            case 0x5b: // [
                return this.wrapCase(this.characterClass(flags), flags);
            case 0x2e: // .
                if ((flags & DOTALL) !== 0) return ANY;
                return (flags & UNIX_LINES) !== 0 ? "[^\\n]" : "[^\\n\\r\\u0085\\u2028\\u2029]";
            case 0x5e: // ^
                return this.caret(flags);
            case 0x24: // $
                return this.dollar(flags, (flags & MULTILINE) !== 0);
            case 0x5c: // \
                return this.escape(flags);
            case 0x2a: // *
            case 0x2b: // +
            case 0x3f: // ?
                throw this.error("Dangling meta character '" + String.fromCodePoint(c) + "'", start);
            case 0x7b: // {
                throw this.error("Illegal repetition", start);
            default:
                return this.literal(c, flags);
        }
    }

    private group(flags: number, start: number): string {
        let prefix: string;
        let groupFlags = flags;
        const rest = this.source.substring(this.index);
        if (rest.startsWith("?:")) {
            this.index += 2;
            prefix = "(?:";
        } else if (rest.startsWith("?=") || rest.startsWith("?!")) {
            this.index += 2;
            prefix = "(" + rest.substring(0, 2);
        } else if (rest.startsWith("?<=") || rest.startsWith("?<!")) {
            this.index += 3;
            prefix = "(" + rest.substring(0, 3);
        } else if (rest.startsWith("?>")) {
            throw this.unsupported("atomic group (?>");
        } else if (rest.startsWith("?<")) {
            const name = /^\?<([a-zA-Z][a-zA-Z0-9]*)>/.exec(rest);
            if (name === null) throw this.error("named capturing group is missing trailing '>'", this.index + 1);
            this.index += name[0].length;
            this.groupsOpened++;
            prefix = "(?<" + name[1] + ">";
        } else if (rest.startsWith("?")) {
            const scoped = /^\?([idmsuxU]*)(?:-([idmsuxU]*))?:/.exec(rest);
            if (scoped === null) throw this.error("Unknown inline modifier", this.index + 1);
            this.index += scoped[0].length;
            groupFlags = this.applyFlags(flags, scoped[1] ?? "", scoped[2] ?? "");
            prefix = "(?:";
        } else {
            this.groupsOpened++;
            prefix = "(";
        }
        const inner = this.body(groupFlags);
        if (this.next() !== 0x29) throw this.error("Unclosed group", this.source.length);
        void start;
        return prefix + inner + ")";
    }

    private quantifier(flags: number): string {
        this.skipComments(flags);
        const c = this.peek();
        let out: string;
        if (c === 0x2a || c === 0x2b || c === 0x3f) {
            this.index++;
            out = String.fromCodePoint(c);
        } else if (c === 0x7b) {
            const repetition = /^\{(\d+)(,(\d*))?\}/.exec(this.source.substring(this.index));
            if (repetition === null) throw this.error("Illegal repetition", this.index + 1);
            const low = Number(repetition[1]);
            const high = repetition[3] === undefined || repetition[3] === "" ? Infinity : Number(repetition[3]);
            if (repetition[2] !== undefined && high < low) {
                throw this.error("Illegal repetition range", this.index + repetition[0].length - 1);
            }
            this.index += repetition[0].length;
            out = repetition[0];
        } else {
            return "";
        }
        const modifier = this.peek();
        if (modifier === 0x3f) {
            this.index++;
            out += "?";
        } else if (modifier === 0x2b) {
            throw this.unsupported("possessive quantifier");
        }
        return out;
    }

    private caret(flags: number): string {
        if ((flags & MULTILINE) === 0) return BEGIN;
        if ((flags & UNIX_LINES) !== 0) return "(?:" + BEGIN + "|(?<=\\n)(?=" + ANY + "))";
        return "(?:" + BEGIN + "|(?<=[\\n\\u0085\\u2028\\u2029]|\\r(?!\\n))(?=" + ANY + "))";
    }

    /** `$` and `\Z`: Java's `Dollar` and `UnixDollar` nodes. */
    private dollar(flags: number, multiline: boolean): string {
        if ((flags & UNIX_LINES) !== 0) {
            return multiline ? "(?=\\n|" + END + ")" : "(?=\\n?" + END + ")";
        }
        if (multiline) return "(?:(?=[\\r\\u0085\\u2028\\u2029])|(?<!\\r)(?=\\n)|" + END + ")";
        return (
            "(?:" + END + "|(?=\\r\\n" + END + ")|(?<!\\r)(?=\\n" + END + ")|(?=[\\r\\u0085\\u2028\\u2029]" + END + "))"
        );
    }

    /** A literal code point, with Java's case-insensitive matching. */
    private literal(c: number, flags: number): string {
        const text = (c >= 0x30 && c <= 0x39) || isAsciiLetter(c) || c === 0x5f ? String.fromCodePoint(c) : hex(c);
        if ((flags & CASE_INSENSITIVE) === 0) return text;
        if ((flags & UNICODE_CASE) !== 0) {
            // Java matches exactly a character whose simple upper case folds back to itself
            const upper = simpleCase(c, true);
            return upper === simpleCase(upper, false) ? text : "(?i:" + text + ")";
        }
        if (!isAsciiLetter(c)) return text;
        return "[" + String.fromCodePoint(c | 0x20) + String.fromCodePoint(c & ~0x20) + "]";
    }

    private wrapCase(classText: string, flags: number): string {
        return (flags & (CASE_INSENSITIVE | UNICODE_CASE)) === (CASE_INSENSITIVE | UNICODE_CASE)
            ? "(?i:" + classText + ")"
            : classText;
    }

    /** An escape outside a character class; the backslash is consumed. */
    private escape(flags: number): string {
        const start = this.index - 1;
        const c = this.next();
        if (c < 0) throw this.error("Unexpected internal error", this.source.length);
        if (c >= 0x31 && c <= 0x39) return this.backReference(c - 0x30, flags);
        switch (c) {
            case 0x41: // A
                return BEGIN;
            case 0x7a: // z
                return END;
            case 0x5a: // Z
                return this.dollar(flags, false);
            case 0x62: // b
                if (this.peek() === 0x7b) throw this.unsupported("\\b{g}");
                return "(?:(?<=" + WORD + ")(?!" + WORD + ")|(?<!" + WORD + ")(?=" + WORD + "))";
            case 0x42: // B
                return "(?:(?<=" + WORD + ")(?=" + WORD + ")|(?<!" + WORD + ")(?!" + WORD + "))";
            case 0x52: // R
                return "(?:\\r\\n|" + VERTICAL + ")";
            case 0x47: // G
                throw this.unsupported("\\G");
            case 0x58: // X
                throw this.unsupported("\\X");
            case 0x4e: // N
                throw this.unsupported("\\N{...}");
            case 0x6b: {
                // k<name>
                const name = /^<([a-zA-Z][a-zA-Z0-9]*)>/.exec(this.source.substring(this.index));
                if (name === null) throw this.error("\\k is not followed by '<' for named capturing group", this.index);
                this.index += name[0].length;
                if ((flags & CASE_INSENSITIVE) !== 0) throw this.unsupported("case-insensitive back reference");
                return "(?:\\k<" + name[1] + ">)";
            }
            case 0x51: {
                // Q ... E
                const end = this.source.indexOf("\\E", this.index);
                const quoted = this.source.substring(this.index, end < 0 ? this.source.length : end);
                this.index = end < 0 ? this.source.length : end + 2;
                let out = "";
                for (const character of quoted) out += this.literal(character.codePointAt(0)!, flags);
                return out;
            }
            default: {
                const item = this.classEscape(c, flags, start);
                if (item.ranges.length === 1 && item.ranges[0]![0] === item.ranges[0]![1] && item.text === "") {
                    return this.literal(item.ranges[0]![0], flags);
                }
                return this.wrapCase("[" + item.text + "]", flags);
            }
        }
    }

    private backReference(first: number, flags: number): string {
        let reference = first;
        while (isDigit(this.peek())) {
            const extended = reference * 10 + (this.peek() - 0x30);
            if (this.groupsOpened < extended) break;
            reference = extended;
            this.index++;
        }
        if ((flags & CASE_INSENSITIVE) !== 0) throw this.unsupported("case-insensitive back reference");
        return "(?:\\" + reference + ")";
    }

    /**
    An escape valid inside a character class (also used outside one); the
    escaped character `c` is consumed.
    @return an item with class text, or with an empty text and a single
    literal range for an escaped literal
    */
    /// OWN (return): new object; the caller owns it
    private classEscape(c: number, flags: number, start: number): ClassItem {
        const literal = (value: number): ClassItem => ({ text: "", ranges: [[value, value]] });
        switch (c) {
            case 0x64: // d
                return { text: "\\d", ranges: [] };
            case 0x44: // D
                return { text: "\\D", ranges: [] };
            case 0x77: // w
                return { text: "\\w", ranges: [] };
            case 0x57: // W
                return { text: "\\W", ranges: [] };
            case 0x73: // s
                return { text: SPACE, ranges: [] };
            case 0x53: // S
                return { text: "[^" + SPACE.substring(1), ranges: [] };
            case 0x68: // h
                return { text: HORIZONTAL, ranges: [] };
            case 0x48: // H
                return { text: "[^" + HORIZONTAL.substring(1), ranges: [] };
            case 0x76: // v
                return { text: VERTICAL, ranges: [] };
            case 0x56: // V
                return { text: "[^" + VERTICAL.substring(1), ranges: [] };
            case 0x70: // p
            case 0x50: // P
                return { text: this.property(c === 0x50, start), ranges: [] };
            case 0x74: // t
                return literal(0x09);
            case 0x6e: // n
                return literal(0x0a);
            case 0x72: // r
                return literal(0x0d);
            case 0x66: // f
                return literal(0x0c);
            case 0x61: // a
                return literal(0x07);
            case 0x65: // e
                return literal(0x1b);
            case 0x30: // 0: octal
                return literal(this.octal(start));
            case 0x63: {
                // c: control character
                const control = this.next();
                if (control < 0) throw this.error("Illegal control escape sequence", this.index);
                return literal(control ^ 64);
            }
            case 0x78: // x
                return literal(this.hexEscape(start));
            case 0x75: // u
                return literal(this.unicodeEscape(start));
            default:
                if (isAsciiLetter(c) || isDigit(c)) throw this.error("Illegal/unsupported escape sequence", start + 1);
                return literal(c);
        }
    }

    private octal(start: number): number {
        const digit = (offset: number): number => {
            const value = this.source.charCodeAt(this.index + offset) - 0x30;
            return value >= 0 && value <= 7 ? value : -1;
        };
        const n = digit(0);
        if (n < 0) throw this.error("Illegal octal escape sequence", start + 1);
        const m = digit(1);
        if (m < 0) {
            this.index += 1;
            return n;
        }
        const o = digit(2);
        if (o >= 0 && n <= 3) {
            this.index += 3;
            return n * 64 + m * 8 + o;
        }
        this.index += 2;
        return n * 8 + m;
    }

    private hexEscape(start: number): number {
        const rest = this.source.substring(this.index);
        const braced = /^\{([0-9a-fA-F]+)\}/.exec(rest);
        if (braced !== null) {
            const value = parseInt(braced[1]!, 16);
            if (braced[1]!.length > 8 || value > 0x10ffff) throw this.error("Hexadecimal codepoint is too big", start);
            this.index += braced[0].length;
            return value;
        }
        const pair = /^[0-9a-fA-F]{2}/.exec(rest);
        if (pair === null) throw this.error("Illegal hexadecimal escape sequence", this.index);
        this.index += 2;
        return parseInt(pair[0], 16);
    }

    private unicodeEscape(start: number): number {
        const unit = (): number => {
            const digits = /^[0-9a-fA-F]{4}/.exec(this.source.substring(this.index));
            if (digits === null) {
                const valid = /^[0-9a-fA-F]*/.exec(this.source.substring(this.index))![0].length;
                throw this.error("Illegal Unicode escape sequence", this.index + valid);
            }
            this.index += 4;
            return parseInt(digits[0], 16);
        };
        const high = unit();
        void start;
        if (high >= 0xd800 && high <= 0xdbff && this.source.startsWith("\\u", this.index)) {
            const saved = this.index;
            this.index += 2;
            const low = unit();
            if (low >= 0xdc00 && low <= 0xdfff) return 0x10000 + ((high - 0xd800) << 10) + (low - 0xdc00);
            this.index = saved;
        }
        return high;
    }

    /** `\p{...}` and `\pL`; the `p` or `P` is consumed. */
    private property(negated: boolean, start: number): string {
        let name: string;
        let nameEnd = this.index;
        if (this.peek() === 0x7b) {
            const end = this.source.indexOf("}", this.index);
            if (end < 0) throw this.error("Unclosed character family", this.source.length);
            name = this.source.substring(this.index + 1, end);
            nameEnd = end;
            this.index = end + 1;
        } else {
            const c = this.next();
            if (c < 0) throw this.error("Illegal character family", start);
            name = String.fromCodePoint(c);
        }
        const posix = POSIX[name];
        if (posix !== undefined) return (negated ? "[^" : "[") + posix + "]";
        const p = negated ? "\\P" : "\\p";
        let expression: string | null = null;
        const equals = name.indexOf("=");
        if (equals >= 0) {
            const key = name.substring(0, equals);
            const value = name.substring(equals + 1);
            if (key === "sc" || key === "script") expression = p + "{Script=" + value + "}";
            else if (key === "gc" || key === "general_category") expression = p + "{" + value + "}";
            else throw this.unsupported("\\p{" + name + "}");
        } else if (name.startsWith("java")) {
            const java = JAVA_PROPERTIES[name];
            if (java === undefined) throw this.unsupported("\\p{" + name + "}");
            return (negated ? "[^" : "[") + java + "]";
        } else if (name.startsWith("In")) {
            throw this.unsupported("\\p{" + name + "}");
        } else if (name.startsWith("Is")) {
            const property = name.substring(2);
            const binary = BINARY_PROPERTIES[property.toUpperCase()];
            if (binary !== undefined) expression = p + "{" + binary + "}";
            else if (propertyIsValid("\\p{" + property + "}") && /^[A-Z][a-z&]?$/.test(property))
                expression = p + "{" + property + "}";
            else expression = p + "{Script=" + property + "}";
        } else if (name === "LD") {
            return (negated ? "[^" : "[") + "\\p{L}\\p{Nd}]";
        } else if (name === "all") {
            return negated ? "[^" + ANY.substring(1) : ANY;
        } else {
            expression = p + "{" + name + "}";
        }
        if (!propertyIsValid(expression)) throw this.error("Unknown character property name {" + name + "}", nameEnd);
        return expression;
    }

    /** A character class; the opening bracket is consumed. */
    private characterClass(flags: number): string {
        const start = this.index - 1;
        let negated = false;
        if (this.peek() === 0x5e) {
            this.index++;
            negated = true;
        }
        const segments: string[] = [];
        let items: ClassItem[] = [];
        const closeSegment = (): void => {
            if (items.length > 0) segments.push(this.segmentText(items, flags));
            items = [];
        };
        for (;;) {
            this.skipComments(flags);
            const c = this.peek();
            if (c < 0) throw this.error("Unclosed character class", this.source.length - 1);
            if (c === 0x5d /* ] */ && this.index > start + (negated ? 2 : 1)) {
                this.index++;
                break;
            }
            if (c === 0x26 && this.source.charCodeAt(this.index + 1) === 0x26) {
                this.index += 2;
                closeSegment();
                continue;
            }
            if (c === 0x5b) {
                this.index++;
                items.push({ text: this.characterClass(flags), ranges: [] });
                continue;
            }
            const low = this.classAtom(flags);
            if (
                low.text === "" &&
                this.peek() === 0x2d &&
                this.index + 1 < this.source.length &&
                this.source.charCodeAt(this.index + 1) !== 0x5d &&
                this.source.charCodeAt(this.index + 1) !== 0x5b
            ) {
                this.index++;
                const high = this.classAtom(flags);
                if (high.text !== "") throw this.error("Illegal character range", this.index - 1);
                const lowValue = low.ranges[0]![0];
                const highValue = high.ranges[0]![0];
                if (highValue < lowValue) throw this.error("Illegal character range", this.index - 1);
                items.push({ text: "", ranges: [[lowValue, highValue]] });
                continue;
            }
            items.push(low);
        }
        closeSegment();
        let body: string;
        if (segments.length === 0) body = "";
        else if (segments.length === 1) body = segments[0]!.substring(1, segments[0]!.length - 1);
        else body = segments.join("&&");
        return (negated ? "[^" : "[") + body + "]";
    }

    /** A literal character or an escape inside a class. */
    /// OWN (return): new object; the caller owns it
    private classAtom(flags: number): ClassItem {
        const start = this.index;
        const c = this.next();
        if (c !== 0x5c) return { text: "", ranges: [[c, c]] };
        const escaped = this.next();
        if (escaped < 0) throw this.error("Unexpected internal error", this.source.length);
        if (escaped === 0x51) {
            // \Q...\E inside a class: each quoted character is a member
            const end = this.source.indexOf("\\E", this.index);
            const quoted = this.source.substring(this.index, end < 0 ? this.source.length : end);
            this.index = end < 0 ? this.source.length : end + 2;
            const ranges: [number, number][] = [];
            for (const character of quoted) ranges.push([character.codePointAt(0)!, character.codePointAt(0)!]);
            return { text: ranges.length === 0 ? "[]" : "[" + this.rangesText(ranges, flags) + "]", ranges: [] };
        }
        void flags;
        return this.classEscape(escaped, flags, start);
    }

    private rangesText(ranges: [number, number][], flags: number): string {
        let out = "";
        const add = (low: number, high: number): void => {
            out += low === high ? hex(low) : hex(low) + "-" + hex(high);
        };
        for (const [low, high] of ranges) {
            add(low, high);
            if ((flags & (CASE_INSENSITIVE | UNICODE_CASE)) === CASE_INSENSITIVE) {
                // ASCII case-insensitive: add the other case of the letters in the range
                const lowerLow = Math.max(low, 0x61);
                const lowerHigh = Math.min(high, 0x7a);
                if (lowerLow <= lowerHigh) add(lowerLow - 0x20, lowerHigh - 0x20);
                const upperLow = Math.max(low, 0x41);
                const upperHigh = Math.min(high, 0x5a);
                if (upperLow <= upperHigh) add(upperLow + 0x20, upperHigh + 0x20);
            }
        }
        return out;
    }

    /** A union segment of a class, as a nested `v` class. */
    private segmentText(items: ClassItem[], flags: number): string {
        let out = "[";
        for (const item of items) {
            out += item.text !== "" ? item.text : this.rangesText(item.ranges, flags);
        }
        return out + "]";
    }
}
