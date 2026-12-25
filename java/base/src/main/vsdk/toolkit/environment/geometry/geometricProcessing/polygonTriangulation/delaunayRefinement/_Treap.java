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
        /// ARENA: node of the same treap; released in `_Treap.remove`.
        private Node<T> parentRef;
        /// ARENA: node of the same treap; released in `_Treap.remove`.
        private Node<T> leftRef;
        /// ARENA: node of the same treap; released in `_Treap.remove`.
        private Node<T> rightRef;

        /// ARENA: `parentRef`: node of this treap; released with the treap.
        public Node(T value, int priority, Node<T> parentRef) {
            this.value = value;
            this.priority = priority;
            this.parentRef = parentRef;
            leftRef = null;
            rightRef = null;
        }

        public T getValue() {
            return value;
        }

        public int getPriority() {
            return priority;
        }

        /// ARENA (return): node of the same treap; released in `_Treap.remove`.
        public Node<T> getParent() {
            return parentRef;
        }

        /// ARENA: `valueRef`: node of the same treap; released in `_Treap.remove`.
        public void setParent(Node<T> valueRef) {
            parentRef = valueRef;
        }

        /// ARENA (return): node of the same treap; released in `_Treap.remove`.
        public Node<T> getLeft() {
            return leftRef;
        }

        /// ARENA: `valueRef`: node of the same treap; released in `_Treap.remove`.
        public void setLeft(Node<T> valueRef) {
            leftRef = valueRef;
        }

        /// ARENA (return): node of the same treap; released in `_Treap.remove`.
        public Node<T> getRight() {
            return rightRef;
        }

        /// ARENA: `valueRef`: node of the same treap; released in `_Treap.remove`.
        public void setRight(Node<T> valueRef) {
            rightRef = valueRef;
        }
    }

    /// OWN: root of the tree; every node is released in `remove` or `clear`.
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
    /// ARENA (return): node of this treap, null when there is none; released with the treap.
    public Node<T> first() {
        return leftmost(root);
    }

    /** Null for the last node. */
    /// BORROW: `startRef`: valid during the call.
    /// ARENA (return): node of this treap, null when there is none; released with the treap.
    public Node<T> next(Node<T> startRef) {
        /// ARENA: node of this treap; released with the treap.
        Node<T> nodeRef = startRef;
        if (nodeRef.getRight() != null)
            return leftmost(nodeRef.getRight());
        while (nodeRef.getParent() != null && nodeRef == nodeRef.getParent().getRight())
            nodeRef = nodeRef.getParent();
        return nodeRef.getParent();
    }

    /**
    Adds a value before the first one for which goesBefore(value, first one) is true, or at the
    end. It must also be true for all the ones that follow it. It is the search of the leaf
    position of section [SEID1996].5.2.
    */
    /// ARENA (return): node of this treap; released with the treap.
    public Node<T> add(T value, BiPredicate<T, T> goesBefore) {
        /// BORROW: `nodeRef`; valid in this method.
        Node<T> parentRef = null;
        boolean atLeft = false;
        /// ARENA: `nodeRef`: node of this treap; released with the treap.
        for (Node<T> nodeRef = root; nodeRef != null; nodeRef = atLeft ? nodeRef.getLeft() : nodeRef.getRight()) {
            parentRef = nodeRef;
            atLeft = goesBefore.test(value, nodeRef.getValue());
        }
        return addLeaf(value, parentRef, atLeft);
    }

    /**
    Adds a value just before the one of the given node. It is the insertion with a handle of
    section [SEID1996].5.3: when the node already has a left subtree, the leaf position is at the
    end of the right spine of that subtree.
    */
    /// ARENA: `positionRef`: node of this treap; released with the treap.
    /// ARENA (return): node of this treap; released with the treap.
    public Node<T> addBefore(T value, Node<T> positionRef) {
        if (positionRef.getLeft() == null)
            return addLeaf(value, positionRef, true);
        /// ARENA: node of this treap; released with the treap.
        Node<T> previousRef = positionRef.getLeft();
        while (previousRef.getRight() != null)
            previousRef = previousRef.getRight();
        return addLeaf(value, previousRef, false);
    }

    /**
    Deletion with a handle, from section [SEID1996].5.3: the node does not have to be searched. It
    is rotated down until it is a leaf, and then it is clipped. At each rotation, the child with
    the larger priority goes up (section [SEID1996].5.2).
    */
    /// OWN: `node`: released by the callee.
    public void remove(Node<T> node) {
        while (node.getLeft() != null || node.getRight() != null) {
            if (node.getRight() == null || (node.getLeft() != null && node.getLeft().getPriority() > node.getRight().getPriority()))
                rotateUp(node.getLeft());
            else
                rotateUp(node.getRight());
        }
        replaceChild(node.getParent(), node, null);
    }

    /// ARENA: `startRef`: node of this treap; released with the treap.
    /// ARENA (return): node of this treap; released with the treap.
    private static <T> Node<T> leftmost(Node<T> startRef) {
        /// ARENA: node of this treap; released with the treap.
        Node<T> nodeRef = startRef;
        while (nodeRef.getLeft() != null)
            nodeRef = nodeRef.getLeft();
        return nodeRef;
    }

    /**
    Second part of an insertion, from sections [SEID1996].2 and [SEID1996].5.2: the new leaf is
    rotated up while its parent has a smaller priority.
    */
    /// ARENA: `parentRef`: node of this treap; released with the treap.
    /// ARENA (return): node of this treap; released with the treap.
    private Node<T> addLeaf(T value, Node<T> parentRef, boolean atLeft) {
        /// OWN: linked to the tree of this treap; released with the treap.
        Node<T> node = new Node<>(value, random.nextInt(), parentRef);
        if (parentRef == null)
            root = node;
        else if (atLeft)
            parentRef.setLeft(node);
        else
            parentRef.setRight(node);

        while (node.getParent() != null && node.getParent().getPriority() < node.getPriority())
            rotateUp(node);
        return node;
    }

    /// ARENA: `parentRef`, `replacementRef`: node of this treap; released with the treap.
    /// BORROW: `childRef`: valid during the call.
    private void replaceChild(Node<T> parentRef, Node<T> childRef, Node<T> replacementRef) {
        if (parentRef == null)
            root = replacementRef;
        else if (parentRef.getLeft() == childRef)
            parentRef.setLeft(replacementRef);
        else
            parentRef.setRight(replacementRef);
        if (replacementRef != null)
            replacementRef.setParent(parentRef);
    }

    /**
    Exchanges the levels of a node and its parent, with the same sequence: the rotation of figure
    [SEID1996].1. The nodes have a reference to their parent, that the operations with handles need
    (section [SEID1996].5.3).
    */
    /// ARENA: `nodeRef`: node of this treap; released with the treap.
    private void rotateUp(Node<T> nodeRef) {
        /// ARENA: node of this treap; released with the treap.
        Node<T> parentRef = nodeRef.getParent();
        /// ARENA: node of this treap; released with the treap.
        Node<T> movedRef = nodeRef == parentRef.getLeft() ? nodeRef.getRight() : nodeRef.getLeft();

        replaceChild(parentRef.getParent(), parentRef, nodeRef);
        if (nodeRef == parentRef.getLeft()) {
            parentRef.setLeft(movedRef);
            nodeRef.setRight(parentRef);
        } else {
            parentRef.setRight(movedRef);
            nodeRef.setLeft(parentRef);
        }
        if (movedRef != null)
            movedRef.setParent(parentRef);
        parentRef.setParent(nodeRef);
    }
}
