use crate::java::lang::String;
use crate::java::util::ArrayList;

/// Emulation of the annotation `java.lang.SuppressWarnings`: the names of the
/// warnings of the compiler to suppress. It only holds these values.
pub struct SuppressWarnings {
    value: ArrayList<String>,
}

impl SuppressWarnings {
    pub fn new(value: ArrayList<String>) -> SuppressWarnings {
        SuppressWarnings { value }
    }

    pub fn getValue(&self) -> &ArrayList<String> {
        &self.value
    }
}
