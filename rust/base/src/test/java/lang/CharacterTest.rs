use vitral_base::java::lang::Character;

#[test]
fn DigitsAreTheDecimalOnesOfAnyScript() {
    // Digits, and the Arabic-indic zero
    for digit in [0x30, 0x39, 0x0660, 0x1fbf9] {
        assert!(Character::isDigit(digit), "{digit:x}");
    }
    // Among them, superscript two
    for other in [0x2f, 0x3a, 0xb2, 0x1fbfa, -1] {
        assert!(!Character::isDigit(other), "{other:x}");
    }
}

#[test]
fn SpaceHasNoVerticalTab() {
    let spaces: Vec<i32> = (-1..256).filter(|value| Character::isSpace(*value)).collect();
    assert_eq!(vec![0x09, 0x0a, 0x0c, 0x0d, 0x20], spaces);
}

#[test]
fn LettersAreTheOnesOfUnicode() {
    // The last ones: e with acute accent, n with tilde and a CJK ideograph
    for letter in [0x41, 0x5a, 0x61, 0x7a, 0xe9, 0xf1, 0x4e2d, 0x3134a] {
        assert!(Character::isLetter(letter), "{letter:x}");
    }
    // Among them, the multiplication sign and the Roman numeral one
    for other in [0x40, 0x5b, 0x5f, 0xd7, 0x2160, 0x3134b, -1] {
        assert!(!Character::isLetter(other), "{other:x}");
    }
}
