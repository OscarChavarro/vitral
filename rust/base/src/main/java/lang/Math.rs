/// Emulation of the static part of `java.lang.Math`.
///
/// Rust port note: the overloads for each type of number are one generic method,
/// so the two arguments of `min`, `max` and `pow` have the same type.
pub struct Math;

/// A number with a decimal point: the `double` and `float` overloads of `Math`.
pub trait _FloatingPoint: Copy {
    fn _apply(self, function32: fn(f32) -> f32, function64: fn(f64) -> f64) -> Self;
    fn _pow(self, e: Self) -> Self;
    fn _getExponent(self) -> i32;
    fn _scalb(self, scaleFactor: i32) -> Self;
}

impl _FloatingPoint for f64 {
    fn _apply(self, _: fn(f32) -> f32, function64: fn(f64) -> f64) -> f64 {
        function64(self)
    }

    fn _pow(self, e: f64) -> f64 {
        self.powf(e)
    }

    /// As the C function `ilogb`.
    fn _getExponent(self) -> i32 {
        if self == 0.0 || self.is_nan() {
            return i32::MIN;
        }
        if self.is_infinite() {
            return i32::MAX;
        }
        let bits = self.to_bits();
        let field = ((bits >> 52) & 0x7ff) as i32;
        if field == 0 {
            let mantissa = bits & 0x000f_ffff_ffff_ffff;
            return -1011 - mantissa.leading_zeros() as i32;
        }
        field - 1023
    }

    fn _scalb(self, scaleFactor: i32) -> f64 {
        const LARGE: f64 = f64::from_bits(0x7fe0_0000_0000_0000);
        // 2^-1022 * 2^53: keeps the bits of the number above the subnormal range
        // up to the last product, which rounds once
        const SMALL: f64 = f64::from_bits(0x0360_0000_0000_0000);
        let mut value = self;
        let mut n = scaleFactor;
        for _ in 0..2 {
            if n > 1023 {
                value *= LARGE;
                n -= 1023;
            } else if n < -1022 {
                value *= SMALL;
                n += 1022 - 53;
            }
        }
        value * f64::from_bits(((n.clamp(-1022, 1023) + 1023) as u64) << 52)
    }
}

impl _FloatingPoint for f32 {
    fn _apply(self, function32: fn(f32) -> f32, _: fn(f64) -> f64) -> f32 {
        function32(self)
    }

    fn _pow(self, e: f32) -> f32 {
        self.powf(e)
    }

    fn _getExponent(self) -> i32 {
        f64::from(self)._getExponent()
    }

    fn _scalb(self, scaleFactor: i32) -> f32 {
        // Any scaled float has all its bits as a double, so only the last
        // conversion rounds
        f64::from(self)._scalb(scaleFactor) as f32
    }
}

/// Any number of the overloads of `Math::abs`, `min` and `max`.
pub trait _Number: Copy + PartialOrd {
    fn _abs(self) -> Self;
}

macro_rules! floatingNumber {
    ($($type:ty),*) => {
        $(
            impl _Number for $type {
                fn _abs(self) -> $type {
                    // Same as java.lang.Math.abs: -0.0 yields +0.0 and NaN stays NaN
                    if self <= 0.0 { 0.0 - self } else { self }
                }
            }
        )*
    };
}

floatingNumber!(f32, f64);

impl _Number for i32 {
    fn _abs(self) -> i32 {
        self.wrapping_abs()
    }
}

impl _Number for i64 {
    fn _abs(self) -> i64 {
        self.wrapping_abs()
    }
}

impl Math {
    pub const E: f64 = std::f64::consts::E;
    pub const PI: f64 = std::f64::consts::PI;

    pub fn floor<T: _FloatingPoint>(a: T) -> T {
        a._apply(f32::floor, f64::floor)
    }

    pub fn ceil(a: f64) -> f64 {
        a.ceil()
    }

    /// As the C function `lround`: the middle of two integers goes away from zero
    /// (up in Java).
    pub fn round(a: f64) -> i64 {
        a.round() as i64
    }

    pub fn log<T: _FloatingPoint>(a: T) -> T {
        a._apply(f32::ln, f64::ln)
    }

    pub fn log10(a: f64) -> f64 {
        a.log10()
    }

    pub fn sin<T: _FloatingPoint>(a: T) -> T {
        a._apply(f32::sin, f64::sin)
    }

    pub fn cos<T: _FloatingPoint>(a: T) -> T {
        a._apply(f32::cos, f64::cos)
    }

    pub fn tan<T: _FloatingPoint>(a: T) -> T {
        a._apply(f32::tan, f64::tan)
    }

    pub fn acos<T: _FloatingPoint>(a: T) -> T {
        a._apply(f32::acos, f64::acos)
    }

    pub fn asin<T: _FloatingPoint>(a: T) -> T {
        a._apply(f32::asin, f64::asin)
    }

    pub fn atan(a: f64) -> f64 {
        a.atan()
    }

    /// Angle of the point (x, y): the first argument is `y`, as in Java.
    pub fn atan2(y: f64, x: f64) -> f64 {
        y.atan2(x)
    }

    pub fn exp<T: _FloatingPoint>(a: T) -> T {
        a._apply(f32::exp, f64::exp)
    }

    pub fn pow<T: _FloatingPoint>(a: T, e: T) -> T {
        a._pow(e)
    }

    pub fn abs<T: _Number>(a: T) -> T {
        a._abs()
    }

    pub fn min<T: _Number>(a: T, b: T) -> T {
        if a < b { a } else { b }
    }

    pub fn max<T: _Number>(a: T, b: T) -> T {
        if a > b { a } else { b }
    }

    pub fn sqrt<T: _FloatingPoint>(a: T) -> T {
        a._apply(f32::sqrt, f64::sqrt)
    }

    pub fn nextAfter(start: f64, direction: f64) -> f64 {
        if start.is_nan() || direction.is_nan() {
            return f64::NAN;
        }
        if start == direction {
            direction
        } else if start < direction {
            start.next_up()
        } else {
            start.next_down()
        }
    }

    pub fn getExponent<T: _FloatingPoint>(a: T) -> i32 {
        a._getExponent()
    }

    /// As Java 9+ (the reference JDK): a single multiplication by the rounded
    /// conversion constant, not `angdeg / 180.0 * PI` (Java 8).
    pub fn toRadians(angdeg: f64) -> f64 {
        angdeg * 0.017453292519943295
    }

    /// As Java 9+: multiplication by the rounded conversion constant.
    pub fn toDegrees(angrad: f64) -> f64 {
        angrad * 57.29577951308232
    }

    pub fn scalb<T: _FloatingPoint>(a: T, scaleFactor: i32) -> T {
        a._scalb(scaleFactor)
    }
}
