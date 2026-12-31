use crate::java::lang::{_FloatingDecimal, NumberFormatException, String};

/// Emulation of the static part of `java.lang.Double`.
pub struct Double;

/// The number of a text, as `FloatingDecimal.readJavaFormatString` of the JDK reads it
/// (internal to `Double` and `Float`, that round it to their formats).
pub enum _NumberText {
    /// Infinity, NaN or a decimal number, as the functions of Rust take them.
    Decimal(std::string::String),
    /// `mantissa` * 2^`exponent`.
    Hexadecimal {
        isNegative: bool,
        mantissa: u64,
        exponent: i32,
    },
}

/// The length of the digits at the start of `text`.
fn countDigits(text: &[u8]) -> usize {
    text.iter().take_while(|digit| digit.is_ascii_digit()).count()
}

/// The exponent after `marker` at the start of `text`: its value and its length,
/// 0 when there is none.
fn readExponent(text: &[u8], marker: u8) -> (i32, usize) {
    if text.first().map(u8::to_ascii_lowercase) != Some(marker) {
        return (0, 0);
    }
    let sign = usize::from(matches!(text.get(1), Some(b'+' | b'-')));
    let digits = &text[1 + sign..];
    let count = countDigits(digits);
    if count == 0 {
        return (0, 0);
    }
    let mut value = 0;
    for digit in &digits[..count] {
        value = (value * 10 + i32::from(digit - b'0')).min(100_000_000);
    }
    (if text[1] == b'-' { -value } else { value }, 1 + sign + count)
}

/// The mantissa, the exponent and the length of the number written in hexadecimal at the
/// start of `text`, after "0x"; `None` without digits or without its exponent.
fn readHexadecimal(text: &[u8]) -> Option<(u64, i32, usize)> {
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
    let (power, powerLength) = readExponent(&text[length..], b'p');
    (hasDigits && powerLength > 0).then(|| (mantissa, exponent.saturating_add(power), length + powerLength))
}

/// The length of the decimal number at the start of `text`, 0 when there is none.
fn countDecimal(text: &[u8]) -> usize {
    let integerDigits = countDigits(text);
    let mut length = integerDigits;
    let mut fractionDigits = 0;
    if text.get(length) == Some(&b'.') {
        fractionDigits = countDigits(&text[length + 1..]);
        length += 1 + fractionDigits;
    }
    if integerDigits + fractionDigits == 0 {
        return 0;
    }
    length + readExponent(&text[length..], b'e').1
}

/// `None` when the text, without blanks around it, is not a number.
fn readNumber(text: &[u8]) -> Option<_NumberText> {
    let sign = usize::from(matches!(text.first(), Some(b'+' | b'-')));
    let isNegative = text.first() == Some(&b'-');
    let body = &text[sign..];
    if body == b"NaN" {
        return Some(_NumberText::Decimal("NaN".to_string()));
    }
    let (number, length) = if body == b"Infinity" {
        (None, body.len())
    } else if body.len() >= 2 && body[..2].eq_ignore_ascii_case(b"0x") {
        let (mantissa, exponent, length) = readHexadecimal(&body[2..])?;
        let number = _NumberText::Hexadecimal {
            isNegative,
            mantissa,
            exponent,
        };
        (Some(number), length + 2)
    } else {
        (None, countDecimal(body))
    };
    // Java accepts an optional float/double suffix
    let isWhole = matches!(body[length..], [] | [b'd' | b'D' | b'f' | b'F']);
    if length == 0 || !isWhole {
        return None;
    }
    let digits = std::string::String::from_utf8_lossy(&text[..sign + length]);
    Some(number.unwrap_or_else(|| _NumberText::Decimal(digits.into_owned())))
}

impl _NumberText {
    /// Leading and trailing characters up to the space are ignored, as in
    /// `String.trim`.
    pub fn parse(text: impl AsRef<[u8]>) -> Result<_NumberText, NumberFormatException> {
        let text = String::from(text.as_ref()).trim();
        if text.isEmpty() {
            return Err(NumberFormatException::new("empty String"));
        }
        readNumber(text.c_str()).ok_or_else(|| NumberFormatException::new(format!("For input string: \"{text}\"")))
    }

    /// The bits of `mantissa` * 2^`exponent`, rounded once to the nearest even number of a
    /// format of `precision` bits and exponents from `minExponent`.
    pub fn roundToBits(mantissa: u64, exponent: i32, precision: i32, minExponent: i32) -> u64 {
        if mantissa == 0 {
            return 0;
        }
        let shift = mantissa.leading_zeros() as i32;
        let bits = mantissa << shift;
        // The value is 1.xxx * 2^top
        let top = exponent.saturating_add(63 - shift);
        let maxExponent = 1 - minExponent;
        if top > maxExponent {
            return ((2 * maxExponent + 1) as u64) << (precision - 1);
        }
        let dropped = 64 - precision + (minExponent - top).max(0);
        if dropped > 64 {
            return 0;
        }
        let wide = u128::from(bits);
        let kept = (wide >> dropped) as u64;
        let rest = wide & ((1u128 << dropped) - 1);
        let half = 1u128 << (dropped - 1);
        let rounded = kept + u64::from(rest > half || (rest == half && kept & 1 == 1));
        // The hidden bit of a normal number adds 1 to the exponent field
        let field = (top - minExponent).max(0) as u64;
        (field << (precision - 1)) + rounded
    }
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
        Ok(match _NumberText::parse(text)? {
            _NumberText::Decimal(digits) => digits.parse().unwrap_or(f64::NAN),
            _NumberText::Hexadecimal {
                isNegative,
                mantissa,
                exponent,
            } => {
                let bits = _NumberText::roundToBits(
                    mantissa,
                    exponent,
                    _FloatingDecimal::DOUBLE_PRECISION,
                    _FloatingDecimal::DOUBLE_MIN_EXPONENT,
                );
                let magnitude = f64::from_bits(bits);
                if isNegative { -magnitude } else { magnitude }
            }
        })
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
