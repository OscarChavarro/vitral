import { Integer } from "../../../../../../java/lang/Integer.js";

/**
An element of a `BinarySpacePartitionTree`: one of its nodes or one of its
leaves, by its index among those of its kind, or none. It is how a program
names a part of the tree when it asks something about it.
Immutable value.
*/
export class BinarySpacePartitionElement {
    private static readonly NONE = Integer.MIN_VALUE;

    // The index of a node, -1 minus the index of a leaf, or `NONE`. Only
    // `ofCode` changes it, before anyone else has the element
    private code: number;

    /** No element */
    public constructor() {
        this.code = BinarySpacePartitionElement.NONE;
    }

    private static ofCode(code: number): BinarySpacePartitionElement {
        const element = new BinarySpacePartitionElement();
        element.code = code;
        return element;
    }

    public static ofNode(index: number): BinarySpacePartitionElement {
        return BinarySpacePartitionElement.ofCode(index);
    }

    public static ofLeaf(index: number): BinarySpacePartitionElement {
        return BinarySpacePartitionElement.ofCode(-1 - index);
    }

    public isNone(): boolean {
        return this.code === BinarySpacePartitionElement.NONE;
    }

    public isNode(): boolean {
        return this.code >= 0;
    }

    public isLeaf(): boolean {
        return this.code < 0 && this.code !== BinarySpacePartitionElement.NONE;
    }

    /** The index among the nodes or among the leaves; it has no meaning for no element */
    public getIndex(): number {
        return this.code >= 0 ? this.code : -1 - this.code;
    }

    public equals(other: BinarySpacePartitionElement): boolean {
        return this.code === other.code;
    }
}
