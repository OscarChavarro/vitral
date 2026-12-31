use std::sync::{Arc, Mutex};

use vitral_base::java::io::{IOException, OutputStream, PrintStream};
use vitral_base::java::lang::{Appendable, IndexOutOfBoundsException, String, ThrowableType};

#[derive(Default)]
struct Record {
    text: Vec<u8>,
    flushes: i32,
    isClosed: bool,
    isBroken: bool,
}

/// Keeps the bytes and counts the calls to `flush`; may refuse everything.
#[derive(Clone, Default)]
struct RecordingStream {
    record: Arc<Mutex<Record>>,
}

impl RecordingStream {
    fn text(&self) -> std::string::String {
        std::string::String::from_utf8(self.record.lock().unwrap().text.clone()).unwrap()
    }

    fn flushes(&self) -> i32 {
        self.record.lock().unwrap().flushes
    }

    fn setBroken(&self, isBroken: bool) {
        self.record.lock().unwrap().isBroken = isBroken;
    }

    fn change(&self, action: impl FnOnce(&mut Record)) -> Result<(), IOException> {
        let mut record = self.record.lock().unwrap();
        if record.isBroken {
            return Err(IOException::new("broken"));
        }
        action(&mut record);
        Ok(())
    }
}

impl OutputStream for RecordingStream {
    fn write(&mut self, value: i32) -> Result<(), IOException> {
        self.change(|record| record.text.push(value as u8))
    }

    fn write_bytes(&mut self, buffer: &[u8], offset: i32, length: i32) -> Result<(), IOException> {
        self.change(|record| {
            record
                .text
                .extend_from_slice(&buffer[offset as usize..][..length as usize]);
        })
    }

    fn flush(&mut self) -> Result<(), IOException> {
        self.change(|record| record.flushes += 1)
    }

    fn close(&mut self) -> Result<(), IOException> {
        self.change(|record| record.isClosed = true)
    }
}

#[test]
fn everyMethodWritesToTheStream() {
    // Arrange
    let stream = RecordingStream::default();
    let output = PrintStream::new(stream.clone());

    // Act
    output.write(i32::from(b'a'));
    output.write_bytes(b"xyz", 1, 2);
    output.printf("[%d %s]", &[&5, &"five"]);
    output
        .append("bcd")
        .append_int_int(&String::from("012345"), 2, 4)
        .unwrap()
        .append(b'!');
    output.print("p");
    output.print("");
    output.println("q");
    output.println_void();

    // Assert
    assert_eq!("ayz[5 five]bcd23!pq\n\n", stream.text());
    assert_eq!(0, stream.flushes());
    assert!(!output.checkError());
    assert_eq!(1, stream.flushes());
    let wrongRange = output.append_int_int(&String::from("ab"), 1, 3).err().unwrap();
    assert!(wrongRange.isInstanceOf::<IndexOutOfBoundsException>());
}

/// As Java: with arrays of bytes, `println`, `printf` and the texts with a new line.
#[test]
fn automaticFlush() {
    // Arrange
    let stream = RecordingStream::default();
    let output = PrintStream::new_boolean(stream.clone(), true);

    // Act / Assert
    output.print("a");
    assert_eq!(0, stream.flushes());
    output.write(i32::from(b'a'));
    assert_eq!(0, stream.flushes());
    output.write(i32::from(b'\n'));
    assert_eq!(1, stream.flushes());
    output.write_bytes(b"x", 0, 1);
    assert_eq!(2, stream.flushes());
    output.println_void();
    assert_eq!(3, stream.flushes());
    output.println("text");
    assert_eq!(4, stream.flushes());
    output.printf("", &[]);
    assert_eq!(5, stream.flushes());
    output.print("a\nb");
    assert_eq!(6, stream.flushes());
    output.append(b'\n');
    assert_eq!(7, stream.flushes());
}

#[test]
fn errorsAreRememberedAndNotThrown() {
    type Output = PrintStream<RecordingStream>;
    let operations: [fn(&Output); 8] = [
        |output| output.write(i32::from(b'a')),
        |output| output.write_bytes(b"x", 0, 1),
        |output| {
            output.printf("%d", &[&1]);
        },
        |output| output.print("a"),
        |output| output.println("a"),
        |output| output.println_void(),
        |output| output.flush(),
        |output| output.close(),
    ];

    for (i, operation) in operations.iter().enumerate() {
        // Arrange
        let stream = RecordingStream::default();
        let output = PrintStream::new(stream.clone());
        let errorBefore = output.checkError();
        stream.setBroken(true);

        // Act
        operation(&output);
        stream.setBroken(false);

        // Assert
        assert!(!errorBefore);
        assert!(output.checkError(), "operation {i}");
    }
}

#[test]
fn closedStreamDoesNotWrite() {
    // Arrange
    let stream = RecordingStream::default();
    let output = PrintStream::new(stream.clone());
    output.print("before");

    // Act
    output.close();
    output.write(i32::from(b'a'));
    output.write_bytes(b"x", 0, 1);
    output.printf("%d", &[&1]);
    output.print("a");
    output.println("a");
    output.println_void();
    output.flush();
    output.close();

    // Assert
    assert!(stream.record.lock().unwrap().isClosed);
    assert_eq!("before", stream.text());
}

/// Closing it twice is not an error.
#[test]
fn checkErrorTellsTheUseOfAClosedStream() {
    type Output = PrintStream<RecordingStream>;
    let operations: [fn(&Output); 7] = [
        |output| output.write(i32::from(b'a')),
        |output| output.write_bytes(b"x", 0, 1),
        |output| {
            output.printf("%d", &[&1]);
        },
        |output| output.print("a"),
        |output| output.println("a"),
        |output| output.println_void(),
        |output| output.flush(),
    ];

    for (i, operation) in operations.iter().enumerate() {
        // Arrange
        let output = PrintStream::new(RecordingStream::default());
        output.close();
        output.close();
        let errorBefore = output.checkError();

        // Act
        operation(&output);

        // Assert
        assert!(!errorBefore);
        assert!(output.checkError(), "operation {i}");
    }
}

#[test]
fn longFormattedText() {
    // Arrange
    let stream = RecordingStream::default();
    let output = PrintStream::new(stream.clone());
    let word = "w".repeat(20000);

    // Act
    output.printf("<%s>", &[&word.as_str()]);

    // Assert
    assert_eq!(format!("<{word}>"), stream.text());
}

/// The texts of `StringBuilder::append`.
#[test]
fn valuesOfEachType() {
    // Arrange
    let stream = RecordingStream::default();
    let output = PrintStream::new(stream.clone());

    // Act
    output.println(-5);
    output.println(u32::MAX);
    output.println(i64::MIN);
    output.println(1.0);
    output.println(1e10);
    output.println(0.1);
    output.println(0.1f32);
    output.println(true);
    output.println(b'c');
    output.println(String::from("text"));
    output.println("cut\0here");

    // Assert
    assert_eq!(
        "-5\n4294967295\n-9223372036854775808\n1.0\n1.0E10\n0.1\n0.1\ntrue\nc\ntext\ncut\n",
        stream.text()
    );
}

/// Each line is whole, and a value that prints while it is converted does not block.
#[test]
fn linesOfSeveralThreads() {
    // Arrange
    let stream = RecordingStream::default();
    let output = PrintStream::new(stream.clone());
    let print = |value: i32| {
        output.println("inner");
        value
    };

    // Act
    std::thread::scope(|scope| {
        for _ in 0..4 {
            scope.spawn(|| {
                for i in 0..200 {
                    output.println(print(i));
                }
            });
        }
    });

    // Assert
    let text = stream.text();
    assert_eq!(1600, text.lines().count());
    assert!(text.lines().all(|line| line == "inner" || line.parse::<i32>().is_ok()));
}

/// A reference to the stream is also a stream and an `Appendable`.
#[test]
fn asAStreamAndAnAppendable() {
    // Arrange
    let stream = RecordingStream::default();
    let output = PrintStream::new(stream.clone());
    let outer = PrintStream::new(&output);
    let mut appendable: &PrintStream<_> = &output;

    // Act
    outer.print("one ");
    Appendable::append(&mut appendable, &String::from("two ")).unwrap();
    appendable.append_char(b'3').unwrap();

    // Assert
    assert_eq!("one two 3", stream.text());
}

#[test]
fn everyInterfaceIsTheOneOfTheClass() {
    // Arrange
    let stream = RecordingStream::default();
    let mut output = PrintStream::new(stream.clone());
    let text = String::from("abcd");

    // Act
    OutputStream::write(&mut output, i32::from(b'1')).unwrap();
    Appendable::append_int_int(&mut output, &text, 1, 3).unwrap();
    let wrongRange = Appendable::append_int_int(&mut output, &text, 3, 5).err().unwrap();
    OutputStream::flush(&mut output).unwrap();
    OutputStream::close(&mut output).unwrap();
    OutputStream::write(&mut output, i32::from(b'2')).unwrap();

    // Assert
    assert_eq!("1bc", stream.text());
    assert_eq!(1, stream.flushes());
    assert!(stream.record.lock().unwrap().isClosed);
    assert!(wrongRange.isInstanceOf::<IndexOutOfBoundsException>());
}
