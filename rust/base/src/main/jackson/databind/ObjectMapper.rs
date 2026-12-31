use crate::jackson::databind::JsonNode;
use crate::java::io::{IOException, InputStream};
use crate::java::lang::{Double, String, StringBuilder};

/// Emulation of Jackson's `com.fasterxml.jackson.databind.ObjectMapper`, with its
/// default features: the reading of the tree of a JSON document (RFC 8259, without
/// comments, single quotes, unquoted names, trailing commas or leading zeros).
///
/// As in C++, it does not follow Jackson's model of exceptions. A content that is not
/// JSON reads as the missing node, and `getReadProblem` tells why (Jackson throws a
/// `JsonProcessingException`).
#[derive(Default)]
pub struct ObjectMapper {
    readProblem_: String,
}

/// Recursive descent reader of a JSON value (RFC 8259).
///
/// Its first problem is kept, and the rest of the text is skipped, so that every
/// loop ends and the value read is discarded.
struct JsonParser<'a> {
    text: &'a [u8],
    position_: usize,
    problem_: String,
}

impl JsonParser<'_> {
    fn new(text: &[u8]) -> JsonParser<'_> {
        JsonParser {
            text,
            position_: 0,
            problem_: String::new(),
        }
    }

    /// The first value of the text, or the missing node if it is blank or it is not
    /// JSON (then `problem_` tells why).
    fn parse(&mut self) -> JsonNode {
        self.skipBlanks();
        if self.position_ >= self.text.len() {
            return JsonNode::missingNode().clone();
        }
        let value = self.parseValue();
        if !self.problem_.isEmpty() {
            return JsonNode::missingNode().clone();
        }
        value
    }

    fn fail(&mut self, problem: &str) {
        if !self.problem_.isEmpty() {
            return;
        }
        self.problem_ = String::from(format!("{problem} at offset {}", self.position_));
        self.position_ = self.text.len();
    }

    /// A problem of a value, which is discarded.
    fn failedValue(&mut self, problem: &str) -> JsonNode {
        self.fail(problem);
        JsonNode::missingNode().clone()
    }

    fn current(&self) -> Option<u8> {
        self.text.get(self.position_).copied()
    }

    /// The next character, or `None` at the end.
    fn take(&mut self) -> Option<u8> {
        let c = self.current()?;
        self.position_ += 1;
        Some(c)
    }

    fn skipBlanks(&mut self) {
        while let Some(b' ' | b'\t' | b'\n' | b'\r') = self.current() {
            self.position_ += 1;
        }
    }

    fn consume(&mut self, expected: u8) -> bool {
        self.skipBlanks();
        let isExpected = self.current() == Some(expected);
        self.position_ += usize::from(isExpected);
        isExpected
    }

    fn expect(&mut self, expected: u8) -> bool {
        if !self.consume(expected) {
            self.fail(&format!("expected '{}'", expected as char));
            return false;
        }
        true
    }

    fn consumeWord(&mut self, word: &str) -> bool {
        let isWord = self.text[self.position_..].starts_with(word.as_bytes());
        if isWord {
            self.position_ += word.len();
        }
        isWord
    }

    fn isDigit(&self) -> bool {
        self.current().is_some_and(|c| c.is_ascii_digit())
    }

    fn skipDigits(&mut self) {
        while self.isDigit() {
            self.position_ += 1;
        }
    }

    /// Appends a code in UTF-8. Half of a surrogate pair, that is not a character,
    /// is written as the others.
    fn appendUtf8(out: &mut StringBuilder, code: u32) {
        if code < 0x80 {
            out.append(code as u8);
        } else if code < 0x800 {
            out.append((0xC0 | (code >> 6)) as u8);
            out.append((0x80 | (code & 0x3F)) as u8);
        } else if code < 0x10000 {
            out.append((0xE0 | (code >> 12)) as u8);
            out.append((0x80 | ((code >> 6) & 0x3F)) as u8);
            out.append((0x80 | (code & 0x3F)) as u8);
        } else {
            out.append((0xF0 | (code >> 18)) as u8);
            out.append((0x80 | ((code >> 12) & 0x3F)) as u8);
            out.append((0x80 | ((code >> 6) & 0x3F)) as u8);
            out.append((0x80 | (code & 0x3F)) as u8);
        }
    }

    fn readHex4(&mut self) -> u32 {
        let mut code = 0;
        for _ in 0..4 {
            let Some(c) = self.take() else {
                self.fail("truncated unicode escape");
                return 0;
            };
            let Some(digit) = (c as char).to_digit(16) else {
                self.fail("bad unicode escape");
                return 0;
            };
            code = code * 16 + digit;
        }
        code
    }

    fn parseString(&mut self) -> String {
        let mut out = StringBuilder::new();
        if !self.expect(b'"') {
            return out.toString();
        }
        loop {
            let Some(c) = self.take() else {
                self.fail("unterminated string");
                return out.toString();
            };
            if c == b'"' {
                return out.toString();
            }
            if c < 0x20 {
                self.fail("control character in a string");
                return out.toString();
            }
            if c != b'\\' {
                out.append(c);
                continue;
            }
            let Some(escape) = self.take() else {
                self.fail("unterminated string");
                return out.toString();
            };
            match escape {
                b'"' | b'\\' | b'/' => {
                    out.append(escape);
                }
                b'b' => {
                    out.append('\u{8}');
                }
                b'f' => {
                    out.append('\u{c}');
                }
                b'n' => {
                    out.append(b'\n');
                }
                b'r' => {
                    out.append(b'\r');
                }
                b't' => {
                    out.append(b'\t');
                }
                b'u' => {
                    let mut code = self.readHex4();
                    while (0xD800..=0xDBFF).contains(&code) && self.consumeWord("\\u") {
                        let low = self.readHex4();
                        if (0xDC00..=0xDFFF).contains(&low) {
                            // Surrogate pair
                            code = 0x10000 + ((code - 0xD800) << 10) + (low - 0xDC00);
                        } else {
                            JsonParser::appendUtf8(&mut out, code);
                            code = low;
                        }
                    }
                    JsonParser::appendUtf8(&mut out, code);
                }
                _ => {
                    self.fail("bad escape");
                    return out.toString();
                }
            }
        }
    }

    /// A number: an optional minus, an integer part without leading zeros, and
    /// optional decimal part and exponent.
    fn parseNumber(&mut self) -> JsonNode {
        let start = self.position_;
        if self.current() == Some(b'-') {
            self.position_ += 1;
        }
        if !self.isDigit() {
            return self.failedValue("unexpected character");
        }
        if self.current() == Some(b'0') && self.text.get(self.position_ + 1).is_some_and(u8::is_ascii_digit) {
            return self.failedValue("leading zero in a number");
        }
        self.skipDigits();
        let mut integral = true;
        if self.current() == Some(b'.') {
            integral = false;
            self.position_ += 1;
            if !self.isDigit() {
                return self.failedValue("missing digits after the decimal point");
            }
            self.skipDigits();
        }
        if let Some(b'e' | b'E') = self.current() {
            integral = false;
            self.position_ += 1;
            if let Some(b'+' | b'-') = self.current() {
                self.position_ += 1;
            }
            if !self.isDigit() {
                return self.failedValue("missing digits in the exponent");
            }
            self.skipDigits();
        }
        let digits = &self.text[start..self.position_];
        if integral {
            return JsonNode::newIntegralNumber(readLong(digits));
        }
        JsonNode::newNumber(Double::parseDouble(digits).unwrap_or(0.0))
    }

    fn parseValue(&mut self) -> JsonNode {
        self.skipBlanks();
        let Some(c) = self.current() else {
            return self.failedValue("unexpected end");
        };
        if c == b'{' {
            self.position_ += 1;
            let mut object = JsonNode::newObject();
            if self.consume(b'}') {
                return object;
            }
            loop {
                self.skipBlanks();
                let name = self.parseString();
                self.expect(b':');
                object.put(&name, self.parseValue());
                if !self.consume(b',') {
                    break;
                }
            }
            self.expect(b'}');
            return object;
        }
        if c == b'[' {
            self.position_ += 1;
            let mut array = JsonNode::newArray();
            if self.consume(b']') {
                return array;
            }
            loop {
                array.add(self.parseValue());
                if !self.consume(b',') {
                    break;
                }
            }
            self.expect(b']');
            return array;
        }
        if c == b'"' {
            return JsonNode::newString(self.parseString());
        }
        if self.consumeWord("true") {
            return JsonNode::newBoolean(true);
        }
        if self.consumeWord("false") {
            return JsonNode::newBoolean(false);
        }
        if self.consumeWord("null") {
            return JsonNode::newNull();
        }
        self.parseNumber()
    }
}

/// An integer with an optional minus. As the C function `strtol`, one that is out of
/// range is the nearest `long`.
fn readLong(digits: &[u8]) -> i64 {
    let limit = if digits.first() == Some(&b'-') {
        i64::MIN
    } else {
        i64::MAX
    };
    std::str::from_utf8(digits)
        .ok()
        .and_then(|text| text.parse().ok())
        .unwrap_or(limit)
}

impl ObjectMapper {
    pub fn new() -> ObjectMapper {
        ObjectMapper::default()
    }

    /// The tree of the first JSON value of the content (what follows it is not read,
    /// as Jackson does by default), or the missing node if the content is empty,
    /// blank or not a JSON value (see `getReadProblem`).
    pub fn readTree(&mut self, content: impl AsRef<[u8]>) -> JsonNode {
        let content = String::from(content.as_ref());
        let mut parser = JsonParser::new(content.c_str());
        let root = parser.parse();
        self.readProblem_ = parser.problem_;
        root
    }

    /// As `readTree`, with the content of the stream (that is not closed).
    pub fn readTree_InputStream(&mut self, source: &mut impl InputStream) -> Result<JsonNode, IOException> {
        let mut content = Vec::new();
        let mut buffer = [0; 4096];
        loop {
            let count = source.read_bytes(&mut buffer, 0, 4096)?;
            if count <= 0 {
                return Ok(self.readTree(content));
            }
            content.extend_from_slice(&buffer[..count as usize]);
        }
    }

    /// Why the content of the last `readTree` is not JSON, as "<problem> at offset
    /// <n>", or an empty text if it was read (or nothing was read yet).
    pub fn getReadProblem(&self) -> &String {
        &self.readProblem_
    }
}
