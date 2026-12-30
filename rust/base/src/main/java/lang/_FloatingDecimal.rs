use std::cmp::Ordering;

use crate::java::lang::String;

/// The texts of `Double.toString` and `Float.toString` (internal to them, as
/// `jdk.internal.math.FloatingDecimal` in the JDK 17), digit by digit the ones of
/// the JDK 17. They are not always the shortest ones: 2.0E23 is written as
/// 1.9999999999999998E23 (the JDK 19 changed it).
pub struct _FloatingDecimal;

/// A natural number of up to 1280 bits: enough for the numbers that the
/// conversion of a `double` compares (about 1140 bits).
#[derive(Clone)]
struct Natural {
    /// Digits in base 65536, from the lowest one.
    digits: [u16; Natural::CAPACITY],
    length: usize,
}

impl Natural {
    const CAPACITY: usize = 80;

    fn new() -> Natural {
        Natural {
            digits: [0; Natural::CAPACITY],
            length: 0,
        }
    }

    fn isZero(&self) -> bool {
        self.length == 0
    }

    fn isOdd(&self) -> bool {
        self.length > 0 && (self.digits[0] & 1) != 0
    }

    /// Keeps the lowest `bits`, a multiple of 16.
    fn truncate(&mut self, bits: usize) {
        if self.length > bits / 16 {
            self.length = bits / 16;
            self.trim();
        }
    }

    fn bitLength(&self) -> usize {
        if self.length == 0 {
            return 0;
        }
        self.length * 16 - self.digits[self.length - 1].leading_zeros() as usize
    }

    fn multiplyAndAdd(&mut self, factor: u32, addend: u32) {
        let mut carry = u64::from(addend);
        for digit in &mut self.digits[..self.length] {
            carry += u64::from(*digit) * u64::from(factor);
            *digit = carry as u16;
            carry >>= 16;
        }
        if carry != 0 {
            self.digits[self.length] = carry as u16;
            self.length += 1;
        }
    }

    fn multiplyByPower(&mut self, base: u32, exponent: i32) {
        for _ in 0..exponent {
            self.multiplyAndAdd(base, 0);
        }
    }

    fn shiftLeft(&mut self, bits: i32) {
        for _ in 0..bits / 15 {
            self.multiplyAndAdd(1 << 15, 0);
        }
        self.multiplyAndAdd(1 << (bits % 15), 0);
    }

    /// Divides this number and gives the remainder.
    fn divide(&mut self, divisor: u32) -> u32 {
        let mut remainder: u32 = 0;
        for digit in self.digits[..self.length].iter_mut().rev() {
            remainder = (remainder << 16) | u32::from(*digit);
            *digit = (remainder / divisor) as u16;
            remainder %= divisor;
        }
        self.trim();
        remainder
    }

    fn add(&mut self, other: &Natural) {
        let mut carry: u32 = 0;
        let mut i = 0;
        while i < other.length || i < self.length || carry != 0 {
            if i == self.length {
                self.digits[i] = 0;
                self.length += 1;
            }
            carry += u32::from(self.digits[i]);
            if i < other.length {
                carry += u32::from(other.digits[i]);
            }
            self.digits[i] = carry as u16;
            carry >>= 16;
            i += 1;
        }
        self.trim();
    }

    /// `other`: a number that is not greater than this one.
    fn subtract(&mut self, other: &Natural) {
        let mut borrow: i32 = 0;
        for i in 0..self.length {
            let mut digit = i32::from(self.digits[i]) - borrow;
            if i < other.length {
                digit -= i32::from(other.digits[i]);
            }
            borrow = i32::from(digit < 0);
            self.digits[i] = digit as u16;
        }
        self.trim();
    }

    fn compareTo(&self, other: &Natural) -> Ordering {
        self.length.cmp(&other.length).then_with(|| {
            self.digits[..self.length]
                .iter()
                .rev()
                .cmp(other.digits[..other.length].iter().rev())
        })
    }

    fn trim(&mut self) {
        while self.length > 0 && self.digits[self.length - 1] == 0 {
            self.length -= 1;
        }
    }
}

/// The decimal digits of a positive number, 0.ddd * 10^exponent.
struct DecimalDigits {
    digits: [u8; DecimalDigits::CAPACITY],
    count: usize,
    exponent: i32,
}

/// A positive number as fraction * 2^exponent, with the fraction in [0.5, 1), as
/// the C function `frexp`.
fn splitNumber(value: f64) -> (f64, i32) {
    const TWO_TO_64: f64 = 18446744073709551616.0;
    let bits = value.to_bits();
    let field = (bits >> 52) & 0x7ff;
    if field == 0 {
        let (fraction, exponent) = splitNumber(value * TWO_TO_64);
        return (fraction, exponent - 64);
    }
    (
        f64::from_bits((bits & 0x800f_ffff_ffff_ffff) | (1022 << 52)),
        field as i32 - 1022,
    )
}

impl DecimalDigits {
    const CAPACITY: usize = 24;
    /// Largest exponent of an integer that fits in a `long`.
    const MAX_INTEGER_EXPONENT: i32 = 62;
    const LOG10_OF_2: f64 = 0.301029995663981;

    /// `value`: a positive number of a format of `precision` bits and exponents
    /// from `minExponent`.
    fn new(value: f64, precision: i32, minExponent: i32) -> DecimalDigits {
        let mut result = DecimalDigits {
            digits: [0; DecimalDigits::CAPACITY],
            count: 0,
            exponent: 0,
        };
        // value = fraction * 2^(binaryExponent + 1), and the fraction is an
        // odd mantissa over 2^mantissaBits
        let (fraction, mut binaryExponent) = splitNumber(value);
        binaryExponent -= 1;
        let significantBits = if binaryExponent < minExponent {
            precision - (minExponent - binaryExponent)
        } else {
            precision
        };
        let mut mantissa = Natural::new();
        let mut mantissaBits: i32 = 0;
        let mut rest = fraction;
        while rest != 0.0 {
            rest *= 256.0;
            let digit = rest.floor();
            mantissa.multiplyAndAdd(256, digit as u32);
            rest -= digit;
            mantissaBits += 8;
        }
        while !mantissa.isOdd() {
            mantissa.divide(2);
            mantissaBits -= 1;
        }

        let fractionBits = (mantissaBits - binaryExponent - 1).max(0);
        if fractionBits == 0 && binaryExponent <= DecimalDigits::MAX_INTEGER_EXPONENT {
            mantissa.shiftLeft(binaryExponent + 1 - mantissaBits);
            let unknownBits = binaryExponent - significantBits - 1;
            let insignificantDigits = if unknownBits > 1 {
                (f64::from(unknownBits) * DecimalDigits::LOG10_OF_2).floor() as i32
            } else {
                0
            };
            result.ofInteger(&mut mantissa, insignificantDigits);
            return result;
        }

        // The value is numerator / denominator * 10^decimalExponent, and
        // halfStep / denominator is half of the distance to the next number
        // of the format
        let mut decimalExponent = ((fraction * 2.0 - 1.5) * 0.289529654
            + 0.176091259
            + f64::from(binaryExponent) * DecimalDigits::LOG10_OF_2)
            .floor() as i32;
        let numeratorPower5 = (-decimalExponent).max(0);
        let denominatorPower5 = decimalExponent.max(0);
        let mut numeratorPower2 = numeratorPower5 + fractionBits + binaryExponent;
        let mut denominatorPower2 = denominatorPower5 + fractionBits;
        let mut halfStepPower2 = numeratorPower2 - significantBits;
        numeratorPower2 -= mantissaBits - 1;
        let commonPower2 = numeratorPower2.min(denominatorPower2);
        numeratorPower2 -= commonPower2;
        denominatorPower2 -= commonPower2;
        halfStepPower2 -= commonPower2;
        if mantissaBits == 1 {
            // The number before a power of 2 is at half of the distance
            halfStepPower2 -= 1;
        }
        if halfStepPower2 < 0 {
            numeratorPower2 -= halfStepPower2;
            denominatorPower2 -= halfStepPower2;
            halfStepPower2 = 0;
        }
        // The JDK uses `int` or `long` for the numbers that fit in them, but
        // the half step and the sum may overflow in the last digit, and then
        // this gives the digit of the JDK too
        let usedBits = (mantissaBits + numeratorPower2 + bitsOfPowerOf5(numeratorPower5))
            .max(denominatorPower2 + 1 + bitsOfPowerOf5(denominatorPower5 + 1));
        let integerBits = match usedBits {
            ..32 => 32,
            32..64 => 64,
            _ => 0,
        };

        let mut numerator = mantissa;
        numerator.multiplyByPower(5, numeratorPower5);
        numerator.shiftLeft(numeratorPower2);
        let mut denominator = Natural::new();
        denominator.multiplyAndAdd(1, 1);
        denominator.multiplyByPower(5, denominatorPower5);
        denominator.shiftLeft(denominatorPower2);
        let mut halfStep = Natural::new();
        halfStep.multiplyAndAdd(1, 1);
        halfStep.multiplyByPower(5, numeratorPower5);
        halfStep.shiftLeft(halfStepPower2);
        let mut tenDenominators = denominator.clone();
        tenDenominators.multiplyAndAdd(10, 0);

        let mut isLow = false;
        let mut isHigh = false;
        let mut isFirst = true;
        while isFirst || (!isLow && !isHigh) {
            let mut digit = 0;
            while numerator.compareTo(&denominator).is_ge() {
                numerator.subtract(&denominator);
                digit += 1;
            }
            numerator.multiplyAndAdd(10, 0);
            halfStep.multiplyAndAdd(10, 0);
            if integerBits != 0 {
                halfStep.truncate(integerBits);
            }
            if integerBits != 0 && (halfStep.isZero() || halfStep.bitLength() == integerBits) {
                // Not a positive number in Java
                isLow = true;
                isHigh = true;
            } else {
                isLow = numerator.compareTo(&halfStep).is_lt();
                let mut upper = numerator.clone();
                upper.add(&halfStep);
                let order = upper.compareTo(&tenDenominators);
                isHigh = if integerBits == 0 {
                    order.is_ge()
                } else {
                    order.is_gt() && upper.bitLength() < integerBits
                };
            }
            if isFirst && digit == 0 && !isHigh {
                decimalExponent -= 1;
            } else {
                result.digits[result.count] = b'0' + digit;
                result.count += 1;
            }
            if isFirst && !(-3..8).contains(&decimalExponent) {
                // At least two digits in the scientific notation
                isLow = false;
                isHigh = false;
            }
            isFirst = false;
        }
        result.exponent = decimalExponent + 1;
        if isHigh && isLow {
            numerator.multiplyAndAdd(2, 0);
            let order = numerator.compareTo(&tenDenominators);
            if order.is_gt() || (order.is_eq() && (result.digits[result.count - 1] & 1) != 0) {
                result.roundUp();
            }
        } else if isHigh {
            result.roundUp();
        }
        result
    }

    fn roundUp(&mut self) {
        let mut i = self.count - 1;
        while i > 0 && self.digits[i] == b'9' {
            self.digits[i] = b'0';
            i -= 1;
        }
        if self.digits[i] == b'9' {
            self.digits[i] = b'1';
            self.exponent += 1;
        } else {
            self.digits[i] += 1;
        }
    }

    /// The digits of an integer, without the ones that its format does not tell
    /// apart.
    fn ofInteger(&mut self, integer: &mut Natural, insignificantDigits: i32) {
        let mut dropped = 0;
        for _ in 0..insignificantDigits {
            dropped = integer.divide(10);
        }
        if dropped >= 5 {
            integer.multiplyAndAdd(1, 1);
        }
        self.count = 0;
        while !integer.isZero() {
            self.digits[self.count] = b'0' + integer.divide(10) as u8;
            self.count += 1;
        }
        self.exponent = self.count as i32 + insignificantDigits;
        self.digits[..self.count].reverse();
        while self.count > 1 && self.digits[self.count - 1] == b'0' {
            self.count -= 1;
        }
    }

    fn appendTo(&self, out: &mut String, from: usize, to: usize) {
        let part = &self.digits[from.min(self.count)..to.min(self.count)];
        *out += if part.is_empty() {
            "0"
        } else {
            std::str::from_utf8(part).unwrap_or("")
        };
    }
}

/// Bits of 5^power, as the table of the JDK: exact up to 26, and an upper bound
/// for the larger ones.
fn bitsOfPowerOf5(power: i32) -> i32 {
    match power {
        0 => 0,
        1..=26 => (f64::from(power) * 2.321928094887362).floor() as i32 + 1,
        _ => power * 3,
    }
}

impl _FloatingDecimal {
    /// Bits of the mantissa of a `double`.
    pub const DOUBLE_PRECISION: i32 = 53;
    /// Exponent of the smallest normal `double`.
    pub const DOUBLE_MIN_EXPONENT: i32 = -1022;
    /// Bits of the mantissa of a `float`.
    pub const FLOAT_PRECISION: i32 = 24;
    /// Exponent of the smallest normal `float`.
    pub const FLOAT_MIN_EXPONENT: i32 = -126;

    /// `value`: number of a format of `precision` bits and exponents from
    /// `minExponent`.
    pub fn toString(value: f64, precision: i32, minExponent: i32) -> String {
        if value.is_nan() {
            return String::from("NaN");
        }
        // Also true for -0.0
        let mut out = String::from(if value.is_sign_negative() { "-" } else { "" });
        let magnitude = value.abs();
        if magnitude == 0.0 {
            return out + "0.0";
        }
        if magnitude.is_infinite() {
            return out + "Infinity";
        }
        let digits = DecimalDigits::new(magnitude, precision, minExponent);
        let exponent = digits.exponent;
        if exponent > 0 && exponent < 8 {
            let integerDigits = exponent as usize;
            digits.appendTo(&mut out, 0, integerDigits);
            for _ in digits.count..integerDigits {
                out += "0";
            }
            out += ".";
            digits.appendTo(&mut out, integerDigits, digits.count);
        } else if exponent <= 0 && exponent > -3 {
            out += "0.";
            for _ in exponent..0 {
                out += "0";
            }
            digits.appendTo(&mut out, 0, digits.count);
        } else {
            digits.appendTo(&mut out, 0, 1);
            out += ".";
            digits.appendTo(&mut out, 1, digits.count);
            out += "E";
            out += String::valueOf(exponent - 1);
        }
        out
    }
}
