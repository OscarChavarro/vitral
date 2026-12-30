use crate::java::util::{_EntryArena, _EntryIndex, _TreeMapEntry, _TreeMapNode};

/// The red-black tree of a `TreeMap` (internal to `TreeMap`), with its entries. The map
/// looks for the place of a key, and this class links the entries and keeps the tree
/// balanced:
///
/// - The root and the empty places are black.
/// - The children of a red entry are black.
/// - All the ways from an entry down to an empty place have the same number of black
///   entries.
///
/// So the way to any entry has at most `2 * log2(size + 1)` entries. The index of an
/// entry is the same while it is in the tree: only its links change.
///
/// Rust port note: in C++ the map deletes the entries, here they are in this tree.
pub struct _RedBlackTree<K, V> {
    entries: _EntryArena<_TreeMapEntry<K, V>>,
    rootRef: Option<_EntryIndex>,
    elementCount: i64,
}

impl<K, V> _RedBlackTree<K, V> {
    pub const fn new() -> _RedBlackTree<K, V> {
        _RedBlackTree {
            entries: _EntryArena::new(),
            rootRef: None,
            elementCount: 0,
        }
    }

    pub fn clear(&mut self) {
        self.entries.clear();
        self.rootRef = None;
        self.elementCount = 0;
    }

    pub fn getElementCount(&self) -> i64 {
        self.elementCount
    }

    pub fn getRoot(&self) -> Option<_EntryIndex> {
        self.rootRef
    }

    pub fn getFirst(&self) -> Option<_EntryIndex> {
        self.rootRef.map(|rootRef| self.getDeepest(rootRef, true))
    }

    pub fn getLast(&self) -> Option<_EntryIndex> {
        self.rootRef.map(|rootRef| self.getDeepest(rootRef, false))
    }

    /// The entry that goes after `entryRef` in the order of the tree.
    pub fn getFollowing(&self, mut entryRef: _EntryIndex) -> Option<_EntryIndex> {
        if let Some(rightRef) = self.node(entryRef).getChild(false) {
            return Some(self.getDeepest(rightRef, true));
        }
        let mut parentRef = self.node(entryRef).getParent();
        while let Some(upRef) = parentRef.filter(|&up| self.node(up).getChild(false) == Some(entryRef)) {
            entryRef = upRef;
            parentRef = self.node(entryRef).getParent();
        }
        parentRef
    }

    pub fn getEntry(&self, entryRef: _EntryIndex) -> &_TreeMapEntry<K, V> {
        &self.entries[entryRef]
    }

    pub fn getEntry_mut(&mut self, entryRef: _EntryIndex) -> &mut _TreeMapEntry<K, V> {
        &mut self.entries[entryRef]
    }

    /// The indices of the entries, in the order of the tree.
    fn order(&self) -> Vec<_EntryIndex> {
        std::iter::successors(self.getFirst(), |&entryRef| self.getFollowing(entryRef)).collect()
    }

    /// The entries in the order of the tree, to change their values.
    pub fn getAll_mut(&mut self) -> std::vec::IntoIter<&mut _TreeMapEntry<K, V>> {
        let order = self.order();
        self.entries.getAll_mut(&order)
    }

    /// The entries out of the tree, in its order.
    pub fn intoEntries(mut self) -> Vec<_TreeMapEntry<K, V>> {
        let order = self.order();
        order
            .into_iter()
            .map(|entryRef| self.entries.remove(entryRef))
            .collect()
    }

    /// Adds an entry in the empty place on a side of `parentRef`, which is `None` when
    /// the tree is empty.
    pub fn add(&mut self, entry: _TreeMapEntry<K, V>, parentRef: Option<_EntryIndex>, isLeft: bool) {
        let entryRef = self.entries.add(entry);
        self.node_mut(entryRef).setParent(parentRef);
        match parentRef {
            None => self.rootRef = Some(entryRef),
            Some(parentRef) => self.node_mut(parentRef).setChild(isLeft, Some(entryRef)),
        }
        self.elementCount += 1;
        self.balanceInsertion(entryRef);
    }

    /// Takes an entry out of the tree.
    pub fn remove(&mut self, entryRef: _EntryIndex) -> _TreeMapEntry<K, V> {
        self.elementCount -= 1;
        let leftRef = self.node(entryRef).getChild(true);
        let rightRef = self.node(entryRef).getChild(false);
        if let (Some(leftRef), Some(rightRef)) = (leftRef, rightRef) {
            self.exchangeWithFollowing(entryRef, leftRef, rightRef);
        }
        let node = self.node(entryRef);
        if let Some(childRef) = node.getChild(true).or(node.getChild(false)) {
            // The child is red, and takes the place and the color of the entry
            self.replaceChild(node.getParent(), entryRef, Some(childRef));
            self.node_mut(childRef).setRed(false);
        } else {
            // Balanced while the entry still marks the place that is left empty
            if !node.isRed() {
                self.balanceDeletion(entryRef);
            }
            self.replaceChild(self.node(entryRef).getParent(), entryRef, None);
        }
        self.entries.remove(entryRef)
    }

    fn node(&self, entryRef: _EntryIndex) -> &_TreeMapNode {
        self.entries[entryRef].getNode()
    }

    fn node_mut(&mut self, entryRef: _EntryIndex) -> &mut _TreeMapNode {
        self.entries[entryRef].getNode_mut()
    }

    fn isRed(&self, entryRef: Option<_EntryIndex>) -> bool {
        entryRef.is_some_and(|entryRef| self.node(entryRef).isRed())
    }

    /// The first (or the last) entry of the part of the tree below `entryRef`.
    fn getDeepest(&self, mut entryRef: _EntryIndex, isLeft: bool) -> _EntryIndex {
        while let Some(childRef) = self.node(entryRef).getChild(isLeft) {
            entryRef = childRef;
        }
        entryRef
    }

    /// Puts `newRef`, or nothing, in the place that `oldRef` has below `parentRef`
    /// (`None`: at the root).
    fn replaceChild(&mut self, parentRef: Option<_EntryIndex>, oldRef: _EntryIndex, newRef: Option<_EntryIndex>) {
        if let Some(newRef) = newRef {
            self.node_mut(newRef).setParent(parentRef);
        }
        match parentRef {
            None => self.rootRef = newRef,
            Some(parentRef) => {
                let parent = self.node_mut(parentRef);
                parent.setChild(parent.getChild(true) == Some(oldRef), newRef);
            }
        }
    }

    /// A child that exists by the rules of the colors.
    fn childOf(&self, entryRef: _EntryIndex, isLeft: bool) -> _EntryIndex {
        self.node(entryRef).getChild(isLeft).expect("The tree is balanced")
    }

    /// Rotates to the left (or to the right): the child of the other side takes the
    /// place of `entryRef`, which goes below it.
    fn rotate(&mut self, entryRef: _EntryIndex, isLeft: bool) {
        let childRef = self.childOf(entryRef, !isLeft);
        let innerRef = self.node(childRef).getChild(isLeft);
        self.node_mut(entryRef).setChild(!isLeft, innerRef);
        if let Some(innerRef) = innerRef {
            self.node_mut(innerRef).setParent(Some(entryRef));
        }
        self.replaceChild(self.node(entryRef).getParent(), entryRef, Some(childRef));
        self.node_mut(childRef).setChild(isLeft, Some(entryRef));
        self.node_mut(entryRef).setParent(Some(childRef));
    }

    /// Restores the colors of the tree after `entryRef` was added as a leaf.
    fn balanceInsertion(&mut self, mut entryRef: _EntryIndex) {
        self.node_mut(entryRef).setRed(true);
        while let Some(mut parentRef) = self.node(entryRef).getParent().filter(|&up| self.isRed(Some(up))) {
            // The root is black, so a red entry has a parent
            let Some(grandRef) = self.node(parentRef).getParent() else {
                break;
            };
            let isLeft = self.node(grandRef).getChild(true) == Some(parentRef);
            let uncleRef = self.node(grandRef).getChild(!isLeft);
            if let Some(uncleRef) = uncleRef.filter(|&uncle| self.isRed(Some(uncle))) {
                self.node_mut(uncleRef).setRed(false);
                self.node_mut(parentRef).setRed(false);
                self.node_mut(grandRef).setRed(true);
                entryRef = grandRef;
                continue;
            }
            if self.node(parentRef).getChild(!isLeft) == Some(entryRef) {
                self.rotate(parentRef, isLeft);
                // The entry is now the parent of the one that was its parent
                std::mem::swap(&mut entryRef, &mut parentRef);
            }
            self.node_mut(parentRef).setRed(false);
            self.node_mut(grandRef).setRed(true);
            self.rotate(grandRef, !isLeft);
        }
        if let Some(rootRef) = self.rootRef {
            self.node_mut(rootRef).setRed(false);
        }
    }

    /// Restores the colors of the tree when the ways through `entryRef` have a black
    /// entry less.
    fn balanceDeletion(&mut self, mut entryRef: _EntryIndex) {
        // Only the root has no parent
        while let Some(parentRef) = self.node(entryRef).getParent().filter(|_| !self.isRed(Some(entryRef))) {
            let isLeft = self.node(parentRef).getChild(true) == Some(entryRef);
            // The brother exists, as its ways have a black entry at least
            let mut brotherRef = self.childOf(parentRef, !isLeft);
            if self.node(brotherRef).isRed() {
                self.node_mut(brotherRef).setRed(false);
                self.node_mut(parentRef).setRed(true);
                self.rotate(parentRef, isLeft);
                brotherRef = self.childOf(parentRef, !isLeft);
            }
            let mut outsideRef = self.node(brotherRef).getChild(!isLeft);
            if !self.isRed(outsideRef) {
                let insideRef = self.node(brotherRef).getChild(isLeft);
                self.node_mut(brotherRef).setRed(true);
                let Some(insideRef) = insideRef.filter(|&inside| self.isRed(Some(inside))) else {
                    entryRef = parentRef;
                    continue;
                };
                self.node_mut(insideRef).setRed(false);
                self.rotate(brotherRef, !isLeft);
                outsideRef = Some(brotherRef);
                brotherRef = insideRef;
            }
            let parentIsRed = self.node(parentRef).isRed();
            self.node_mut(brotherRef).setRed(parentIsRed);
            self.node_mut(parentRef).setRed(false);
            if let Some(outsideRef) = outsideRef {
                self.node_mut(outsideRef).setRed(false);
            }
            self.rotate(parentRef, isLeft);
            return;
        }
        self.node_mut(entryRef).setRed(false);
    }

    /// An entry with two children changes places with the one that follows it, which has
    /// no left child.
    fn exchangeWithFollowing(&mut self, entryRef: _EntryIndex, leftRef: _EntryIndex, rightRef: _EntryIndex) {
        let followingRef = self.getDeepest(rightRef, true);
        let followingRightRef = self.node(followingRef).getChild(false);
        let followingParentRef = self.node(followingRef).getParent();
        let followingIsRed = self.node(followingRef).isRed();
        let entryIsRed = self.node(entryRef).isRed();
        self.node_mut(followingRef).setRed(entryIsRed);
        self.node_mut(entryRef).setRed(followingIsRed);
        self.replaceChild(self.node(entryRef).getParent(), entryRef, Some(followingRef));
        match followingParentRef.filter(|_| followingRef != rightRef) {
            None => {
                self.node_mut(followingRef).setChild(false, Some(entryRef));
                self.node_mut(entryRef).setParent(Some(followingRef));
            }
            Some(followingParentRef) => {
                self.node_mut(followingParentRef).setChild(true, Some(entryRef));
                self.node_mut(entryRef).setParent(Some(followingParentRef));
                self.node_mut(followingRef).setChild(false, Some(rightRef));
                self.node_mut(rightRef).setParent(Some(followingRef));
            }
        }
        self.node_mut(followingRef).setChild(true, Some(leftRef));
        self.node_mut(leftRef).setParent(Some(followingRef));
        self.node_mut(entryRef).setChild(true, None);
        self.node_mut(entryRef).setChild(false, followingRightRef);
        if let Some(followingRightRef) = followingRightRef {
            self.node_mut(followingRightRef).setParent(Some(entryRef));
        }
    }
}
