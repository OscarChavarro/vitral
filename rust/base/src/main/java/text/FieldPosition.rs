/// Emulation of `java.text.FieldPosition`: asks a format for the place of one of its
/// fields in the text that it writes.
pub struct FieldPosition {
    field: i32,
    beginIndex: i32,
    endIndex: i32,
}

impl FieldPosition {
    /// `field`: number of the field, i.e. `DecimalFormat::INTEGER_FIELD`.
    pub fn new(field: i32) -> FieldPosition {
        FieldPosition {
            field,
            beginIndex: 0,
            endIndex: 0,
        }
    }

    pub fn getField(&self) -> i32 {
        self.field
    }

    pub fn getBeginIndex(&self) -> i32 {
        self.beginIndex
    }

    pub fn getEndIndex(&self) -> i32 {
        self.endIndex
    }

    pub fn setBeginIndex(&mut self, index: i32) {
        self.beginIndex = index;
    }

    pub fn setEndIndex(&mut self, index: i32) {
        self.endIndex = index;
    }
}
