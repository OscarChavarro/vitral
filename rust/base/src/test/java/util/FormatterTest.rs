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
