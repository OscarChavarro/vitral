use crate::java::io::{IOException, Reader};
use crate::java::lang::String;

const NEED_CHAR: i32 = 0x7FFF_FFFF;
const SKIP_LF: i32 = 0x7FFF_FFFE;

const CT_WHITESPACE: u8 = 1;
const CT_DIGIT: u8 = 2;
const CT_ALPHA: u8 = 4;
const CT_COMMENT: u8 = 16;

const NEW_LINE: i32 = b'\n' as i32;
const CARRIAGE_RETURN: i32 = b'\r' as i32;

/// Port of the subset of `java.io.StreamTokenizer` (table-driven, as in OpenJDK) used by
/// Vitral. The "/" comment handling is not implemented (Vitral only disables it).
///
/// Omitted: `quoteChar`, `ordinaryChar`, `ordinaryChars`, `lowerCaseMode`, `pushBack`,
/// `lineno`, `toString`, and the quoted string tokens.
///
/// Rust port note: `slashSlashComments` and `slashStarComments` do not keep the flags,
/// that nothing reads.
pub struct StreamTokenizer<R: Reader> {
    reader: R,
    peekc: i32,
    eolIsSignificantP: bool,
    ctype: [u8; 256],

    pub ttype: i32,
    pub nval: f64,
    pub sval: String,
}

/// The constants are of one type of reader so that `StreamTokenizer::TT_EOF` does not
/// need it.
impl StreamTokenizer<Box<dyn Reader>> {
    pub const TT_EOF: i32 = -1;
    pub const TT_EOL: i32 = NEW_LINE;
    pub const TT_NUMBER: i32 = -2;
    pub const TT_WORD: i32 = -3;
}

impl<R: Reader> StreamTokenizer<R> {
    pub fn new(reader: R) -> StreamTokenizer<R> {
        let mut tokenizer = StreamTokenizer {
            reader,
            peekc: NEED_CHAR,
            eolIsSignificantP: false,
            ctype: [0; 256],
            // `TT_NOTHING` of the JDK
            ttype: -4,
            nval: 0.0,
            sval: String::new(),
        };
        tokenizer.wordChars(i32::from(b'a'), i32::from(b'z'));
        tokenizer.wordChars(i32::from(b'A'), i32::from(b'Z'));
        tokenizer.wordChars(128 + 32, 255);
        tokenizer.whitespaceChars(0, i32::from(b' '));
        tokenizer.commentChar(i32::from(b'/'));
        tokenizer.parseNumbers();
        tokenizer
    }

    /// The end of the stream has no type.
    fn typeOf(&self, c: i32) -> u8 {
        if c < 0 {
            return 0;
        }
        self.ctype.get(c as usize).copied().unwrap_or(CT_ALPHA)
    }

    pub fn resetSyntax(&mut self) {
        self.ctype = [0; 256];
    }

    pub fn eolIsSignificant(&mut self, flag: bool) {
        self.eolIsSignificantP = flag;
    }

    pub fn slashSlashComments(&mut self, _flag: bool) {}

    pub fn slashStarComments(&mut self, _flag: bool) {}

    pub fn commentChar(&mut self, ch: i32) {
        if (0..256).contains(&ch) {
            self.ctype[ch as usize] = CT_COMMENT;
        }
    }

    pub fn whitespaceChars(&mut self, low: i32, hi: i32) {
        for c in low.max(0)..=hi.min(255) {
            self.ctype[c as usize] = CT_WHITESPACE;
        }
    }

    pub fn wordChars(&mut self, low: i32, hi: i32) {
        for c in low.max(0)..=hi.min(255) {
            self.ctype[c as usize] |= CT_ALPHA;
        }
    }

    pub fn parseNumbers(&mut self) {
        for c in b"0123456789.-" {
            self.ctype[usize::from(*c)] |= CT_DIGIT;
        }
    }

    /// Reads the next token: its type, which `ttype` keeps, is one of the constants
    /// `TT_...` or a character. `nval` has the value of a number and `sval` the text of
    /// a word.
    pub fn nextToken(&mut self) -> Result<i32, IOException> {
        self.sval = String::new();
        self.ttype = self.readToken()?;
        Ok(self.ttype)
    }

    fn readToken(&mut self) -> Result<i32, IOException> {
        let mut c = if self.peekc < 0 { NEED_CHAR } else { self.peekc };
        if c == SKIP_LF {
            c = self.reader.read()?;
            if c < 0 {
                return Ok(StreamTokenizer::TT_EOF);
            }
            if c == NEW_LINE {
                c = NEED_CHAR;
            }
        }
        if c == NEED_CHAR {
            c = self.reader.read()?;
            if c < 0 {
                return Ok(StreamTokenizer::TT_EOF);
            }
        }
        self.peekc = NEED_CHAR;

        loop {
            let mut ct = self.typeOf(c);
            while ct & CT_WHITESPACE != 0 {
                if c == CARRIAGE_RETURN {
                    if self.eolIsSignificantP {
                        self.peekc = SKIP_LF;
                        return Ok(StreamTokenizer::TT_EOL);
                    }
                    c = self.reader.read()?;
                    if c == NEW_LINE {
                        c = self.reader.read()?;
                    }
                } else {
                    if c == NEW_LINE && self.eolIsSignificantP {
                        return Ok(StreamTokenizer::TT_EOL);
                    }
                    c = self.reader.read()?;
                }
                if c < 0 {
                    return Ok(StreamTokenizer::TT_EOF);
                }
                ct = self.typeOf(c);
            }

            if ct & CT_DIGIT != 0 {
                return self.readNumber(c);
            }

            if ct & CT_ALPHA != 0 {
                return self.readWord(c);
            }

            if ct & CT_COMMENT != 0 {
                c = self.reader.read()?;
                while c != NEW_LINE && c != CARRIAGE_RETURN && c >= 0 {
                    c = self.reader.read()?;
                }
                if c < 0 {
                    return Ok(StreamTokenizer::TT_EOF);
                }
                // c is the line terminator: process it as the next char
                continue;
            }

            return Ok(c);
        }
    }

    /// Reads a number, or a "-" that does not start one, from its first character.
    fn readNumber(&mut self, first: i32) -> Result<i32, IOException> {
        let zero = i32::from(b'0');
        let nine = i32::from(b'9');
        let point = i32::from(b'.');
        let minus = i32::from(b'-');
        let mut c = first;
        let mut neg = false;
        if c == minus {
            c = self.reader.read()?;
            if c != point && (c < zero || c > nine) {
                self.peekc = c;
                return Ok(minus);
            }
            neg = true;
        }
        let mut v = 0.0;
        let mut decexp = 0;
        let mut seendot = 0;
        loop {
            if c == point && seendot == 0 {
                seendot = 1;
            } else if zero <= c && c <= nine {
                v = v * 10.0 + f64::from(c - zero);
                decexp += seendot;
            } else {
                break;
            }
            c = self.reader.read()?;
        }
        self.peekc = c;
        if decexp != 0 {
            let mut denom = 10.0;
            for _ in 1..decexp {
                denom *= 10.0;
            }
            v /= denom;
        }
        self.nval = if neg { -v } else { v };
        Ok(StreamTokenizer::TT_NUMBER)
    }

    fn readWord(&mut self, first: i32) -> Result<i32, IOException> {
        let mut c = first;
        let mut buf = Vec::with_capacity(32);
        loop {
            buf.push(c as u8);
            c = self.reader.read()?;
            if self.typeOf(c) & (CT_ALPHA | CT_DIGIT) == 0 {
                break;
            }
        }
        self.peekc = c;
        self.sval = String::from(buf);
        Ok(StreamTokenizer::TT_WORD)
    }
}
