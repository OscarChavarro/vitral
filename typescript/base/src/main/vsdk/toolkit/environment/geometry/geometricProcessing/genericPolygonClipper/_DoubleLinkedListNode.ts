/** Node exposed by the circular list used by the Weiler--Atherton clipper. */
export class _DoubleLinkedListNode<E> {
    private data!: E;
    private next!: _DoubleLinkedListNode<E>;
    private previous!: _DoubleLinkedListNode<E>;
    /** Guards against inserting a head belonging to another list. */
    private head = false;

    public getData(): E {
        return this.data;
    }

    public setData(value: E): void {
        this.data = value;
    }

    public getNext(): _DoubleLinkedListNode<E> {
        return this.next;
    }

    public setNext(value: _DoubleLinkedListNode<E>): void {
        this.next = value;
    }

    public getPrevious(): _DoubleLinkedListNode<E> {
        return this.previous;
    }

    public setPrevious(value: _DoubleLinkedListNode<E>): void {
        this.previous = value;
    }

    public isHead(): boolean {
        return this.head;
    }

    public setHead(value: boolean): void {
        this.head = value;
    }
}
