use crate::java::lang::ArrayIndexOutOfBoundsException;

/// Emulation of `java.util.zip.Checksum`: a number that is computed from bytes,
/// to find out whether they were damaged.
pub trait Checksum {
    /// `value`: a byte; only its lowest 8 bits are used.
    fn update(&mut self, value: i32);

    /// The `length` bytes of `bytes` from `offset`; an error when they are not in
    /// it.
    fn update_bytes(&mut self, bytes: &[u8], offset: i32, length: i32) -> Result<(), ArrayIndexOutOfBoundsException>;

    fn getValue(&self) -> i64;

    fn reset(&mut self);
}
