import { CircularListBase } from "./CircularListBase.js";
import { CircularListLink } from "./CircularListLink.js";

export class CircularListBaseIterator {
    /// ARENA: link of `currentListRef`, or null
    private currentElementRef: CircularListLink | null;
    /// BORROW: list of the caller; must outlive this iterator
    private currentListRef: CircularListBase | null;

    /// BORROW: `listRef`: valid during the call
    public constructor(listRef: CircularListBase) {
        this.currentElementRef = null;
        this.currentListRef = null;
        this.init(listRef);
    }

    /// BORROW: `listRef`: kept in attribute `currentListRef`
    public init(listRef: CircularListBase): void {
        this.currentListRef = listRef;
        this.currentElementRef = this.currentListRef.lastLink();
    }

    /// ARENA (return): `responseRef`
    public next(): CircularListLink | null {
        /// ARENA: attribute `currentElementRef`; valid in this function
        let responseRef: CircularListLink | null;

        if (this.currentElementRef === null) {
            responseRef = null;
        } else {
            this.currentElementRef = this.currentElementRef.getNextLink();
            responseRef = this.currentElementRef;
        }

        if (this.currentListRef !== null && this.currentElementRef === this.currentListRef.lastLink()) {
            this.currentElementRef = null;
        }

        return responseRef;
    }
}
