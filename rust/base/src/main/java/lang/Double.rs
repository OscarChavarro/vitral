use crate::java::lang::{_FloatingDecimal, NumberFormatException, String};

/// Emulation of the static part of `java.lang.Double`.
pub struct Double;

fn isSpace(c: u8) -> bool {
    matches!(c, b' ' | b'\t' | b'\n' | b'\r' | 0x0C)
}

/// The length of the digits at the start of `text`.
fn countDigits(text: &[u8], isDigit: fn(&u8) -> bool) -> usize {
    text.iter().take_while(|digit| isDigit(digit)).count()
}

/// The exponent after `marker` at the start of `text`: its value and its length,
/// 0 when there is none.
fn readExponent(text: &[u8], marker: u8) -> (i32, usize) {
    if text.first().map(u8::to_ascii_lowercase) != Some(marker) {
        return (0, 0);
    }
    let sign = usize::from(matches!(text.get(1), Some(b'+' | b'-')));
    let digits = &text[1 + sign..];
    let count = countDigits(digits, u8::is_ascii_digit);
    if count == 0 {
        return (0, 0);
    }
    let mut value = 0;
    for digit in &digits[..count] {
        value = (value * 10 + i32::from(digit - b'0')).min(100_000_000);
    }
    (if text[1] == b'-' { -value } else { value }, 1 + sign + count)
}

/// The number written in hexadecimal at the start of `text`, after "0x", and its
/// length; 0 when there are no digits.
fn readHexadecimal(text: &[u8]) -> (f64, usize) {
    let mut mantissa: u64 = 0;
    let mut exponent: i32 = 0;
    let mut hasDigits = false;
    let mut hasPoint = false;
    let mut length = 0;
    while let Some(&c) = text.get(length) {
        if c == b'.' && !hasPoint {
            hasPoint = true;
        } else if let Some(digit) = (c as char).to_digit(16) {
            hasDigits = true;
            if mantissa >> 60 == 0 {
                mantissa = (mantissa << 4) | u64::from(digit);
                exponent -= if hasPoint { 4 } else { 0 };
            } else {
                // Only tells if the number is over the middle of two of them
                mantissa |= u64::from(digit != 0);
                exponent += if hasPoint { 0 } else { 4 };
            }
        } else {
            break;
        }
        length += 1;
    }
    if !hasDigits {
        return (0.0, 0);
    }
    let (power, powerLength) = readExponent(&text[length..], b'p');
    (
        makeNumber(mantissa, exponent.saturating_add(power)),
        length + powerLength,
    )
}

/// `mantissa` * 2^`exponent`, rounded once to the nearest even number.
fn makeNumber(mantissa: u64, exponent: i32) -> f64 {
    if mantissa == 0 {
        return 0.0;
    }
    let shift = mantissa.leading_zeros() as i32;
    let bits = mantissa << shift;
    // The value is 1.xxx * 2^top
    let top = exponent.saturating_add(63 - shift);
    if top > 1023 {
        return f64::INFINITY;
    }
    let dropped = if top >= -1022 { 11 } else { 11 + (-1022 - top) };
    if dropped > 64 {
        return 0.0;
    }
    let wide = u128::from(bits);
    let kept = (wide >> dropped) as u64;
    let rest = wide & ((1u128 << dropped) - 1);
    let half = 1u128 << (dropped - 1);
    let rounded = kept + u64::from(rest > half || (rest == half && kept & 1 == 1));
    // The hidden bit of a normal number adds 1 to the exponent field
    let field = if top >= -1022 { (top + 1022) as u64 } else { 0 };
    f64::from_bits((field << 52) + rounded)
}

/// The number at the start of a text and its length, as the C function `strtod`;
/// the length is 0 when there is none.
fn readNumber(text: &[u8]) -> (f64, usize) {
    let sign = usize::from(matches!(text.first(), Some(b'+' | b'-')));
    let isNegative = text.first() == Some(&b'-');
    let body = &text[sign..];
    let startsWith = |word: &[u8]| body.len() >= word.len() && body[..word.len()].eq_ignore_ascii_case(word);
    let (magnitude, length) = if startsWith(b"infinity") {
        (f64::INFINITY, 8)
    } else if startsWith(b"inf") {
        (f64::INFINITY, 3)
    } else if startsWith(b"nan") {
        (f64::NAN, 3)
    } else {
        let (value, length) = if startsWith(b"0x") {
            readHexadecimal(&body[2..])
        } else {
            (0.0, 0)
        };
        if length > 0 {
            (value, length + 2)
        } else {
            readDecimal(body)
        }
    };
    if length == 0 {
        return (0.0, 0);
    }
    (if isNegative { -magnitude } else { magnitude }, sign + length)
}

fn readDecimal(text: &[u8]) -> (f64, usize) {
    let integerDigits = countDigits(text, u8::is_ascii_digit);
    let mut length = integerDigits;
    let mut fractionDigits = 0;
    if text.get(length) == Some(&b'.') {
        fractionDigits = countDigits(&text[length + 1..], u8::is_ascii_digit);
        length += 1 + fractionDigits;
    }
    if integerDigits + fractionDigits == 0 {
        return (0.0, 0);
    }
    length += readExponent(&text[length..], b'e').1;
    let digits = std::str::from_utf8(&text[..length]).unwrap_or("");
    (digits.parse::<f64>().unwrap_or(0.0), length)
}

impl Double {
    pub const MIN_VALUE: f64 = f64::from_bits(1);
    pub const MAX_VALUE: f64 = f64::MAX;
    /// Smallest positive normal value (2^-1022).
    pub const MIN_NORMAL: f64 = f64::MIN_POSITIVE;
    pub const POSITIVE_INFINITY: f64 = f64::INFINITY;
    pub const NEGATIVE_INFINITY: f64 = f64::NEG_INFINITY;
    pub const NaN: f64 = f64::NAN;

    pub fn isNaN(value: f64) -> bool {
        value.is_nan()
    }

    pub fn isFinite(value: f64) -> bool {
        value.is_finite()
    }

    /// Emulation of `Double.parseDouble`: leading and trailing white space is
    /// ignored.
    pub fn parseDouble(text: impl AsRef<[u8]>) -> Result<f64, NumberFormatException> {
        let text = String::from(text.as_ref());
        let wrongText = || NumberFormatException::new(format!("For input string: \"{text}\""));
        let bytes = text.c_str();
        let start = bytes.iter().take_while(|&&c| isSpace(c)).count();
        if start == bytes.len() {
            return Err(NumberFormatException::new(if text.isEmpty() {
                String::from("empty String")
            } else {
                text
            }));
        }
        let (value, length) = readNumber(&bytes[start..]);
        if length == 0 {
            return Err(wrongText());
        }
        let mut rest = &bytes[start + length..];
        // Java accepts an optional float/double suffix
        if let Some(b'd' | b'D' | b'f' | b'F') = rest.first() {
            rest = &rest[1..];
        }
        if !rest.iter().all(|&c| isSpace(c)) {
            return Err(wrongText());
        }
        Ok(value)
    }

    /// The number at the start of a text and its length, as the C function `strtod`; the
    /// length is 0 when there is none.
    pub fn _readNumber(text: &[u8]) -> (f64, usize) {
        readNumber(text)
    }

    /// Emulation of `Double.toString`: the decimal text of the JDK 17, that reads
    /// back as the same number, with at least one decimal digit ("10.0"), in
    /// computerized scientific notation ("1.0E7") for magnitudes out of
    /// [1e-3, 1e7).
    pub fn toString(value: f64) -> String {
        _FloatingDecimal::toString(
            value,
            _FloatingDecimal::DOUBLE_PRECISION,
            _FloatingDecimal::DOUBLE_MIN_EXPONENT,
        )
    }

    /// Emulation of `Double.compare`: a total order where -0.0 is smaller than
    /// 0.0, and NaN is equal to itself and greater than any other value.
    pub fn compare(d1: f64, d2: f64) -> i32 {
        if d1 < d2 {
            return -1;
        }
        if d1 > d2 {
            return 1;
        }
        // Values are equal or some of them is NaN: compare as Java
        // `doubleToLongBits`, where NaN is canonical and sorts last, and -0.0
        // sorts before 0.0
        if d1.is_nan() || d2.is_nan() {
            return i32::from(d1.is_nan()) - i32::from(d2.is_nan());
        }
        i32::from(d2.is_sign_negative()) - i32::from(d1.is_sign_negative())
    }

    /// Emulation of `Double.doubleToRawLongBits`: the bits of the number in the
    /// IEEE 754 format, with the payload of a NaN as it is.
    pub fn doubleToRawLongBits(value: f64) -> i64 {
        value.to_bits() as i64
    }

    /// Emulation of `Double.doubleToLongBits`: the bits of the number in the IEEE
    /// 754 format; 0x7ff8000000000000 for any NaN.
    pub fn doubleToLongBits(value: f64) -> i64 {
        if value.is_nan() {
            0x7ff8000000000000
        } else {
            Double::doubleToRawLongBits(value)
        }
    }

    /// Emulation of `Double.longBitsToDouble`.
    pub fn longBitsToDouble(bits: i64) -> f64 {
        f64::from_bits(bits as u64)
    }
}
