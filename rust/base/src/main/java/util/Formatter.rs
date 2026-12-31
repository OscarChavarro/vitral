use crate::java::io::{Closeable, Flushable, IOException, OutputStream};
use crate::java::lang::{Appendable, AutoCloseable, Exception, String, StringBuilder, ThrowableType};
use crate::java::util::{_CFormatter, _FormatArgument, FormatterClosedException};

/// Port of `java.util.Formatter`, with the formats of C `printf`. As in Java, all the
/// operations but `close` and `ioException` give `FormatterClosedException` after
/// `close`, and a failure of the destination is not an error: `ioException` gives
/// it. Dropping it does not close nor flush the destination.
///
/// Rust port note: `D` is the class of the destination, so `out` gives it without a
/// cast. For one of the caller, give `&mut destination`.
pub struct Formatter<D = StringBuilder> {
    /// `None` once closed
    destination: Option<D>,
    lastException: Option<IOException>,
}

/// Buffered text over a byte stream (internal to `Formatter`): the `BufferedWriter`
/// used by the JDK.
pub struct _StreamAppendable<O> {
    stream: O,
    buffer: StringBuilder,
}

/// The size of the text that is written to the stream without `flush`.
const BUFFER_SIZE: i32 = 8192;

impl<O: OutputStream> _StreamAppendable<O> {
    fn writeBuffer(&mut self) -> Result<(), IOException> {
        let text = std::mem::take(&mut self.buffer).toString();
        if !text.isEmpty() {
            self.stream.write_bytes(text.c_str(), 0, text.length())?;
        }
        Ok(())
    }

    fn writeFullBuffer(&mut self) -> Result<(), Exception> {
        if self.buffer.length() >= BUFFER_SIZE {
            self.writeBuffer()?;
        }
        Ok(())
    }
}

impl<O: OutputStream> Appendable for _StreamAppendable<O> {
    fn append(&mut self, text: &String) -> Result<(), Exception> {
        self.buffer.append(text);
        self.writeFullBuffer()
    }

    fn append_int_int(&mut self, text: &String, start: i32, end: i32) -> Result<(), Exception> {
        self.buffer.append_int_int(text, start, end)?;
        self.writeFullBuffer()
    }

    fn append_char(&mut self, ch: u8) -> Result<(), Exception> {
        self.buffer.append(ch);
        self.writeFullBuffer()
    }

    fn _asFlushable(&mut self) -> Option<&mut dyn Flushable> {
        Some(self)
    }

    fn _asCloseable(&mut self) -> Option<&mut dyn Closeable> {
        Some(self)
    }
}

impl<O: OutputStream> Flushable for _StreamAppendable<O> {
    fn flush(&mut self) -> Result<(), IOException> {
        self.writeBuffer()?;
        self.stream.flush()
    }
}

impl<O: OutputStream> AutoCloseable for _StreamAppendable<O> {
    /// The error is the one of the text, or else the one of closing the stream, or else
    /// the one of its `flush`, as in Java.
    fn close(&mut self) -> Result<(), IOException> {
        let written = self.writeBuffer();
        let flushed = if written.is_ok() { self.stream.flush() } else { Ok(()) };
        let closed = self.stream.close();
        written.and(closed).and(flushed)
    }
}

impl<O: OutputStream> Closeable for _StreamAppendable<O> {}

impl Formatter {
    /// Formats to a new `StringBuilder`.
    pub fn new() -> Formatter {
        Formatter::new_Appendable(StringBuilder::new())
    }
}

impl<O: OutputStream> Formatter<_StreamAppendable<O>> {
    /// The text is written to the stream by `flush` and `close`, or when there is much
    /// of it.
    pub fn new_OutputStream(stream: O) -> Formatter<_StreamAppendable<O>> {
        Formatter::new_Appendable(_StreamAppendable {
            stream,
            buffer: StringBuilder::new(),
        })
    }
}

impl<D: Appendable> Formatter<D> {
    /// Formats to `destination`, as a `StringBuilder` or a `PrintStream`.
    pub fn new_Appendable(destination: D) -> Formatter<D> {
        Formatter {
            destination: Some(destination),
            lastException: None,
        }
    }

    pub fn format(
        &mut self,
        format: impl AsRef<[u8]>,
        arguments: &[&dyn _FormatArgument],
    ) -> Result<&mut Formatter<D>, FormatterClosedException> {
        let text = _CFormatter::toString(format, arguments);
        if let Err(exception) = self.out()?.append(&text) {
            match exception.cast::<IOException>() {
                Ok(exception) => self.lastException = Some(exception),
                Err(exception) => panic!("{exception}"),
            }
        }
        Ok(self)
    }

    /// The destination of the text.
    pub fn out(&mut self) -> Result<&mut D, FormatterClosedException> {
        self.destination.as_mut().ok_or_else(FormatterClosedException::default)
    }

    /// The text of the destination when it is a `StringBuilder`; an empty string for
    /// the others, whose text in Java is the name of their class.
    pub fn toString(&self) -> Result<String, FormatterClosedException> {
        let destination = self
            .destination
            .as_ref()
            .ok_or_else(FormatterClosedException::default)?;
        Ok(destination
            ._asStringBuilder()
            .map_or(String::new(), StringBuilder::toString))
    }

    pub fn flush(&mut self) -> Result<(), FormatterClosedException> {
        if let Some(flushable) = self.out()?._asFlushable()
            && let Err(exception) = flushable.flush()
        {
            self.lastException = Some(exception);
        }
        Ok(())
    }

    /// Closes also the destination, when it is `Closeable`.
    pub fn close(&mut self) {
        if let Some(mut destination) = self.destination.take()
            && let Some(closeable) = destination._asCloseable()
            && let Err(exception) = closeable.close()
        {
            self.lastException = Some(exception);
        }
    }

    /// The last exception of the destination.
    pub fn ioException(&self) -> Option<&IOException> {
        self.lastException.as_ref()
    }
}
