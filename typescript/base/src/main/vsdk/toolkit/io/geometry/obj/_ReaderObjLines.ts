import { IOException } from "../../../../../java/io/IOException.js";
import { StringTokenizer } from "../../../../../java/util/StringTokenizer.js";

/** The tokens of the lines of OBJ and MTL files. */
export class _ReaderObjLines {
    public static tokens(line: string): string[] {
        const tokens: string[] = [];
        const tokenizer = new StringTokenizer(line);
        while (tokenizer.hasMoreTokens()) {
            tokens.push(tokenizer.nextToken().toString());
        }
        return tokens;
    }

    /** The token at the place of the line. */
    public static token(tokens: readonly string[], at: number, line: string): string {
        if (at >= tokens.length) {
            throw _ReaderObjLines.malformed(line);
        }
        return tokens[at]!;
    }

    public static malformed(line: string): IOException {
        return new IOException('OBJ line "' + line + '" is malformed');
    }
}
