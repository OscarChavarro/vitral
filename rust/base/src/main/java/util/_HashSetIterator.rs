use crate::java::lang::IllegalStateException;
use crate::java::util::{_EntryIndex, HashMap, Iterator, NoSuchElementException};

/// The iterator of `HashSet` (internal to it), with the methods of Java
/// `Iterator`: the keys of its map, in the order of the table.
///
/// Rust port note: the set can not change while it has an iterator, so there is no
/// `ConcurrentModificationException`. The iterator with `remove` is
/// `_HashSetIterator_mut`.
pub struct _HashSetIterator<'a, E> {
    mapRef: &'a HashMap<E, bool>,
    /// Entry that `next` gives.
    followingRef: Option<_EntryIndex>,
}

impl<'a, E> _HashSetIterator<'a, E> {
    pub fn new(mapRef: &'a HashMap<E, bool>) -> _HashSetIterator<'a, E> {
        _HashSetIterator {
            mapRef,
            followingRef: mapRef._getFirst(),
        }
    }
}

impl<'a, E> Iterator<&'a E> for _HashSetIterator<'a, E> {
    fn hasNext(&self) -> bool {
        self.followingRef.is_some()
    }

    fn next(&mut self) -> Result<&'a E, NoSuchElementException> {
        let currentRef = self.followingRef.ok_or_else(NoSuchElementException::default)?;
        self.followingRef = self.mapRef._getFollowing(currentRef);
        Ok(self.mapRef._getEntry(currentRef).getKey())
    }
}

/// As `_HashSetIterator`, for a loop that removes elements of the set.
///
/// Rust port note: it does not implement `Iterator`, because an element that `next`
/// gives can be used only until the next call.
pub struct _HashSetIterator_mut<'a, E> {
    mapRef: &'a mut HashMap<E, bool>,
    /// Entry that `next` gives.
    followingRef: Option<_EntryIndex>,
    /// Entry that `next` gave, or `None` once removed.
    currentRef: Option<_EntryIndex>,
}

impl<'a, E> _HashSetIterator_mut<'a, E> {
    pub fn new(mapRef: &'a mut HashMap<E, bool>) -> _HashSetIterator_mut<'a, E> {
        _HashSetIterator_mut {
            followingRef: mapRef._getFirst(),
            mapRef,
            currentRef: None,
        }
    }

    pub fn hasNext(&self) -> bool {
        self.followingRef.is_some()
    }

    pub fn next(&mut self) -> Result<&E, NoSuchElementException> {
        let currentRef = self.followingRef.ok_or_else(NoSuchElementException::default)?;
        self.currentRef = self.followingRef;
        self.followingRef = self.mapRef._getFollowing(currentRef);
        Ok(self.mapRef._getEntry(currentRef).getKey())
    }

    /// Removes from the set the element that `next` gave. An error when `next` was
    /// not called after the last `remove`.
    pub fn remove(&mut self) -> Result<(), IllegalStateException> {
        let currentRef = self.currentRef.take().ok_or_else(IllegalStateException::default)?;
        self.mapRef._removeEntry(currentRef, false);
        Ok(())
    }
}
