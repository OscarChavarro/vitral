// References:
// [SEID1996] Seidel, R. and Aragon, C. R. "Randomized Search Trees".
//     Algorithmica 16(4/5), 1996, pp. 464-497.

import { Random } from "../../../../../../../java/util/Random.js";

/**
Sequence of values in a binary tree, in which values can be added and removed anywhere in
logarithmic time.

It is the randomized search tree of section [SEID1996].3: a treap whose priorities are random.
From section [SEID1996].2, a treap is a binary tree that is in order with respect to its keys,
and where no node has a lower priority than its children. The priorities only have an effect on
the shape of the tree, not on the sequence. The expected times are the ones of theorem 3.1 of
section [SEID1996].3: O(log n) to add a value, and O(1) when its place is known, or to remove a
node.

With respect to the article, the nodes do not have a key: their order is given when they are
added.
*/
export class _Treap<T> {
    /// OWN: root of the tree; every node is held until `remove` or `clear`
    private root: _Treap.Node<T> | null = null;
    private readonly random: Random = new Random(1);

    public isEmpty(): boolean {
        return this.root === null;
    }

    /** The sequence must not be empty. */
    /// ARENA (return): node of this treap, null when there is none; held until `remove` or `clear`
    public first(): _Treap.Node<T> {
        return _Treap.leftmost(this.root!);
    }

    /** Null for the last node. */
    /// BORROW: `nodeRef`: valid during the call
    /// ARENA (return): node of this treap, null when there is none; held until `remove` or `clear`
    public next(nodeRef: _Treap.Node<T>): _Treap.Node<T> | null {
        if (nodeRef.getRight() !== null) {
            return _Treap.leftmost(nodeRef.getRight()!);
        }
        while (nodeRef.getParent() !== null && nodeRef === nodeRef.getParent()!.getRight()) {
            nodeRef = nodeRef.getParent()!;
        }
        return nodeRef.getParent();
    }

    /**
    Adds a value before the first one for which goesBefore(value, first one) is true, or at the
    end. It must also be true for all the ones that follow it. It is the search of the leaf
    position of section [SEID1996].5.2.
    */
    /// ARENA (return): node of this treap; held until `remove` or `clear`
    public add(value: T, goesBefore: (value: T, other: T) => boolean): _Treap.Node<T> {
        /// BORROW: `nodeRef`; valid in this function
        let parentRef: _Treap.Node<T> | null = null;
        let atLeft = false;
        /// ARENA: node of this treap; held until `remove` or `clear`
        for (let nodeRef = this.root; nodeRef !== null; nodeRef = atLeft ? nodeRef.getLeft() : nodeRef.getRight()) {
            parentRef = nodeRef;
            atLeft = goesBefore(value, nodeRef.getValue());
        }
        return this.addLeaf(value, parentRef, atLeft);
    }

    /**
    Adds a value just before the one of the given node. It is the insertion with a handle of
    section [SEID1996].5.3: when the node already has a left subtree, the leaf position is at the
    end of the right spine of that subtree.
    */
    /// ARENA: `positionRef`: node of this treap; held until `remove` or `clear`
    public addBefore(value: T, positionRef: _Treap.Node<T>): _Treap.Node<T> {
        if (positionRef.getLeft() === null) {
            return this.addLeaf(value, positionRef, true);
        }
        /// ARENA: node of this treap; held until `remove` or `clear`
        let previousRef = positionRef.getLeft()!;
        while (previousRef.getRight() !== null) {
            previousRef = previousRef.getRight()!;
        }
        return this.addLeaf(value, previousRef, false);
    }

    /**
    Deletion with a handle, from section [SEID1996].5.3: the node does not have to be searched. It
    is rotated down until it is a leaf, and then it is clipped. At each rotation, the child with
    the larger priority goes up (section [SEID1996].5.2).
    */
    /// OWN: `node`: ownership passes to the callee
    public remove(node: _Treap.Node<T>): void {
        while (node.getLeft() !== null || node.getRight() !== null) {
            if (
                node.getRight() === null ||
                (node.getLeft() !== null && node.getLeft()!.getPriority() > node.getRight()!.getPriority())
            ) {
                this.rotateUp(node.getLeft()!);
            } else {
                this.rotateUp(node.getRight()!);
            }
        }
        this.replaceChild(node.getParent(), node, null);
    }

    /// ARENA: `nodeRef`: node of this treap; held until `remove` or `clear`
    private static leftmost<T>(nodeRef: _Treap.Node<T>): _Treap.Node<T> {
        while (nodeRef.getLeft() !== null) {
            nodeRef = nodeRef.getLeft()!;
        }
        return nodeRef;
    }

    /**
    Second part of an insertion, from sections [SEID1996].2 and [SEID1996].5.2: the new leaf is
    rotated up while its parent has a smaller priority.
    */
    /// ARENA: `parentRef`: node of this treap; held until `remove` or `clear`
    private addLeaf(value: T, parentRef: _Treap.Node<T> | null, atLeft: boolean): _Treap.Node<T> {
        /// OWN: linked to the tree of this treap; held until `remove` or `clear`
        const node = new _Treap.Node<T>(value, this.random.nextInt(), parentRef);
        if (parentRef === null) {
            this.root = node;
        } else if (atLeft) {
            parentRef.setLeft(node);
        } else {
            parentRef.setRight(node);
        }

        while (node.getParent() !== null && node.getParent()!.getPriority() < node.getPriority()) {
            this.rotateUp(node);
        }
        return node;
    }

    /// ARENA: `parentRef`, `replacementRef`: node of this treap; held until `remove` or `clear`
    /// BORROW: `childRef`: valid during the call
    private replaceChild(
        parentRef: _Treap.Node<T> | null,
        childRef: _Treap.Node<T>,
        replacementRef: _Treap.Node<T> | null,
    ): void {
        if (parentRef === null) {
            this.root = replacementRef;
        } else if (parentRef.getLeft() === childRef) {
            parentRef.setLeft(replacementRef);
        } else {
            parentRef.setRight(replacementRef);
        }
        if (replacementRef !== null) {
            replacementRef.setParent(parentRef);
        }
    }

    /**
    Exchanges the levels of a node and its parent, with the same sequence: the rotation of figure
    [SEID1996].1. The nodes have a pointer to their parent, that the operations with handles need
    (section [SEID1996].5.3).
    */
    /// ARENA: `nodeRef`: node of this treap; held until `remove` or `clear`
    private rotateUp(nodeRef: _Treap.Node<T>): void {
        /// ARENA: node of this treap; held until `remove` or `clear`
        const parentRef = nodeRef.getParent()!;
        /// ARENA: node of this treap; held until `remove` or `clear`
        const movedRef = nodeRef === parentRef.getLeft() ? nodeRef.getRight() : nodeRef.getLeft();

        this.replaceChild(parentRef.getParent(), parentRef, nodeRef);
        if (nodeRef === parentRef.getLeft()) {
            parentRef.setLeft(movedRef);
            nodeRef.setRight(parentRef);
        } else {
            parentRef.setRight(movedRef);
            nodeRef.setLeft(parentRef);
        }
        if (movedRef !== null) {
            movedRef.setParent(parentRef);
        }
        parentRef.setParent(nodeRef);
    }
}

export namespace _Treap {
    export class Node<T> {
        private readonly value: T;
        private readonly priority: number;
        /// ARENA: node of the same treap; held until `_Treap.remove`
        private parentRef: Node<T> | null;
        private left: Node<T> | null = null;
        private right: Node<T> | null = null;

        /// ARENA: `parentRef`: kept in attribute `parentRef`
        public constructor(value: T, priority: number, parentRef: Node<T> | null) {
            this.value = value;
            this.priority = priority;
            this.parentRef = parentRef;
        }

        public getValue(): T {
            return this.value;
        }

        public getPriority(): number {
            return this.priority;
        }

        /// ARENA (return): node of the same treap; held until `_Treap.remove`
        public getParent(): Node<T> | null {
            return this.parentRef;
        }

        /// ARENA: `valueRef`: node of the same treap; held until `_Treap.remove`
        public setParent(valueRef: Node<T> | null): void {
            this.parentRef = valueRef;
        }

        /// ARENA (return): node of the same treap; held until `_Treap.remove`
        public getLeft(): Node<T> | null {
            return this.left;
        }

        /// ARENA: `valueRef`: node of the same treap; held until `_Treap.remove`
        public setLeft(valueRef: Node<T> | null): void {
            this.left = valueRef;
        }

        /// ARENA (return): node of the same treap; held until `_Treap.remove`
        public getRight(): Node<T> | null {
            return this.right;
        }

        /// ARENA: `valueRef`: node of the same treap; held until `_Treap.remove`
        public setRight(valueRef: Node<T> | null): void {
            this.right = valueRef;
        }
    }
}
