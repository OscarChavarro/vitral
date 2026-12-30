use crate::java::lang::String;
use crate::java::util::NoSuchElementException;

/// Emulation of `java.util.StringTokenizer`: the parts of a text between
/// delimiters, which are single characters.
pub struct StringTokenizer {
    text: String,
    delimiters: String,
    cursor: i32,
}

impl StringTokenizer {
    /// The delimiters are the white space.
    pub fn new(text: impl AsRef<[u8]>) -> StringTokenizer {
        StringTokenizer::new_String(text, " \t\n\r\x0C")
    }

    /// `delimiters`: each one of its characters is a delimiter.
    pub fn new_String(text: impl AsRef<[u8]>, delimiters: impl AsRef<[u8]>) -> StringTokenizer {
        StringTokenizer {
            text: String::from(text.as_ref()),
            delimiters: String::from(delimiters.as_ref()),
            cursor: 0,
        }
    }

    fn isDelimiter(&self, ch: u8) -> bool {
        self.delimiters.indexOf(ch) >= 0
    }

    /// The first character from `from` that is not a delimiter, or -1.
    fn findTokenStart(&self, from: i32) -> i32 {
        (from..self.text.length())
            .find(|&index| !self.isDelimiter(self.text.charAt(index)))
            .unwrap_or(-1)
    }

    /// The first delimiter from `from`, or -1.
    fn findTokenEnd(&self, from: i32) -> i32 {
        (from..self.text.length())
            .find(|&index| self.isDelimiter(self.text.charAt(index)))
            .unwrap_or(-1)
    }

    pub fn hasMoreTokens(&self) -> bool {
        self.findTokenStart(self.cursor) >= 0
    }

    /// An error when there are no more parts.
    pub fn nextToken(&mut self) -> Result<String, NoSuchElementException> {
        let tokenStart = self.findTokenStart(self.cursor);
        if tokenStart < 0 {
            return Err(NoSuchElementException::default());
        }
        let tokenEnd = self.findTokenEnd(tokenStart);
        if tokenEnd < 0 {
            self.cursor = self.text.length();
            return Ok(self.text.substring(tokenStart));
        }
        self.cursor = tokenEnd + 1;
        Ok(self.text.substring_int(tokenStart, tokenEnd))
    }
}
