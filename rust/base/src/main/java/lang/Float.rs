use crate::java::lang::{_FloatingDecimal, _NumberText, NumberFormatException, String};

/// Emulation of the static part of `java.lang.Float`.
pub struct Float;

impl Float {
    pub const MIN_VALUE: f32 = f32::from_bits(1);
    pub const MAX_VALUE: f32 = f32::MAX;

    pub fn isFinite(a: f32) -> bool {
        a.is_finite()
    }

    /// Emulation of `Float.parseFloat`: leading and trailing white space is
    /// ignored.
    pub fn parseFloat(text: impl AsRef<[u8]>) -> Result<f32, NumberFormatException> {
        // Not through a `double`, which would round the number twice
        Ok(match _NumberText::parse(text)? {
            _NumberText::Decimal(digits) => digits.parse().unwrap_or(f32::NAN),
            _NumberText::Hexadecimal {
                isNegative,
                mantissa,
                exponent,
            } => {
                let bits = _NumberText::roundToBits(
                    mantissa,
                    exponent,
                    _FloatingDecimal::FLOAT_PRECISION,
                    _FloatingDecimal::FLOAT_MIN_EXPONENT,
                );
                let magnitude = f32::from_bits(bits as u32);
                if isNegative { -magnitude } else { magnitude }
            }
        })
    }

    /// Emulation of `Float.toString`: the decimal text of the JDK 17, that reads
    /// back as the same float, written as `Double::toString` does ("0.1",
    /// "1.0E7").
    pub fn toString(value: f32) -> String {
        _FloatingDecimal::toString(
            f64::from(value),
            _FloatingDecimal::FLOAT_PRECISION,
            _FloatingDecimal::FLOAT_MIN_EXPONENT,
        )
    }

    /// Emulation of `Float.floatToRawIntBits`: the bits of the number in the IEEE
    /// 754 format, with the payload of a NaN as it is.
    pub fn floatToRawIntBits(value: f32) -> i32 {
        value.to_bits() as i32
    }

    /// Emulation of `Float.floatToIntBits`: the bits of the number in the IEEE 754
    /// format; 0x7fc00000 for any NaN.
    pub fn floatToIntBits(value: f32) -> i32 {
        if value.is_nan() {
            0x7fc00000
        } else {
            Float::floatToRawIntBits(value)
        }
    }

    /// Emulation of `Float.intBitsToFloat`.
    pub fn intBitsToFloat(bits: i32) -> f32 {
        f32::from_bits(bits as u32)
    }
}
