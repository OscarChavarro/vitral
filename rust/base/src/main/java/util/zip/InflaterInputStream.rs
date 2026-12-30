use std::borrow::BorrowMut;

use crate::java::io::{EOFException, IOException, InputStream};
use crate::java::lang::{Exception, IllegalArgumentException, NullPointerException, ThrowableType};
use crate::java::util::zip::{DataFormatException, Inflater, ZipException};

/// Emulation of `java.util.zip.InflaterInputStream`: gives the bytes that were
/// compressed in another stream in the format DEFLATE, inside the one of zlib or as
/// the given `Inflater` says.
///
/// Rust port notes:
/// - The layer has no `FilterInputStream`, the superclass in Java.
/// - `F` is the inflater: its own one, or `&mut Inflater` for the one of the caller.
/// - Dropping it frees the memory, but does not close the other stream.
/// - `GZIPInputStream` has one of these, as Rust has no subclasses.
pub struct InflaterInputStream<I, F = Inflater> {
    ownsInflater: bool,
    closed: bool,
    endReached: bool,
    input: I,
    inflater: F,
    /// The compressed bytes that were read
    buffer: Vec<u8>,
    /// How many bytes `buffer` has
    bufferLength: usize,
}

const DEFAULT_SIZE: i32 = 512;

impl<I: InputStream> InflaterInputStream<I> {
    /// Data in the format of zlib.
    pub fn new(input: I) -> InflaterInputStream<I> {
        InflaterInputStream::make(input, Inflater::new(), DEFAULT_SIZE, true)
    }

    /// Internal to `GZIPInputStream`: data without the format of zlib.
    pub fn _new_nowrap(input: I) -> InflaterInputStream<I> {
        InflaterInputStream::make(input, Inflater::new_bool(true), DEFAULT_SIZE, true)
    }

    /// Internal to `GZIPInputStream`: as `_new_nowrap`, with the size of
    /// `new_Inflater_int`.
    pub fn _new_nowrap_int(input: I, size: i32) -> Result<InflaterInputStream<I>, IllegalArgumentException> {
        checkSize(size)?;
        Ok(InflaterInputStream::make(input, Inflater::new_bool(true), size, true))
    }
}

fn checkSize(size: i32) -> Result<(), IllegalArgumentException> {
    if size <= 0 {
        return Err(IllegalArgumentException::new("buffer size <= 0"));
    }
    Ok(())
}

impl<I: InputStream, F: BorrowMut<Inflater>> InflaterInputStream<I, F> {
    fn make(input: I, inflater: F, size: i32, ownsInflater: bool) -> InflaterInputStream<I, F> {
        InflaterInputStream {
            ownsInflater,
            closed: false,
            endReached: false,
            input,
            inflater,
            buffer: vec![0; size as usize],
            bufferLength: 0,
        }
    }

    /// The caller ends the inflater: `close` does not.
    pub fn new_Inflater(input: I, inflater: F) -> InflaterInputStream<I, F> {
        InflaterInputStream::make(input, inflater, DEFAULT_SIZE, false)
    }

    /// `size`: how many compressed bytes are read each time; an error when it is not
    /// positive.
    pub fn new_Inflater_int(
        input: I,
        inflater: F,
        size: i32,
    ) -> Result<InflaterInputStream<I, F>, IllegalArgumentException> {
        checkSize(size)?;
        Ok(InflaterInputStream::make(input, inflater, size, false))
    }

    /// Internal to `GZIPInputStream`: the other stream.
    pub fn _getInput(&mut self) -> &mut I {
        &mut self.input
    }

    /// Internal to `GZIPInputStream`.
    pub fn _getInflater(&mut self) -> &mut Inflater {
        self.inflater.borrow_mut()
    }

    /// Internal to `GZIPInputStream`: the last compressed bytes that were read.
    pub fn _getBuffer(&self) -> &[u8] {
        &self.buffer[..self.bufferLength]
    }

    /// Internal to `GZIPInputStream`: starts the inflater again with the last
    /// `leftover` bytes of the buffer.
    pub fn _restart(&mut self, leftover: usize) -> Result<(), NullPointerException> {
        let inflater = self.inflater.borrow_mut();
        inflater.reset()?;
        inflater.setInput(&self.buffer[self.bufferLength - leftover..self.bufferLength]);
        Ok(())
    }

    /// Internal to `GZIPInputStream`.
    pub fn _setEndReached(&mut self) {
        self.endReached = true;
    }

    /// An error when this stream is closed.
    pub fn _ensureOpen(&self) -> Result<(), IOException> {
        if self.closed {
            return Err(IOException::new("Stream closed"));
        }
        Ok(())
    }

    /// Reads more compressed bytes and gives them to the inflater. The error is
    /// `EOFException` when the other stream has no more.
    fn fill(&mut self) -> Result<(), IOException> {
        self._ensureOpen()?;
        let size = self.buffer.len() as i32;
        let count = self.input.read_bytes(&mut self.buffer, 0, size)?;
        self.bufferLength = count.max(0) as usize;
        if count < 0 {
            return Err(EOFException::new("Unexpected end of ZLIB input stream").into());
        }
        self.inflater.borrow_mut().setInput(&self.buffer[..self.bufferLength]);
        Ok(())
    }

    pub fn read(&mut self) -> Result<i32, IOException> {
        let mut value = [0];
        Ok(if self.read_bytes(&mut value, 0, 1)? == -1 {
            -1
        } else {
            i32::from(value[0])
        })
    }

    /// Gives the number of bytes read, or -1 after the end of the compressed data, or
    /// when they need a dictionary. The error is `EOFException` when the other stream
    /// ends before the compressed data, `ZipException` when the data are damaged, and
    /// `IOException` when this stream is closed.
    pub fn read_bytes(&mut self, buffer: &mut [u8], offset: i32, length: i32) -> Result<i32, IOException> {
        self._ensureOpen()?;
        let output = &mut buffer[offset as usize..(offset + length) as usize];
        if output.is_empty() {
            return Ok(0);
        }
        loop {
            let inflater = self.inflater.borrow_mut();
            let count = inflater.inflate(output).map_err(toIOException)?;
            if count > 0 {
                return Ok(count);
            }
            if inflater.finished() || inflater.needsDictionary() {
                self.endReached = true;
                return Ok(-1);
            }
            if inflater.needsInput() {
                self.fill()?;
            }
        }
    }

    /// 0 after the end was found, or 1.
    pub fn available(&mut self) -> Result<i32, IOException> {
        self._ensureOpen()?;
        self.endReached = self.endReached || self.inflater.borrow_mut().finished();
        Ok(i32::from(!self.endReached))
    }

    /// The error is `IllegalArgumentException` when the count is negative, or
    /// `IOException`.
    pub fn skip(&mut self, count: i64) -> Result<i64, Exception> {
        _checkSkipLength(count)?;
        self._ensureOpen()?;
        let (skipped, isAtEnd) = _discard(self, count)?;
        self.endReached |= isAtEnd;
        Ok(skipped)
    }

    /// Closes also the other stream.
    pub fn close(&mut self) -> Result<(), IOException> {
        if self.closed {
            return Ok(());
        }
        if self.ownsInflater {
            self.inflater.borrow_mut().end();
        }
        self.input.close()?;
        self.closed = true;
        Ok(())
    }

    /// False: `mark` does nothing.
    pub fn markSupported(&self) -> bool {
        false
    }

    pub fn mark(&mut self, _readAheadLimit: i32) {}

    /// Always an error.
    pub fn reset(&mut self) -> Result<(), IOException> {
        Err(IOException::new("mark/reset not supported"))
    }
}

/// Internal to the `InputStream.skip` of this package: panics when the count was
/// negative.
pub fn _asIOException(problem: Exception) -> IOException {
    problem
        .cast::<IOException>()
        .unwrap_or_else(|problem| panic!("{problem}"))
}

/// Internal to the `skip` of this package.
pub fn _checkSkipLength(count: i64) -> Result<(), IllegalArgumentException> {
    if count < 0 {
        return Err(IllegalArgumentException::new("negative skip length"));
    }
    Ok(())
}

/// Internal to the `skip` of this package: reads up to `count` bytes. Gives how many
/// there were, and whether the end was found.
pub fn _discard(stream: &mut impl InputStream, count: i64) -> Result<(i64, bool), IOException> {
    let mut discarded = [0; DEFAULT_SIZE as usize];
    // As Java, which counts them with an int
    let total = count.min(i64::from(i32::MAX));
    let mut skipped = 0;
    while skipped < total {
        let wanted = (total - skipped).min(i64::from(DEFAULT_SIZE));
        let given = stream.read_bytes(&mut discarded, 0, wanted as i32)?;
        if given == -1 {
            return Ok((skipped, true));
        }
        skipped += i64::from(given);
    }
    Ok((skipped, false))
}

/// The exception of a stream for the one of the inflater: damaged data, or an
/// inflater that was ended (there, Java throws its `NullPointerException`).
fn toIOException(problem: Exception) -> IOException {
    match problem.cast::<DataFormatException>() {
        Ok(problem) if problem.getMessage().isEmpty() => ZipException::new("Invalid ZLIB data format").into(),
        Ok(problem) => ZipException::new(problem.getMessage()).into(),
        Err(problem) => IOException::new(problem.getMessage()),
    }
}

impl<I: InputStream, F: BorrowMut<Inflater>> InputStream for InflaterInputStream<I, F> {
    fn read(&mut self) -> Result<i32, IOException> {
        InflaterInputStream::read(self)
    }

    fn read_bytes(&mut self, buffer: &mut [u8], offset: i32, length: i32) -> Result<i32, IOException> {
        InflaterInputStream::read_bytes(self, buffer, offset, length)
    }

    fn close(&mut self) -> Result<(), IOException> {
        InflaterInputStream::close(self)
    }

    /// Panics when the count is negative.
    fn skip(&mut self, count: i64) -> Result<i64, IOException> {
        InflaterInputStream::skip(self, count).map_err(_asIOException)
    }

    fn available(&mut self) -> Result<i32, IOException> {
        InflaterInputStream::available(self)
    }
}
