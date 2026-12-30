import type { _TreeMapNode } from "./_TreeMapNode.js";

/**
The red-black tree of a `TreeMap` (internal to `TreeMap`): the part that does
not depend on the types of the key and the value. The map looks for the place of
a key, and this class links the entries and keeps the tree balanced:

- The root and the empty places are black.
- The children of a red entry are black.
- All the ways from an entry down to an empty place have the same number of
  black entries.

So the way to any entry has at most `2 * log2(size + 1)` entries.
*/
export class _RedBlackTree {
    /// ARENA: entries of the map, or null when it is empty
    private rootRef: _TreeMapNode | null = null;
    private elementCount = 0;

    public clear(): void {
        this.rootRef = null;
        this.elementCount = 0;
    }

    public getElementCount(): number {
        return this.elementCount;
    }

    /// ARENA (return): entry of the tree, or null when it is empty
    public getRoot(): _TreeMapNode | null {
        return this.rootRef;
    }

    /// ARENA (return): entry of the tree, or null when it is empty
    public getFirst(): _TreeMapNode | null {
        return _RedBlackTree.getDeepest(this.rootRef, true);
    }

    /// ARENA (return): entry of the tree, or null when it is empty
    public getLast(): _TreeMapNode | null {
        return _RedBlackTree.getDeepest(this.rootRef, false);
    }

    private static isRed(nodeRef: _TreeMapNode | null): boolean {
        return nodeRef !== null && nodeRef.isRed();
    }

    /**
    @return the first (or the last) entry of the part of the tree below `nodeRef`
    */
    private static getDeepest(nodeRef: _TreeMapNode | null, isLeft: boolean): _TreeMapNode | null {
        while (nodeRef !== null && nodeRef.getChild(isLeft) !== null) {
            nodeRef = nodeRef.getChild(isLeft);
        }
        return nodeRef;
    }

    /**
    @return the entry that goes after `nodeRef` in the order of the tree, or
    null when it is the last one
    */
    /// ARENA: `nodeRef`: entry of the tree. Return: as it
    public static getFollowing(nodeRef: _TreeMapNode): _TreeMapNode | null {
        if (nodeRef.getChild(false) !== null) {
            return _RedBlackTree.getDeepest(nodeRef.getChild(false), true);
        }
        /// ARENA: entry above `nodeRef`, or null; valid in this function
        let parentRef = nodeRef.getParent();
        while (parentRef !== null && parentRef.getChild(false) === nodeRef) {
            nodeRef = parentRef;
            parentRef = nodeRef.getParent();
        }
        return parentRef;
    }

    /**
    Puts `newRef`, or nothing, in the place that `oldRef` has below `parentRef`
    (null: at the root).
    */
    /// ARENA: `parentRef`, `oldRef`, `newRef`: entries of the tree, or null
    private replaceChild(parentRef: _TreeMapNode | null, oldRef: _TreeMapNode, newRef: _TreeMapNode | null): void {
        if (newRef !== null) {
            newRef.setParent(parentRef);
        }
        if (parentRef === null) {
            this.rootRef = newRef;
        } else {
            parentRef.setChild(parentRef.getChild(true) === oldRef, newRef);
        }
    }

    /**
    Rotates to the left (or to the right): the child of the other side takes the
    place of `nodeRef`, which goes below it.
    */
    /// ARENA: `nodeRef`: entry of the tree
    private rotate(nodeRef: _TreeMapNode, isLeft: boolean): void {
        /// ARENA: child that goes up; valid in this function
        const childRef = nodeRef.getChild(!isLeft)!;
        /// ARENA: child of `childRef` that changes its parent, or null; valid in this function
        const innerRef = childRef.getChild(isLeft);
        nodeRef.setChild(!isLeft, innerRef);
        if (innerRef !== null) {
            innerRef.setParent(nodeRef);
        }
        this.replaceChild(nodeRef.getParent(), nodeRef, childRef);
        childRef.setChild(isLeft, nodeRef);
        nodeRef.setParent(childRef);
    }

    /**
    Restores the colors of the tree after `nodeRef` was added as a leaf.
    */
    /// ARENA: `nodeRef`: entry of the tree
    private balanceInsertion(nodeRef: _TreeMapNode): void {
        nodeRef.setRed(true);
        while (_RedBlackTree.isRed(nodeRef.getParent())) {
            /// ARENA: parent of the entry, red; valid in this turn of the loop
            let parentRef = nodeRef.getParent()!;
            /// ARENA: parent of `parentRef`, as the root is black; valid in this turn of the loop
            const grandRef = parentRef.getParent()!;
            const isLeft = grandRef.getChild(true) === parentRef;
            /// ARENA: brother of `parentRef`, or null; valid in this turn of the loop
            const uncleRef = grandRef.getChild(!isLeft);
            if (_RedBlackTree.isRed(uncleRef)) {
                uncleRef!.setRed(false);
                parentRef.setRed(false);
                grandRef.setRed(true);
                nodeRef = grandRef;
                continue;
            }
            if (parentRef.getChild(!isLeft) === nodeRef) {
                this.rotate(parentRef, isLeft);
                nodeRef = parentRef;
                parentRef = nodeRef.getParent()!;
            }
            parentRef.setRed(false);
            grandRef.setRed(true);
            this.rotate(grandRef, !isLeft);
        }
        this.rootRef!.setRed(false);
    }

    /**
    Restores the colors of the tree when the ways through `nodeRef` have a black
    entry less.
    */
    /// ARENA: `nodeRef`: entry of the tree
    private balanceDeletion(nodeRef: _TreeMapNode): void {
        while (nodeRef !== this.rootRef && !_RedBlackTree.isRed(nodeRef)) {
            /// ARENA: parent of the entry; valid in this turn of the loop
            const parentRef = nodeRef.getParent()!;
            const isLeft = parentRef.getChild(true) === nodeRef;
            /// ARENA: brother of the entry, which exists as its ways have a black entry at least;
            /// valid in this turn of the loop
            let brotherRef = parentRef.getChild(!isLeft)!;
            if (_RedBlackTree.isRed(brotherRef)) {
                brotherRef.setRed(false);
                parentRef.setRed(true);
                this.rotate(parentRef, isLeft);
                brotherRef = parentRef.getChild(!isLeft)!;
            }
            /// ARENA: child of the brother on the other side of the entry, or null; valid in this
            /// turn of the loop
            let outsideRef = brotherRef.getChild(!isLeft);
            if (!_RedBlackTree.isRed(outsideRef)) {
                /// ARENA: child of the brother on the side of the entry, or null; valid in this block
                const insideRef = brotherRef.getChild(isLeft);
                brotherRef.setRed(true);
                if (!_RedBlackTree.isRed(insideRef)) {
                    nodeRef = parentRef;
                    continue;
                }
                insideRef!.setRed(false);
                this.rotate(brotherRef, !isLeft);
                outsideRef = brotherRef;
                brotherRef = insideRef!;
            }
            brotherRef.setRed(parentRef.isRed());
            parentRef.setRed(false);
            outsideRef!.setRed(false);
            this.rotate(parentRef, isLeft);
            nodeRef = this.rootRef!;
        }
        nodeRef.setRed(false);
    }

    /**
    An entry with two children changes places with the one that follows it, which
    has no left child.
    */
    /// ARENA: `nodeRef`: entry of the tree
    private exchangeWithFollowing(nodeRef: _TreeMapNode): void {
        /// ARENA: children of the entry; valid in this function
        const leftRef = nodeRef.getChild(true)!;
        /// ARENA: as `leftRef`
        const rightRef = nodeRef.getChild(false)!;
        /// ARENA: entry that follows; valid in this function
        const followingRef = _RedBlackTree.getDeepest(rightRef, true)!;
        /// ARENA: right child of `followingRef`, or null; valid in this function
        const followingRightRef = followingRef.getChild(false);
        /// ARENA: parent of `followingRef`; valid in this function
        const followingParentRef = followingRef.getParent()!;
        const followingIsRed = followingRef.isRed();
        followingRef.setRed(nodeRef.isRed());
        nodeRef.setRed(followingIsRed);
        this.replaceChild(nodeRef.getParent(), nodeRef, followingRef);
        if (followingRef === rightRef) {
            followingRef.setChild(false, nodeRef);
            nodeRef.setParent(followingRef);
        } else {
            followingParentRef.setChild(true, nodeRef);
            nodeRef.setParent(followingParentRef);
            followingRef.setChild(false, rightRef);
            rightRef.setParent(followingRef);
        }
        followingRef.setChild(true, leftRef);
        leftRef.setParent(followingRef);
        nodeRef.setChild(true, null);
        nodeRef.setChild(false, followingRightRef);
        if (followingRightRef !== null) {
            followingRightRef.setParent(nodeRef);
        }
    }

    /**
    Adds an entry in an empty place.
    @param isLeft the side of `parentRef` where the place is
    */
    /// ARENA: `nodeRef`, `parentRef`: new entry, and the one above its place, or null when the tree
    /// is empty
    public add(nodeRef: _TreeMapNode, parentRef: _TreeMapNode | null, isLeft: boolean): void {
        nodeRef.setParent(parentRef);
        if (parentRef === null) {
            this.rootRef = nodeRef;
        } else {
            parentRef.setChild(isLeft, nodeRef);
        }
        this.elementCount++;
        this.balanceInsertion(nodeRef);
    }

    /**
    Takes an entry out of the tree.
    */
    /// ARENA: `nodeRef`: entry of the tree
    public remove(nodeRef: _TreeMapNode): void {
        this.elementCount--;
        if (nodeRef.getChild(true) !== null && nodeRef.getChild(false) !== null) {
            this.exchangeWithFollowing(nodeRef);
        }
        /// ARENA: only child of the entry, or null; valid in this function
        const childRef = nodeRef.getChild(nodeRef.getChild(true) !== null);
        if (childRef !== null) {
            // The child is red, and takes the place and the color of the entry
            this.replaceChild(nodeRef.getParent(), nodeRef, childRef);
            childRef.setRed(false);
            return;
        }
        // Balanced while the entry still marks the place that is left empty
        if (!nodeRef.isRed()) {
            this.balanceDeletion(nodeRef);
        }
        this.replaceChild(nodeRef.getParent(), nodeRef, null);
    }
}
