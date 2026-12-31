use crate::java::lang::{Double, Float, String};

/// The formatting of C `printf` (internal to `String.format`, `Formatter` and
/// `PrintStream.printf`, which take C format strings).
///
/// Rust port note: the arguments know their type, so the lengths (`l`, `ll`,
/// `z`...) are read and only matter to keep the formats of C++. An argument
/// whose type is not the one of the conversion, or that is missing, is undefined
/// in C; here the first one is written with its own type, and the second one is
/// empty.
pub struct _CFormatter;

/// A value given to a format.
pub enum _Argument<'a> {
    /// The value, and the bits of its type.
    Integer(i64, u32),
    Unsigned(u64, u32),
    Real(f64),
    Text(&'a [u8]),
    /// Only its address is written.
    Pointer(usize),
}

/// The types that can be given to a format.
pub trait _FormatArgument {
    fn _asArgument(&self) -> _Argument<'_>;

    /// The text of `String.valueOf`.
    fn _toText(&self) -> Vec<u8> {
        let mut out = Vec::new();
        let conversion = Conversion::new();
        match self._asArgument() {
            _Argument::Integer(value, _) => conversion.writeDecimal(&mut out, value),
            _Argument::Unsigned(value, _) => conversion.writeNatural(&mut out, value.to_string(), ""),
            _Argument::Real(value) => out.extend_from_slice(Double::toString(value).c_str()),
            _Argument::Text(text) => out.extend_from_slice(text),
            _Argument::Pointer(address) => conversion.writePointer(&mut out, address),
        }
        out
    }
}

macro_rules! integerArgument {
    ($variant:ident, $wide:ty, $($type:ty),*) => {
        $(
            impl _FormatArgument for $type {
                fn _asArgument(&self) -> _Argument<'_> {
                    _Argument::$variant(*self as $wide, <$type>::BITS)
                }
            }
        )*
    };
}

integerArgument!(Integer, i64, i8, i16, i32, i64, isize);
integerArgument!(Unsigned, u64, u8, u16, u32, u64, usize);

impl _FormatArgument for bool {
    fn _asArgument(&self) -> _Argument<'_> {
        _Argument::Integer(i64::from(*self), 32)
    }
}

impl _FormatArgument for char {
    fn _asArgument(&self) -> _Argument<'_> {
        _Argument::Unsigned(u64::from(u32::from(*self)), 32)
    }
}

impl _FormatArgument for f64 {
    fn _asArgument(&self) -> _Argument<'_> {
        _Argument::Real(*self)
    }
}

impl _FormatArgument for f32 {
    fn _asArgument(&self) -> _Argument<'_> {
        _Argument::Real(f64::from(*self))
    }

    fn _toText(&self) -> Vec<u8> {
        Float::toString(*self).c_str().to_vec()
    }
}

impl _FormatArgument for &str {
    fn _asArgument(&self) -> _Argument<'_> {
        _Argument::Text(self.as_bytes())
    }
}

impl _FormatArgument for String {
    fn _asArgument(&self) -> _Argument<'_> {
        _Argument::Text(self.c_str())
    }
}

impl _FormatArgument for &String {
    fn _asArgument(&self) -> _Argument<'_> {
        _Argument::Text(self.c_str())
    }
}

/// The flags, the width and the precision of a conversion.
#[derive(Default)]
struct Conversion {
    isLeft: bool,
    hasPlus: bool,
    hasSpace: bool,
    hasZeros: bool,
    isAlternative: bool,
    width: usize,
    precision: Option<usize>,
}

impl Conversion {
    fn new() -> Conversion {
        Conversion::default()
    }

    /// Writes a prefix and a body in the width: the zeros go between them.
    fn writePadded(&self, out: &mut Vec<u8>, prefix: &str, body: &[u8], withZeros: bool) {
        let padding = self.width.saturating_sub(prefix.len() + body.len());
        let isZeros = withZeros && self.hasZeros && !self.isLeft;
        if !self.isLeft && !isZeros {
            out.resize(out.len() + padding, b' ');
        }
        out.extend_from_slice(prefix.as_bytes());
        if isZeros {
            out.resize(out.len() + padding, b'0');
        }
        out.extend_from_slice(body);
        if self.isLeft {
            out.resize(out.len() + padding, b' ');
        }
    }

    fn sign(&self, isNegative: bool) -> &'static str {
        if isNegative {
            "-"
        } else if self.hasPlus {
            "+"
        } else if self.hasSpace {
            " "
        } else {
            ""
        }
    }

    fn writeNatural(&self, out: &mut Vec<u8>, mut digits: std::string::String, prefix: &str) {
        if let Some(precision) = self.precision {
            if precision == 0 && digits == "0" {
                digits.clear();
            }
            digits.insert_str(0, &"0".repeat(precision.saturating_sub(digits.len())));
        }
        self.writePadded(out, prefix, digits.as_bytes(), self.precision.is_none());
    }

    fn writeDecimal(&self, out: &mut Vec<u8>, value: i64) {
        self.writeNatural(out, value.unsigned_abs().to_string(), self.sign(value < 0));
    }

    fn writeUnsigned(&self, out: &mut Vec<u8>, value: u64, conversion: u8) {
        let isMarked = self.isAlternative && value != 0;
        match conversion {
            b'x' => self.writeNatural(out, format!("{value:x}"), if isMarked { "0x" } else { "" }),
            b'X' => self.writeNatural(out, format!("{value:X}"), if isMarked { "0X" } else { "" }),
            b'o' => {
                let mut digits = format!("{value:o}");
                if self.isAlternative && !digits.starts_with('0') && self.precision.unwrap_or(0) <= digits.len() {
                    digits.insert(0, '0');
                }
                self.writeNatural(out, digits, "");
            }
            _ => self.writeNatural(out, value.to_string(), ""),
        }
    }

    fn writePointer(&self, out: &mut Vec<u8>, address: usize) {
        if address == 0 {
            self.writePadded(out, "", b"(nil)", false);
        } else {
            self.writePadded(out, "", format!("0x{address:x}").as_bytes(), false);
        }
    }

    /// The conversions `f`, `e`, `g`, `a` and their uppercase ones.
    fn writeReal(&self, out: &mut Vec<u8>, value: f64, conversion: u8) {
        let isUpper = conversion.is_ascii_uppercase();
        let sign = self.sign(value.is_sign_negative());
        let magnitude = value.abs();
        let isFinite = magnitude.is_finite();
        let mut prefix = std::string::String::from(sign);
        let mut text = if magnitude.is_nan() {
            "nan".to_string()
        } else if !isFinite {
            "inf".to_string()
        } else {
            match conversion.to_ascii_lowercase() {
                b'f' => self.fixed(magnitude, self.precision.unwrap_or(6)),
                b'e' => self.scientific(magnitude, self.precision.unwrap_or(6)),
                b'a' => {
                    prefix += "0x";
                    self.hexadecimal(magnitude)
                }
                _ => self.shortest(magnitude),
            }
        };
        if isUpper {
            text.make_ascii_uppercase();
            prefix.make_ascii_uppercase();
        }
        self.writePadded(out, &prefix, text.as_bytes(), isFinite);
    }

    fn fixed(&self, magnitude: f64, precision: usize) -> std::string::String {
        let mut text = format!("{magnitude:.precision$}");
        if precision == 0 && self.isAlternative {
            text.push('.');
        }
        text
    }

    fn scientific(&self, magnitude: f64, precision: usize) -> std::string::String {
        let (mantissa, exponent) = splitScientific(magnitude, precision);
        let point = if precision == 0 && self.isAlternative { "." } else { "" };
        let sign = if exponent < 0 { '-' } else { '+' };
        format!("{mantissa}{point}e{sign}{:02}", exponent.abs())
    }

    /// The conversion `g`: fixed or scientific, without zeros at the end.
    fn shortest(&self, magnitude: f64) -> std::string::String {
        let precision = self.precision.unwrap_or(6).max(1);
        let exponent = splitScientific(magnitude, precision - 1).1;
        let isFixed = exponent >= -4 && exponent < precision as i32;
        let text = if isFixed {
            self.fixed(magnitude, (precision as i32 - 1 - exponent) as usize)
        } else {
            self.scientific(magnitude, precision - 1)
        };
        if self.isAlternative {
            return text;
        }
        let (mantissa, rest) = text.split_at(text.find('e').unwrap_or(text.len()));
        if !mantissa.contains('.') {
            return text;
        }
        mantissa.trim_end_matches('0').trim_end_matches('.').to_string() + rest
    }

    /// The conversion `a`, after "0x".
    fn hexadecimal(&self, magnitude: f64) -> std::string::String {
        let bits = magnitude.to_bits();
        let field = (bits >> 52) as i32;
        let mut exponent = if field == 0 { -1022 } else { field - 1023 };
        if magnitude == 0.0 {
            exponent = 0;
        }
        let mut mantissa = (bits & 0x000f_ffff_ffff_ffff) | (u64::from(field != 0) << 52);
        let mut digits = 13;
        if let Some(precision) = self.precision {
            if precision < 13 {
                let dropped = (13 - precision) * 4;
                let half = 1u64 << (dropped - 1);
                let rest = mantissa & ((1 << dropped) - 1);
                mantissa >>= dropped;
                mantissa += u64::from(rest > half || (rest == half && mantissa & 1 == 1));
            }
            digits = precision.min(13);
        }
        let fraction = mantissa & ((1u64 << (digits * 4)) - 1);
        let integer = mantissa >> (digits * 4);
        let mut text = if digits == 0 {
            std::string::String::new()
        } else {
            format!("{fraction:0digits$x}")
        };
        match self.precision {
            None => text.truncate(text.trim_end_matches('0').len()),
            Some(precision) => text += &"0".repeat(precision.saturating_sub(13)),
        }
        let point = if text.is_empty() && !self.isAlternative {
            ""
        } else {
            "."
        };
        format!("{integer:x}{point}{text}p{exponent:+}")
    }
}

/// The mantissa with `precision` decimals and the exponent of a number, rounded as
/// `printf` does.
fn splitScientific(magnitude: f64, precision: usize) -> (std::string::String, i32) {
    let text = format!("{magnitude:.precision$e}");
    match text.split_once('e') {
        Some((mantissa, exponent)) => (mantissa.to_string(), exponent.parse().unwrap_or(0)),
        None => (text, 0),
    }
}

/// The arguments not used yet.
struct Arguments<'a> {
    pending: std::slice::Iter<'a, &'a dyn _FormatArgument>,
}

impl<'a> Arguments<'a> {
    fn next(&mut self) -> _Argument<'a> {
        self.pending
            .next()
            .map_or(_Argument::Text(b""), |argument| argument._asArgument())
    }

    /// The value of a `*`.
    fn nextInteger(&mut self) -> i64 {
        match self.next() {
            _Argument::Integer(value, _) => value,
            _Argument::Unsigned(value, _) => value as i64,
            _ => 0,
        }
    }
}

/// Reads the digits at `position`, which advances.
fn readNumber(format: &[u8], position: &mut usize) -> usize {
    let mut value: usize = 0;
    while let Some(digit) = format.get(*position).filter(|c| c.is_ascii_digit()) {
        value = value.saturating_mul(10).saturating_add(usize::from(digit - b'0'));
        *position += 1;
    }
    value
}

impl _CFormatter {
    /// The formatted text.
    pub fn toString(format: impl AsRef<[u8]>, arguments: &[&dyn _FormatArgument]) -> String {
        String::from(_CFormatter::vformat(format, arguments))
    }

    /// The characters of the formatted text.
    pub fn vformat(format: impl AsRef<[u8]>, arguments: &[&dyn _FormatArgument]) -> Vec<u8> {
        let format = format.as_ref();
        let mut arguments = Arguments {
            pending: arguments.iter(),
        };
        let mut out = Vec::with_capacity(format.len() + 16);
        let mut position = 0;
        while position < format.len() {
            let start = position;
            position += 1;
            if format[start] != b'%' {
                out.push(format[start]);
                continue;
            }
            let mut conversion = Conversion::new();
            while let Some(flag) = format.get(position) {
                match flag {
                    b'-' => conversion.isLeft = true,
                    b'+' => conversion.hasPlus = true,
                    b' ' => conversion.hasSpace = true,
                    b'0' => conversion.hasZeros = true,
                    b'#' => conversion.isAlternative = true,
                    _ => break,
                }
                position += 1;
            }
            if format.get(position) == Some(&b'*') {
                position += 1;
                let width = arguments.nextInteger();
                conversion.isLeft |= width < 0;
                conversion.width = width.unsigned_abs() as usize;
            } else {
                conversion.width = readNumber(format, &mut position);
            }
            if format.get(position) == Some(&b'.') {
                position += 1;
                conversion.precision = if format.get(position) == Some(&b'*') {
                    position += 1;
                    usize::try_from(arguments.nextInteger()).ok()
                } else {
                    Some(readNumber(format, &mut position))
                };
            }
            while let Some(b'h' | b'l' | b'L' | b'q' | b'j' | b'z' | b't') = format.get(position) {
                position += 1;
            }
            let Some(&letter) = format.get(position) else {
                // An unfinished conversion is written as it is
                out.extend_from_slice(&format[start..]);
                break;
            };
            position += 1;
            if letter == b'%' {
                out.push(b'%');
                continue;
            }
            if !b"diouxXcspfFeEgGaA".contains(&letter) {
                out.extend_from_slice(&format[start..position]);
                continue;
            }
            writeArgument(&mut out, &conversion, letter, arguments.next());
        }
        out
    }
}

fn writeArgument(out: &mut Vec<u8>, conversion: &Conversion, letter: u8, argument: _Argument<'_>) {
    match argument {
        _Argument::Integer(value, bits) => {
            let unsigned = if bits < 64 {
                value as u64 & ((1u64 << bits.max(32)) - 1)
            } else {
                value as u64
            };
            writeInteger(out, conversion, letter, value, unsigned);
        }
        _Argument::Unsigned(value, bits) => {
            // `%d` reads the bits of the argument as a number with sign
            let signed = if bits == 32 {
                i64::from(value as u32 as i32)
            } else {
                value as i64
            };
            writeInteger(out, conversion, letter, signed, value);
        }
        _Argument::Real(value) => {
            let letter = if b"fFeEgGaA".contains(&letter) { letter } else { b'g' };
            conversion.writeReal(out, value, letter);
        }
        _Argument::Text(text) => {
            let text = &text[..text.len().min(conversion.precision.unwrap_or(usize::MAX))];
            conversion.writePadded(out, "", text, false);
        }
        _Argument::Pointer(address) => conversion.writePointer(out, address),
    }
}

fn writeInteger(out: &mut Vec<u8>, conversion: &Conversion, letter: u8, signed: i64, unsigned: u64) {
    match letter {
        b'c' => conversion.writePadded(out, "", &[unsigned as u8], false),
        b'x' | b'X' | b'o' | b'u' => conversion.writeUnsigned(out, unsigned, letter),
        b'p' => conversion.writePointer(out, unsigned as usize),
        b'f' | b'F' | b'e' | b'E' | b'g' | b'G' | b'a' | b'A' => conversion.writeReal(out, signed as f64, letter),
        _ => conversion.writeDecimal(out, signed),
    }
}
