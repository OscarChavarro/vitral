// Test support of the XML persistence tests: Node has no DOM, so this is a
// minimal one, with the part of the standard DOM that the persistence
// classes use (elements, attributes, text and comments), a parser that keeps
// the white space text and the comments, as Java's DocumentBuilder does, and
// an indented writer, as the Transformer of the scene editor.
import type { Document } from "org/w3c/dom/Document.js";
import type { Element } from "org/w3c/dom/Element.js";

const ELEMENT_NODE = 1;
const TEXT_NODE = 3;
const COMMENT_NODE = 8;

class TestNodeList {
    public constructor(private readonly nodes: TestNode[]) {}

    public get length(): number {
        return this.nodes.length;
    }

    public item(index: number): TestNode | null {
        return this.nodes[index] ?? null;
    }
}

class TestNode {
    public readonly children: TestNode[] = [];
    private readonly attributes = new Map<string, string>();

    public constructor(
        public readonly nodeType: number,
        public readonly nodeName: string,
        public nodeValue: string | null,
    ) {}

    public get childNodes(): TestNodeList {
        return new TestNodeList(this.children);
    }

    public get firstChild(): TestNode | null {
        return this.children[0] ?? null;
    }

    public appendChild(child: TestNode): TestNode {
        this.children.push(child);
        return child;
    }

    public get textContent(): string {
        if (this.nodeType !== ELEMENT_NODE) {
            return this.nodeValue ?? "";
        }
        return this.children
            .filter((child) => child.nodeType !== COMMENT_NODE)
            .map((child) => child.textContent)
            .join("");
    }

    public set textContent(text: string) {
        this.children.length = 0;
        this.children.push(new TestNode(TEXT_NODE, "#text", text));
    }

    public getAttribute(name: string): string | null {
        return this.attributes.get(name) ?? null;
    }

    public hasAttribute(name: string): boolean {
        return this.attributes.has(name);
    }

    public setAttribute(name: string, value: string): void {
        this.attributes.set(name, value);
    }

    public attributeEntries(): [string, string][] {
        return [...this.attributes.entries()];
    }
}

class TestDocument {
    public createElement(tagName: string): TestNode {
        return new TestNode(ELEMENT_NODE, tagName, null);
    }
}

function asElement(node: TestNode): Element {
    return node as unknown as Element;
}

function unescape(text: string): string {
    return text
        .replace(/&lt;/g, "<")
        .replace(/&gt;/g, ">")
        .replace(/&quot;/g, '"')
        .replace(/&apos;/g, "'")
        .replace(/&amp;/g, "&");
}

function escape(text: string): string {
    return text.replace(/&/g, "&amp;").replace(/</g, "&lt;").replace(/>/g, "&gt;").replace(/"/g, "&quot;");
}

export function newDocument(): Document {
    return new TestDocument() as unknown as Document;
}

/** The root element of the XML text. */
export function parse(text: string): Element {
    const root = new TestNode(ELEMENT_NODE, "#root", null);
    const open: TestNode[] = [root];
    const token =
        /<!--([\s\S]*?)-->|<\?[\s\S]*?\?>|<\/([^\s>]+)\s*>|<([^\s/>]+)((?:\s+[^\s=]+\s*=\s*"[^"]*")*)\s*(\/?)>|([^<]+)/g;
    let match: RegExpExecArray | null;
    while ((match = token.exec(text)) !== null) {
        const parent = open[open.length - 1]!;
        if (match[1] !== undefined) {
            parent.appendChild(new TestNode(COMMENT_NODE, "#comment", match[1]));
        } else if (match[2] !== undefined) {
            if (parent.nodeName !== match[2]) {
                throw new Error("Not well formed: " + text);
            }
            open.pop();
        } else if (match[3] !== undefined) {
            const element = new TestNode(ELEMENT_NODE, match[3], null);
            for (const attribute of match[4]!.matchAll(/([^\s=]+)\s*=\s*"([^"]*)"/g)) {
                element.setAttribute(attribute[1]!, unescape(attribute[2]!));
            }
            parent.appendChild(element);
            if (match[5] !== "/") {
                open.push(element);
            }
        } else if (match[6] !== undefined && parent !== root) {
            parent.appendChild(new TestNode(TEXT_NODE, "#text", unescape(match[6])));
        }
    }
    const elements = root.children.filter((node) => node.nodeType === ELEMENT_NODE);
    if (open.length !== 1 || elements.length !== 1) {
        throw new Error("Not well formed: " + text);
    }
    return asElement(elements[0]!);
}

function write(node: TestNode, indent: string, out: string[]): void {
    if (node.nodeType !== ELEMENT_NODE) {
        out.push(indent + escape(node.nodeValue ?? "") + "\n");
        return;
    }
    const attributes = node
        .attributeEntries()
        .map(([name, value]) => " " + name + '="' + escape(value) + '"')
        .join("");
    if (node.children.length === 0) {
        out.push(indent + "<" + node.nodeName + attributes + "/>\n");
    } else if (node.children.every((child) => child.nodeType === TEXT_NODE)) {
        out.push(
            indent + "<" + node.nodeName + attributes + ">" + escape(node.textContent) + "</" + node.nodeName + ">\n",
        );
    } else {
        out.push(indent + "<" + node.nodeName + attributes + ">\n");
        for (const child of node.children) {
            write(child, indent + "    ", out);
        }
        out.push(indent + "</" + node.nodeName + ">\n");
    }
}

/**
The element written as an indented XML file, as the scene editor does, and
parsed back.
*/
export function throughIndentedText(element: Element, _document: Document): Element {
    const out: string[] = ['<?xml version="1.0" encoding="UTF-8"?>\n'];
    write(element as unknown as TestNode, "", out);
    return parse(out.join(""));
}
