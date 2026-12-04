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

    public clear(): void {
        this.root = null;
    }

    /** The sequence must not be empty. */
    public first(): _Treap.Node<T> {
        return _Treap.leftmost(this.root!);
    }

    /** Null for the last node. */
    public next(node: _Treap.Node<T>): _Treap.Node<T> | null {
        if (node.right !== null) {
            return _Treap.leftmost(node.right);
        }
        while (node.parent !== null && node === node.parent.right) {
            node = node.parent;
        }
        return node.parent;
    }

    /**
    Adds a value before the first one for which goesBefore(value, first one) is true, or at the
    end. It must also be true for all the ones that follow it. It is the search of the leaf
    position of section [SEID1996].5.2.
    */
    public add(value: T, goesBefore: (value: T, other: T) => boolean): _Treap.Node<T> {
        let parent: _Treap.Node<T> | null = null;
        let atLeft = false;
        for (let node = this.root; node !== null; node = atLeft ? node.left : node.right) {
            parent = node;
            atLeft = goesBefore(value, node.value);
        }
        return this.addLeaf(value, parent, atLeft);
    }

    /**
    Adds a value just before the one of the given node. It is the insertion with a handle of
    section [SEID1996].5.3: when the node already has a left subtree, the leaf position is at the
    end of the right spine of that subtree.
    */
    public addBefore(value: T, position: _Treap.Node<T>): _Treap.Node<T> {
        if (position.left === null) {
            return this.addLeaf(value, position, true);
        }
        let previous = position.left;
        while (previous.right !== null) {
            previous = previous.right;
        }
        return this.addLeaf(value, previous, false);
    }

    /**
    Deletion with a handle, from section [SEID1996].5.3: the node does not have to be searched. It
    is rotated down until it is a leaf, and then it is clipped. At each rotation, the child with
    the larger priority goes up (section [SEID1996].5.2).
    */
    public remove(node: _Treap.Node<T>): void {
        while (node.left !== null || node.right !== null) {
            if (node.right === null || (node.left !== null && node.left.priority > node.right.priority)) {
                this.rotateUp(node.left!);
            } else {
                this.rotateUp(node.right);
            }
        }
        this.replaceChild(node.parent, node, null);
    }

    private static leftmost<T>(node: _Treap.Node<T>): _Treap.Node<T> {
        while (node.left !== null) {
            node = node.left;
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
            parent.left = node;
        } else {
            parent.right = node;
        }

        while (node.parent !== null && node.parent.priority < node.priority) {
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
        } else if (parent.left === child) {
            parent.left = replacement;
        } else {
            parent.right = replacement;
        }
        if (replacement !== null) {
            replacement.parent = parent;
        }
    }

    /**
    Exchanges the levels of a node and its parent, with the same sequence: the rotation of figure
    [SEID1996].1. The nodes have a pointer to their parent, that the operations with handles need
    (section [SEID1996].5.3).
    */
    private rotateUp(node: _Treap.Node<T>): void {
        const parent = node.parent!;
        const moved = node === parent.left ? node.right : node.left;

        this.replaceChild(parent.parent, parent, node);
        if (node === parent.left) {
            parent.left = moved;
            node.right = parent;
        } else {
            parent.right = moved;
            node.left = parent;
        }
        if (moved !== null) {
            moved.parent = parent;
        }
        parent.parent = node;
    }
}

export namespace _Treap {
    export class Node<T> {
        public readonly value: T;
        public readonly priority: number;
        public parent: Node<T> | null;
        public left: Node<T> | null = null;
        public right: Node<T> | null = null;

        public constructor(value: T, priority: number, parent: Node<T> | null) {
            this.value = value;
            this.priority = priority;
            this.parent = parent;
        }
    }
}
