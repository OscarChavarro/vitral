use crate::java::lang::{IllegalArgumentException, String, StringBuilder};
use crate::java::util::ArrayList;

const ALPHABET: &[u8; 64] = b"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

/// Emulation of `java.util.Base64`, with the basic alphabet of RFC 4648 and
/// padding.
pub struct Base64;

impl Base64 {
    pub fn getEncoder() -> Base64_Encoder {
        Base64_Encoder
    }

    pub fn getDecoder() -> Base64_Decoder {
        Base64_Decoder
    }
}

/// Emulation of `java.util.Base64.Encoder`.
pub struct Base64_Encoder;

impl Base64_Encoder {
    pub fn encodeToString(&self, bytes: &[u8]) -> String {
        let mut text = StringBuilder::new();
        for group in bytes.chunks(3) {
            let mut bits: u32 = 0;
            for j in 0..3 {
                bits = (bits << 8) | u32::from(*group.get(j).unwrap_or(&0));
            }
            let character = |shift: u32| ALPHABET[((bits >> shift) & 63) as usize];
            text.append(character(18));
            text.append(character(12));
            text.append(if group.len() > 1 { character(6) } else { b'=' });
            text.append(if group.len() > 2 { character(0) } else { b'=' });
        }
        text.toString()
    }
}

/// Emulation of `java.util.Base64.Decoder`.
pub struct Base64_Decoder;

/// The 6 bits of a character.
fn bitsOf(c: u8) -> Result<u32, IllegalArgumentException> {
    ALPHABET
        .iter()
        .position(|&character| character == c)
        .map(|place| place as u32)
        .ok_or_else(|| IllegalArgumentException::new("Illegal base64 character"))
}

impl Base64_Decoder {
    /// As in Java, the padding may be absent, but not incomplete. An error if the text
    /// is not in Base64.
    pub fn decode(&self, text: impl AsRef<[u8]>) -> Result<ArrayList<u8>, IllegalArgumentException> {
        let text = String::from(text.as_ref());
        let mut bytes = ArrayList::new();
        let mut length = text.length();
        while length > 0 && text.length() - length < 2 && text.charAt(length - 1) == b'=' {
            length -= 1;
        }
        // As Java, the padding may be absent, but not incomplete
        if length % 4 == 1 || (length < text.length() && text.length() % 4 != 0) {
            return Err(IllegalArgumentException::new("Wrong length of a base64 text"));
        }
        let mut bits: u32 = 0;
        let mut bitCount = 0;
        for i in 0..length {
            bits = (bits << 6) | bitsOf(text.charAt(i))?;
            bitCount += 6;
            if bitCount >= 8 {
                bitCount -= 8;
                bytes.add((bits >> bitCount) as u8);
            }
        }
        Ok(bytes)
    }
}
