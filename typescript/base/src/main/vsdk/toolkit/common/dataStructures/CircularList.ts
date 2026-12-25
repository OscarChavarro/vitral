import { CircularListBase } from "./CircularListBase.js";
import { CircularListNode } from "./CircularListNode.js";

export class CircularList<T> extends CircularListBase {
    public add(data: T): void {
        this.addLink(new CircularListNode<T>(data));
    }

    public append(data: T): void {
        this.appendLink(new CircularListNode<T>(data));
    }

    public removeAll(): void {
        /// ARENA: result of `CircularListBase.remove`; valid in this function
        let linkRef = this.remove() as CircularListNode<T> | null;
        while (linkRef !== null) {
            linkRef.setNextLink(null);
            linkRef = this.remove() as CircularListNode<T> | null;
        }
    }

    public override clear(): void {
        super.clear();
    }

    /// BORROW (return): this object
    public baseList(): CircularListBase {
        return this;
    }
}
