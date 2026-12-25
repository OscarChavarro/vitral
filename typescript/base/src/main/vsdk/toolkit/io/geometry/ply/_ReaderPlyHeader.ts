import type { InputStream } from "../../../../../java/io/InputStream.js";
import { IOException } from "../../../../../java/io/IOException.js";
import { IllegalArgumentException } from "../../../../../java/lang/IllegalArgumentException.js";
import { Integer } from "../../../../../java/lang/Integer.js";
import { StringTokenizer } from "../../../../../java/util/StringTokenizer.js";

/**
A property of an element: a scalar of a type, or a list of values of a type
preceded by their count, of the count type.
*/
export class _ReaderPlyProperty {
    private readonly list: boolean;

    public constructor(
        private readonly name: string,
        private readonly countType: string | null,
        private readonly type: string,
    ) {
        this.list = countType !== null;
    }

    /** True for the list of vertex indices of a face. */
    public isFaceIndexList(): boolean {
        return this.list && (this.name === "vertex_indices" || this.name === "vertex_index");
    }

    public isList(): boolean {
        return this.list;
    }

    public getName(): string {
        return this.name;
    }

    public getCountType(): string | null {
        return this.countType;
    }

    public getType(): string {
        return this.type;
    }
}

export class _ReaderPlyElement {
    private readonly properties: _ReaderPlyProperty[] = [];

    public constructor(
        private readonly name: string,
        private readonly count: number,
    ) {}

    public getProperties(): _ReaderPlyProperty[] {
        return this.properties;
    }

    public getName(): string {
        return this.name;
    }

    public getCount(): number {
        return this.count;
    }
}

/**
The header of a PLY file: its format and its elements, each with a number of
records and the properties of a record. Keywords are read in any case.
*/
export class _ReaderPlyHeader {
    public static readonly ASCII = 0;
    public static readonly BINARY_LITTLE_ENDIAN = 1;
    public static readonly BINARY_BIG_ENDIAN = 2;

    private constructor(
        private readonly format: number,
        private readonly elements: readonly _ReaderPlyElement[],
    ) {}

    /**
    Reads the header up to its `end_header` line.
    @throws IllegalArgumentException when the stream is not PLY or its format
    is not supported
    @throws IOException when the header ends early or has a malformed line
    */
    public static read(input: InputStream): _ReaderPlyHeader {
        let line = _ReaderPlyHeader.readLine(input);
        if (line === null || line.trim() !== "ply") {
            throw new IllegalArgumentException("input is not a PLY stream");
        }

        let format = _ReaderPlyHeader.ASCII;
        const elements: _ReaderPlyElement[] = [];
        for (line = _ReaderPlyHeader.readLine(input); line !== null; line = _ReaderPlyHeader.readLine(input)) {
            const tokens = _ReaderPlyHeader.splitWhitespace(line);
            if (tokens.length === 0) {
                continue;
            }
            const keyword = tokens[0]!.toLowerCase();
            if (keyword === "end_header") {
                return new _ReaderPlyHeader(format, elements);
            } else if (keyword === "format") {
                _ReaderPlyHeader.requireTokens(tokens, 2, line);
                format = _ReaderPlyHeader.format(tokens[1]!.toLowerCase());
            } else if (keyword === "element") {
                _ReaderPlyHeader.requireTokens(tokens, 3, line);
                elements.push(new _ReaderPlyElement(tokens[1]!, Integer.parseInt(tokens[2]!)));
            } else if (keyword === "property" && elements.length > 0) {
                elements[elements.length - 1]!.getProperties().push(_ReaderPlyHeader.property(tokens, line));
            }
            // comment, obj_info and properties before any element are ignored
        }
        throw new IOException("PLY header ends before end_header");
    }

    private static format(name: string): number {
        if (name === "ascii") {
            return _ReaderPlyHeader.ASCII;
        }
        if (name === "binary_little_endian") {
            return _ReaderPlyHeader.BINARY_LITTLE_ENDIAN;
        }
        if (name === "binary_big_endian") {
            return _ReaderPlyHeader.BINARY_BIG_ENDIAN;
        }
        throw new IllegalArgumentException("unsupported PLY format: " + name);
    }

    /** `property type name` or `property list countType type name`. */
    private static property(tokens: readonly string[], line: string): _ReaderPlyProperty {
        if (tokens.length >= 2 && tokens[1] === "list") {
            _ReaderPlyHeader.requireTokens(tokens, 5, line);
            return new _ReaderPlyProperty(tokens[4]!, tokens[2]!, tokens[3]!);
        }
        _ReaderPlyHeader.requireTokens(tokens, 3, line);
        return new _ReaderPlyProperty(tokens[2]!, null, tokens[1]!);
    }

    private static requireTokens(tokens: readonly string[], count: number, line: string): void {
        if (tokens.length < count) {
            throw new IOException('PLY header line "' + line + '" is malformed');
        }
    }

    /**
    The next line, without its end (`\n`, and `\r` anywhere), or null at the
    end of the stream. The bytes are read one by one, since binary data may
    follow.
    */
    public static readLine(input: InputStream): string | null {
        let out = "";
        let value = input.read();
        if (value < 0) {
            return null;
        }
        for (; value >= 0 && value !== 10; value = input.read()) {
            if (value !== 13) {
                out += String.fromCharCode(value);
            }
        }
        return out;
    }

    public static splitWhitespace(line: string): string[] {
        const tokens: string[] = [];
        const tokenizer = new StringTokenizer(line);
        while (tokenizer.hasMoreTokens()) {
            tokens.push(tokenizer.nextToken().toString());
        }
        return tokens;
    }

    public getFormat(): number {
        return this.format;
    }

    public getElements(): readonly _ReaderPlyElement[] {
        return this.elements;
    }
}
