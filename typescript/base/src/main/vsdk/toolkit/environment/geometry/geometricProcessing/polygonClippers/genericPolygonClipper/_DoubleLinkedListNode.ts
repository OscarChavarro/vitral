/** Node exposed by the circular list used by the Weiler--Atherton clipper. */
export class _DoubleLinkedListNode<E> {
    private data!: E;
    /// ARENA: node of the same `_CircularDoubleLinkedList`; released by the list
    private nextRef!: _DoubleLinkedListNode<E>;
    /// ARENA: node of the same `_CircularDoubleLinkedList`; released by the list
    private previousRef!: _DoubleLinkedListNode<E>;
    /** Guards against inserting a head belonging to another list. */
    private head = false;

    public getData(): E {
        return this.data;
    }

    public setData(value: E): void {
        this.data = value;
    }

    /// ARENA (return): node of the same `_CircularDoubleLinkedList`; released by the list
    public getNext(): _DoubleLinkedListNode<E> {
        return this.nextRef;
    }

    /// ARENA: `valueRef`: node of the same `_CircularDoubleLinkedList`; released by the list
    public setNext(valueRef: _DoubleLinkedListNode<E>): void {
        this.nextRef = valueRef;
    }

    /// ARENA (return): node of the same `_CircularDoubleLinkedList`; released by the list
    public getPrevious(): _DoubleLinkedListNode<E> {
        return this.previousRef;
    }

    /// ARENA: `valueRef`: node of the same `_CircularDoubleLinkedList`; released by the list
    public setPrevious(valueRef: _DoubleLinkedListNode<E>): void {
        this.previousRef = valueRef;
    }

    public isHead(): boolean {
        return this.head;
    }

    public setHead(value: boolean): void {
        this.head = value;
    }
}
