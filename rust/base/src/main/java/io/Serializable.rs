/// Emulation of the marker interface `java.io.Serializable`. `ObjectOutputStream` only
/// writes texts and nulls, and does not look for it.
pub trait Serializable {}
