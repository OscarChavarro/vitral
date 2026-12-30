use crate::java::util::_EntryIndex;

/// The place of an entry in the tree of its `TreeMap` (internal to `TreeMap`).
#[derive(Default)]
pub struct _TreeMapNode {
    parentRef: Option<_EntryIndex>,
    leftRef: Option<_EntryIndex>,
    rightRef: Option<_EntryIndex>,
    red: bool,
}

impl _TreeMapNode {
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

    pub fn isRed(&self) -> bool {
        self.red
    }

    pub fn setRed(&mut self, value: bool) {
        self.red = value;
    }
}
