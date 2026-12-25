import { ArrayList } from "../../../../java/util/ArrayList.js";
import { FilePersistenceElement } from "../FilePersistenceElement.js";
import { XmlNode } from "./XmlNode.js";

const BLANK = [0x20, 0x09, 0x0d, 0x0a];
const DOUBLE_QUOTE = 0x22;
const SINGLE_QUOTE = 0x27;
const LESS = 0x3c;
const GREATER = 0x3e;
const EQUALS = 0x3d;
const SLASH = 0x2f;

/**
Basic processing of one line of XML code: it is split into the `XmlNode`
segments of its tags and of the texts between them, so that a filter can
write the line again from them.

A tag `<name a="v" b='w' c=x d>` gives a node with its name and a parameter
by attribute, whose value is the quoted or unquoted text after `=`, or null
when it has none. Inside quotes, `<`, `>`, `=` and blanks are part of the
value. A tag that ends with `/>` is closed, and a closing tag `</name>` is
named "/name". A tag that is not ended in the line runs up to its end.

The texts out of the tags, comments `<!-- ... -->` included, give `_NOTAG_`
nodes whose content is the text as it is in the line. The text is decoded as
UTF-8, and the source positions count bytes.
*/
export class XmlImporter extends FilePersistenceElement {
    private static readonly COMMENT_START = "<!--";
    private static readonly COMMENT_END = "-->";

    public importFromLine(line: string): ArrayList<XmlNode> {
        return this.importFromByteArray(new TextEncoder().encode(line));
    }

    public importFromByteArray(arr: Uint8Array | Int8Array): ArrayList<XmlNode> {
        const bytes = new Uint8Array(arr.buffer, arr.byteOffset, arr.length);
        const list = new ArrayList<XmlNode>();
        let start = 0;
        while (start < bytes.length) {
            let end: number;
            /// OWN: handed to list `list`
            let node: XmlNode;
            if (XmlImporter.startsWith(bytes, start, XmlImporter.COMMENT_START)) {
                end = XmlImporter.commentEnd(bytes, start);
                node = new XmlNode(XmlNode.NOTAG_NAME, XmlImporter.text(bytes, start, end));
            } else if (bytes[start] === LESS) {
                end = XmlImporter.tagEnd(bytes, start);
                node = XmlImporter.tagNode(bytes, start, end);
            } else {
                end = start;
                while (end + 1 < bytes.length && bytes[end + 1] !== LESS) {
                    end++;
                }
                node = new XmlNode(XmlNode.NOTAG_NAME, XmlImporter.text(bytes, start, end));
            }
            node.setSourceStart(start);
            node.setSourceEnd(end);
            list.add(node);
            start = end + 1;
        }
        return list;
    }

    /** The bytes from start to end, both included, as UTF-8 text */
    private static text(arr: Uint8Array, start: number, end: number): string {
        return new TextDecoder().decode(arr.subarray(start, end + 1));
    }

    private static startsWith(arr: Uint8Array, start: number, prefix: string): boolean {
        if (start + prefix.length > arr.length) {
            return false;
        }
        for (let i = 0; i < prefix.length; i++) {
            if (arr[start + i] !== prefix.charCodeAt(i)) {
                return false;
            }
        }
        return true;
    }

    private static isBlank(b: number): boolean {
        return BLANK.includes(b);
    }

    private static isQuote(b: number): boolean {
        return b === DOUBLE_QUOTE || b === SINGLE_QUOTE;
    }

    /** @return the position of the last byte of the comment, or of the line */
    private static commentEnd(arr: Uint8Array, start: number): number {
        for (let i = start + XmlImporter.COMMENT_START.length; i < arr.length; i++) {
            if (XmlImporter.startsWith(arr, i, XmlImporter.COMMENT_END)) {
                return i + XmlImporter.COMMENT_END.length - 1;
            }
        }
        return arr.length - 1;
    }

    /**
    @return the position of the `>` that ends the tag, out of quotes, or of
    the last byte of the line
    */
    private static tagEnd(arr: Uint8Array, start: number): number {
        let delimiter = 0;
        for (let i = start + 1; i < arr.length; i++) {
            if (delimiter !== 0) {
                if (arr[i] === delimiter) {
                    delimiter = 0;
                }
            } else if (XmlImporter.isQuote(arr[i]!)) {
                delimiter = arr[i]!;
            } else if (arr[i] === GREATER) {
                return i;
            }
        }
        return arr.length - 1;
    }

    /** @return the node of the tag from start (its `<`) to end */
    /// OWN (return): new object; the caller owns it
    private static tagNode(arr: Uint8Array, start: number, end: number): XmlNode {
        // The name and the attributes are between the "<" and the ">" or "/>"
        let limit = arr[end] === GREATER ? end : end + 1;
        let last = limit - 1;
        while (last > start && XmlImporter.isBlank(arr[last]!)) {
            last--;
        }
        const closed = last > start + 1 && arr[last] === SLASH;
        if (closed) {
            limit = last;
        }

        /// OWN: returned to the caller
        let node: XmlNode | null = null;
        let onValue = false;
        let i = start + 1;
        while (i < limit) {
            if (XmlImporter.isBlank(arr[i]!)) {
                i++;
            } else if (arr[i] === EQUALS) {
                onValue = true;
                i++;
            } else if (XmlImporter.isQuote(arr[i]!)) {
                // Quoted texts are only values
                let close = i + 1;
                while (close < limit && arr[close] !== arr[i]) {
                    close++;
                }
                if (node !== null && onValue) {
                    node.addString(XmlImporter.text(arr, i + 1, close - 1));
                }
                onValue = false;
                i = close + 1;
            } else {
                let wordEnd = i;
                while (
                    wordEnd < limit &&
                    !XmlImporter.isBlank(arr[wordEnd]!) &&
                    arr[wordEnd] !== EQUALS &&
                    !XmlImporter.isQuote(arr[wordEnd]!)
                ) {
                    wordEnd++;
                }
                const word = XmlImporter.text(arr, i, wordEnd - 1);
                if (node === null) {
                    node = new XmlNode(word);
                } else if (onValue) {
                    node.addString(word);
                } else {
                    node.addIdentifier(word);
                }
                onValue = false;
                i = wordEnd;
            }
        }

        if (node === null) {
            node = new XmlNode("");
        }
        node.setClosed(closed);
        return node;
    }
}
