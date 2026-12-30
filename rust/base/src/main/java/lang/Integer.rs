use crate::java::lang::{Long, NumberFormatException, String};

/// Emulation of the static part of `java.lang.Integer`.
pub struct Integer;

impl Integer {
    pub const MIN_VALUE: i32 = i32::MIN;
    pub const MAX_VALUE: i32 = i32::MAX;

    /// Emulation of `Integer.parseInt` (base 10), with an optional sign. It is an
    /// error if the text is not an integer in range.
    pub fn parseInt(text: impl AsRef<[u8]>) -> Result<i32, NumberFormatException> {
        let text = String::from(text.as_ref());
        let value = Long::parseLong(&text)?;
        i32::try_from(value).map_err(|_| NumberFormatException::new(format!("For input string: \"{text}\"")))
    }
}
