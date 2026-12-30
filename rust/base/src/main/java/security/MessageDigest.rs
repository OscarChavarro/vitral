use crate::java::lang::{Exception, IllegalArgumentException, IndexOutOfBoundsException, String};
use crate::java::security::{_Sha1MessageDigest, DigestException, NoSuchAlgorithmException};

/// The methods that each algorithm of `MessageDigest` implements: the ones of
/// `java.security.MessageDigestSpi`.
pub trait _MessageDigestSpi: Send {
    fn engineGetDigestLength(&self) -> i32;

    fn engineUpdate(&mut self, input: u8);

    fn engineUpdate_bytes(&mut self, input: &[u8]);

    /// Writes the hash at the start of `output` and resets the digest. Gives the
    /// number of bytes written; an error if `output` is shorter than the hash.
    fn engineDigest(&mut self, output: &mut [u8]) -> Result<i32, DigestException>;

    fn engineReset(&mut self);
}

/// Emulation of `java.security.MessageDigest`: the hash of the bytes given to
/// `update`, made by the algorithm that `getInstance` names. As in Java, `digest`
/// gives the hash and resets the digest, so that it can be used again.
///
/// Deviations from Java: the only algorithm is SHA-1 (named `SHA-1`, `SHA1` or
/// `SHA`, in any case, as in the JDK), without providers or `clone`; and the hash is
/// written in an array of the caller by `digest(output, offset, length)` (there is no
/// `digest()` that gives a new array).
///
/// Rust port note: each algorithm is not a subclass, but the attribute `engine`.
pub struct MessageDigest {
    algorithm: String,
    engine: Box<dyn _MessageDigestSpi>,
}

impl MessageDigest {
    /// A new digest of the algorithm with a name. An error if no algorithm has it.
    pub fn getInstance(algorithm: impl AsRef<[u8]>) -> Result<MessageDigest, NoSuchAlgorithmException> {
        let algorithm = String::from(algorithm.as_ref());
        if ["SHA-1", "SHA1", "SHA"]
            .iter()
            .any(|name| algorithm.equalsIgnoreCase(name))
        {
            return Ok(MessageDigest {
                algorithm,
                engine: Box::new(_Sha1MessageDigest::new()),
            });
        }
        Err(NoSuchAlgorithmException::new(
            algorithm + " MessageDigest not available",
        ))
    }

    /// The name given to `getInstance`.
    pub fn getAlgorithm(&self) -> &String {
        &self.algorithm
    }

    /// The length of the hash, in bytes.
    pub fn getDigestLength(&self) -> i32 {
        self.engine.engineGetDigestLength()
    }

    pub fn update(&mut self, input: u8) {
        self.engine.engineUpdate(input);
    }

    /// Adds the `length` bytes of `input` from `offset`. An error if they are not in
    /// it.
    pub fn update_bytes(&mut self, input: &[u8], offset: i32, length: i32) -> Result<(), IndexOutOfBoundsException> {
        if offset < 0 || length < 0 {
            return Err(IndexOutOfBoundsException::new("offset or length is negative"));
        }
        let part = input
            .get(offset as usize..)
            .and_then(|rest| rest.get(..length as usize))
            .ok_or_else(|| IndexOutOfBoundsException::new("the range is not in the input"))?;
        self.engine.engineUpdate_bytes(part);
        Ok(())
    }

    /// Writes the hash of the bytes given since the last reset in `output`, from
    /// `offset`, and resets the digest. Gives the length of the hash. `length` is the
    /// space for the hash in `output`. The error is `IllegalArgumentException` if
    /// the space is not in `output`, and `DigestException` if it is shorter than the
    /// hash.
    pub fn digest(&mut self, output: &mut [u8], offset: i32, length: i32) -> Result<i32, Exception> {
        if offset < 0 || length < 0 {
            return Err(IllegalArgumentException::new("offset or len is less than 0").into());
        }
        let space = output
            .get_mut(offset as usize..)
            .and_then(|rest| rest.get_mut(..length as usize))
            .ok_or_else(|| IllegalArgumentException::new("Output buffer too small for specified offset and length"))?;
        Ok(self.engine.engineDigest(space)?)
    }

    /// Discards the bytes given since the last reset.
    pub fn reset(&mut self) {
        self.engine.engineReset();
    }
}
