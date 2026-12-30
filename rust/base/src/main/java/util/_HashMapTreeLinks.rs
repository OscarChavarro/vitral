use crate::java::util::_EntryIndex;

/// Place of an entry of a `HashMap` in the red-black tree of its bucket
/// (internal to `HashMap`). It is apart from the entry, as most of the buckets
/// are plain lists.
#[derive(Default)]
pub struct _HashMapTreeLinks {
    parentRef: Option<_EntryIndex>,
    leftRef: Option<_EntryIndex>,
    rightRef: Option<_EntryIndex>,
    /// The entry whose next one is this entry.
    previousRef: Option<_EntryIndex>,
    red: bool,
}

impl _HashMapTreeLinks {
    pub fn new() -> _HashMapTreeLinks {
        _HashMapTreeLinks::default()
    }

    pub fn getParent(&self) -> Option<_EntryIndex> {
        self.parentRef
    }

    pub fn setParent(&mut self, valueRef: Option<_EntryIndex>) {
        self.parentRef = valueRef;
    }

    pub fn getChild(&self, isLeft: bool) -> Option<_EntryIndex> {
        if isLeft { self.leftRef } else { self.rightRef }
    }

    pub fn setChild(&mut self, isLeft: bool, valueRef: Option<_EntryIndex>) {
        if isLeft {
            self.leftRef = valueRef;
        } else {
            self.rightRef = valueRef;
        }
    }

    pub fn getPrevious(&self) -> Option<_EntryIndex> {
        self.previousRef
    }

    pub fn setPrevious(&mut self, valueRef: Option<_EntryIndex>) {
        self.previousRef = valueRef;
    }

    pub fn isRed(&self) -> bool {
        self.red
    }

    pub fn setRed(&mut self, value: bool) {
        self.red = value;
    }
}
