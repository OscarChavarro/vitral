use crate::java::lang::ArrayIndexOutOfBoundsException;
use crate::java::util::zip::{_rangeOf, Checksum};

/// The effect of each value of 4 bits, for the polynomial 0xEDB88320
const CRC_OF_NIBBLE: [u32; 16] = [
    0x00000000, 0x1DB71064, 0x3B6E20C8, 0x26D930AC, 0x76DC4190, 0x6B6B51F4, 0x4DB26158, 0x5005713C, 0xEDB88320,
    0xF00F9344, 0xD6D6A3E8, 0xCB61B38C, 0x9B64C2B0, 0x86D3D2D4, 0xA00AE278, 0xBDBDF21C,
];

/// Emulation of `java.util.zip.CRC32`, the checksum of the GZIP and ZIP formats.
#[derive(Clone, Default)]
pub struct CRC32 {
    crc: u32,
}

impl CRC32 {
    pub fn new() -> CRC32 {
        CRC32::default()
    }

    /// `value`: a byte; only its lowest 8 bits are used.
    pub fn update(&mut self, value: i32) {
        let mut next = self.crc ^ 0xFFFFFFFF;
        next ^= (value & 0xFF) as u32;
        next = CRC_OF_NIBBLE[(next & 15) as usize] ^ (next >> 4);
        next = CRC_OF_NIBBLE[(next & 15) as usize] ^ (next >> 4);
        self.crc = next ^ 0xFFFFFFFF;
    }

    /// The `length` bytes of `bytes` from `offset`; an error when they are not in
    /// it.
    pub fn update_bytes(
        &mut self,
        bytes: &[u8],
        offset: i32,
        length: i32,
    ) -> Result<(), ArrayIndexOutOfBoundsException> {
        self.update_array(&bytes[_rangeOf(bytes.len(), offset, length)?]);
        Ok(())
    }

    /// The whole array.
    pub fn update_array(&mut self, bytes: &[u8]) {
        for &byte in bytes {
            self.update(i32::from(byte));
        }
    }

    /// From 0 to 0xFFFFFFFF.
    pub fn getValue(&self) -> i64 {
        i64::from(self.crc)
    }

    pub fn reset(&mut self) {
        self.crc = 0;
    }
}

impl Checksum for CRC32 {
    fn update(&mut self, value: i32) {
        CRC32::update(self, value);
    }

    fn update_bytes(&mut self, bytes: &[u8], offset: i32, length: i32) -> Result<(), ArrayIndexOutOfBoundsException> {
        CRC32::update_bytes(self, bytes, offset, length)
    }

    fn getValue(&self) -> i64 {
        CRC32::getValue(self)
    }

    fn reset(&mut self) {
        CRC32::reset(self);
    }
}
