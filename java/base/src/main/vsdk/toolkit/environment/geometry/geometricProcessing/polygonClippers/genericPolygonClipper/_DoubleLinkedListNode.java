package vsdk.toolkit.environment.geometry.geometricProcessing.polygonClippers.genericPolygonClipper;

/**
 * Node of the linked list (CircDoubleLinkedListNode), this is the structure
 * node.
 *
 * @author Demami
 * @param <E>
 */
public class _DoubleLinkedListNode<E> {

    private E data;
    /// ARENA: node of the same `_CircularDoubleLinkedList`; released by the list.
    private _DoubleLinkedListNode<E> nextRef;
    /// ARENA: node of the same `_CircularDoubleLinkedList`; released by the list.
    private _DoubleLinkedListNode<E> previousRef;
    private boolean head; //To help to avoid corrupted linked lists. See insertBefore in DoubleLinkedList class.

    public E getData() {
        return data;
    }

    public void setData(E value) {
        data = value;
    }

    /// ARENA (return): node of the same `_CircularDoubleLinkedList`; released by the list.
    public _DoubleLinkedListNode<E> getNext() {
        return nextRef;
    }

    /// ARENA: `valueRef`: node of the same `_CircularDoubleLinkedList`; released by the list.
    public void setNext(_DoubleLinkedListNode<E> valueRef) {
        nextRef = valueRef;
    }

    /// ARENA (return): node of the same `_CircularDoubleLinkedList`; released by the list.
    public _DoubleLinkedListNode<E> getPrevious() {
        return previousRef;
    }

    /// ARENA: `valueRef`: node of the same `_CircularDoubleLinkedList`; released by the list.
    public void setPrevious(_DoubleLinkedListNode<E> valueRef) {
        previousRef = valueRef;
    }

    public boolean isHead() {
        return head;
    }

    public void setHead(boolean value) {
        head = value;
    }
}
