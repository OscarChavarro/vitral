use std::sync::Arc;

use vitral_base::java::lang::{
    Appendable, CharSequence, IndexOutOfBoundsException, String, StringBuffer, StringBuilder, Thread, ThrowableType,
};

/// The message of the exception of `subSequence`.
fn subSequenceMessage(text: &dyn CharSequence, start: i32, end: i32) -> String {
    text.subSequence(start, end).unwrap_err().getMessage().clone()
}

#[test]
fn given_aText_when_usingItAsACharSequence_then_asInJava() {
    // Arrange
    let buffer = StringBuffer::new_String("ab");
    let builder = StringBuilder::new_String("abc");

    // Act
    buffer
        .append('c')
        .append(1)
        .append(2.0)
        .append(true)
        .append_int_int(&String::from("xyz"), 1, 2)
        .unwrap();

    // Assert
    assert_eq!("abc12.0truey", buffer.toString());
    assert_eq!("c1", buffer.subSequence(2, 4).unwrap());
    assert_eq!("start 2, end 5, length 3", subSequenceMessage(&builder, 2, 5));
    assert_eq!("start -1, end 2, length 3", subSequenceMessage(&builder, -1, 2));
    assert_eq!("start 2, end 1, length 12", subSequenceMessage(&buffer, 2, 1));
    assert_eq!("index 12, length 12", *buffer.charAt(12).unwrap_err().getMessage());
    assert_eq!(
        "String index out of range: -1",
        *buffer.setLength(-1).unwrap_err().getMessage()
    );
    buffer.setLength(2).unwrap();
    assert_eq!(2, buffer.length());
    assert_eq!(b'b', buffer.charAt(1).unwrap());
}

#[test]
fn given_twoThreads_when_appending_then_noTextIsLostOrMixed() {
    // Arrange
    let buffer = Arc::new(StringBuffer::new());
    let writer = || {
        let buffer = Arc::clone(&buffer);
        Thread::new(move || {
            for _ in 0..2000 {
                buffer.append("0123456789");
            }
        })
    };
    let mut first = writer();
    let mut second = writer();

    // Act
    first.start().unwrap();
    second.start().unwrap();
    first.join();
    second.join();

    // Assert
    let text = buffer.toString();
    assert_eq!(40000, text.length());
    for i in 0..40000 {
        assert_eq!(b'0' + (i % 10) as u8, text.charAt(i), "{i}");
    }
}

/// What `CharSequence` and `Appendable` do with each class.
fn checkInterfaces(mut text: impl CharSequence + Appendable) {
    fn append(mut output: impl Appendable) {
        output.append(&String::from("ab")).unwrap();
        output.append_char(b'c').unwrap();
        output.append_int_int(&String::from("wxyz"), 1, 3).unwrap();
        let problem = output.append_int_int(&String::from("wxyz"), 3, 5).unwrap_err();
        assert!(problem.isInstanceOf::<IndexOutOfBoundsException>());
    }

    append(&mut text);

    assert_eq!(5, text.length());
    assert_eq!(b'x', text.charAt(3));
    assert_eq!("bcx", text.subSequence(1, 4).unwrap());
    assert_eq!("abcxy", text.toString());
}

#[test]
fn given_theInterfaces_when_using_then_theyAreTheOnesOfTheClasses() {
    checkInterfaces(StringBuffer::new());
    checkInterfaces(StringBuilder::new());
    assert!(Appendable::_asStringBuilder(&StringBuilder::new()).is_some());
    assert!(Appendable::_asStringBuilder(&StringBuffer::new()).is_none());
}

/// This port gives the null character, where Java throws.
#[test]
fn given_anIndexOutOfTheBuilder_when_askingForIt_then_theNullCharacter() {
    let builder = StringBuilder::new_String("ab");

    assert_eq!(0, builder.charAt(2));
    assert_eq!(0, builder.charAt(-1));
}
