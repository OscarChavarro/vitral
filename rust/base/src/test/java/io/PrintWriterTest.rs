use std::cell::{Cell, RefCell};
use vitral_base::java::io::{IOException, OutputStream, PrintWriter};
use vitral_base::java::lang::String;

#[derive(Default)]
struct StringOutputStream {
    text: RefCell<String>,
    failing: Cell<bool>,
    flushes: Cell<i32>,
}

impl OutputStream for &StringOutputStream {
    fn write(&mut self, value: i32) -> Result<(), IOException> {
        self.write_bytes(&[value as u8], 0, 1)
    }

    fn write_bytes(&mut self, buffer: &[u8], offset: i32, length: i32) -> Result<(), IOException> {
        if self.failing.get() {
            return Err(IOException::new("closed"));
        }
        *self.text.borrow_mut() += String::from(&buffer[offset as usize..][..length as usize]);
        Ok(())
    }

    fn flush(&mut self) -> Result<(), IOException> {
        self.flushes.set(self.flushes.get() + 1);
        Ok(())
    }

    fn close(&mut self) -> Result<(), IOException> {
        Ok(())
    }
}

#[test]
fn PrintWriterFlushesAndReportsErrors() {
    // Arrange
    let out = StringOutputStream::default();
    let mut writer = PrintWriter::new(&out, true);

    // Act
    writer.println("{\"id\":1}");

    // Assert
    assert_eq!("{\"id\":1}\n", *out.text.borrow());
    assert_eq!(1, out.flushes.get());

    // Act
    let hasError1 = writer.checkError();
    out.failing.set(true);
    writer.println("lost");
    let hasError2 = writer.checkError();

    // Assert
    assert!(!hasError1);
    assert!(hasError2);
}
