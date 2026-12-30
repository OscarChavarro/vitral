/// Emulation of the constants of `java.lang.Byte`, as the `char` of C++.
pub struct Byte;

impl Byte {
    pub const MIN_VALUE: i8 = i8::MIN;
    pub const MAX_VALUE: i8 = i8::MAX;
}
