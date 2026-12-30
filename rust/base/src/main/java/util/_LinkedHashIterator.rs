use std::marker::PhantomData;

use crate::java::lang::IllegalStateException;
use crate::java::util::{_EntryIndex, _LinkedHashTable, _LinkedHashViewOf, Iterator, NoSuchElementException};

/// The iterator of `LinkedHashSet` and of the views of `LinkedHashMap` (internal
/// to them), with the methods of Java `Iterator`: the entries in the order of
/// insertion. `View` chooses what it gives of each one: the entry, its key or its
/// value (see `_LinkedHashView.rs`).
///
/// Rust port note: the collection can not change while it has an iterator, so there
/// is no `ConcurrentModificationException`. The iterator with `remove` is
/// `_LinkedHashIterator_mut`.
pub struct _LinkedHashIterator<'a, K, V, View> {
    tableRef: &'a _LinkedHashTable<K, V>,
    /// Entry that `next` gives.
    followingRef: Option<_EntryIndex>,
    view: PhantomData<View>,
}

impl<'a, K, V, View> _LinkedHashIterator<'a, K, V, View> {
    pub fn new(tableRef: &'a _LinkedHashTable<K, V>) -> Self {
        _LinkedHashIterator {
            tableRef,
            followingRef: tableRef.getFirst(),
            view: PhantomData,
        }
    }
}

impl<'a, K, V, View: _LinkedHashViewOf<K, V>> Iterator<View::Result<'a>> for _LinkedHashIterator<'a, K, V, View> {
    fn hasNext(&self) -> bool {
        self.followingRef.is_some()
    }

    fn next(&mut self) -> Result<View::Result<'a>, NoSuchElementException> {
        let currentRef = self.followingRef.ok_or_else(NoSuchElementException::default)?;
        let entry = self.tableRef.getEntry(currentRef);
        self.followingRef = entry._getAfter();
        Ok(View::of(entry))
    }
}

/// As `_LinkedHashIterator`, for a loop that removes elements of the collection or
/// that changes them.
///
/// Rust port note: it does not implement `Iterator`, because what `next` gives can be
/// used only until the next call.
pub struct _LinkedHashIterator_mut<'a, K, V, View> {
    tableRef: &'a mut _LinkedHashTable<K, V>,
    /// Entry that `next` gives.
    followingRef: Option<_EntryIndex>,
    /// Entry that `next` gave, or `None` once removed.
    currentRef: Option<_EntryIndex>,
    view: PhantomData<View>,
}

impl<'a, K, V, View: _LinkedHashViewOf<K, V>> _LinkedHashIterator_mut<'a, K, V, View> {
    pub fn new(tableRef: &'a mut _LinkedHashTable<K, V>) -> Self {
        _LinkedHashIterator_mut {
            followingRef: tableRef.getFirst(),
            tableRef,
            currentRef: None,
            view: PhantomData,
        }
    }

    pub fn hasNext(&self) -> bool {
        self.followingRef.is_some()
    }

    pub fn next(&mut self) -> Result<View::Result_mut<'_>, NoSuchElementException> {
        let currentRef = self.followingRef.ok_or_else(NoSuchElementException::default)?;
        self.currentRef = self.followingRef;
        let entry = self.tableRef.getEntry_mut(currentRef);
        self.followingRef = entry._getAfter();
        Ok(View::of_mut(entry))
    }

    /// Removes from the collection the element that `next` gave. An error when `next`
    /// was not called after the last `remove`.
    pub fn remove(&mut self) -> Result<(), IllegalStateException> {
        let currentRef = self.currentRef.take().ok_or_else(IllegalStateException::default)?;
        self.tableRef.removeEntry(currentRef);
        Ok(())
    }
}

/// As `_LinkedHashIterator`, for the loops of Rust.
pub struct _LinkedHashElements<'a, K, V, View> {
    tableRef: &'a _LinkedHashTable<K, V>,
    followingRef: Option<_EntryIndex>,
    remaining: usize,
    view: PhantomData<View>,
}

impl<'a, K, V, View> _LinkedHashElements<'a, K, V, View> {
    pub fn new(tableRef: &'a _LinkedHashTable<K, V>) -> Self {
        _LinkedHashElements {
            tableRef,
            followingRef: tableRef.getFirst(),
            remaining: tableRef.size() as usize,
            view: PhantomData,
        }
    }
}

impl<'a, K, V, View: _LinkedHashViewOf<K, V>> std::iter::Iterator for _LinkedHashElements<'a, K, V, View> {
    type Item = View::Result<'a>;

    fn next(&mut self) -> Option<Self::Item> {
        let entry = self.tableRef.getEntry(self.followingRef?);
        self.followingRef = entry._getAfter();
        self.remaining -= 1;
        Some(View::of(entry))
    }

    fn size_hint(&self) -> (usize, Option<usize>) {
        (self.remaining, Some(self.remaining))
    }
}

impl<K, V, View: _LinkedHashViewOf<K, V>> ExactSizeIterator for _LinkedHashElements<'_, K, V, View> {}

impl<K, V, View> Clone for _LinkedHashElements<'_, K, V, View> {
    fn clone(&self) -> Self {
        _LinkedHashElements {
            tableRef: self.tableRef,
            followingRef: self.followingRef,
            remaining: self.remaining,
            view: PhantomData,
        }
    }
}
