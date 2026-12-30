use std::fs::File;
use std::io::Read;

use crate::java::lang::IllegalStateException;

/// Emulation of `java.security.SecureRandom`: random bytes that can not be guessed,
/// from the generator of the operating system.
#[derive(Default)]
pub struct SecureRandom;

impl SecureRandom {
    pub fn new() -> SecureRandom {
        SecureRandom
    }

    /// Fills an array with random bytes. An error if the system has no generator.
    pub fn nextBytes(&mut self, bytes: &mut [u8]) -> Result<(), IllegalStateException> {
        File::open("/dev/urandom")
            .and_then(|mut source| source.read_exact(bytes))
            .map_err(|_| IllegalStateException::new("There is no source of random bytes"))
    }
}
