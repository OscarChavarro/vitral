import { CircularList } from "./CircularList.js";
import { CircularListBaseIterator } from "./CircularListBaseIterator.js";
import { CircularListNode } from "./CircularListNode.js";

export class CircularListIterator<T> extends CircularListBaseIterator {
    /// BORROW: `listRef`: valid during the call
    public constructor(listRef: CircularList<T>) {
        super(listRef.baseList());
    }

    public nextOnSequence(): T | null {
        /// ARENA: result of `CircularListBaseIterator.next`; valid in this function
        const linkRef = this.next() as CircularListNode<T> | null;
        return linkRef !== null ? linkRef.getData() : null;
    }

    /// BORROW: `listRef`: valid during the call
    public override init(listRef: CircularList<T>): void {
        super.init(listRef.baseList());
    }
}
