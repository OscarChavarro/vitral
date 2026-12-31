use std::cell::RefCell;
use std::rc::Rc;

use vitral_base::java::io::{IOException, OutputStream, PrintStream};
use vitral_base::java::lang::{Appendable, Exception, IllegalStateException, String, StringBuilder, ThrowableType};
use vitral_base::java::util::Formatter;

// The expected values are the ones of the JDK 17.

#[derive(Default)]
struct Log {
    text: Vec<u8>,
    flushes: i32,
    closes: i32,
}

/// Its copies write to the same log, so that a test reads it while the formatter has
/// one of them.
#[derive(Clone, Default)]
struct LogStream {
    log: Rc<RefCell<Log>>,
}

impl LogStream {
    fn text(&self) -> String {
        String::from(self.log.borrow().text.as_slice())
    }

    fn flushes(&self) -> i32 {
        self.log.borrow().flushes
    }

    fn closes(&self) -> i32 {
        self.log.borrow().closes
    }
}

impl OutputStream for LogStream {
    fn write(&mut self, value: i32) -> Result<(), IOException> {
        self.log.borrow_mut().text.push(value as u8);
        Ok(())
    }

    fn write_bytes(&mut self, buffer: &[u8], offset: i32, length: i32) -> Result<(), IOException> {
        let part = &buffer[offset as usize..(offset + length) as usize];
        self.log.borrow_mut().text.extend_from_slice(part);
        Ok(())
    }

    fn flush(&mut self) -> Result<(), IOException> {
        self.log.borrow_mut().flushes += 1;
        Ok(())
    }

    fn close(&mut self) -> Result<(), IOException> {
        self.log.borrow_mut().closes += 1;
        Ok(())
    }
}

struct FailingAppendable;

impl Appendable for FailingAppendable {
    fn append(&mut self, _text: &String) -> Result<(), Exception> {
        Err(IOException::new("bad").into())
    }

    fn append_int_int(&mut self, _text: &String, _start: i32, _end: i32) -> Result<(), Exception> {
        Err(IOException::new("bad").into())
    }

    fn append_char(&mut self, _ch: u8) -> Result<(), Exception> {
        Err(IOException::new("bad").into())
    }
}

#[test]
fn ownStringBuilder() {
    // 1. Arrange
    let mut f = Formatter::new();

    // Action
    f.format("%d-%s", &[&1, &"a"]).unwrap().format("!", &[]).unwrap();

    // Assert
    assert_eq!("1-a!", f.out().unwrap().toString());
    assert_eq!("1-a!", f.toString().unwrap());

    // Action
    f.flush().unwrap();

    // Assert
    assert!(f.ioException().is_none());
}

#[test]
fn closed() {
    // 1. Arrange
    let mut f = Formatter::new();

    // Action
    f.close();
    f.close();

    // Action / Assert
    assert!(f.out().is_err());
    assert!(f.toString().is_err());
    assert!(f.flush().is_err());
    let problem = f.format("x", &[]).err().unwrap();
    assert!(problem.isInstanceOf::<IllegalStateException>());
    assert!(f.ioException().is_none());
}

#[test]
fn givenStringBuilder() {
    // 1. Arrange
    let mut sb = StringBuilder::new_String("p");
    let mut f = Formatter::new_Appendable(&mut sb);

    // Action
    f.format("%d", &[&5]).unwrap();

    // Assert
    assert_eq!("p5", f.toString().unwrap());

    // Action
    f.close();

    // Assert
    assert_eq!("p5", sb.toString());
}

#[test]
fn outputStreamIsBuffered() {
    // 1. Arrange
    let log = LogStream::default();
    let mut f = Formatter::new_OutputStream(log.clone());
    f.format("%s", &[&"abc"]).unwrap();

    // Action
    let out = f.out().unwrap();
    out.append_int_int(&String::from("xyz"), 1, 2).unwrap();
    out.append_char(b'-').unwrap();

    // Assert
    assert_eq!("", log.text());

    // Action
    f.flush().unwrap();

    // Assert
    assert_eq!("abcy-", log.text());
    assert_eq!(1, log.flushes());

    // Action
    f.format("d", &[]).unwrap();
    f.close();

    // Assert
    assert_eq!("abcy-d", log.text());
    assert_eq!(2, log.flushes());
    assert_eq!(1, log.closes());
}

#[test]
fn aLongTextIsWrittenWithoutFlush() {
    let log = LogStream::default();
    let mut f = Formatter::new_OutputStream(log.clone());
    f.format("%8191d", &[&1]).unwrap();
    assert_eq!(0, log.text().length());
    f.format("ab", &[]).unwrap();
    f.format("c", &[]).unwrap();
    // Dropping the formatter does not flush
    drop(f);
    assert_eq!((8193, 0, 0), (log.text().length(), log.flushes(), log.closes()));
}

#[test]
fn printStreamIsTheDestination() {
    // 1. Arrange
    let log = LogStream::default();
    let mut ps = PrintStream::new(log.clone());
    let mut f = Formatter::new_Appendable(&mut ps);
    f.format("%s", &[&"abc"]).unwrap();

    // Action
    f.out().unwrap().append(&String::from(".")).unwrap();
    f.flush().unwrap();

    // Assert
    assert_eq!("abc.", log.text());
    assert_eq!(1, log.flushes());

    // Action
    f.close();

    // Assert
    assert_eq!(1, log.closes());
}

#[test]
fn exceptionsOfTheDestination() {
    // 1. Arrange
    let mut f = Formatter::new_Appendable(FailingAppendable);
    f.format("x", &[]).unwrap();

    // Action / Assert
    assert_eq!("bad", *f.ioException().unwrap().getMessage());
    f.close();
    assert_eq!("bad", *f.ioException().unwrap().getMessage());
}

#[test]
fn appendables() {
    // 1. Arrange
    let mut sb = StringBuilder::new();

    // Action
    sb.append_int_int(&String::from("abcdef"), 2, 4).unwrap().append(b'z');

    // Assert
    assert_eq!("cdz", sb.toString());
    assert!(sb.append_int_int(&String::from("abc"), 2, 1).is_err());
    assert!(sb.append_int_int(&String::from("abc"), 0, 9).is_err());

    // Action
    let log = LogStream::default();
    let ps = PrintStream::new(log.clone());
    ps.append_int_int(&String::from("abcdef"), 2, 4)
        .unwrap()
        .append("Q")
        .append(b'z');

    // Assert
    assert_eq!("cdQz", log.text());
    assert!(ps.append_int_int(&String::from("abc"), 2, 1).is_err());
}

/// A stream whose operations fail with their name when they are in `failing`.
struct FailingStream {
    failing: &'static str,
}

impl FailingStream {
    fn doOperation(&self, name: &str) -> Result<(), IOException> {
        if self.failing.contains(name) {
            return Err(IOException::new(name));
        }
        Ok(())
    }
}

impl OutputStream for FailingStream {
    fn write(&mut self, _value: i32) -> Result<(), IOException> {
        self.doOperation("write")
    }

    fn write_bytes(&mut self, _buffer: &[u8], _offset: i32, _length: i32) -> Result<(), IOException> {
        self.doOperation("write")
    }

    fn flush(&mut self) -> Result<(), IOException> {
        self.doOperation("flush")
    }

    fn close(&mut self) -> Result<(), IOException> {
        self.doOperation("close")
    }
}

#[test]
fn exceptionsOfTheStream() {
    let cases = [
        // The operations that fail, and the exception after `flush` and after `close`
        ("", "", ""),
        ("write", "write", "write"),
        ("flush", "flush", "flush"),
        ("write flush", "write", "write"),
        ("close", "", "close"),
        ("write close", "write", "write"),
        ("flush close", "flush", "close"),
        ("write flush close", "write", "write"),
    ];
    let problemOf = |f: &Formatter<_>| {
        f.ioException()
            .map_or(String::new(), |problem| problem.getMessage().clone())
    };
    for (failing, afterFlush, afterClose) in cases {
        // 1. Arrange
        let mut flushed = Formatter::new_OutputStream(FailingStream { failing });
        let mut closed = Formatter::new_OutputStream(FailingStream { failing });
        flushed.format("abc", &[]).unwrap();
        closed.format("abc", &[]).unwrap();
        // The text waits for one of them
        assert!(flushed.ioException().is_none());

        // Action
        flushed.flush().unwrap();
        closed.close();

        // Assert
        assert_eq!(afterFlush, problemOf(&flushed), "{failing}");
        assert_eq!(afterClose, problemOf(&closed), "{failing}");
    }
}

/// An exception that is not an `IOException` is of the program, and `format` does not
/// keep it.
#[test]
#[should_panic(expected = "not of the destination")]
fn otherExceptionsAreNotKept() {
    struct WrongAppendable;
    impl Appendable for WrongAppendable {
        fn append(&mut self, _text: &String) -> Result<(), Exception> {
            Err(IllegalStateException::new("not of the destination").into())
        }

        fn append_int_int(&mut self, _text: &String, _start: i32, _end: i32) -> Result<(), Exception> {
            Ok(())
        }

        fn append_char(&mut self, _ch: u8) -> Result<(), Exception> {
            Ok(())
        }
    }
    let _ = Formatter::new_Appendable(WrongAppendable).format("x", &[]);
}

#[test]
fn flushAndCloseWithoutText() {
    let log = LogStream::default();
    let mut f = Formatter::new_OutputStream(log.clone());
    f.flush().unwrap();
    assert_eq!(1, log.flushes());
    f.close();
    assert_eq!((0, 2, 1), (log.text().length(), log.flushes(), log.closes()));
}
