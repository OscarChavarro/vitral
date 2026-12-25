// References:
// [SEID1996] Seidel, R. and Aragon, C. R. "Randomized Search Trees".
//     Algorithmica 16(4/5), 1996, pp. 464-497.

package vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.delaunayRefinement;

import java.util.Random;
import java.util.function.BiPredicate;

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
public class _Treap<T> {
    public static class Node<T> {
        private final T value;
        private final int priority;
        private Node<T> parent;
        private Node<T> left;
        private Node<T> right;

        public Node(T value, int priority, Node<T> parent) {
            this.value = value;
            this.priority = priority;
            this.parent = parent;
            left = null;
            right = null;
        }

        public T getValue() {
            return value;
        }

        public int getPriority() {
            return priority;
        }

        public Node<T> getParent() {
            return parent;
        }

        public void setParent(Node<T> value) {
            parent = value;
        }

        public Node<T> getLeft() {
            return left;
        }

        public void setLeft(Node<T> value) {
            left = value;
        }

        public Node<T> getRight() {
            return right;
        }

        public void setRight(Node<T> value) {
            right = value;
        }
    }

    private Node<T> root;
    private final Random random;

    public _Treap() {
        root = null;
        random = new Random(1);
    }

    public boolean isEmpty() {
        return root == null;
    }

    /** The sequence must not be empty. */
    public Node<T> first() {
        return leftmost(root);
    }

    /** Null for the last node. */
    public Node<T> next(Node<T> start) {
        Node<T> node = start;
        if (node.getRight() != null)
            return leftmost(node.getRight());
        while (node.getParent() != null && node == node.getParent().getRight())
            node = node.getParent();
        return node.getParent();
    }

    /**
    Adds a value before the first one for which goesBefore(value, first one) is true, or at the
    end. It must also be true for all the ones that follow it. It is the search of the leaf
    position of section [SEID1996].5.2.
    */
    public Node<T> add(T value, BiPredicate<T, T> goesBefore) {
        Node<T> parent = null;
        boolean atLeft = false;
        for (Node<T> node = root; node != null; node = atLeft ? node.getLeft() : node.getRight()) {
            parent = node;
            atLeft = goesBefore.test(value, node.getValue());
        }
        return addLeaf(value, parent, atLeft);
    }

    /**
    Adds a value just before the one of the given node. It is the insertion with a handle of
    section [SEID1996].5.3: when the node already has a left subtree, the leaf position is at the
    end of the right spine of that subtree.
    */
    public Node<T> addBefore(T value, Node<T> position) {
        if (position.getLeft() == null)
            return addLeaf(value, position, true);
        Node<T> previous = position.getLeft();
        while (previous.getRight() != null)
            previous = previous.getRight();
        return addLeaf(value, previous, false);
    }

    /**
    Deletion with a handle, from section [SEID1996].5.3: the node does not have to be searched. It
    is rotated down until it is a leaf, and then it is clipped. At each rotation, the child with
    the larger priority goes up (section [SEID1996].5.2).
    */
    public void remove(Node<T> node) {
        while (node.getLeft() != null || node.getRight() != null) {
            if (node.getRight() == null || (node.getLeft() != null && node.getLeft().getPriority() > node.getRight().getPriority()))
                rotateUp(node.getLeft());
            else
                rotateUp(node.getRight());
        }
        replaceChild(node.getParent(), node, null);
    }

    private static <T> Node<T> leftmost(Node<T> start) {
        Node<T> node = start;
        while (node.getLeft() != null)
            node = node.getLeft();
        return node;
    }

    /**
    Second part of an insertion, from sections [SEID1996].2 and [SEID1996].5.2: the new leaf is
    rotated up while its parent has a smaller priority.
    */
    private Node<T> addLeaf(T value, Node<T> parent, boolean atLeft) {
        Node<T> node = new Node<>(value, random.nextInt(), parent);
        if (parent == null)
            root = node;
        else if (atLeft)
            parent.setLeft(node);
        else
            parent.setRight(node);

        while (node.getParent() != null && node.getParent().getPriority() < node.getPriority())
            rotateUp(node);
        return node;
    }

    private void replaceChild(Node<T> parent, Node<T> child, Node<T> replacement) {
        if (parent == null)
            root = replacement;
        else if (parent.getLeft() == child)
            parent.setLeft(replacement);
        else
            parent.setRight(replacement);
        if (replacement != null)
            replacement.setParent(parent);
    }

    /**
    Exchanges the levels of a node and its parent, with the same sequence: the rotation of figure
    [SEID1996].1. The nodes have a reference to their parent, that the operations with handles need
    (section [SEID1996].5.3).
    */
    private void rotateUp(Node<T> node) {
        Node<T> parent = node.getParent();
        Node<T> moved = node == parent.getLeft() ? node.getRight() : node.getLeft();

        replaceChild(parent.getParent(), parent, node);
        if (node == parent.getLeft()) {
            parent.setLeft(moved);
            node.setRight(parent);
        } else {
            parent.setRight(moved);
            node.setLeft(parent);
        }
        if (moved != null)
            moved.setParent(parent);
        parent.setParent(node);
    }
}
