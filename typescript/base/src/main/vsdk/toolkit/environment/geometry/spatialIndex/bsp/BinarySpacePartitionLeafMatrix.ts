import { ArrayList } from "../../../../../../java/util/ArrayList.js";
import { BinarySpacePartitionLeafSet } from "./BinarySpacePartitionLeafSet.js";

/**
A relation between the leaves of a `BinarySpacePartitionTree`: a row for each
leaf, with the set of the leaves that it is related to. Which relation it is (what can be
seen from a leaf, or what can be reached from it) belongs to the program that
fills it. It can have no symmetry.
*/
export class BinarySpacePartitionLeafMatrix {
    /// OWN: elements are part of this object; released with it
    private readonly rows: ArrayList<BinarySpacePartitionLeafSet>;

    /** Without any relation between the `leafCount` leaves */
    public constructor(leafCount: number) {
        this.rows = new ArrayList<BinarySpacePartitionLeafSet>(leafCount);
        for (let i = 0; i < leafCount; i++) {
            this.rows.add(new BinarySpacePartitionLeafSet(leafCount));
        }
    }

    public getLeafCount(): number {
        return this.rows.size();
    }

    /** The row itself, only to read it: a program that changes it makes a copy before */
    public getRow(leaf: number): BinarySpacePartitionLeafSet {
        return this.rows.get(leaf);
    }

    public contains(leaf: number, other: number): boolean {
        return this.rows.get(leaf).contains(other);
    }

    /** @throws IndexOutOfBoundsException if one of the leaves does not exist */
    public add(leaf: number, other: number): void {
        this.rows.get(leaf).add(other);
    }
}
