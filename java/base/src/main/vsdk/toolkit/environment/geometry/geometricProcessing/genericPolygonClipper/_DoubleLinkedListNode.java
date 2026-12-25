package vsdk.toolkit.environment.geometry.geometricProcessing.polygonClipper;

/**
 * Node of the linked list (CircDoubleLinkedListNode), this is the structure
 * node.
 *
 * @author Demami
 * @param <E>
 */
public class _DoubleLinkedListNode<E> {

    private E data;
    private _DoubleLinkedListNode<E> next;
    private _DoubleLinkedListNode<E> previous;
    private boolean head; //To help to avoid corrupted linked lists. See insertBefore in DoubleLinkedList class.

    public E getData() {
        return data;
    }

    public void setData(E value) {
        data = value;
    }

    public _DoubleLinkedListNode<E> getNext() {
        return next;
    }

    public void setNext(_DoubleLinkedListNode<E> value) {
        next = value;
    }

    public _DoubleLinkedListNode<E> getPrevious() {
        return previous;
    }

    public void setPrevious(_DoubleLinkedListNode<E> value) {
        previous = value;
    }

    public boolean isHead() {
        return head;
    }

    public void setHead(boolean value) {
        head = value;
    }
}
