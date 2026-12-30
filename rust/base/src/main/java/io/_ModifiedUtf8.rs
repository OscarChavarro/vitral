use crate::java::io::{
    ByteArrayOutputStream, EOFException, IOException, InputStream, OutputStream, UTFDataFormatException,
};
use crate::java::lang::{String, StringBuilder};

/// The modified UTF-8 of `java.io.DataInput`: each UTF-16 unit is encoded alone, so a
/// character above U+FFFF takes six bytes, and the character 0 takes two.
///
/// As in `String::hashCode`, a byte of a `String` that is not UTF-8 counts as one unit.
/// The character 0, that a `String` can not have, is kept in it as the bytes C0 80.
pub struct _ModifiedUtf8;

fn unitLength(unit: u32) -> i64 {
    match unit {
        0x01..=0x7F => 1,
        0..=0x7FF => 2,
        _ => 3,
    }
}

fn writeUnit(unit: u32, output: &mut (impl OutputStream + ?Sized)) -> Result<(), IOException> {
    match unitLength(unit) {
        1 => output.write(unit as i32),
        2 => {
            output.write((0xC0 | (unit >> 6)) as i32)?;
            output.write((0x80 | (unit & 0x3F)) as i32)
        }
        _ => {
            output.write((0xE0 | (unit >> 12)) as i32)?;
            output.write((0x80 | ((unit >> 6) & 0x3F)) as i32)?;
            output.write((0x80 | (unit & 0x3F)) as i32)
        }
    }
}

fn malformed(position: usize) -> UTFDataFormatException {
    UTFDataFormatException::new(format!("malformed input around byte {position}"))
}

/// Appends a unit as three bytes.
fn appendLongUnit(text: &mut StringBuilder, unit: u32) {
    text.append((0xE0 | (unit >> 12)) as u8);
    text.append((0x80 | ((unit >> 6) & 0x3F)) as u8);
    text.append((0x80 | (unit & 0x3F)) as u8);
}

/// The bytes before the character that the end of the stream cut, if any.
fn wholePart(bytes: &[u8]) -> &[u8] {
    match bytes {
        [whole @ .., first, _] if first & 0xF0 == 0xE0 => whole,
        [whole @ .., last] if last & 0xF0 == 0xE0 || last & 0xE0 == 0xC0 => whole,
        _ => bytes,
    }
}

impl _ModifiedUtf8 {
    /// Takes the next character of a text in UTF-8, which advances. Gives its code, or
    /// `None` at the end of the text (its end or its first null character).
    pub fn nextCode(bytes: &mut &[u8]) -> Option<u32> {
        let (&first, mut next) = bytes.split_first().filter(|(first, _)| **first != 0)?;
        let mut code = u32::from(first);
        let extra = match first {
            0xF0..=0xF7 => 3,
            0xE0..=0xEF => 2,
            0xC0..=0xDF => 1,
            _ => 0,
        };
        let count = next.iter().take(extra).take_while(|byte| **byte & 0xC0 == 0x80).count();
        if extra > 0 && count == extra {
            code &= 0x3F >> extra;
            for &byte in &next[..extra] {
                code = (code << 6) | u32::from(byte & 0x3F);
            }
            next = &next[extra..];
        }
        *bytes = next;
        Some(code)
    }

    pub fn encodedLength(text: impl AsRef<[u8]>) -> i64 {
        let mut next = text.as_ref();
        let mut length = 0;
        while let Some(code) = _ModifiedUtf8::nextCode(&mut next) {
            length += if code >= 0x10000 { 6 } else { unitLength(code) };
        }
        length
    }

    pub fn encode(text: impl AsRef<[u8]>, output: &mut (impl OutputStream + ?Sized)) -> Result<(), IOException> {
        let mut next = text.as_ref();
        while let Some(code) = _ModifiedUtf8::nextCode(&mut next) {
            if code >= 0x10000 {
                writeUnit(0xD800 + ((code - 0x10000) >> 10), output)?;
                writeUnit(0xDC00 + ((code - 0x10000) & 0x3FF), output)?;
            } else {
                writeUnit(code, output)?;
            }
        }
        Ok(())
    }

    /// Gives the `UTFDataFormatException` of `java.io.DataInputStream.readUTF` when
    /// the bytes are not modified UTF-8.
    pub fn decode(bytes: &[u8]) -> Result<String, UTFDataFormatException> {
        let mut text = StringBuilder::new();
        // First half of a surrogate pair, or 0
        let mut high = 0;
        let mut i = 0;
        while i < bytes.len() {
            let first = u32::from(bytes[i]);
            let size = match first {
                0..=0x7F => 1,
                0xC0..=0xDF => 2,
                0xE0..=0xEF => 3,
                _ => return Err(malformed(i)),
            };
            if size > bytes.len() - i {
                return Err(UTFDataFormatException::new("malformed input: partial character at end"));
            }
            let mut unit = match size {
                1 => first,
                2 => first & 0x1F,
                _ => first & 0x0F,
            };
            for &byte in &bytes[i + 1..i + size] {
                if byte & 0xC0 != 0x80 {
                    return Err(malformed(i + 2));
                }
                unit = (unit << 6) | u32::from(byte & 0x3F);
            }
            i += size;
            if high != 0 && (0xDC00..0xE000).contains(&unit) {
                let code = 0x10000 + ((high - 0xD800) << 10) + (unit - 0xDC00);
                text.append((0xF0 | (code >> 18)) as u8);
                text.append((0x80 | ((code >> 12) & 0x3F)) as u8);
                text.append((0x80 | ((code >> 6) & 0x3F)) as u8);
                text.append((0x80 | (code & 0x3F)) as u8);
                high = 0;
                continue;
            }
            if high != 0 {
                // The half that had no pair
                appendLongUnit(&mut text, high);
                high = 0;
            }
            match unit {
                0xD800..=0xDBFF => high = unit,
                0x01..=0x7F => {
                    text.append(unit as u8);
                }
                0..=0x7FF => {
                    text.append((0xC0 | (unit >> 6)) as u8);
                    text.append((0x80 | (unit & 0x3F)) as u8);
                }
                _ => appendLongUnit(&mut text, unit),
            }
        }
        if high != 0 {
            appendLongUnit(&mut text, high);
        }
        Ok(text.toString())
    }

    /// Reads a text of `length` bytes from the stream and decodes it. Gives
    /// `EOFException` when the stream ends before, and `UTFDataFormatException` when what
    /// could be read is wrong, also if the stream ends before.
    pub fn read(input: &mut (impl InputStream + ?Sized), length: i64) -> Result<String, IOException> {
        // In parts, so that a wrong length ends the stream before taking its memory
        let mut bytes = ByteArrayOutputStream::new();
        let mut part = [0; 1024];
        while i64::from(bytes.size()) < length {
            let size = (length - i64::from(bytes.size())).min(part.len() as i64) as i32;
            let count = match input.read_bytes(&mut part, 0, size) {
                Ok(count) if count >= 0 => count,
                failure => {
                    // A wrong character found before is the first problem
                    _ModifiedUtf8::decode(wholePart(bytes.toByteArray()))?;
                    return Err(failure.err().unwrap_or_else(|| EOFException::default().into()));
                }
            };
            bytes.write_bytes(&part, 0, count);
        }
        Ok(_ModifiedUtf8::decode(bytes.toByteArray())?)
    }
}
