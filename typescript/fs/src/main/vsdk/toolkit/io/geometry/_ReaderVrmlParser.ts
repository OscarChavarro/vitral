import { IOException } from "@vitral/base/java/io/IOException";
import { Character } from "@vitral/base/java/lang/Character";
import { _ReaderVrmlNode, type _ReaderVrmlItem } from "./_ReaderVrmlNode.js";

interface Token {
    readonly text: string;
    readonly quoted: boolean;
    readonly line: number;
}

/**
Port of `vsdk.toolkit.io.geometry._ReaderVrmlParser`: parser of the text of
a VRML 97 file into its tree of `_ReaderVrmlNode`.

It knows the syntax but not the node types, so it tells field values apart
by their look: a value is a list in brackets, a node (`DEF`, `USE`, `NULL` or
a name followed by `{`), or a run of numbers, strings, TRUE and FALSE. `USE`
gives the node that `DEF` named. Prototypes, routes and the interface
declarations of scripts are skipped. Commas are white space and `#` starts a
comment.
*/
export class _ReaderVrmlParser {
    private static readonly BOOLEANS = new Set(["TRUE", "FALSE"]);

    private readonly tokens: Token[] = [];
    private readonly definitions = new Map<string, _ReaderVrmlNode>();
    private next = 0;

    private constructor(text: string) {
        this.tokenize(text);
    }

    /** The nodes at the top level of the file. */
    public static parse(text: string): _ReaderVrmlNode[] {
        const parser = new _ReaderVrmlParser(text);
        const nodes: _ReaderVrmlItem[] = [];

        while (parser.next < parser.tokens.length) {
            if (!parser.skipDeclaration()) {
                parser.addNode(nodes);
            }
        }
        return nodes as _ReaderVrmlNode[];
    }

    //= Tokens ==============================================================

    private tokenize(text: string): void {
        let line = 1;
        let i = 0;

        while (i < text.length) {
            const c = text.charAt(i);
            if (c === "\n") {
                line++;
                i++;
            } else if (Character.isWhitespace(c) || c === ",") {
                i++;
            } else if (c === "#") {
                while (i < text.length && text.charAt(i) !== "\n") {
                    i++;
                }
            } else if ("{}[]".indexOf(c) >= 0) {
                this.tokens.push({ text: c, quoted: false, line });
                i++;
            } else if (c === '"') {
                let string = "";
                const start = line;
                for (i++; i < text.length && text.charAt(i) !== '"'; i++) {
                    if (text.charAt(i) === "\\" && i + 1 < text.length) {
                        i++;
                    }
                    if (text.charAt(i) === "\n") {
                        line++;
                    }
                    string += text.charAt(i);
                }
                this.tokens.push({ text: string, quoted: true, line: start });
                i++;
            } else {
                let end = i;
                while (
                    end < text.length &&
                    !Character.isWhitespace(text.charAt(end)) &&
                    ',#"{}[]'.indexOf(text.charAt(end)) < 0
                ) {
                    end++;
                }
                this.tokens.push({ text: text.substring(i, end), quoted: false, line });
                i = end;
            }
        }
    }

    private peek(ahead: number): Token | null {
        return this.tokens[this.next + ahead] ?? null;
    }

    private nextIs(text: string): boolean {
        const token = this.peek(0);

        return token !== null && !token.quoted && token.text === text;
    }

    private take(): Token {
        if (this.next >= this.tokens.length) {
            throw new IOException("VRML file ends inside a node");
        }
        return this.tokens[this.next++]!;
    }

    private expect(text: string): void {
        const token = this.take();

        if (token.quoted || token.text !== text) {
            throw _ReaderVrmlParser.error(token, '"' + text + '" expected');
        }
    }

    private static error(token: Token, problem: string): IOException {
        return new IOException("VRML line " + token.line + ": " + problem + ', found "' + token.text + '"');
    }

    //= Nodes and fields ====================================================

    private nodeStarts(): boolean {
        const token = this.peek(0);
        const after = this.peek(1);

        if (token === null || this.atomStarts()) {
            return false;
        }
        return (
            token.text === "DEF" ||
            token.text === "USE" ||
            token.text === "NULL" ||
            (after !== null && !after.quoted && after.text === "{")
        );
    }

    /** Adds the next node to the list, unless it is NULL. */
    private addNode(nodes: _ReaderVrmlItem[]): void {
        const token = this.take();
        let node: _ReaderVrmlNode | undefined;

        if (token.quoted) {
            throw _ReaderVrmlParser.error(token, "node expected");
        }
        switch (token.text) {
            case "NULL":
                return;
            case "DEF": {
                const name = this.take().text;
                const count = nodes.length;
                this.addNode(nodes);
                if (nodes.length > count) {
                    this.definitions.set(name, nodes[nodes.length - 1] as _ReaderVrmlNode);
                }
                return;
            }
            case "USE": {
                const use = this.take();
                node = this.definitions.get(use.text);
                if (node === undefined) {
                    throw _ReaderVrmlParser.error(use, "USE of a name that DEF did not define");
                }
                nodes.push(node);
                return;
            }
            default:
                node = new _ReaderVrmlNode(token.text);
                this.expect("{");
                while (!this.nextIs("}")) {
                    this.readField(node);
                }
                this.take();
                nodes.push(node);
        }
    }

    private readField(node: _ReaderVrmlNode): void {
        if (this.skipDeclaration()) {
            return;
        }
        const name = this.take();
        switch (name.text) {
            case "eventIn":
            case "eventOut":
                this.take();
                this.take();
                return;
            case "field":
            case "exposedField":
                this.take();
                node.setField(this.take().text, this.readValue());
                return;
            default:
                node.setField(name.text, this.readValue());
        }
    }

    private readValue(): _ReaderVrmlItem[] {
        const items: _ReaderVrmlItem[] = [];

        if (this.nextIs("[")) {
            this.take();
            while (!this.nextIs("]")) {
                this.readItem(items);
            }
            this.take();
        } else if (this.nodeStarts()) {
            this.addNode(items);
        } else {
            do {
                this.readItem(items);
            } while (this.atomStarts());
        }
        return items;
    }

    private readItem(items: _ReaderVrmlItem[]): void {
        if (this.nodeStarts()) {
            this.addNode(items);
        } else if (this.atomStarts()) {
            items.push(this.take().text);
        } else {
            throw _ReaderVrmlParser.error(this.take(), "value expected");
        }
    }

    /** A number, a string, TRUE or FALSE. */
    private atomStarts(): boolean {
        const token = this.peek(0);

        if (token === null) {
            return false;
        }
        if (token.quoted || _ReaderVrmlParser.BOOLEANS.has(token.text)) {
            return true;
        }
        const c = token.text.charAt(0);
        return Character.isDigit(c) || c === "-" || c === "+" || c === ".";
    }

    /** Skips a PROTO, EXTERNPROTO or ROUTE statement, if one is next. */
    private skipDeclaration(): boolean {
        if (this.nextIs("ROUTE")) {
            this.take();
            this.take();
            this.expect("TO");
            this.take();
            return true;
        }
        if (this.nextIs("PROTO")) {
            this.take();
            this.take();
            this.skipBlock("[", "]");
            this.skipBlock("{", "}");
            return true;
        }
        if (this.nextIs("EXTERNPROTO")) {
            this.take();
            this.take();
            this.skipBlock("[", "]");
            if (this.nextIs("[")) {
                this.skipBlock("[", "]");
            } else {
                this.take();
            }
            return true;
        }
        return false;
    }

    private skipBlock(open: string, close: string): void {
        let depth = 1;

        this.expect(open);
        while (depth > 0) {
            const token = this.take();
            if (!token.quoted && token.text === open) {
                depth++;
            } else if (!token.quoted && token.text === close) {
                depth--;
            }
        }
    }
}
