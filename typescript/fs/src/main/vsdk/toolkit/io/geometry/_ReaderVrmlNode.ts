import { IOException } from "@vitral/base/java/io/IOException";
import { Double } from "@vitral/base/java/lang/Double";
import { NumberFormatException } from "@vitral/base/java/lang/NumberFormatException";

/** An item of a field value: a node, or the text of a number, a string, TRUE or FALSE. */
export type _ReaderVrmlItem = _ReaderVrmlNode | string;

/**
Port of `vsdk.toolkit.io.geometry._ReaderVrmlNode`: a node of a VRML 97
file, such as `Transform { ... }`, with the values of its fields as
`_ReaderVrmlParser` read them. The value of a field is a list of items: each
item is a node, or the text of a number, a string (without its quotes), TRUE
or FALSE.
*/
export class _ReaderVrmlNode {
    private readonly fields = new Map<string, _ReaderVrmlItem[]>();

    public constructor(public readonly type: string) {}

    public setField(name: string, value: _ReaderVrmlItem[]): void {
        this.fields.set(name, value);
    }

    public hasField(name: string): boolean {
        return this.fields.has(name);
    }

    /** The nodes of the field, in order; empty when it has none. */
    public nodes(name: string): _ReaderVrmlNode[] {
        return (this.fields.get(name) ?? []).filter((item): item is _ReaderVrmlNode => item instanceof _ReaderVrmlNode);
    }

    /** The first node of the field, or null. */
    public node(name: string): _ReaderVrmlNode | null {
        return this.nodes(name)[0] ?? null;
    }

    /**
    The numbers of the field, or the default values when the field is
    missing. Throws IOException when an item is not a number.
    */
    public numbers(name: string, ...defaults: number[]): number[] {
        const value = this.fields.get(name);

        if (value === undefined) {
            return defaults;
        }
        return value.map((item) => {
            try {
                return Double.parseDouble(String(item));
            } catch (e) {
                if (e instanceof NumberFormatException) {
                    throw new IOException(
                        "VRML field " +
                            name +
                            " of " +
                            this.type +
                            ' has "' +
                            String(item) +
                            '" where a number is expected',
                    );
                }
                throw e;
            }
        });
    }

    /** The boolean of the field, or the default value when it is missing. */
    public bool(name: string, defaultValue: boolean): boolean {
        const value = this.fields.get(name);

        if (value === undefined || value.length === 0) {
            return defaultValue;
        }
        return value[0] === "TRUE";
    }
}
