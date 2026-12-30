use crate::java::security::{_MessageDigestSpi, DigestException};

const INITIAL_STATE: [u32; 5] = [0x67452301, 0xEFCDAB89, 0x98BADCFE, 0x10325476, 0xC3D2E1F0];
const BLOCK_LENGTH: usize = 64;

/// The SHA-1 of FIPS 180-4, a hash of 160 bits (internal to `MessageDigest`, as
/// `sun.security.provider.SHA` of the JDK): the message, padded to a whole number of
/// blocks of 64 bytes, changes the five words of the hash one block at a time.
pub struct _Sha1MessageDigest {
    /// The five words of the hash of the blocks processed
    state: [u32; 5],
    /// The bytes of the block that is not complete yet
    block: [u8; BLOCK_LENGTH],
    blockLength: usize,
    /// The number of bytes given since the last reset
    byteCount: u64,
}

impl _Sha1MessageDigest {
    pub const DIGEST_LENGTH: usize = 20;

    pub fn new() -> _Sha1MessageDigest {
        _Sha1MessageDigest {
            state: INITIAL_STATE,
            block: [0; BLOCK_LENGTH],
            blockLength: 0,
            byteCount: 0,
        }
    }

    fn appendToBlock(&mut self, value: u8) {
        self.block[self.blockLength] = value;
        self.blockLength += 1;
        if self.blockLength == BLOCK_LENGTH {
            processBlock(&mut self.state, &self.block);
            self.blockLength = 0;
        }
    }
}

fn processBlock(state: &mut [u32; 5], bytes: &[u8]) {
    // The message schedule of the block
    let mut schedule = [0u32; 80];
    for (word, part) in schedule.iter_mut().zip(bytes.as_chunks::<4>().0) {
        *word = u32::from_be_bytes(*part);
    }
    for t in 16..80 {
        schedule[t] = (schedule[t - 3] ^ schedule[t - 8] ^ schedule[t - 14] ^ schedule[t - 16]).rotate_left(1);
    }

    let [mut a, mut b, mut c, mut d, mut e] = *state;
    for (t, word) in schedule.into_iter().enumerate() {
        let (f, k) = match t {
            0..20 => ((b & c) | (!b & d), 0x5A827999),
            20..40 => (b ^ c ^ d, 0x6ED9EBA1),
            40..60 => ((b & c) | (b & d) | (c & d), 0x8F1BBCDC),
            _ => (b ^ c ^ d, 0xCA62C1D6),
        };
        let temporary = a
            .rotate_left(5)
            .wrapping_add(f)
            .wrapping_add(e)
            .wrapping_add(k)
            .wrapping_add(word);
        e = d;
        d = c;
        c = b.rotate_left(30);
        b = a;
        a = temporary;
    }
    for (word, change) in state.iter_mut().zip([a, b, c, d, e]) {
        *word = word.wrapping_add(change);
    }
}

impl _MessageDigestSpi for _Sha1MessageDigest {
    fn engineGetDigestLength(&self) -> i32 {
        _Sha1MessageDigest::DIGEST_LENGTH as i32
    }

    fn engineUpdate(&mut self, input: u8) {
        self.engineUpdate_bytes(&[input]);
    }

    fn engineUpdate_bytes(&mut self, input: &[u8]) {
        self.byteCount = self.byteCount.wrapping_add(input.len() as u64);
        let mut rest = input;
        while !rest.is_empty() {
            if self.blockLength == 0 && rest.len() >= BLOCK_LENGTH {
                processBlock(&mut self.state, &rest[..BLOCK_LENGTH]);
                rest = &rest[BLOCK_LENGTH..];
            } else {
                self.appendToBlock(rest[0]);
                rest = &rest[1..];
            }
        }
    }

    fn engineDigest(&mut self, output: &mut [u8]) -> Result<i32, DigestException> {
        if output.len() < _Sha1MessageDigest::DIGEST_LENGTH {
            return Err(DigestException::new("Length must be at least 20 for SHA-1 digests"));
        }

        let bitCount = self.byteCount << 3;
        self.appendToBlock(0x80);
        while self.blockLength != BLOCK_LENGTH - 8 {
            self.appendToBlock(0);
        }
        for byte in bitCount.to_be_bytes() {
            self.appendToBlock(byte);
        }

        for (part, word) in output.as_chunks_mut::<4>().0.iter_mut().zip(self.state) {
            *part = word.to_be_bytes();
        }
        self.engineReset();
        Ok(_Sha1MessageDigest::DIGEST_LENGTH as i32)
    }

    fn engineReset(&mut self) {
        self.state = INITIAL_STATE;
        self.blockLength = 0;
        self.byteCount = 0;
    }
}
