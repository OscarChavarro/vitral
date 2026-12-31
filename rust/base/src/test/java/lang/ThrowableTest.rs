use std::mem::size_of;

use vitral_base::java::io::{EOFException, FileNotFoundException, IOException};
use vitral_base::java::lang::{
    Error, Exception, IllegalArgumentException, NumberFormatException, RuntimeException, Throwable, ThrowableType,
};
use vitral_base::java::text::ParseException;
use vitral_base::java::util::regex::PatternSyntaxException;

fn readHeader() -> Result<i32, EOFException> {
    Err(EOFException::new("header"))
}

fn readFile() -> Result<i32, IOException> {
    Ok(readHeader()? + 1)
}

fn load() -> Result<i32, Exception> {
    Ok(readFile()? + 1)
}

#[test]
fn given_anException_when_itGoesUpWithTheOperator_then_itKeepsItsClass() {
    // Act
    let problem = load().unwrap_err();

    // Assert
    assert_eq!("header", *problem.getMessage());
    assert_eq!("java.io.EOFException", problem.getClass().getName());
    assert!(problem.isInstanceOf::<EOFException>());
    assert!(problem.isInstanceOf::<IOException>());
    assert!(problem.isInstanceOf::<Throwable>());
    assert!(!problem.isInstanceOf::<FileNotFoundException>());
    assert!(!problem.isInstanceOf::<RuntimeException>());
    assert!(!problem.isInstanceOf::<Error>());
}

#[test]
fn given_anException_when_cast_then_onlyItsClassesTakeIt() {
    let problem = load().unwrap_err();

    let problem = problem.cast::<FileNotFoundException>().unwrap_err();
    let ended = problem.cast::<EOFException>().unwrap();

    assert_eq!("header", *ended.getMessage());
}

#[test]
fn given_aCause_when_itIsAsked_then_itIsTheSame() {
    let problem = RuntimeException::new("outer").initCause(IOException::new("inner"));

    let cause = problem.getCause().unwrap();

    assert!(cause.isInstanceOf::<IOException>());
    assert_eq!("inner", *cause.getMessage());
    assert!(cause.getCause().is_none());
}

#[test]
fn given_anException_when_written_then_asToStringOfJava() {
    assert_eq!("java.io.IOException: disk", IOException::new("disk").to_string());
    assert_eq!("java.io.IOException", IOException::default().to_string());
}

#[test]
fn given_theDetailsOfAnException_when_itsTypeChanges_then_theyRemain() {
    let parse: Exception = ParseException::new_int("wrong", 7).into();
    let pattern: IllegalArgumentException = PatternSyntaxException::new_String_int("Unclosed", "a(b", 1).into();

    assert_eq!(7, parse.cast::<ParseException>().unwrap().getErrorOffset());
    let pattern = pattern.cast::<PatternSyntaxException>().unwrap();
    assert_eq!("Unclosed near index 1\na(b\n ^", *pattern.getMessage());
    assert_eq!("a(b", *pattern.getPattern());
    assert_eq!("Unclosed", *pattern.getDescription());
    assert_eq!(1, pattern.getIndex());
}

/// The error is one pointer, so that a `Result` is as small as in C++.
#[test]
fn given_theExceptions_when_measured_then_theyAreAPointer() {
    assert_eq!(size_of::<usize>(), size_of::<NumberFormatException>());
    assert_eq!(size_of::<usize>(), size_of::<Result<(), IOException>>());
}

#[test]
fn given_aCauseOfAnyClass_when_theExceptionIsShown_then_bothAreThere() {
    let cause: Throwable = EOFException::new("inner").into();
    let problem = RuntimeException::new("outer").initCause(cause);

    assert_eq!(
        "java.lang.RuntimeException: outer, caused by java.io.EOFException: inner",
        format!("{problem:?}")
    );
    assert!(problem.getCause().unwrap().isInstanceOf::<EOFException>());
}
