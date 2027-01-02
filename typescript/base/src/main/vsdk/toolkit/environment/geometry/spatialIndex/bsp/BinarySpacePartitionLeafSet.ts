import { IllegalArgumentException } from "../../../../../../java/lang/IllegalArgumentException.js";
import { ArrayList } from "../../../../../../java/util/ArrayList.js";
import { Objects } from "../../../../../../java/util/Objects.js";

/**
A set of leaves of a `BinarySpacePartitionTree`, with one bit for each leaf: the
bit i % 32 of the word i / 32 is the leaf i.
*/
export class BinarySpacePartitionLeafSet {
    private readonly leafCount: number;
    private readonly words: ArrayList<number>;

    /** A set that cannot have any leaf */
    public constructor();
    /** An empty set of the leaves from 0 to `leafCount` - 1 */
    public constructor(leafCount: number);
    /** A copy: the changes of one of the two sets do not reach the other */
    public constructor(other: BinarySpacePartitionLeafSet);
    public constructor(source: number | BinarySpacePartitionLeafSet = 0) {
        if (source instanceof BinarySpacePartitionLeafSet) {
            this.leafCount = source.leafCount;
            this.words = new ArrayList<number>(source.words);
            return;
        }
        this.leafCount = source;
        this.words = new ArrayList<number>((source + 31) >> 5);
        for (let i = 0; i < (source + 31) >> 5; i++) {
            this.words.add(0);
        }
    }

    /** The leaves that can be in the set */
    public getLeafCount(): number {
        return this.leafCount;
    }

    /** The leaves that are in the set */
    public getCount(): number {
        let count = 0;
        for (let i = 0; i < this.leafCount; i++) {
            count += this.contains(i) ? 1 : 0;
        }
        return count;
    }

    /** False also for the leaves that cannot be in the set */
    public contains(leaf: number): boolean {
        return leaf >= 0 && leaf < this.leafCount && ((this.words.get(leaf >> 5) >> (leaf & 31)) & 1) !== 0;
    }

    /** @throws IndexOutOfBoundsException if the leaf cannot be in the set */
    public add(leaf: number): void {
        Objects.checkIndex(leaf, this.leafCount);
        this.words.set(leaf >> 5, this.words.get(leaf >> 5) | (1 << (leaf & 31)));
    }

    /** @throws IllegalArgumentException if the other set is of another number of leaves */
    public addAll(other: BinarySpacePartitionLeafSet): void {
        this.checkLeafCount(other);
        for (let i = 0; i < this.words.size(); i++) {
            this.words.set(i, this.words.get(i) | other.words.get(i));
        }
    }

    /**
    Leaves only what is also in the other set
    @throws IllegalArgumentException if the other set is of another number of leaves
    */
    public retainAll(other: BinarySpacePartitionLeafSet): void {
        this.checkLeafCount(other);
        for (let i = 0; i < this.words.size(); i++) {
            this.words.set(i, this.words.get(i) & other.words.get(i));
        }
    }

    /** @throws IllegalArgumentException if the other set is of another number of leaves */
    public containsAll(other: BinarySpacePartitionLeafSet): boolean {
        this.checkLeafCount(other);
        for (let i = 0; i < this.words.size(); i++) {
            if ((other.words.get(i) & ~this.words.get(i)) !== 0) {
                return false;
            }
        }
        return true;
    }

    private checkLeafCount(other: BinarySpacePartitionLeafSet): void {
        if (other.leafCount !== this.leafCount) {
            throw new IllegalArgumentException("The sets are of trees with another number of leaves");
        }
    }
}
