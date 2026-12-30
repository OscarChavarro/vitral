use crate::java::lang::String;

/// Emulation of the annotation `java.lang.Deprecated`: the version that deprecated
/// an element (an empty text by default, as in Java) and if it will be removed. It
/// only holds these values.
#[derive(Default)]
pub struct Deprecated {
    since: String,
    forRemoval: bool,
}

impl Deprecated {
    pub fn new(since: impl AsRef<[u8]>, forRemoval: bool) -> Deprecated {
        Deprecated {
            since: String::from(since.as_ref()),
            forRemoval,
        }
    }

    pub fn getSince(&self) -> &String {
        &self.since
    }

    pub fn isForRemoval(&self) -> bool {
        self.forRemoval
    }
}
