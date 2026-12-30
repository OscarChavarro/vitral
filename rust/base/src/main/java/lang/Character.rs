/// Emulation of the static helpers of `java.lang.Character`, for ASCII.
pub struct Character;

impl Character {
    pub fn isDigit(value: i32) -> bool {
        (i32::from(b'0')..=i32::from(b'9')).contains(&value)
    }

    pub fn isSpace(value: i32) -> bool {
        value == i32::from(b' ') || (9..=13).contains(&value)
    }

    pub fn isLetter(value: i32) -> bool {
        (i32::from(b'A')..=i32::from(b'Z')).contains(&value) || (i32::from(b'a')..=i32::from(b'z')).contains(&value)
    }
}
