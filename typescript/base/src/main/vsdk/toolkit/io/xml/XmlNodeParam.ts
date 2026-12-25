import { FilePersistenceElement } from "../FilePersistenceElement.js";

/**
A parameter of an `XmlNode`: the name of an attribute and its value, which is
null when the attribute has none.
*/
export class XmlNodeParam extends FilePersistenceElement {
    private value: string | null = null;

    public constructor(private param: string) {
        super();
    }

    public getValue(): string | null {
        return this.value;
    }

    public setValue(value: string | null): void {
        this.value = value;
    }

    public getParam(): string {
        return this.param;
    }
}
