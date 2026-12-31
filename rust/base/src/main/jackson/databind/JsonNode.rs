use std::sync::OnceLock;

use crate::java::lang::{Double, Integer, Long, String};
use crate::java::util::{_ArrayListIterator, ArrayList};

/// The types of a `JsonNode`.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum JsonNode_Type {
    NULL_VALUE,
    BOOLEAN,
    NUMBER,
    STRING,
    ARRAY,
    OBJECT,
    MISSING,
}

/// Emulation of Jackson's `com.fasterxml.jackson.databind.JsonNode`: a node of the
/// tree of a JSON document, as `ObjectMapper.readTree` gives it.
///
/// As Jackson:
/// - `get` gives null (here `None`) for an absent field or index, and `path` gives
///   the missing node (`isMissingNode`), so that a chain of `path` calls can be
///   checked once at its end.
/// - The fields of an object keep the order of the document (Jackson's
///   `ObjectNode` is a `LinkedHashMap`); a repeated name keeps its first place and
///   its last value.
/// - A number written without a decimal part or an exponent is integral (an
///   `IntNode` or a `LongNode` in Jackson), and its text has no decimal part; the
///   other numbers are doubles, whose text is the one of `Double.toString`
///   ("1.0").
/// - `asText`, `asInt`, `asDouble` and `asBoolean` convert scalars between them as
///   Jackson does.
///
/// Rust port note: the nodes are values (cloned with their children), and `get` and
/// `path` give references to the nodes inside this one. Both take an index or the
/// name of a field.
#[derive(Clone, Debug)]
pub struct JsonNode {
    type_: JsonNode_Type,
    boolValue_: bool,
    numberValue_: f64,
    /// The value of a string, or the digits of an integral number.
    stringValue_: String,
    /// The elements of an array, or the values of the fields of an object.
    children_: ArrayList<JsonNode>,
    /// The names of the fields of an object, in the order of their values.
    fieldNames_: ArrayList<String>,
}

/// As Jackson's `NumberInput.parseAsInt`: the integer of a text around its blanks, or
/// another number without its decimal part; the default value if it is none of them, or an
/// integer out of the range of an `int`.
fn parseAsInt(text: &String, defaultValue: i32) -> i32 {
    let trimmed = text.trim();
    let bytes = trimmed.c_str();
    let digits = bytes.strip_prefix(b"+").or(bytes.strip_prefix(b"-")).unwrap_or(bytes);
    if digits.iter().all(u8::is_ascii_digit) {
        return Integer::parseInt(&trimmed).unwrap_or(defaultValue);
    }
    Double::parseDouble(&trimmed).map_or(defaultValue, |value| value as i32)
}

impl JsonNode {
    pub const NULL_VALUE: JsonNode_Type = JsonNode_Type::NULL_VALUE;
    pub const BOOLEAN: JsonNode_Type = JsonNode_Type::BOOLEAN;
    pub const NUMBER: JsonNode_Type = JsonNode_Type::NUMBER;
    pub const STRING: JsonNode_Type = JsonNode_Type::STRING;
    pub const ARRAY: JsonNode_Type = JsonNode_Type::ARRAY;
    pub const OBJECT: JsonNode_Type = JsonNode_Type::OBJECT;
    pub const MISSING: JsonNode_Type = JsonNode_Type::MISSING;

    fn new(type_: JsonNode_Type) -> JsonNode {
        JsonNode {
            type_,
            boolValue_: false,
            numberValue_: 0.0,
            stringValue_: String::new(),
            children_: ArrayList::new(),
            fieldNames_: ArrayList::new(),
        }
    }

    pub fn newNull() -> JsonNode {
        JsonNode::new(JsonNode::NULL_VALUE)
    }

    pub fn newBoolean(value: bool) -> JsonNode {
        JsonNode {
            boolValue_: value,
            ..JsonNode::new(JsonNode::BOOLEAN)
        }
    }

    /// A double number, as Jackson's `DoubleNode`.
    pub fn newNumber(value: f64) -> JsonNode {
        JsonNode {
            numberValue_: value,
            ..JsonNode::new(JsonNode::NUMBER)
        }
    }

    /// An integral number, as Jackson's `IntNode` or `LongNode`.
    pub fn newIntegralNumber(value: i64) -> JsonNode {
        JsonNode {
            numberValue_: value as f64,
            stringValue_: String::valueOf(value),
            ..JsonNode::new(JsonNode::NUMBER)
        }
    }

    pub fn newString(value: impl AsRef<[u8]>) -> JsonNode {
        JsonNode {
            stringValue_: String::from(value.as_ref()),
            ..JsonNode::new(JsonNode::STRING)
        }
    }

    pub fn newArray() -> JsonNode {
        JsonNode::new(JsonNode::ARRAY)
    }

    pub fn newObject() -> JsonNode {
        JsonNode::new(JsonNode::OBJECT)
    }

    /// As Jackson's `MissingNode.getInstance()`: the node that `path` gives for an
    /// absent field or index, and `ObjectMapper.readTree` for an empty document.
    pub fn missingNode() -> &'static JsonNode {
        static MISSING: OnceLock<JsonNode> = OnceLock::new();
        MISSING.get_or_init(|| JsonNode::new(JsonNode::MISSING))
    }

    pub fn r#type(&self) -> JsonNode_Type {
        self.type_
    }

    pub fn isNull(&self) -> bool {
        self.type_ == JsonNode::NULL_VALUE
    }

    pub fn isBoolean(&self) -> bool {
        self.type_ == JsonNode::BOOLEAN
    }

    pub fn isNumber(&self) -> bool {
        self.type_ == JsonNode::NUMBER
    }

    pub fn isIntegralNumber(&self) -> bool {
        self.type_ == JsonNode::NUMBER && !self.stringValue_.isEmpty()
    }

    pub fn isString(&self) -> bool {
        self.type_ == JsonNode::STRING
    }

    pub fn isArray(&self) -> bool {
        self.type_ == JsonNode::ARRAY
    }

    pub fn isObject(&self) -> bool {
        self.type_ == JsonNode::OBJECT
    }

    pub fn isMissingNode(&self) -> bool {
        self.type_ == JsonNode::MISSING
    }

    /// As `asBoolean_bool(false)`.
    pub fn asBoolean(&self) -> bool {
        self.asBoolean_bool(false)
    }

    /// The value of a boolean; for an integral number, if it is not zero; for a
    /// string, true for "true" and false for "false" (around their blanks);
    /// otherwise the default value.
    pub fn asBoolean_bool(&self, defaultValue: bool) -> bool {
        if self.isBoolean() {
            return self.boolValue_;
        }
        if self.isIntegralNumber() {
            return self.numberValue_ != 0.0;
        }
        if self.isString() {
            let text = self.stringValue_.trim();
            if text.equals("true") {
                return true;
            }
            if text.equals("false") {
                return false;
            }
        }
        defaultValue
    }

    /// As `asDouble_double(0.0)`.
    pub fn asDouble(&self) -> f64 {
        self.asDouble_double(0.0)
    }

    /// The value of a number; for a boolean, 1 or 0; for a string, its number (as
    /// Java's `Double.parseDouble`); otherwise the default value.
    pub fn asDouble_double(&self, defaultValue: f64) -> f64 {
        match self.type_ {
            JsonNode::NUMBER => self.numberValue_,
            JsonNode::BOOLEAN => f64::from(self.boolValue_),
            JsonNode::STRING => Double::parseDouble(&self.stringValue_).unwrap_or(defaultValue),
            _ => defaultValue,
        }
    }

    /// As `asInt_int(0)`.
    pub fn asInt(&self) -> i32 {
        self.asInt_int(0)
    }

    /// As `asDouble`, without the decimal part, as an `int`.
    pub fn asInt_int(&self, defaultValue: i32) -> i32 {
        match self.type_ {
            // The low bits of the `long`
            JsonNode::NUMBER if self.isIntegralNumber() => {
                Long::parseLong(&self.stringValue_).map_or(defaultValue, |value| value as i32)
            }
            // The nearest `int`
            JsonNode::NUMBER => self.numberValue_ as i32,
            JsonNode::BOOLEAN => i32::from(self.boolValue_),
            JsonNode::STRING => parseAsInt(&self.stringValue_, defaultValue),
            _ => defaultValue,
        }
    }

    /// The text of a scalar: a string itself, the text of a number or a boolean,
    /// "null" for a null; and an empty text for an array, an object or the missing
    /// node.
    pub fn asText(&self) -> String {
        match self.type_ {
            JsonNode::STRING => self.stringValue_.clone(),
            JsonNode::NUMBER if self.isIntegralNumber() => self.stringValue_.clone(),
            JsonNode::NUMBER => Double::toString(self.numberValue_),
            JsonNode::BOOLEAN => String::from(if self.boolValue_ { "true" } else { "false" }),
            JsonNode::NULL_VALUE => String::from("null"),
            _ => String::new(),
        }
    }

    /// The default value for a null or the missing node, and `asText()` for the
    /// others.
    pub fn asText_String(&self, defaultValue: impl AsRef<[u8]>) -> String {
        if self.isNull() || self.isMissingNode() {
            return String::from(defaultValue.as_ref());
        }
        self.asText()
    }

    /// The number of elements of an array or of fields of an object, 0 otherwise.
    pub fn size(&self) -> i64 {
        self.children_.size()
    }

    /// The element of an array at an index, or the field of an object with a name;
    /// `None` if this node does not have it.
    pub fn get(&self, key: impl _JsonNodeKey) -> Option<&JsonNode> {
        self.children_.get(key._indexIn(self)).ok()
    }

    /// As `get`, but the missing node instead of `None`.
    pub fn path(&self, key: impl _JsonNodeKey) -> &JsonNode {
        self.get(key).unwrap_or_else(|| JsonNode::missingNode())
    }

    /// The names of the fields of an object, in their order, or no names for other
    /// nodes.
    pub fn fieldNames(&self) -> _ArrayListIterator<'_, String> {
        self.fieldNames_.iterator()
    }

    /// Appends an element to an array (other nodes do not change).
    pub fn add(&mut self, value: JsonNode) {
        if self.isArray() {
            self.children_.add(value);
        }
    }

    /// Sets a field of an object (other nodes do not change).
    pub fn put(&mut self, fieldName: impl AsRef<[u8]>, value: JsonNode) {
        if !self.isObject() {
            return;
        }
        let index = self.indexOfField(fieldName.as_ref());
        if index >= 0 {
            self.children_[index] = value;
            return;
        }
        self.fieldNames_.add(String::from(fieldName.as_ref()));
        self.children_.add(value);
    }

    fn indexOfField(&self, fieldName: &[u8]) -> i64 {
        self.fieldNames_
            .iter()
            .position(|name| name.equals(fieldName))
            .map_or(-1, |index| index as i64)
    }
}

/// How `JsonNode::get` finds a child: by its index or by its name, which are
/// overloads in Java and C++.
pub trait _JsonNodeKey {
    /// The place of the child in its parent, or -1.
    fn _indexIn(&self, parent: &JsonNode) -> i64;
}

impl _JsonNodeKey for i64 {
    fn _indexIn(&self, parent: &JsonNode) -> i64 {
        if parent.isArray() { *self } else { -1 }
    }
}

impl _JsonNodeKey for i32 {
    fn _indexIn(&self, parent: &JsonNode) -> i64 {
        i64::from(*self)._indexIn(parent)
    }
}

impl _JsonNodeKey for &str {
    fn _indexIn(&self, parent: &JsonNode) -> i64 {
        parent.indexOfField(self.as_bytes())
    }
}

impl _JsonNodeKey for &String {
    fn _indexIn(&self, parent: &JsonNode) -> i64 {
        parent.indexOfField(self.c_str())
    }
}
