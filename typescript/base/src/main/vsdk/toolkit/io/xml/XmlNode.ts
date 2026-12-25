import { ArrayList } from "../../../../java/util/ArrayList.js";
import { FilePersistenceElement } from "../FilePersistenceElement.js";
import { XmlNodeParam } from "./XmlNodeParam.js";

/**
A segment of a line of XML code, as `XmlImporter` gives it: a tag, with its
name and its attributes as parameters, or a text out of the tags (white space
or comments included), named `NOTAG_NAME`, with its text as the value of its
only parameter, `CONTENT_PARAM`. The source start and end are the positions of
its first and last bytes in the line.
*/
export class XmlNode extends FilePersistenceElement {
    public static readonly NOTAG_NAME = "_NOTAG_";
    public static readonly CONTENT_PARAM = "content";

    /// OWN: parameters of this node; released with it
    private readonly params = new ArrayList<XmlNodeParam>();
    private sourceStart = 0;
    private sourceEnd = 0;
    private closed = false;
    /// ARENA: last element of `params`, or null; released with this node
    private currentParamRef: XmlNodeParam | null = null;

    /** With a content, a segment with a content parameter, as the ones out of the tags. */
    public constructor(
        private name: string,
        content?: string | null,
    ) {
        super();
        if (content !== undefined) {
            /// OWN: handed to list `params`
            const p = new XmlNodeParam(XmlNode.CONTENT_PARAM);
            p.setValue(content);
            this.params.add(p);
        }
    }

    /** @return true for a tag that ends with "/>" */
    public isClosed(): boolean {
        return this.closed;
    }

    public setClosed(c: boolean): void {
        this.closed = c;
    }

    /**
    @return true for a segment out of the tags whose content has only blanks
    (spaces, tabs and line ends) or is empty
    */
    public isEmpty(): boolean {
        if (
            this.name !== XmlNode.NOTAG_NAME ||
            this.params.size() !== 1 ||
            this.params.get(0).getParam() !== XmlNode.CONTENT_PARAM
        ) {
            return false;
        }
        const content = this.params.get(0).getValue();
        if (content === null) {
            return true;
        }
        for (let i = 0; i < content.length; i++) {
            if (" \t\r\n".indexOf(content.charAt(i)) < 0) {
                return false;
            }
        }
        return true;
    }

    /** Adds a parameter without value, which `addString` gives one. */
    public addIdentifier(val: string): void {
        this.currentParamRef = new XmlNodeParam(val);
        this.params.add(this.currentParamRef);
    }

    /** Sets the value of the last parameter added by `addIdentifier`, if any. */
    public addString(val: string): void {
        if (this.currentParamRef !== null) {
            this.currentParamRef.setValue(val);
        }
    }

    /**
    @return the value of the first parameter with the name, or null if there
    is none or it has no value
    */
    public getValueByParam(key: string): string | null {
        /// BORROW: element of `params`; valid in this function
        for (const pRef of this.params) {
            if (pRef.getParam() === key) {
                return pRef.getValue();
            }
        }
        return null;
    }

    /** The same as `getValueByParam`. */
    public value(param: string): string | null {
        return this.getValueByParam(param);
    }

    /**
    @return the name, and the parameters as "name: p1=v1, p2", without the
    values that are null or empty
    */
    public override toString(): string {
        let msg = this.getName();
        for (let i = 0; i < this.params.size(); i++) {
            msg += i === 0 ? ": " : ", ";
            msg += this.params.get(i).getParam();
            const val = this.params.get(i).getValue();
            if (val !== null && val.length > 0) {
                msg += "=" + val;
            }
        }
        return msg;
    }

    public getName(): string {
        return this.name;
    }

    public setName(name: string): void {
        this.name = name;
    }

    public getSourceStart(): number {
        return this.sourceStart;
    }

    public setSourceStart(sourceStart: number): void {
        this.sourceStart = sourceStart;
    }

    public getSourceEnd(): number {
        return this.sourceEnd;
    }

    public setSourceEnd(sourceEnd: number): void {
        this.sourceEnd = sourceEnd;
    }
}
