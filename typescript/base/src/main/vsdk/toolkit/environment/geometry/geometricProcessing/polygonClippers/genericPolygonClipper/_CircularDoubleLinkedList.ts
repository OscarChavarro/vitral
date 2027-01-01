import { Logger } from "../../../../../common/logging/Logger.js";
import { VSDK } from "../../../../../common/VSDK.js";
import { _DoubleLinkedListNode } from "./_DoubleLinkedListNode.js";

/** Circular doubly linked list which deliberately exposes its nodes. */
export class _CircularDoubleLinkedList<E> {
    /// OWN: the ring of nodes; each one is held until `remove`
    private head: _DoubleLinkedListNode<E> | null = null;
    private currentSize = 0;

    public size(): number {
        return this.currentSize;
    }

    public add(data: E): void;
    public add(ind: number, data: E): void;
    public add(indOrData: number | E, possibleData?: E): void {
        if (possibleData === undefined) {
            this.append(indOrData as E);
            return;
        }
        const ind = indOrData as number;
        if (this.head === null || ind >= this.currentSize) {
            this.append(possibleData);
            return;
        }
        /// OWN: handed to the ring of this list
        const newNode = this.node(possibleData);
        if (ind === 0) {
            /// BORROW: attribute `head`; valid in this function
            const oldHeadRef = this.head;
            oldHeadRef.getPrevious().setNext(newNode);
            newNode.setPrevious(oldHeadRef.getPrevious());
            newNode.setNext(oldHeadRef);
            newNode.setHead(true);
            oldHeadRef.setPrevious(newNode);
            oldHeadRef.setHead(false);
            this.head = newNode;
            this.currentSize++;
            return;
        }
        /// ARENA: node of this list; held until `remove`
        let iteratorRef = this.head;
        for (let i = 0; i < ind; i++) iteratorRef = iteratorRef.getNext();
        iteratorRef.getPrevious().setNext(newNode);
        newNode.setPrevious(iteratorRef.getPrevious());
        newNode.setNext(iteratorRef);
        iteratorRef.setPrevious(newNode);
        this.currentSize++;
    }

    public remove(ind: number): void {
        if (ind >= this.currentSize) {
            Logger.reportMessage(
                this,
                VSDK.FATAL_ERROR,
                "remove",
                "Circ double linked list error: index out of bounds for remove operation.",
            );
            return;
        }
        /// BORROW: attribute `head`; valid in this function
        const oldHeadRef = this.head!;
        if (this.currentSize === 1) {
            this.head = null;
            this.currentSize = 0;
            return;
        }
        if (ind === 0) {
            oldHeadRef.getPrevious().setNext(oldHeadRef.getNext());
            oldHeadRef.getNext().setPrevious(oldHeadRef.getPrevious());
            this.head = oldHeadRef.getNext();
            this.head.setHead(true);
        } else {
            /// ARENA: `oldHeadRef`, result of `_DoubleLinkedListNode.getNext`; valid in this function
            let iteratorRef = oldHeadRef;
            for (let i = 0; i < ind; i++) iteratorRef = iteratorRef.getNext();
            iteratorRef.getPrevious().setNext(iteratorRef.getNext());
            iteratorRef.getNext().setPrevious(iteratorRef.getPrevious());
        }
        this.currentSize--;
    }

    /// ARENA: `nodeRef`: node of this list; held until `remove`
    public insertBefore(data: E, nodeRef: _DoubleLinkedListNode<E>): _DoubleLinkedListNode<E> | null {
        if ((nodeRef.isHead() && nodeRef !== this.head) || this.head === null) {
            Logger.reportMessage(
                this,
                VSDK.FATAL_ERROR,
                "insertBefore",
                "Circ double linked list error: the node not belongs to thislinked list, insert before this node will corrupt both linked lists.",
            );
            return null;
        }
        /// OWN: handed to the ring of this list
        const newNode = this.node(data);
        if (nodeRef === this.head) {
            nodeRef.getPrevious().setNext(newNode);
            newNode.setHead(true);
            newNode.setPrevious(nodeRef.getPrevious());
            newNode.setNext(nodeRef);
            nodeRef.setHead(false);
            nodeRef.setPrevious(newNode);
            this.head = newNode;
        } else {
            nodeRef.getPrevious().setNext(newNode);
            newNode.setPrevious(nodeRef.getPrevious());
            newNode.setNext(nodeRef);
            nodeRef.setPrevious(newNode);
        }
        this.currentSize++;
        return newNode;
    }

    /// ARENA (return): node of this list; held until `remove`
    public getHead(): _DoubleLinkedListNode<E> | null {
        return this.head;
    }

    private append(data: E): void {
        /// OWN: kept in attribute `head`
        const newNode = this.node(data);
        if (this.head === null) {
            newNode.setPrevious(newNode);
            newNode.setNext(newNode);
            newNode.setHead(true);
            this.head = newNode;
            this.currentSize = 1;
            return;
        }
        newNode.setPrevious(this.head.getPrevious());
        newNode.setNext(this.head);
        this.head.getPrevious().setNext(newNode);
        this.head.setPrevious(newNode);
        this.currentSize++;
    }

    /// OWN (return): new object; the caller owns it
    private node(data: E): _DoubleLinkedListNode<E> {
        /// OWN: returned to the caller
        const node = new _DoubleLinkedListNode<E>();
        node.setData(data);
        return node;
    }
}
