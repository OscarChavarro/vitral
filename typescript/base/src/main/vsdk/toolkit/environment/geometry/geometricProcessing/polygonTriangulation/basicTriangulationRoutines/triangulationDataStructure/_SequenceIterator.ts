/** Operations that the iterators of the data structure have in common. */
export interface _SequenceIterator<E> {
    /// OWN (return): new object; the caller owns it
    copy(): _SequenceIterator<E>;

    /** Moves to the next element, or to the end. */
    increment(): void;

    get(): E;

    /** The other one must be of the same class. */
    /// BORROW: `otherRef`: valid during the call
    equals(otherRef: _SequenceIterator<E>): boolean;
}
