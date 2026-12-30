use std::ops::{Deref, DerefMut};

use crate::java::lang::{IndexOutOfBoundsException, RuntimeException};
use crate::java::nio::{Buffer, BufferUnderflowException};

/// Emulation of `java.nio.ByteBuffer`, the part that a channel needs: a buffer over an
/// array of bytes of the caller, which is not copied nor owned.
///
/// Rust port note: the methods of its superclass `Buffer` are reached with `Deref`.
pub struct ByteBuffer<'a> {
    buffer: Buffer,
    bytes: &'a mut [u8],
}

impl<'a> ByteBuffer<'a> {
    /// A buffer over the first `length` bytes of an array. Gives an exception when they
    /// are not in it.
    pub fn wrap(array: &'a mut [u8], length: i32) -> Result<ByteBuffer<'a>, IndexOutOfBoundsException> {
        if length < 0 || length as usize > array.len() {
            return Err(IndexOutOfBoundsException::default());
        }
        Ok(ByteBuffer {
            buffer: Buffer::_new(length),
            bytes: array,
        })
    }

    /// The array of the buffer.
    pub fn array(&self) -> &[u8] {
        self.bytes
    }

    pub fn array_mut(&mut self) -> &mut [u8] {
        self.bytes
    }

    /// Copies the next `length` bytes to `destination`, from its index `offset`. Gives
    /// `IndexOutOfBoundsException` when the bytes are not in `destination`, and
    /// `BufferUnderflowException` when fewer bytes remain.
    pub fn get(
        &mut self,
        destination: &mut [u8],
        offset: i32,
        length: i32,
    ) -> Result<&mut ByteBuffer<'a>, RuntimeException> {
        if offset < 0 || length < 0 || offset as usize + length as usize > destination.len() {
            return Err(IndexOutOfBoundsException::default().into());
        }
        if length > self.remaining() {
            return Err(BufferUnderflowException::default().into());
        }
        let start = self.position();
        destination[offset as usize..][..length as usize]
            .copy_from_slice(&self.bytes[start as usize..][..length as usize]);
        self.position_int(start + length)?;
        Ok(self)
    }
}

impl Deref for ByteBuffer<'_> {
    type Target = Buffer;

    fn deref(&self) -> &Buffer {
        &self.buffer
    }
}

impl DerefMut for ByteBuffer<'_> {
    fn deref_mut(&mut self) -> &mut Buffer {
        &mut self.buffer
    }
}
