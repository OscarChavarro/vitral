/// Emulation of `java.lang.Void`: it has no instances, so an `Option<Void>` is always
/// `None`, as the `Void` results of Java.
#[derive(Clone, Copy)]
pub enum Void {}
