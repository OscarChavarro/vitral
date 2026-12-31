use crate::java::lang::{Appendable, CharSequence, Double, Exception, IllegalArgumentException, String, StringBuilder};
use crate::java::text::FieldPosition;

/// Emulation of `java.text.DecimalFormat` with the symbols of the English language:
/// writes a number with the digits of a pattern, rounded to the nearest one, and to
/// the even digit when both are at the same distance.
///
/// The patterns only have `#`, `0`, `,` and `.`: without a prefix, a suffix, a
/// percent, an exponent nor a pattern for the negative numbers.
pub struct DecimalFormat {
    minimumIntegerDigits: i32,
    minimumFractionDigits: i32,
    maximumFractionDigits: i32,
    /// Digits of each group of the integer part, 0 without groups
    groupingSize: i32,
    decimalSeparatorAlwaysShown: bool,
}

/// A number for `DecimalFormat.format`: an integer or a `f64`, which are overloads
/// in Java and C++.
#[derive(Clone, Copy)]
pub enum _FormattedNumber {
    Integer(i64),
    Real(f64),
}

impl From<i32> for _FormattedNumber {
    fn from(value: i32) -> _FormattedNumber {
        _FormattedNumber::Integer(i64::from(value))
    }
}

impl From<i64> for _FormattedNumber {
    fn from(value: i64) -> _FormattedNumber {
        _FormattedNumber::Integer(value)
    }
}

impl From<f64> for _FormattedNumber {
    fn from(value: f64) -> _FormattedNumber {
        _FormattedNumber::Real(value)
    }
}

/// The text of a number, and the places in it of its fields.
struct FormattedText {
    text: StringBuilder,
    integerBegin: i32,
    integerEnd: i32,
    fractionBegin: i32,
    fractionEnd: i32,
}

impl FormattedText {
    /// A text that is not a number, as "NaN", after its sign.
    fn ofSymbol(sign: &str, symbol: &str) -> FormattedText {
        let mut text = StringBuilder::new_String(sign);
        let integerBegin = text.length();
        text.append(symbol);
        FormattedText {
            integerBegin,
            integerEnd: text.length(),
            fractionBegin: 0,
            fractionEnd: 0,
            text,
        }
    }
}

/// The digits of a number, `0.digits * 10^exponent`, and the exponent, from the text
/// that `Double.toString` gives.
fn splitDigits(magnitude: f64) -> (String, i32) {
    let text = Double::toString(magnitude);
    let exponentAt = text.indexOf(b'E');
    let mut exponent = 0;
    let mut mantissa = text.clone();
    if exponentAt >= 0 {
        exponent = text.substring(exponentAt + 1)._asStr().parse().unwrap_or(0);
        mantissa = text.substring_int(0, exponentAt);
    }
    let point = mantissa.indexOf(b'.');
    exponent += point;
    let all = mantissa.substring_int(0, point) + mantissa.substring(point + 1);
    let mut start = 0;
    while all.charAt(start) == b'0' {
        start += 1;
        exponent -= 1;
    }
    let mut end = all.length();
    while end > start && all.charAt(end - 1) == b'0' {
        end -= 1;
    }
    let digits = all.substring_int(start, end);
    if digits.isEmpty() {
        exponent = 0;
    }
    (digits, exponent)
}

fn zeros(count: i32) -> String {
    String::from(vec![b'0'; count.max(0) as usize])
}

fn malformedPattern(pattern: &String) -> IllegalArgumentException {
    IllegalArgumentException::new(format!("Malformed pattern \"{pattern}\""))
}

impl DecimalFormat {
    pub const INTEGER_FIELD: i32 = 0;
    pub const FRACTION_FIELD: i32 = 1;

    /// With the pattern `#,##0.###`.
    pub fn new() -> DecimalFormat {
        DecimalFormat {
            minimumIntegerDigits: 1,
            minimumFractionDigits: 0,
            maximumFractionDigits: 3,
            groupingSize: 3,
            decimalSeparatorAlwaysShown: false,
        }
    }

    /// An error when the pattern is not valid, or has something that is not in this
    /// port.
    pub fn new_String(pattern: impl AsRef<[u8]>) -> Result<DecimalFormat, IllegalArgumentException> {
        let mut format = DecimalFormat {
            minimumIntegerDigits: 0,
            minimumFractionDigits: 0,
            maximumFractionDigits: 0,
            groupingSize: 0,
            decimalSeparatorAlwaysShown: false,
        };
        format.applyPattern(&String::from(pattern.as_ref()))?;
        Ok(format)
    }

    fn applyPattern(&mut self, pattern: &String) -> Result<(), IllegalArgumentException> {
        if pattern.isEmpty() {
            // As Java: all the digits, in groups of three
            self.groupingSize = 3;
            self.maximumFractionDigits = i32::MAX;
            return Ok(());
        }
        let mut leftCount = 0;
        let mut zeroCount = 0;
        let mut rightCount = 0;
        let mut point = -1;
        let mut grouping = -1;
        for &symbol in pattern.c_str() {
            match symbol {
                b'#' | b'0' => {
                    if symbol == b'0' {
                        if rightCount > 0 {
                            return Err(IllegalArgumentException::new(format!(
                                "Unexpected '0' in pattern \"{pattern}\""
                            )));
                        }
                        zeroCount += 1;
                    } else if zeroCount > 0 {
                        rightCount += 1;
                    } else {
                        leftCount += 1;
                    }
                    if grouping >= 0 && point < 0 {
                        grouping += 1;
                    }
                }
                // After the point it stays at 0, which is an error at the end
                b',' => grouping = 0,
                b'.' if point < 0 => point = leftCount + zeroCount + rightCount,
                b'.' => {
                    return Err(IllegalArgumentException::new(format!(
                        "Multiple decimal separators in pattern \"{pattern}\""
                    )));
                }
                _ => {
                    return Err(IllegalArgumentException::new(format!(
                        "Unsupported DecimalFormat pattern: {pattern}"
                    )));
                }
            }
        }

        if zeroCount == 0 && leftCount > 0 && point >= 0 {
            // Without zeros, as "#.##": the digit before the point is taken for one, or
            // the first one after it
            let first = point.max(1);
            rightCount = leftCount - first;
            leftCount = first - 1;
            zeroCount = 1;
        }
        if (point < 0 && rightCount > 0)
            || (point >= 0 && (point < leftCount || point > leftCount + zeroCount))
            || grouping == 0
        {
            return Err(malformedPattern(pattern));
        }
        let total = leftCount + zeroCount + rightCount;
        let effectivePoint = if point >= 0 { point } else { total };
        self.minimumIntegerDigits = effectivePoint - leftCount;
        self.maximumFractionDigits = total - effectivePoint;
        self.minimumFractionDigits = if point >= 0 {
            (leftCount + zeroCount - point).max(0)
        } else {
            0
        };
        self.groupingSize = grouping.max(0);
        self.decimalSeparatorAlwaysShown = point == 0 || point == total;
        Ok(())
    }

    fn write(&self, isNegative: bool, integerDigits: &String, fractionDigits: &String) -> FormattedText {
        let mut start = 0;
        while integerDigits.charAt(start) == b'0' {
            start += 1;
        }
        let mut end = fractionDigits.length();
        while end > self.minimumFractionDigits && fractionDigits.charAt(end - 1) == b'0' {
            end -= 1;
        }
        let mut whole = integerDigits.substring(start);
        whole = zeros(self.minimumIntegerDigits - whole.length()) + whole;
        if whole.isEmpty() && end == 0 {
            whole = String::from("0");
        }

        let mut text = StringBuilder::new();
        if isNegative {
            text.append(b'-');
        }
        let integerBegin = text.length();
        for i in 0..whole.length() {
            if i > 0 && self.groupingSize > 0 && (whole.length() - i) % self.groupingSize == 0 {
                text.append(b',');
            }
            text.append(whole.charAt(i));
        }
        let integerEnd = text.length();
        if self.decimalSeparatorAlwaysShown || end > 0 {
            text.append(b'.');
        }
        let fractionBegin = text.length();
        text.append(fractionDigits.substring_int(0, end));
        FormattedText {
            integerBegin,
            integerEnd,
            fractionBegin,
            fractionEnd: text.length(),
            text,
        }
    }

    fn formatReal(&self, value: f64) -> FormattedText {
        if value.is_nan() {
            return FormattedText::ofSymbol("", "NaN");
        }
        let isNegative = value.is_sign_negative();
        let magnitude = value.abs();
        if magnitude > Double::MAX_VALUE {
            return FormattedText::ofSymbol(if isNegative { "-" } else { "" }, "\u{221E}");
        }

        let (digits, exponent) = splitDigits(magnitude);
        let mut integerDigits = String::new();
        let mut fractionDigits = String::new();
        if digits.length() - exponent > self.maximumFractionDigits {
            // The digits of `Double.toString` are too many. They are rounded as the
            // exact number, which the formats of Rust do, and not as that text
            let text = format!("{magnitude:.*}", self.maximumFractionDigits as usize);
            let (integer, fraction) = text.split_once('.').unwrap_or((&text, ""));
            integerDigits = String::from(integer);
            fractionDigits = String::from(fraction);
        } else if exponent <= 0 {
            if !digits.isEmpty() {
                fractionDigits = zeros(-exponent) + digits;
            }
        } else if exponent >= digits.length() {
            let count = exponent - digits.length();
            integerDigits = digits + zeros(count);
        } else {
            integerDigits = digits.substring_int(0, exponent);
            fractionDigits = digits.substring(exponent);
        }
        let missing = self.minimumFractionDigits - fractionDigits.length();
        self.write(isNegative, &integerDigits, &(fractionDigits + zeros(missing)))
    }

    fn formatNumber(&self, value: _FormattedNumber) -> FormattedText {
        match value {
            _FormattedNumber::Real(value) => self.formatReal(value),
            _FormattedNumber::Integer(value) => self.write(
                value < 0,
                &String::from(value.unsigned_abs().to_string()),
                &zeros(self.minimumFractionDigits),
            ),
        }
    }

    /// `value`: an `i32`, an `i64` or a `f64`.
    pub fn format(&self, value: impl Into<_FormattedNumber>) -> String {
        self.formatNumber(value.into()).text.toString()
    }

    /// Adds the text to `out`, a `StringBuffer`, and gives it. `position` receives the
    /// place in `out` of its field. The error is the one of `out`.
    pub fn format_StringBuffer_FieldPosition<'a, B: Appendable + CharSequence>(
        &self,
        value: impl Into<_FormattedNumber>,
        out: &'a mut B,
        position: &mut FieldPosition,
    ) -> Result<&'a mut B, Exception> {
        let formatted = self.formatNumber(value.into());
        let before = out.length();
        out.append(&formatted.text.toString())?;
        let (begin, end) = match position.getField() {
            DecimalFormat::INTEGER_FIELD => (before + formatted.integerBegin, before + formatted.integerEnd),
            DecimalFormat::FRACTION_FIELD if formatted.fractionBegin > 0 => {
                (before + formatted.fractionBegin, before + formatted.fractionEnd)
            }
            _ => (0, 0),
        };
        position.setBeginIndex(begin);
        position.setEndIndex(end);
        Ok(out)
    }
}
