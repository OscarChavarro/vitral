use crate::jackson::databind::JsonNode;
use crate::java::lang::{Double, String, StringBuilder};
use crate::java::util::Iterator;

/// Writes a tree of `JsonNode` as JSON text (RFC 8259), in one line and without
/// blanks, as Jackson's `ObjectWriter.writeValueAsString`.
/// - A double is written with the fewest digits that read back as the same number.
///   NaN and the infinities, that JSON does not have, are written as null; so is the
///   missing node.
/// - The text is always valid UTF-8: each wrong byte of a string is replaced by
///   U+FFFD.
#[derive(Default)]
pub struct ObjectWriter;

impl ObjectWriter {
    pub fn new() -> ObjectWriter {
        ObjectWriter
    }

    pub fn writeValueAsString(&self, value: &JsonNode) -> String {
        let mut out = StringBuilder::new();
        ObjectWriter::appendNode(&mut out, value);
        out.toString()
    }

    fn appendNode(out: &mut StringBuilder, node: &JsonNode) {
        match node.r#type() {
            JsonNode::BOOLEAN => {
                out.append(node.asBoolean());
            }
            JsonNode::NUMBER if node.isIntegralNumber() => {
                out.append(node.asText());
            }
            JsonNode::NUMBER => ObjectWriter::appendDouble(out, node.asDouble()),
            JsonNode::STRING => ObjectWriter::appendString(out, &node.asText()),
            JsonNode::ARRAY => {
                out.append('[');
                for i in 0..node.size() {
                    if i > 0 {
                        out.append(',');
                    }
                    ObjectWriter::appendNode(out, node.path(i));
                }
                out.append(']');
            }
            JsonNode::OBJECT => {
                out.append('{');
                let mut names = node.fieldNames();
                let mut isFirst = true;
                while let Ok(name) = names.next() {
                    if !isFirst {
                        out.append(',');
                    }
                    isFirst = false;
                    ObjectWriter::appendString(out, name);
                    out.append(':');
                    ObjectWriter::appendNode(out, node.path(name));
                }
                out.append('}');
            }
            _ => {
                out.append("null");
            }
        }
    }

    fn appendDouble(out: &mut StringBuilder, value: f64) {
        if !Double::isFinite(value) {
            out.append("null");
            return;
        }
        let mut digits = String::new();
        for precision in 1..=17 {
            digits = String::format("%.*g", &[&precision, &value]);
            if Double::parseDouble(&digits).is_ok_and(|number| number == value) {
                break;
            }
        }
        out.append(&digits);
        if digits.indexOf('.') < 0 && digits.indexOf('e') < 0 {
            // So it is read again as a double
            out.append(".0");
        }
    }

    fn appendString(out: &mut StringBuilder, text: &String) {
        let bytes = text.c_str();
        out.append('"');
        let mut i = 0;
        while i < bytes.len() {
            let c = bytes[i];
            let count = ObjectWriter::utf8Length(&bytes[i..]);
            if count == 0 {
                out.append('\u{FFFD}');
                i += 1;
                continue;
            }
            if count > 1 {
                out.append(&bytes[i..i + count]);
                i += count;
                continue;
            }
            match c {
                b'"' => out.append("\\\""),
                b'\\' => out.append("\\\\"),
                0x08 => out.append("\\b"),
                0x0C => out.append("\\f"),
                b'\n' => out.append("\\n"),
                b'\r' => out.append("\\r"),
                b'\t' => out.append("\\t"),
                0x00..0x20 | 0x7F => out.append(String::format("\\u%04x", &[&c])),
                _ => out.append(c),
            };
            i += 1;
        }
        out.append('"');
    }

    /// The bytes of the character at the start of the text, or 0 if they are not
    /// UTF-8 (RFC 3629: no overlong forms, no surrogates, up to U+10FFFF).
    pub fn utf8Length(text: &[u8]) -> usize {
        let Some(&first) = text.first() else {
            return 0;
        };
        let (count, second) = match first {
            0x00..=0x7F => return 1,
            0xC2..=0xDF => (2, 0x80..=0xBF),
            0xE0 => (3, 0xA0..=0xBF),
            0xED => (3, 0x80..=0x9F),
            0xE1..=0xEF => (3, 0x80..=0xBF),
            0xF0 => (4, 0x90..=0xBF),
            0xF1..=0xF3 => (4, 0x80..=0xBF),
            0xF4 => (4, 0x80..=0x8F),
            _ => return 0,
        };
        let isComplete = text.len() >= count
            && second.contains(&text[1])
            && text[2..count].iter().all(|next| (0x80..=0xBF).contains(next));
        if isComplete { count } else { 0 }
    }
}
