use crate::java::io::{IOException, OutputStream};
use crate::java::lang::String;

/// Emulation of `java.io.PrintWriter` writing text to a byte stream. It stands for
/// `new PrintWriter(new OutputStreamWriter(out, StandardCharsets.UTF_8), autoFlush)`:
/// the strings of the port are UTF-8 bytes. As in Java, it never gives an error: write
/// errors are reported by `checkError`.
pub struct PrintWriter<O: OutputStream> {
    out: O,
    autoFlush: bool,
    error: bool,
}

impl<O: OutputStream> PrintWriter<O> {
    pub fn new(out: O, autoFlush: bool) -> PrintWriter<O> {
        PrintWriter {
            out,
            autoFlush,
            error: false,
        }
    }

    fn remember(&mut self, result: Result<(), IOException>) {
        self.error |= result.is_err();
    }

    pub fn print(&mut self, text: impl AsRef<[u8]>) {
        let text = String::from(text.as_ref());
        let result = self.out.write_bytes(text.c_str(), 0, text.length());
        self.remember(result);
    }

    /// Writes the text and a line separator ("\n"), flushing the stream when auto flush
    /// is enabled.
    pub fn println(&mut self, text: impl AsRef<[u8]>) {
        self.print(text);
        self.print("\n");
        if self.autoFlush {
            self.flush();
        }
    }

    pub fn flush(&mut self) {
        let result = self.out.flush();
        self.remember(result);
    }

    /// Flushes the stream. True if a write failed (i.e. the peer closed the
    /// connection).
    pub fn checkError(&mut self) -> bool {
        self.flush();
        self.error
    }
}
