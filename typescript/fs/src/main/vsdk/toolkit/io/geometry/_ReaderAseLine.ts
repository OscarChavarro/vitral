import { IOException } from "@vitral/base/java/io/IOException";
import { Character } from "@vitral/base/java/lang/Character";
import { Double } from "@vitral/base/java/lang/Double";
import { Integer } from "@vitral/base/java/lang/Integer";
import { NumberFormatException } from "@vitral/base/java/lang/NumberFormatException";

/**
Port of `vsdk.toolkit.io.geometry._ReaderAseLine`: a line of an ASE file: a
node name such as `*MESH_VERTEX`, its values, and whether it opens a block
(it ends with `{`) or closes one (it is `}`). Values in double quotes keep
their spaces and lose the quotes.
*/
export class _ReaderAseLine {
    private constructor(
        private readonly lineNumber: number,
        private readonly key: string,
        private readonly values: string[],
        private readonly opensBlock: boolean,
    ) {}

    public static parse(text: string, lineNumber: number): _ReaderAseLine {
        const tokens = _ReaderAseLine.tokens(text);
        const opensBlock = tokens.length > 0 && tokens[tokens.length - 1] === "{";

        if (opensBlock) {
            tokens.pop();
        }
        const key = tokens.length === 0 ? "" : tokens.shift()!;
        return new _ReaderAseLine(lineNumber, key, tokens, opensBlock);
    }

    private static tokens(text: string): string[] {
        const tokens: string[] = [];
        let i = 0;

        while (i < text.length) {
            const c = text.charAt(i);
            let end: number;
            if (Character.isWhitespace(c)) {
                i++;
                continue;
            }
            if (c === '"') {
                end = text.indexOf('"', i + 1);
                end = end < 0 ? text.length : end;
                tokens.push(text.substring(i + 1, end));
                i = end + 1;
                continue;
            }
            if (c === "{" || c === "}") {
                tokens.push(c);
                i++;
                continue;
            }
            end = i;
            while (
                end < text.length &&
                !Character.isWhitespace(text.charAt(end)) &&
                '"{}'.indexOf(text.charAt(end)) < 0
            ) {
                end++;
            }
            tokens.push(text.substring(i, end));
            i = end;
        }
        return tokens;
    }

    public closesBlock(): boolean {
        return this.key === "}";
    }

    public value(index: number): string {
        if (index >= this.values.length) {
            throw this.error("misses value " + (index + 1));
        }
        return this.values[index]!;
    }

    public intValue(index: number): number {
        const value = this.value(index);
        try {
            return Integer.parseInt(value);
        } catch (e) {
            if (e instanceof NumberFormatException) {
                throw this.error('has "' + value + '" where an integer is expected');
            }
            throw e;
        }
    }

    public doubleValue(index: number): number {
        const value = this.value(index);
        try {
            return Double.parseDouble(value);
        } catch (e) {
            if (e instanceof NumberFormatException) {
                throw this.error('has "' + value + '" where a number is expected');
            }
            throw e;
        }
    }

    /** Index of the value after the given one, or -1 when it is missing. */
    public indexAfter(label: string): number {
        const index = this.values.indexOf(label);

        return index < 0 || index + 1 >= this.values.length ? -1 : index + 1;
    }

    public error(problem: string): IOException {
        return new IOException("ASE line " + this.lineNumber + " (" + this.key + ") " + problem);
    }

    public getLineNumber(): number {
        return this.lineNumber;
    }

    public getKey(): string {
        return this.key;
    }

    public getValues(): string[] {
        return this.values;
    }

    public isOpensBlock(): boolean {
        return this.opensBlock;
    }
}
