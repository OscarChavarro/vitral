import { FilePersistenceElement } from "../FilePersistenceElement.js";

/**
A parameter of an `XmlNode`: the name of an attribute and its value, which is
null when the attribute has none.
*/
export class XmlNodeParam extends FilePersistenceElement {
    public value: string | null = null;

    public constructor(public param: string) {
        super();
    }
}
