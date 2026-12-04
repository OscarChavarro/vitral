/** Operations that the iterators of the data structure have in common. */
export interface _SequenceIterator<E> {
    copy(): _SequenceIterator<E>;

    /** Moves to the next element, or to the end. */
    increment(): void;

    get(): E;

    /** The other one must be of the same class. */
    equals(other: _SequenceIterator<E>): boolean;
}
