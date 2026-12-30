use crate::java::util::{_EntryIndex, _RedBlackTree, Iterator, NoSuchElementException};

/// The iterator of `TreeSet` (internal to it), with the methods of Java `Iterator`: the
/// keys of its map, in ascending order.
///
/// Rust port note: in C++ it is a function that `Iterator` calls.
pub struct _TreeSetIterator<'a, T> {
    treeRef: &'a _RedBlackTree<T, bool>,
    /// Entry that `next` gives.
    followingRef: Option<_EntryIndex>,
}

impl<'a, T> _TreeSetIterator<'a, T> {
    pub fn new(treeRef: &'a _RedBlackTree<T, bool>) -> _TreeSetIterator<'a, T> {
        _TreeSetIterator {
            treeRef,
            followingRef: treeRef.getFirst(),
        }
    }
}

impl<'a, T> Iterator<&'a T> for _TreeSetIterator<'a, T> {
    fn hasNext(&self) -> bool {
        self.followingRef.is_some()
    }

    fn next(&mut self) -> Result<&'a T, NoSuchElementException> {
        let currentRef = self.followingRef.ok_or_else(NoSuchElementException::default)?;
        self.followingRef = self.treeRef.getFollowing(currentRef);
        Ok(self.treeRef.getEntry(currentRef).getKey())
    }
}
