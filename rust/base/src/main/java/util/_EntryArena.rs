use std::num::NonZeroU32;
use std::ops::{Index, IndexMut};

/// Place of an entry in its `_EntryArena`. A link of an entry is an
/// `Option<_EntryIndex>`, which takes four bytes.
#[derive(Clone, Copy, Debug, PartialEq, Eq, PartialOrd, Ord)]
pub struct _EntryIndex(NonZeroU32);

impl _EntryIndex {
    fn of(place: usize) -> _EntryIndex {
        let number = u32::try_from(place + 1).ok().and_then(NonZeroU32::new);
        _EntryIndex(number.expect("Too many entries in a map"))
    }

    fn place(self) -> usize {
        self.0.get() as usize - 1
    }
}

/// A place of an `_EntryArena`.
enum Place<T> {
    Used(T),
    /// Without entry; it has the next one in the chain of the released places.
    Released(Option<_EntryIndex>),
}

/// The entries of a map or of a set (internal to them), which are linked by their
/// index. The places of the removed ones are used again: the maps are often many
/// and small, or are cleared and filled again. An arena that never had entries has
/// no memory.
///
/// Rust port note: in C++ the entries are linked by their address. `HashMap` makes
/// each one with `new`, and `_LinkedHashTable` in blocks of memory, whose places it
/// uses again as here.
pub struct _EntryArena<T> {
    places: Vec<Place<T>>,
    /// The last released place, in a chain.
    releasedRef: Option<_EntryIndex>,
}

impl<T> _EntryArena<T> {
    pub const fn new() -> _EntryArena<T> {
        _EntryArena {
            places: Vec::new(),
            releasedRef: None,
        }
    }

    /// The index of the entry is the same until it is removed.
    pub fn add(&mut self, entry: T) -> _EntryIndex {
        if let Some(index) = self.releasedRef {
            let place = &mut self.places[index.place()];
            if let Place::Released(next) = place {
                self.releasedRef = *next;
            }
            *place = Place::Used(entry);
            return index;
        }
        let index = _EntryIndex::of(self.places.len());
        self.places.push(Place::Used(entry));
        index
    }

    /// Takes the entry out of the arena.
    pub fn remove(&mut self, index: _EntryIndex) -> T {
        let place = &mut self.places[index.place()];
        match std::mem::replace(place, Place::Released(self.releasedRef)) {
            Place::Used(entry) => {
                self.releasedRef = Some(index);
                entry
            }
            Place::Released(_) => wrongIndex(),
        }
    }

    /// Removes all the entries, and keeps the memory.
    pub fn clear(&mut self) {
        self.places.clear();
        self.releasedRef = None;
    }

    /// The entries of the indices, which are all different, in their order.
    pub fn getAll_mut(&mut self, order: &[_EntryIndex]) -> std::vec::IntoIter<&mut T> {
        let mut entries: Vec<Option<&mut T>> = self
            .places
            .iter_mut()
            .map(|place| match place {
                Place::Used(entry) => Some(entry),
                Place::Released(_) => None,
            })
            .collect();
        let ordered: Vec<&mut T> = order
            .iter()
            .map(|index| entries[index.place()].take().unwrap_or_else(|| wrongIndex()))
            .collect();
        ordered.into_iter()
    }
}

impl<T> Index<_EntryIndex> for _EntryArena<T> {
    type Output = T;

    fn index(&self, index: _EntryIndex) -> &T {
        match &self.places[index.place()] {
            Place::Used(entry) => entry,
            Place::Released(_) => wrongIndex(),
        }
    }
}

impl<T> IndexMut<_EntryIndex> for _EntryArena<T> {
    fn index_mut(&mut self, index: _EntryIndex) -> &mut T {
        match &mut self.places[index.place()] {
            Place::Used(entry) => entry,
            Place::Released(_) => wrongIndex(),
        }
    }
}

/// The links of a map are always to entries that it has.
#[cold]
fn wrongIndex() -> ! {
    panic!("Link to an entry that was removed")
}
