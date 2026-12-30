use vitral_base::java::lang::StringBuilder;

#[test]
fn SetLengthTruncatesAndEmpties() {
    // Arrange
    let mut builder = StringBuilder::new();
    builder.append("hello");

    // Act / Assert
    builder.setLength(2).unwrap();
    assert_eq!(2, builder.length());
    assert_eq!("he", builder.toString());

    builder.setLength(0).unwrap();
    assert_eq!(0, builder.length());

    builder.append("x");
    assert_eq!("x", builder.toString());

    builder.setLength(3).unwrap();
    assert_eq!(3, builder.length());

    assert!(builder.setLength(-1).is_err());
}

/// The null characters added by `setLength` are part of the text: what follows them
/// is kept when the builder grows or is copied.
#[test]
fn GrowingKeepsTheTextAfterNullCharacters() {
    // Arrange
    let mut builder = StringBuilder::new();
    builder.append("ab");
    builder.setLength(4).unwrap();
    builder.append("cd");

    // Act
    for _ in 0..100 {
        builder.append(b'x');
    }

    // Assert
    assert_eq!(106, builder.length());
    for (i, &expected) in b"ab\0\0cd".iter().enumerate() {
        assert_eq!(expected, builder.charAt(i as i32));
    }
    for i in 6..106 {
        assert_eq!(b'x', builder.charAt(i), "index {i}");
    }
}

#[test]
fn CopiesKeepTheTextAfterNullCharacters() {
    // Arrange
    let mut builder = StringBuilder::new();
    builder.append("ab");
    builder.setLength(3).unwrap();
    builder.append("cd");

    // Act
    let copy = builder.clone();
    let mut assigned = StringBuilder::new_String("a longer text than the one assigned");
    assigned.clone_from(&builder);

    // Assert
    assert_eq!(5, copy.length());
    assert_eq!(0, copy.charAt(2));
    assert_eq!(b'd', copy.charAt(4));
    assert_eq!(5, assigned.length());
    assert_eq!(b'b', assigned.charAt(1));
    assert_eq!(b'c', assigned.charAt(3));

    // Act
    assigned.append(b'e');

    // Assert
    assert_eq!(b'e', assigned.charAt(5));
    assert_eq!(5, builder.length());
}

#[test]
fn StringBuilderAppendsValuesAsJava() {
    // Arrange
    let mut sb = StringBuilder::new();

    // Act
    sb.append("[")
        .append(1)
        .append(',')
        .append(2.0)
        .append(',')
        .append(0.5)
        .append(',')
        .append(true)
        .append(',')
        .append(-7i64)
        .append("]");

    // Assert
    assert_eq!("[1,2.0,0.5,true,-7]", sb.toString());
}

#[test]
fn AppendsUnsignedValuesAndIgnoresMissingTexts() {
    // Arrange
    let mut builder = StringBuilder::new();

    // Act
    builder
        .append(4294967295u32)
        .append(' ')
        .append(4294967296u64)
        .append(' ')
        .append(18446744073709551615u64);
    builder.append("")._append_int_int("text", 1, 0);

    // Assert
    assert_eq!("4294967295 4294967296 18446744073709551615", builder.toString());
}
