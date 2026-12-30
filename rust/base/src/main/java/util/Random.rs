use crate::java::lang::System;

const MULTIPLIER: u64 = 0x5_DEEC_E66D;
const ADDEND: u64 = 0xB;
const MASK: u64 = (1 << 48) - 1;

/// Emulation of `java.util.Random`: the same 48-bit linear congruential
/// generator, so a given seed produces the same sequence as in the Java port.
#[derive(Clone, Debug)]
pub struct Random {
    seed: u64,
    nextNextGaussian: f64,
    haveNextNextGaussian: bool,
}

fn initialScramble(value: i64) -> u64 {
    (value as u64 ^ MULTIPLIER) & MASK
}

impl Random {
    /// The seed comes from the clocks: `nanoTime` alone starts near zero in each
    /// program.
    pub fn new() -> Random {
        let time = System::currentTimeMillis()
            .wrapping_mul(1_000_000)
            .wrapping_add(System::nanoTime());
        Random::new_long(time ^ 8_682_522_807_148_012_i64.wrapping_mul(181_783_497_276_652_981))
    }

    pub fn new_long(seedValue: i64) -> Random {
        Random {
            seed: initialScramble(seedValue),
            nextNextGaussian: 0.0,
            haveNextNextGaussian: false,
        }
    }

    pub fn setSeed(&mut self, seedValue: i64) {
        self.seed = initialScramble(seedValue);
        self.haveNextNextGaussian = false;
    }

    fn next(&mut self, bits: u32) -> i32 {
        self.seed = self.seed.wrapping_mul(MULTIPLIER).wrapping_add(ADDEND) & MASK;
        (self.seed >> (48 - bits)) as i32
    }

    pub fn nextInt(&mut self) -> i32 {
        self.next(32)
    }

    /// A uniformly distributed value in [0, bound). Panics when `bound` is
    /// not positive (Java: `IllegalArgumentException`).
    pub fn nextInt_int(&mut self, bound: i32) -> i32 {
        assert!(bound > 0, "bound must be positive");
        if bound.count_ones() == 1 {
            return ((i64::from(bound) * i64::from(self.next(31))) >> 31) as i32;
        }
        loop {
            let bits = self.next(31);
            let value = bits % bound;
            // The last values, which do not fill a group of `bound`, are not used
            if (bits - value).wrapping_add(bound - 1) >= 0 {
                return value;
            }
        }
    }

    /// A uniformly distributed value in [0, 1).
    pub fn nextDouble(&mut self) -> f64 {
        let high = i64::from(self.next(26)) << 27;
        (high + i64::from(self.next(27))) as f64 * (1.0 / (1_i64 << 53) as f64)
    }

    pub fn nextBoolean(&mut self) -> bool {
        self.next(1) != 0
    }

    /// Gaussian value of mean 0 and deviation 1, by the polar method, as
    /// `java.util.Random.nextGaussian`. Java uses `StrictMath.log` and
    /// `StrictMath.sqrt`: `sqrt` is exact in both; the logarithm is the one of the C
    /// library, which may differ from fdlibm in the last bit.
    pub fn nextGaussian(&mut self) -> f64 {
        if self.haveNextNextGaussian {
            self.haveNextNextGaussian = false;
            return self.nextNextGaussian;
        }
        loop {
            let v1 = 2.0 * self.nextDouble() - 1.0;
            let v2 = 2.0 * self.nextDouble() - 1.0;
            let s = v1 * v1 + v2 * v2;
            if s < 1.0 && s != 0.0 {
                let multiplier = (-2.0 * s.ln() / s).sqrt();
                self.nextNextGaussian = v2 * multiplier;
                self.haveNextNextGaussian = true;
                return v1 * multiplier;
            }
        }
    }
}
