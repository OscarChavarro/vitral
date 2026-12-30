use std::borrow::Cow;
use std::fmt;
use std::ops::{Add, AddAssign};

use crate::java::lang::{Comparable, Object};
use crate::java::util::{_CFormatter, _FormatArgument};

/// Emulation of `java.lang.String`.
///
/// As in C++, the text is in UTF-8, `char` is a byte (`u8`), the indices and the
/// length count bytes, and the text ends at the first null character. A part of a
/// text may cut a character of several bytes, so the content is not always
/// valid UTF-8.
///
/// Rust port note: the parameters that are `const String &` or `const char *` in
/// C++ are `impl AsRef<[u8]>`, which takes a `String`, a `&str` or an array of
/// bytes.
#[derive(Clone, Default)]
pub struct String {
    value: Vec<u8>,
}

/// The characters before the first null one.
fn textOf(bytes: &[u8]) -> &[u8] {
    match bytes.iter().position(|&byte| byte == 0) {
        Some(length) => &bytes[..length],
        None => bytes,
    }
}

impl String {
    pub const fn new() -> String {
        String { value: Vec::new() }
    }

    /// The characters, without a null one at the end.
    pub fn c_str(&self) -> &[u8] {
        &self.value
    }

    /// The text of Rust, with a replacement character for each part that is not
    /// UTF-8.
    pub fn _asStr(&self) -> Cow<'_, str> {
        std::string::String::from_utf8_lossy(&self.value)
    }

    pub fn length(&self) -> i32 {
        self.value.len() as i32
    }

    pub fn isEmpty(&self) -> bool {
        self.value.is_empty()
    }

    /// The null character when the index is not in the text.
    pub fn charAt(&self, index: i32) -> u8 {
        if index < 0 || index >= self.length() {
            return b'\0';
        }
        self.value[index as usize]
    }

    pub fn equals(&self, other: impl AsRef<[u8]>) -> bool {
        self.value == textOf(other.as_ref())
    }

    /// As Java `String.hashCode`, over the UTF-16 units of the text (here in
    /// UTF-8; a byte that is not UTF-8 counts as one unit).
    pub fn hashCode(&self) -> i32 {
        let bytes = &self.value;
        let mut hash: u32 = 0;
        let mut i = 0;
        while i < bytes.len() {
            let mut code = u32::from(bytes[i]);
            i += 1;
            let extra = match code {
                0xF0..=0xF7 => 3,
                0xE0..=0xEF => 2,
                0xC0..=0xDF => 1,
                _ => 0,
            };
            let mut count = 0;
            while count < extra && i + count < bytes.len() && (bytes[i + count] & 0xC0) == 0x80 {
                count += 1;
            }
            if extra > 0 && count == extra {
                code &= 0x3F >> extra;
                for _ in 0..extra {
                    code = (code << 6) | (u32::from(bytes[i]) & 0x3F);
                    i += 1;
                }
            }
            if code >= 0x10000 {
                hash = hash.wrapping_mul(31).wrapping_add(0xD800 + ((code - 0x10000) >> 10));
                code = 0xDC00 + ((code - 0x10000) & 0x3FF);
            }
            hash = hash.wrapping_mul(31).wrapping_add(code);
        }
        hash as i32
    }

    pub fn substring(&self, beginIndex: i32) -> String {
        self.substring_int(beginIndex, self.length())
    }

    /// The part from `beginIndex` to `endIndex` (not included) that is in the text.
    pub fn substring_int(&self, beginIndex: i32, endIndex: i32) -> String {
        let begin = beginIndex.max(0);
        let end = endIndex.min(self.length());
        if begin >= self.length() || end <= begin {
            return String::new();
        }
        String {
            value: self.value[begin as usize..end as usize].to_vec(),
        }
    }

    /// The index of the first occurrence of a text or of a character, or -1.
    pub fn indexOf(&self, token: impl _Token) -> i32 {
        self.indexOf_int(token, 0)
    }

    /// As `indexOf`, from the position `fromIndex`.
    pub fn indexOf_int(&self, token: impl _Token, fromIndex: i32) -> i32 {
        let from = fromIndex.max(0);
        if from > self.length() {
            return -1;
        }
        token._withBytes(|bytes| {
            let token = textOf(bytes);
            let source = &self.value[from as usize..];
            if token.is_empty() {
                return from;
            }
            let found = if token.len() == 1 {
                source.iter().position(|&byte| byte == token[0])
            } else {
                source.windows(token.len()).position(|part| part == token)
            };
            found.map_or(-1, |index| from + index as i32)
        })
    }

    pub fn startsWith(&self, prefix: impl AsRef<[u8]>) -> bool {
        self.value.starts_with(textOf(prefix.as_ref()))
    }

    /// True if `prefix` occurs at `offset`.
    pub fn startsWith_int(&self, prefix: impl AsRef<[u8]>, offset: i32) -> bool {
        offset >= 0 && offset <= self.length() && self.value[offset as usize..].starts_with(textOf(prefix.as_ref()))
    }

    /// The index of the last occurrence of a text or of a character, or -1. It is
    /// the length for an empty text.
    pub fn lastIndexOf(&self, token: impl _Token) -> i32 {
        self.lastIndexOf_int(token, self.length())
    }

    /// The last occurrence that starts at `fromIndex` or before (-1 when
    /// `fromIndex` is negative).
    pub fn lastIndexOf_int(&self, token: impl _Token, fromIndex: i32) -> i32 {
        token._withBytes(|bytes| {
            let token = textOf(bytes);
            let from = fromIndex.min(self.length() - token.len() as i32);
            for i in (0..=from).rev() {
                if self.value[i as usize..].starts_with(token) {
                    return i;
                }
            }
            -1
        })
    }

    /// As Java `String.compareTo`: lexicographic order of the bytes.
    pub fn compareTo(&self, other: impl AsRef<[u8]>) -> i32 {
        let otherText = textOf(other.as_ref());
        for (&a, &b) in self.value.iter().zip(otherText) {
            if a != b {
                return i32::from(a) - i32::from(b);
            }
        }
        self.length() - otherText.len() as i32
    }

    pub fn contains(&self, text: impl AsRef<[u8]>) -> bool {
        self.indexOf(text.as_ref()) >= 0
    }

    pub fn endsWith(&self, suffix: impl AsRef<[u8]>) -> bool {
        self.value.ends_with(textOf(suffix.as_ref()))
    }

    /// Emulation of `String.replace(CharSequence, CharSequence)`: replaces every
    /// occurrence of the target, from the start to the end.
    pub fn replace(&self, target: impl AsRef<[u8]>, replacement: impl AsRef<[u8]>) -> String {
        let target = textOf(target.as_ref());
        let replacement = textOf(replacement.as_ref());
        if target.is_empty() {
            return self.clone();
        }
        let mut value = Vec::with_capacity(self.value.len());
        let mut start = 0;
        loop {
            let found = self.indexOf_int(target, start);
            if found < 0 {
                break;
            }
            value.extend_from_slice(&self.value[start as usize..found as usize]);
            value.extend_from_slice(replacement);
            start = found + target.len() as i32;
        }
        value.extend_from_slice(&self.value[start as usize..]);
        String { value }
    }

    /// ASCII only, as the texts of the port are.
    pub fn toUpperCase(&self) -> String {
        String {
            value: self.value.to_ascii_uppercase(),
        }
    }

    /// ASCII only, as the texts of the port are.
    pub fn toLowerCase(&self) -> String {
        String {
            value: self.value.to_ascii_lowercase(),
        }
    }

    pub fn equalsIgnoreCase(&self, other: impl AsRef<[u8]>) -> bool {
        self.value.eq_ignore_ascii_case(textOf(other.as_ref()))
    }

    /// The text without leading and trailing characters up to the space (as Java
    /// `trim`).
    pub fn trim(&self) -> String {
        let begin = self.value.iter().position(|&byte| byte > b' ');
        let end = self.value.iter().rposition(|&byte| byte > b' ');
        match (begin, end) {
            (Some(begin), Some(end)) => String {
                value: self.value[begin..=end].to_vec(),
            },
            _ => String::new(),
        }
    }

    pub fn concat(&self, other: impl AsRef<[u8]>) -> String {
        let mut result = self.clone();
        result.value.extend_from_slice(textOf(other.as_ref()));
        result
    }

    /// The text of a number: the integers in decimal and the others as `%g` of
    /// `printf`. `Double::toString` gives the text of Java.
    pub fn valueOf(value: impl _FormatArgument) -> String {
        String::from(value._toText())
    }

    /// Emulation of `String.format`, with the conversions of C `printf`:
    /// `String::format("%d %5.2f %s", &[&count, &size, &name])`.
    pub fn format(format: impl AsRef<[u8]>, arguments: &[&dyn _FormatArgument]) -> String {
        _CFormatter::toString(format, arguments)
    }
}

impl From<&str> for String {
    fn from(text: &str) -> String {
        String::from(text.as_bytes())
    }
}

impl From<&[u8]> for String {
    fn from(text: &[u8]) -> String {
        String {
            value: textOf(text).to_vec(),
        }
    }
}

impl From<Vec<u8>> for String {
    fn from(mut text: Vec<u8>) -> String {
        text.truncate(textOf(&text).len());
        String { value: text }
    }
}

impl From<std::string::String> for String {
    fn from(text: std::string::String) -> String {
        String::from(text.into_bytes())
    }
}

impl From<&String> for String {
    fn from(text: &String) -> String {
        text.clone()
    }
}

impl AsRef<[u8]> for String {
    fn as_ref(&self) -> &[u8] {
        &self.value
    }
}

impl Object for String {
    fn equals(&self, other: &Self) -> bool {
        self.value == other.value
    }

    fn hashCode(&self) -> i32 {
        String::hashCode(self)
    }

    fn _compareKeys(&self, other: &Self) -> Option<i32> {
        Some(String::compareTo(self, other))
    }
}

impl Comparable for String {
    fn compareTo(&self, other: &Self) -> i32 {
        String::compareTo(self, other)
    }
}

impl PartialEq for String {
    fn eq(&self, other: &Self) -> bool {
        self.value == other.value
    }
}

impl Eq for String {}

impl PartialEq<str> for String {
    fn eq(&self, other: &str) -> bool {
        self.equals(other)
    }
}

impl PartialEq<&str> for String {
    fn eq(&self, other: &&str) -> bool {
        self.equals(other)
    }
}

impl PartialEq<String> for &str {
    fn eq(&self, other: &String) -> bool {
        other.equals(self)
    }
}

impl fmt::Display for String {
    fn fmt(&self, formatter: &mut fmt::Formatter<'_>) -> fmt::Result {
        fmt::Display::fmt(&self._asStr(), formatter)
    }
}

impl fmt::Debug for String {
    fn fmt(&self, formatter: &mut fmt::Formatter<'_>) -> fmt::Result {
        fmt::Debug::fmt(&self._asStr(), formatter)
    }
}

macro_rules! concatenation {
    ($($type:ty),*) => {
        $(
            impl Add<$type> for &String {
                type Output = String;

                fn add(self, other: $type) -> String {
                    self.concat(other)
                }
            }

            impl Add<$type> for String {
                type Output = String;

                fn add(mut self, other: $type) -> String {
                    self += other;
                    self
                }
            }

            impl AddAssign<$type> for String {
                fn add_assign(&mut self, other: $type) {
                    let bytes: &[u8] = other.as_ref();
                    self.value.extend_from_slice(textOf(bytes));
                }
            }
        )*
    };
}

concatenation!(&str, &String, String);

impl Add<u8> for String {
    type Output = String;

    fn add(mut self, other: u8) -> String {
        self += other;
        self
    }
}

impl AddAssign<u8> for String {
    fn add_assign(&mut self, other: u8) {
        if other != 0 {
            self.value.push(other);
        }
    }
}

/// What `String::indexOf` looks for: a text or a character, which are overloads in
/// Java and C++.
pub trait _Token {
    fn _withBytes<R>(&self, action: impl FnOnce(&[u8]) -> R) -> R;
}

macro_rules! textToken {
    ($($type:ty),*) => {
        $(
            impl _Token for $type {
                fn _withBytes<R>(&self, action: impl FnOnce(&[u8]) -> R) -> R {
                    action(self.as_ref())
                }
            }
        )*
    };
}

textToken!(&str, &String, String, &[u8]);

impl _Token for u8 {
    fn _withBytes<R>(&self, action: impl FnOnce(&[u8]) -> R) -> R {
        action(&[*self])
    }
}

impl _Token for char {
    fn _withBytes<R>(&self, action: impl FnOnce(&[u8]) -> R) -> R {
        action(self.encode_utf8(&mut [0; 4]).as_bytes())
    }
}
