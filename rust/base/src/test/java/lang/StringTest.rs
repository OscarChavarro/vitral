use vitral_base::java::lang::String;

#[test]
fn CompareToAndLastIndexOf() {
    // Arrange
    let path = String::from("a/b/c.txt");

    // Act
    let lastIndexOf1 = path.lastIndexOf(b'/');
    let lastIndexOf2 = path.lastIndexOf_int(b'/', 2);
    let lastIndexOf3 = path.lastIndexOf_int(b'/', -1);
    let lastIndexOf4 = path.lastIndexOf(".txt");
    let lastIndexOf5 = path.lastIndexOf_int(".txt", 4);

    // Assert
    assert!(String::from("apple").compareTo("pear") < 0);
    assert!(String::from("pear").compareTo("apple") > 0);
    assert_eq!(0, String::from("fig").compareTo("fig"));
    assert!(String::from("ab").compareTo("abc") < 0);
    assert_eq!(3, lastIndexOf1);
    assert_eq!(1, lastIndexOf2);
    assert_eq!(-1, lastIndexOf3);
    assert_eq!(5, lastIndexOf4);
    assert_eq!(-1, lastIndexOf5);
}

#[test]
fn StringHelpersFollowJava() {
    // Arrange
    let text = String::from("  a\"b\\c  ");

    // Act
    let trimmed = text.trim();
    let replaced1 = text.replace("\\", "\\\\").replace("\"", "\\\"");
    let upperCase = String::from("phong").toUpperCase();
    let lowerCase = String::from("CPU").toLowerCase();
    let equalsIgnoreCase = String::from("GPU").equalsIgnoreCase("gpu");
    let replaced2 = String::from("aa").replace("", "x");

    // Assert
    assert_eq!("a\"b\\c", trimmed);
    assert_eq!("  a\\\"b\\\\c  ", replaced1);
    assert_eq!("PHONG", upperCase);
    assert_eq!("cpu", lowerCase);
    assert!(equalsIgnoreCase);
    assert_eq!(3, String::from("abcabc").indexOf_int("abc", 1));
    assert_eq!(-1, String::from("abc").indexOf("x"));
    assert!(String::from("file.json").endsWith(".json"));
    assert_eq!("aa", replaced2);
}

#[test]
fn EqualsIgnoreCaseComparesTheLettersWithoutCase() {
    // Arrange
    let name = String::from("F_SKY1");

    // Act
    let sameLetters = name.equalsIgnoreCase("f_sky1");
    let longer = name.equalsIgnoreCase("F_SKY12");
    let shorter = name.equalsIgnoreCase("F_SKY");
    let otherSymbol = String::from("[").equalsIgnoreCase("{");
    let empty = String::new().equalsIgnoreCase("");
    let emptyAndText = String::from("").equalsIgnoreCase("A");

    // Assert
    assert!(sameLetters);
    assert!(!longer);
    assert!(!shorter);
    assert!(!otherSymbol);
    assert!(empty);
    assert!(!emptyAndText);
    assert_eq!("mixed_case9", String::from("MiXeD_CaSe9").toLowerCase());
    assert_eq!("MIXED_CASE9", String::from("MiXeD_CaSe9").toUpperCase());
}

#[test]
fn SearchesFromAPosition() {
    // Arrange
    let text = String::from("abcabc");

    // Act / Assert
    assert_eq!(0, text.indexOf_int(b'a', -5));
    assert_eq!(3, text.indexOf_int(b'a', 1));
    assert_eq!(-1, text.indexOf_int(b'a', 4));
    assert_eq!(-1, text.indexOf_int(b'z', 0));
    assert_eq!(1, text.indexOf_int("bc", -1));
    assert_eq!(4, text.indexOf_int("bc", 2));
    assert_eq!(-1, text.indexOf_int("bc", 7));
    assert_eq!(5, text.lastIndexOf_int(b'c', 100));
    assert_eq!(2, text.lastIndexOf_int(b'c', 4));
    assert_eq!(-1, text.lastIndexOf_int("a", -1));
}

#[test]
fn StartsWithAtAPosition() {
    // Arrange
    let text = String::from("abcabc");

    // Act / Assert
    assert!(text.startsWith_int("abc", 0));
    assert!(text.startsWith_int("abc", 3));
    assert!(text.startsWith_int("", 6));
    assert!(!text.startsWith_int("abc", 1));
    assert!(!text.startsWith_int("abc", 4));
    assert!(!text.startsWith_int("", 7));
    assert!(!text.startsWith_int("abc", -1));
}

#[test]
fn ValueOfNumbers() {
    // Act / Assert
    assert_eq!("18446744073709551615", String::valueOf(18446744073709551615u64));
    assert_eq!("4294967295", String::valueOf(4294967295u32));
}

#[test]
fn ValueOfNumbersWithDecimalsHasTheTextOfTheirClasses() {
    assert_eq!("1.0", String::valueOf(1.0));
    assert_eq!("0.1234567890123", String::valueOf(0.1234567890123));
    assert_eq!("1.0E10", String::valueOf(1e10));
    assert_eq!("0.1", String::valueOf(0.1f32));
    assert_eq!("NaN", String::valueOf(f64::NAN));
}

#[test]
fn AnIndexOutOfTheTextGivesTheNullCharacter() {
    let text = String::from("ab");

    assert_eq!(b'b', text.charAt(1));
    assert_eq!(0, text.charAt(2));
    assert_eq!(0, text.charAt(-1));
}

#[test]
fn SubstringKeepsThePartThatIsInTheText() {
    let text = String::from("abcdef");

    assert_eq!("cd", text.substring_int(2, 4));
    assert_eq!("ab", text.substring_int(-3, 2));
    assert_eq!("ef", text.substring(4));
    assert_eq!("ef", text.substring_int(4, 100));
    assert_eq!("", text.substring(6));
    assert_eq!("", text.substring_int(4, 2));
}

#[test]
fn TheTextEndsAtTheFirstNullCharacter() {
    let text = String::from("ab\0cd");

    assert_eq!(2, text.length());
    assert_eq!("abxy", text + "xy\0z");
}

/// The hashes are those of `String.hashCode` in the JDK 17.
#[test]
fn HashCodeIsTheOneOfJavaForAnyText() {
    assert_eq!(0, String::new().hashCode());
    assert_eq!(96354, String::from("abc").hashCode());
    assert_eq!(0xf1, String::from("\u{f1}").hashCode());
    assert_eq!(0x20ac, String::from("\u{20ac}").hashCode());
    // A surrogate pair: 31 * 0xd83d + 0xde00
    assert_eq!(31 * 0xd83d + 0xde00, String::from("\u{1f600}").hashCode());
    // A byte that is not UTF-8 is one unit
    assert_eq!(0xe2 * 31 + 0x41, String::from(&[0xe2, 0x41][..]).hashCode());
}

#[test]
fn AnEmptyTextIsFoundWhereTheSearchStarts() {
    let text = String::from("ab");

    assert_eq!(0, text.indexOf(""));
    assert_eq!(1, text.indexOf_int("", 1));
    assert_eq!(2, text.lastIndexOf(""));
}

#[test]
fn TextsAreCopiedJoinedAndCompared() {
    let text = String::from("ab");
    let copy = String::from(&text);

    assert_eq!(text, copy);
    assert!(copy == *"ab");
    assert!(copy != *"a");
    assert_eq!("abc", copy + b'c');
    // A null character does not enter in a text
    assert_eq!("ab", text + b'\0');
}
