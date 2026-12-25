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
    private root: _Treap.Node<T> | null = null;
    private readonly random: Random = new Random(1);

    public isEmpty(): boolean {
        return this.root === null;
    }

    /** The sequence must not be empty. */
    public first(): _Treap.Node<T> {
        return _Treap.leftmost(this.root!);
    }

    /** Null for the last node. */
    public next(node: _Treap.Node<T>): _Treap.Node<T> | null {
        if (node.getRight() !== null) {
            return _Treap.leftmost(node.getRight()!);
        }
        while (node.getParent() !== null && node === node.getParent()!.getRight()) {
            node = node.getParent()!;
        }
        return node.getParent();
    }

    /**
    Adds a value before the first one for which goesBefore(value, first one) is true, or at the
    end. It must also be true for all the ones that follow it. It is the search of the leaf
    position of section [SEID1996].5.2.
    */
    public add(value: T, goesBefore: (value: T, other: T) => boolean): _Treap.Node<T> {
        let parent: _Treap.Node<T> | null = null;
        let atLeft = false;
        for (let node = this.root; node !== null; node = atLeft ? node.getLeft() : node.getRight()) {
            parent = node;
            atLeft = goesBefore(value, node.getValue());
        }
        return this.addLeaf(value, parent, atLeft);
    }

    /**
    Adds a value just before the one of the given node. It is the insertion with a handle of
    section [SEID1996].5.3: when the node already has a left subtree, the leaf position is at the
    end of the right spine of that subtree.
    */
    public addBefore(value: T, position: _Treap.Node<T>): _Treap.Node<T> {
        if (position.getLeft() === null) {
            return this.addLeaf(value, position, true);
        }
        let previous = position.getLeft()!;
        while (previous.getRight() !== null) {
            previous = previous.getRight()!;
        }
        return this.addLeaf(value, previous, false);
    }

    /**
    Deletion with a handle, from section [SEID1996].5.3: the node does not have to be searched. It
    is rotated down until it is a leaf, and then it is clipped. At each rotation, the child with
    the larger priority goes up (section [SEID1996].5.2).
    */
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

    private static leftmost<T>(node: _Treap.Node<T>): _Treap.Node<T> {
        while (node.getLeft() !== null) {
            node = node.getLeft()!;
        }
        return node;
    }

    /**
    Second part of an insertion, from sections [SEID1996].2 and [SEID1996].5.2: the new leaf is
    rotated up while its parent has a smaller priority.
    */
    private addLeaf(value: T, parent: _Treap.Node<T> | null, atLeft: boolean): _Treap.Node<T> {
        const node = new _Treap.Node<T>(value, this.random.nextInt(), parent);
        if (parent === null) {
            this.root = node;
        } else if (atLeft) {
            parent.setLeft(node);
        } else {
            parent.setRight(node);
        }

        while (node.getParent() !== null && node.getParent()!.getPriority() < node.getPriority()) {
            this.rotateUp(node);
        }
        return node;
    }

    private replaceChild(
        parent: _Treap.Node<T> | null,
        child: _Treap.Node<T>,
        replacement: _Treap.Node<T> | null,
    ): void {
        if (parent === null) {
            this.root = replacement;
        } else if (parent.getLeft() === child) {
            parent.setLeft(replacement);
        } else {
            parent.setRight(replacement);
        }
        if (replacement !== null) {
            replacement.setParent(parent);
        }
    }

    /**
    Exchanges the levels of a node and its parent, with the same sequence: the rotation of figure
    [SEID1996].1. The nodes have a pointer to their parent, that the operations with handles need
    (section [SEID1996].5.3).
    */
    private rotateUp(node: _Treap.Node<T>): void {
        const parent = node.getParent()!;
        const moved = node === parent.getLeft() ? node.getRight() : node.getLeft();

        this.replaceChild(parent.getParent(), parent, node);
        if (node === parent.getLeft()) {
            parent.setLeft(moved);
            node.setRight(parent);
        } else {
            parent.setRight(moved);
            node.setLeft(parent);
        }
        if (moved !== null) {
            moved.setParent(parent);
        }
        parent.setParent(node);
    }
}

export namespace _Treap {
    export class Node<T> {
        private readonly value: T;
        private readonly priority: number;
        private parent: Node<T> | null;
        private left: Node<T> | null = null;
        private right: Node<T> | null = null;

        public constructor(value: T, priority: number, parent: Node<T> | null) {
            this.value = value;
            this.priority = priority;
            this.parent = parent;
        }

        public getValue(): T {
            return this.value;
        }

        public getPriority(): number {
            return this.priority;
        }

        public getParent(): Node<T> | null {
            return this.parent;
        }

        public setParent(value: Node<T> | null): void {
            this.parent = value;
        }

        public getLeft(): Node<T> | null {
            return this.left;
        }

        public setLeft(value: Node<T> | null): void {
            this.left = value;
        }

        public getRight(): Node<T> | null {
            return this.right;
        }

        public setRight(value: Node<T> | null): void {
            this.right = value;
        }
    }
}
