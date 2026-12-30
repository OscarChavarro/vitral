use crate::java::lang::{NumberFormatException, String};

/// Emulation of the static part of `java.lang.Long`.
pub struct Long;

impl Long {
    pub const MIN_VALUE: i64 = i64::MIN;
    pub const MAX_VALUE: i64 = i64::MAX;

    /// Emulation of `Long.parseLong` (base 10), with an optional sign. It is an
    /// error if the text is not an integer in range.
    pub fn parseLong(text: impl AsRef<[u8]>) -> Result<i64, NumberFormatException> {
        let text = String::from(text.as_ref());
        // The text accepted by Rust is the same one: a sign and digits
        std::str::from_utf8(text.c_str())
            .ok()
            .and_then(|digits| digits.parse::<i64>().ok())
            .ok_or_else(|| NumberFormatException::new(format!("For input string: \"{text}\"")))
    }
}
