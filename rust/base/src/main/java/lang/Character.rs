use super::_CharacterData_module::_CharacterData;

/// Emulation of the static helpers of `java.lang.Character`: the argument is a
/// code point, and a negative one is in no class.
pub struct Character;

impl Character {
    pub fn isDigit(value: i32) -> bool {
        _CharacterData::isDigit(value)
    }

    /// The ISO-LATIN-1 white space, without the vertical tab.
    pub fn isSpace(value: i32) -> bool {
        matches!(value, 0x09 | 0x0a | 0x0c | 0x0d | 0x20)
    }

    pub fn isLetter(value: i32) -> bool {
        _CharacterData::isLetter(value)
    }
}
