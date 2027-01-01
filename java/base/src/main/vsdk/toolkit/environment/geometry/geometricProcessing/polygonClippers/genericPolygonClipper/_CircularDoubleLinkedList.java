package vsdk.toolkit.environment.geometry.geometricProcessing.polygonClippers.genericPolygonClipper;

import vsdk.toolkit.common.VSDK;
import vsdk.toolkit.common.logging.Logger;

/**
 * Circular double linked list that exposes its nodes.
 *
 * @param <E> data to hold.
 */
public class _CircularDoubleLinkedList<E> { //Circular.

    /// OWN: the ring of nodes; each one is released in `remove`.
    private _DoubleLinkedListNode<E> head;
    //private DoubleLinkedListNode<E> last;
    private int currentSize;

    public _CircularDoubleLinkedList() {
        head = null;
//        last = null;
        currentSize = 0;
    }

    /**
     * Return linked list size
     *
     * @return current size
     */
    public int size() {
        return currentSize;
    }

    /**
     * Add a new node in the linked list, if doesn't have head add like head
     * else add at the end
     *
     * @param data
     */
    public void add(E data) {
        /// OWN: handed to the ring of this list; released with the list.
        _DoubleLinkedListNode<E> newNode = new _DoubleLinkedListNode<E>();

        newNode.setData(data);
        if ( head == null ) {
            newNode.setPrevious(newNode);
            newNode.setNext(newNode);
            newNode.setHead(true);
            head = newNode;
            currentSize = 1;
        } else {
            newNode.setPrevious(head.getPrevious());
            newNode.setNext(head);
            newNode.setHead(false);
            head.getPrevious().setNext(newNode);
            head.setPrevious(newNode);
            ++currentSize;
        }
    }

    /**
     * Add a new node in the linked list. If the index is equals or greater to
     * the size, the node is appended to the end.
     *
     * @param ind index.
     * @param data data in the new node to append.
     */
    public void add(int ind, E data) {
        int i;
        /// ARENA: node of this list; released with the list.
        _DoubleLinkedListNode<E> iteratorRef;
        /// OWN: handed to the ring of this list; released with the list.
        _DoubleLinkedListNode<E> newNode;

        if ( head == null || ind >= currentSize ) {
            add(data);
            return;
        }
        newNode = new _DoubleLinkedListNode<E>();
        newNode.setData(data);
        if ( ind == 0 ) {
            head.getPrevious().setNext(newNode);
            newNode.setPrevious(head.getPrevious());
            newNode.setNext(head);
            newNode.setHead(true);
            head.setPrevious(newNode);
            head.setHead(false);
            head = newNode;
            ++currentSize;
            return;
        }
        iteratorRef = head;
        for ( i = 0; i < ind; ++i ) {
            iteratorRef = iteratorRef.getNext();
        }
        iteratorRef.getPrevious().setNext(newNode);
        newNode.setPrevious(iteratorRef.getPrevious());
        newNode.setNext(iteratorRef);
        newNode.setHead(false);
        iteratorRef.setPrevious(newNode);
        ++currentSize;
    }

    /**
     * Remove a node in the linked list, at the position indicated in 'ind'.
     *
     * @param ind
     */
    public void remove(int ind) {
        int i;
        /// BORROW: `head`; valid in this method.
        _DoubleLinkedListNode<E> iteratorRef;

        if ( ind >= currentSize ) {
            String msg;
            msg = "Circ double linked list error: index out of bounds for remove operation.";
            Logger.reportMessage(this, VSDK.FATAL_ERROR, "remove", msg);
            return;
        }
        if ( currentSize == 1 ) {
            head = null;
            currentSize = 0;
            return;
        }
        if ( ind == 0 ) {
            head.getPrevious().setNext(head.getNext());
            head.getNext().setPrevious(head.getPrevious());
            head = head.getNext();
            head.setHead(true);
        } else {
            iteratorRef = head;
            for ( i = 0; i < ind; ++i ) {
                iteratorRef = iteratorRef.getNext();
            }
            iteratorRef.getPrevious().setNext(iteratorRef.getNext());
            iteratorRef.getNext().setPrevious(iteratorRef.getPrevious());
        }
        --currentSize;
    }

    /**
     * Insert a new node in the linked list before a given node.
     *
     * @param data Data in the new node to append.
     * @param nodeRef After insertion, the new node will be before this node.
     * @return The linked list node created.
     */
    /// ARENA: `nodeRef`: node of this list; released with the list.
    public _DoubleLinkedListNode<E> insertBefore(E data, _DoubleLinkedListNode<E> nodeRef) {
        /// OWN: handed to the ring of this list; released with the list.
        _DoubleLinkedListNode<E> newNode;

        if ( (nodeRef.isHead() && nodeRef != head) || head == null ) {
            String msg;
            msg = "Circ double linked list error: the node not belongs to this"
                + "linked list, insert before this node will corrupt both linked lists.";
            Logger.reportMessage(this, VSDK.FATAL_ERROR, "insertBefore", msg);
            return null;
        }
        newNode = new _DoubleLinkedListNode<E>();
        newNode.setData(data);
        if ( nodeRef == head ) {
            head.getPrevious().setNext(newNode);
            newNode.setHead(true);
            newNode.setPrevious(head.getPrevious());
            newNode.setNext(head);
            head.setHead(false);
            head.setPrevious(newNode);
            head = newNode;
        } else {
            nodeRef.getPrevious().setNext(newNode);
            newNode.setPrevious(nodeRef.getPrevious());
            newNode.setNext(nodeRef);
            nodeRef.setPrevious(newNode);
        }
        ++currentSize;
        return newNode;
    }

    /**
     * Return the head of the linked list
     *
     * @return head
     */
    /// ARENA (return): node of this list; released with the list.
    public _DoubleLinkedListNode<E> getHead() {
        return head;
    }

//    public DoubleLinkedListNode<E> getLast() {
//        return last;
//    }
}
