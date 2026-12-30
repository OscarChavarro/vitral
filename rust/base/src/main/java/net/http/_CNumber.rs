use crate::java::lang::String;

/// The functions of the C library that read the integers of the protocols (internal to
/// this package). They ignore the blanks before the number and what comes after it.
pub struct _CNumber;

impl _CNumber {
    /// As `strtol`: the number at the start of the text, that is the nearest `long` when it
    /// is out of range, and the index of its end, or 0 when there is none.
    ///
    /// `base`: 10, or 16, where the number may start with "0x".
    pub fn strtol(text: &String, base: u32) -> (i64, usize) {
        let bytes = text.c_str();
        let digitAt = |i: usize| bytes.get(i).and_then(|&c| char::from(c).to_digit(base));
        let mut i = 0;
        while bytes.get(i).is_some_and(|c| matches!(c, b' ' | b'\t'..=b'\r')) {
            i += 1;
        }
        let isNegative = bytes.get(i) == Some(&b'-');
        if isNegative || bytes.get(i) == Some(&b'+') {
            i += 1;
        }
        let hasPrefix = base == 16 && bytes.get(i) == Some(&b'0') && matches!(bytes.get(i + 1), Some(b'x' | b'X'));
        if hasPrefix && digitAt(i + 2).is_some() {
            i += 2;
        }
        let start = i;
        let mut value: i64 = 0;
        while let Some(digit) = digitAt(i) {
            let digit = i64::from(digit);
            let shifted = value.saturating_mul(i64::from(base));
            value = if isNegative {
                shifted.saturating_sub(digit)
            } else {
                shifted.saturating_add(digit)
            };
            i += 1;
        }
        (value, if i == start { 0 } else { i })
    }

    pub fn atol(text: &String) -> i64 {
        _CNumber::strtol(text, 10).0
    }

    /// The low 32 bits of `atol`.
    pub fn atoi(text: &String) -> i32 {
        _CNumber::atol(text) as i32
    }
}
