use std::fs;

use crate::java::io::File;
use crate::java::lang::String;
use crate::java::util::ArrayList;
use crate::org::w3c::dom::{Document, Element, Node};

/// Minimal emulation of `javax.xml.parsers.DocumentBuilder`: a small non validating
/// XML parser, enough for Vitral XML persistence files. It supports elements,
/// attributes, text, character/entity references, comments, processing instructions,
/// CDATA sections and a skipped DOCTYPE declaration. Whitespace-only text nodes are
/// not kept in the tree.
pub struct DocumentBuilder;

/// The text is not well formed.
struct Failure;

struct XmlTextParser<'a> {
    text: &'a [u8],
    position: usize,
}

fn isSpace(c: u8) -> bool {
    matches!(c, b' ' | b'\t' | b'\n' | b'\r')
}

fn isNameChar(c: u8) -> bool {
    !isSpace(c) && !matches!(c, b'\0' | b'=' | b'>' | b'/' | b'<' | b'"' | b'\'')
}

/// The number at the start of a text, as the C function `strtoul`.
fn readNumber(text: &[u8], radix: u32) -> u64 {
    let digits = text.trim_ascii_start();
    let isNegative = digits.first() == Some(&b'-');
    let mut digits = digits
        .strip_prefix(b"-")
        .or(digits.strip_prefix(b"+"))
        .unwrap_or(digits);
    if radix == 16 && digits.len() > 2 && digits[..2].eq_ignore_ascii_case(b"0x") && digits[2].is_ascii_hexdigit() {
        digits = &digits[2..];
    }
    let mut value: u64 = 0;
    for digit in digits.iter().map_while(|&c| (c as char).to_digit(radix)) {
        match value
            .checked_mul(u64::from(radix))
            .and_then(|v| v.checked_add(u64::from(digit)))
        {
            Some(next) => value = next,
            None => return u64::MAX,
        }
    }
    if isNegative { value.wrapping_neg() } else { value }
}

fn appendCodePoint(out: &mut String, cp: u64) {
    if cp < 0x80 {
        *out += cp as u8;
    } else if cp < 0x800 {
        *out += (0xC0 | (cp >> 6)) as u8;
        *out += (0x80 | (cp & 0x3F)) as u8;
    } else if cp < 0x10000 {
        *out += (0xE0 | (cp >> 12)) as u8;
        *out += (0x80 | ((cp >> 6) & 0x3F)) as u8;
        *out += (0x80 | (cp & 0x3F)) as u8;
    } else {
        *out += (0xF0 | (cp >> 18)) as u8;
        *out += (0x80 | ((cp >> 12) & 0x3F)) as u8;
        *out += (0x80 | ((cp >> 6) & 0x3F)) as u8;
        *out += (0x80 | (cp & 0x3F)) as u8;
    }
}

fn decodeEntities(raw: &[u8]) -> String {
    let mut out = String::new();
    let mut i = 0;
    while i < raw.len() {
        let length = if raw[i] == b'&' {
            raw[i..].iter().position(|&c| c == b';')
        } else {
            None
        };
        let Some(length) = length else {
            out += raw[i];
            i += 1;
            continue;
        };
        match &raw[i + 1..i + length] {
            b"lt" => out += "<",
            b"gt" => out += ">",
            b"amp" => out += "&",
            b"quot" => out += "\"",
            b"apos" => out += "'",
            [b'#', b'x' | b'X', digits @ ..] => appendCodePoint(&mut out, readNumber(digits, 16)),
            [b'#', digits @ ..] if !digits.is_empty() => appendCodePoint(&mut out, readNumber(digits, 10)),
            _ => out += String::from(&raw[i..=i + length]),
        }
        i += length + 1;
    }
    out
}

fn addText(parent: &Node, raw: &[u8], decode: bool) {
    if raw.iter().all(|&c| isSpace(c)) {
        return;
    }
    let text = if decode { decodeEntities(raw) } else { String::from(raw) };
    parent.appendChild(Node::new(Node::TEXT_NODE, "#text", text));
}

impl<'a> XmlTextParser<'a> {
    fn atEnd(&self) -> bool {
        self.position >= self.text.len()
    }

    fn current(&self) -> u8 {
        self.text.get(self.position).copied().unwrap_or(b'\0')
    }

    fn startsWithAt(&self, token: &str) -> bool {
        self.text[self.position..].starts_with(token.as_bytes())
    }

    fn skipSpaces(&mut self) {
        while isSpace(self.current()) {
            self.position += 1;
        }
    }

    /// The characters while a condition is true, which are skipped.
    fn takeWhile(&mut self, isPart: impl Fn(u8) -> bool) -> &'a [u8] {
        let start = self.position;
        while !self.atEnd() && isPart(self.current()) {
            self.position += 1;
        }
        &self.text[start..self.position]
    }

    /// The characters up to a token, which are skipped with it.
    fn skipPast(&mut self, token: &str) -> Result<&'a [u8], Failure> {
        let rest = &self.text[self.position..];
        let length = rest
            .windows(token.len())
            .position(|part| part == token.as_bytes())
            .ok_or(Failure)?;
        self.position += length + token.len();
        Ok(&rest[..length])
    }

    /// Skips "<!DOCTYPE ... >", including an optional internal subset.
    fn skipDoctype(&mut self) -> Result<(), Failure> {
        let mut depth = 0;
        while !self.atEnd() {
            let c = self.current();
            self.position += 1;
            match c {
                b'[' => depth += 1,
                b']' => depth -= 1,
                b'>' if depth <= 0 => return Ok(()),
                _ => {}
            }
        }
        Err(Failure)
    }

    fn readName(&mut self) -> String {
        String::from(self.takeWhile(isNameChar))
    }

    /// Reads up to the end of a tag, and tells if it closes itself.
    fn parseAttributes(&mut self, element: &Element) -> Result<bool, Failure> {
        loop {
            self.skipSpaces();
            if self.startsWithAt("/>") {
                self.position += 2;
                return Ok(true);
            }
            if self.current() == b'>' {
                self.position += 1;
                return Ok(false);
            }
            let name = self.readName();
            if name.isEmpty() {
                return Err(Failure);
            }
            self.skipSpaces();
            if self.current() != b'=' {
                return Err(Failure);
            }
            self.position += 1;
            self.skipSpaces();
            let quote = self.current();
            if quote != b'"' && quote != b'\'' {
                return Err(Failure);
            }
            self.position += 1;
            let value = self.takeWhile(|c| c != quote);
            if self.atEnd() {
                return Err(Failure);
            }
            element.setAttribute(name, decodeEntities(value));
            self.position += 1;
        }
    }

    fn parse(&mut self) -> Result<Document, Failure> {
        let document = Document::new();
        let mut stack: ArrayList<Element> = ArrayList::new();
        while !self.atEnd() {
            // The element that is open, or the document
            let last = stack.size() - 1;
            let parent: &Node = if last < 0 { &document } else { &stack[last] };
            if self.startsWithAt("<?") {
                self.skipPast("?>")?;
            } else if self.startsWithAt("<!--") {
                self.skipPast("-->")?;
            } else if self.startsWithAt("<![CDATA[") {
                self.position += 9;
                addText(parent, self.skipPast("]]>")?, false);
            } else if self.startsWithAt("<!") {
                self.skipDoctype()?;
            } else if self.startsWithAt("</") {
                self.position += 2;
                let name = self.readName();
                self.skipSpaces();
                if self.current() != b'>' || last < 0 || *stack[last].getNodeName() != name {
                    return Err(Failure);
                }
                self.position += 1;
                stack.remove(last).map_err(|_| Failure)?;
            } else if self.current() == b'<' {
                self.position += 1;
                let name = self.readName();
                if name.isEmpty() {
                    return Err(Failure);
                }
                let element = Element::new(name);
                parent.appendChild(&element);
                if !self.parseAttributes(&element)? {
                    stack.add(element);
                }
            } else {
                let raw = self.takeWhile(|c| c != b'<');
                if last >= 0 {
                    addText(parent, raw, true);
                }
            }
        }
        if !stack.isEmpty() || document.getDocumentElement().is_none() {
            return Err(Failure);
        }
        Ok(document)
    }
}

impl DocumentBuilder {
    /// A new empty document.
    pub fn newDocument() -> Document {
        Document::new()
    }

    /// The document of an XML file, or `None` if the file could not be read or is not
    /// well formed.
    pub fn parse(file: &File) -> Option<Document> {
        DocumentBuilder::parseText(fs::read(&*file.getPath()._asStr()).ok()?)
    }

    /// The document of an XML text, or `None` if the text is not well formed.
    pub fn parseText(text: impl AsRef<[u8]>) -> Option<Document> {
        let text = String::from(text.as_ref());
        let mut parser = XmlTextParser {
            text: text.c_str(),
            position: 0,
        };
        parser.parse().ok()
    }
}
