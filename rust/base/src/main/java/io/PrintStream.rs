use std::sync::{Mutex, MutexGuard, PoisonError};

use crate::java::io::{Closeable, Flushable, IOException, OutputStream};
use crate::java::lang::{_Appended, Appendable, AutoCloseable, Exception, IndexOutOfBoundsException, String};
use crate::java::util::{_CFormatter, _FormatArgument};

/// Port of `java.io.PrintStream`. As in Java, it never gives an `IOException`: a failed
/// write, flush or close of the wrapped stream, or the use of a closed one, is recorded,
/// and `checkError` reports it.
///
/// Rust port note: the methods take `&self`, and each one writes its text without other
/// threads in the middle, so `&stream` is also an `OutputStream` and an `Appendable`.
/// `print` and `println` take what `StringBuilder::append` does, with the same text; the
/// ones of C++ only take texts.
pub struct PrintStream<O: OutputStream> {
    content: Mutex<Content<O>>,
    autoFlush: bool,
}

struct Content<O> {
    /// `None` once closed.
    stream: Option<O>,
    trouble: bool,
}

/// The text of a value, that ends at the first null character.
fn textOf(value: impl _Appended) -> Vec<u8> {
    let mut text = Vec::new();
    value._appendTo(&mut text);
    text.truncate(text.iter().position(|&byte| byte == 0).unwrap_or(text.len()));
    text
}

fn writeText(stream: &mut impl OutputStream, text: &[u8]) -> Result<(), IOException> {
    if text.is_empty() {
        return Ok(());
    }
    stream.write_bytes(text, 0, text.len() as i32)
}

impl<O: OutputStream> PrintStream<O> {
    pub fn new(stream: O) -> PrintStream<O> {
        PrintStream::new_boolean(stream, false)
    }

    /// `autoFlush`: as Java, when true, the stream is flushed after each `println`,
    /// `printf`, array of bytes and text with a new line.
    pub fn new_boolean(stream: O, autoFlush: bool) -> PrintStream<O> {
        PrintStream {
            content: Mutex::new(Content {
                stream: Some(stream),
                trouble: false,
            }),
            autoFlush,
        }
    }

    fn lock(&self) -> MutexGuard<'_, Content<O>> {
        self.content.lock().unwrap_or_else(PoisonError::into_inner)
    }

    /// Does an action with the stream, and remembers its error, or that it is closed.
    fn withStream(&self, action: impl FnOnce(&mut O) -> Result<(), IOException>) {
        let mut content = self.lock();
        let isDone = content.stream.as_mut().is_some_and(|stream| action(stream).is_ok());
        content.trouble |= !isDone;
    }

    /// As `withStream`, and then flushes the stream if it has to.
    fn withFlush(&self, action: impl FnOnce(&mut O) -> Result<(), IOException>) {
        self.withStream(|stream| {
            action(stream)?;
            if self.autoFlush { stream.flush() } else { Ok(()) }
        });
    }

    pub fn write(&self, value: i32) {
        if value == i32::from(b'\n') {
            self.withFlush(|stream| stream.write(value));
        } else {
            self.withStream(|stream| stream.write(value));
        }
    }

    pub fn write_bytes(&self, buffer: &[u8], offset: i32, length: i32) {
        self.withFlush(|stream| stream.write_bytes(buffer, offset, length));
    }

    /// Writes a text with the conversions of C `printf`:
    /// `out.printf("%d %s\n", &[&count, &name])`.
    pub fn printf(&self, format: impl AsRef<[u8]>, arguments: &[&dyn _FormatArgument]) -> &PrintStream<O> {
        let text = _CFormatter::toString(format, arguments);
        self.withFlush(|stream| writeText(stream, text.c_str()));
        self
    }

    pub fn append(&self, value: impl _Appended) -> &PrintStream<O> {
        self.print(value);
        self
    }

    /// Appends the characters of `text` from `start` to `end` (not included).
    pub fn append_int_int(
        &self,
        text: &String,
        start: i32,
        end: i32,
    ) -> Result<&PrintStream<O>, IndexOutOfBoundsException> {
        if start < 0 || start > end || end > text.length() {
            return Err(IndexOutOfBoundsException::new(
                "PrintStream::append: range not in the text",
            ));
        }
        Ok(self.append(text.substring_int(start, end)))
    }

    pub fn print(&self, value: impl _Appended) {
        let text = textOf(value);
        if text.contains(&b'\n') {
            self.withFlush(|stream| writeText(stream, &text));
        } else {
            self.withStream(|stream| writeText(stream, &text));
        }
    }

    /// Prints a value and ends the line. Both are given in one write, so that a file
    /// without buffer gets the whole line at once.
    pub fn println(&self, value: impl _Appended) {
        let mut line = textOf(value);
        line.push(b'\n');
        self.withFlush(|stream| writeText(stream, &line));
    }

    /// The `println` without parameters: ends the line.
    pub fn println_void(&self) {
        self.println("");
    }

    pub fn flush(&self) {
        self.withStream(O::flush);
    }

    /// Closes the wrapped stream.
    pub fn close(&self) {
        let mut content = self.lock();
        if let Some(mut stream) = content.stream.take() {
            content.trouble |= stream.close().is_err();
        }
    }

    /// As Java: flushes the stream when it is open and tells whether any operation on
    /// it failed.
    pub fn checkError(&self) -> bool {
        let mut content = self.lock();
        if let Some(stream) = &mut content.stream {
            let isFlushed = stream.flush().is_ok();
            content.trouble |= !isFlushed;
        }
        content.trouble
    }
}

macro_rules! printStream {
    ($($type:ty),*) => {
        $(
            impl<O: OutputStream> OutputStream for $type {
                fn write(&mut self, value: i32) -> Result<(), IOException> {
                    PrintStream::write(self, value);
                    Ok(())
                }

                fn write_bytes(&mut self, buffer: &[u8], offset: i32, length: i32) -> Result<(), IOException> {
                    PrintStream::write_bytes(self, buffer, offset, length);
                    Ok(())
                }

                fn flush(&mut self) -> Result<(), IOException> {
                    PrintStream::flush(self);
                    Ok(())
                }

                fn close(&mut self) -> Result<(), IOException> {
                    PrintStream::close(self);
                    Ok(())
                }
            }

            impl<O: OutputStream> Flushable for $type {
                fn flush(&mut self) -> Result<(), IOException> {
                    PrintStream::flush(self);
                    Ok(())
                }
            }

            impl<O: OutputStream> Closeable for $type {}

            impl<O: OutputStream> AutoCloseable for $type {
                fn close(&mut self) -> Result<(), IOException> {
                    PrintStream::close(self);
                    Ok(())
                }
            }

            impl<O: OutputStream> Appendable for $type {
                fn append(&mut self, text: &String) -> Result<(), Exception> {
                    PrintStream::append(self, text);
                    Ok(())
                }

                fn append_int_int(&mut self, text: &String, start: i32, end: i32) -> Result<(), Exception> {
                    PrintStream::append_int_int(self, text, start, end)?;
                    Ok(())
                }

                fn append_char(&mut self, ch: u8) -> Result<(), Exception> {
                    PrintStream::append(self, ch);
                    Ok(())
                }

                fn _asFlushable(&mut self) -> Option<&mut dyn Flushable> {
                    Some(self)
                }

                fn _asCloseable(&mut self) -> Option<&mut dyn Closeable> {
                    Some(self)
                }
            }
        )*
    };
}

printStream!(PrintStream<O>, &PrintStream<O>);
