use std::ops::Range;

use crate::java::lang::{
    ArrayIndexOutOfBoundsException, Exception, IllegalArgumentException, NullPointerException, RuntimeException,
};
use crate::java::nio::ByteBuffer;
use crate::java::util::zip::{_InflateDecoder, _InflateStatus, _rangeOf, DataFormatException};

/// Emulation of `java.util.zip.Inflater`: decompresses data in the format DEFLATE
/// (RFC 1951), inside the one of zlib (RFC 1950) or alone. The input is given in
/// pieces of any size, and the output is taken in pieces of any size too:
///
/// ```text
/// let mut inflater = Inflater::new();
/// inflater.setInput(&compressed);
/// let count = inflater.inflate(&mut result)?;
/// inflater.end();
/// ```
///
/// `inflate` gives 0 bytes when it needs more input (`needsInput`), when it needs a
/// dictionary (`needsDictionary`) or after the end (`finished`).
///
/// Rust port notes:
/// - `_InflateDecoder` takes the place of the library zlib of C++.
/// - The input is copied, so that the array of the caller is free after
///   `setInput`. So the position of an input buffer goes to its limit at once, and not as
///   its bytes are used: the ones that were not used are `getRemaining`.
pub struct Inflater {
    /// `None` after `end`
    stream: Option<Box<_InflateDecoder>>,
    input: Vec<u8>,
    inputPosition: usize,
    ended: bool,
    dictionaryNeeded: bool,
    bytesRead: i64,
    bytesWritten: i64,
}

impl Inflater {
    /// Data in the format of zlib (RFC 1950).
    pub fn new() -> Inflater {
        Inflater::new_bool(false)
    }

    /// `nowrap`: true for data without the header and the checksum of zlib, as the
    /// ones inside the formats GZIP and ZIP.
    pub fn new_bool(nowrap: bool) -> Inflater {
        Inflater {
            stream: Some(Box::new(_InflateDecoder::new(nowrap))),
            input: Vec::new(),
            inputPosition: 0,
            ended: false,
            dictionaryNeeded: false,
            bytesRead: 0,
            bytesWritten: 0,
        }
    }

    fn ensureOpen(&self) -> Result<&_InflateDecoder, NullPointerException> {
        self.stream.as_deref().ok_or_else(closedException)
    }

    /// Gives the next compressed bytes, when `needsInput`.
    pub fn setInput(&mut self, input: &[u8]) {
        self.input.clear();
        self.input.extend_from_slice(input);
        self.inputPosition = 0;
    }

    /// The `length` bytes of `input` from `offset`; an error when they are not in
    /// it.
    pub fn setInput_int_int(
        &mut self,
        input: &[u8],
        offset: i32,
        length: i32,
    ) -> Result<(), ArrayIndexOutOfBoundsException> {
        self.setInput(&input[_rangeOf(input.len(), offset, length)?]);
        Ok(())
    }

    /// The bytes that remain in the buffer, whose position goes to its limit.
    pub fn setInput_ByteBuffer(&mut self, input: &mut ByteBuffer) {
        self.setInput(&input.array()[remainingOf(input)]);
        skip(input, input.remaining());
    }

    /// Gives the bytes that the compressor had as dictionary, when
    /// `needsDictionary`; `getAdler` tells which one it is. The error is
    /// `IllegalArgumentException` when it is not that one, or when no dictionary is
    /// needed, and `NullPointerException` after `end`.
    pub fn setDictionary(&mut self, dictionary: &[u8]) -> Result<(), RuntimeException> {
        let stream = self.stream.as_deref_mut().ok_or_else(closedException)?;
        if !stream.setDictionary(dictionary) {
            return Err(IllegalArgumentException::new(stream.getMessage()).into());
        }
        self.dictionaryNeeded = false;
        Ok(())
    }

    /// As `setDictionary`, with the `length` bytes of `dictionary` from `offset`; the
    /// error is `ArrayIndexOutOfBoundsException` when they are not in it.
    pub fn setDictionary_int_int(
        &mut self,
        dictionary: &[u8],
        offset: i32,
        length: i32,
    ) -> Result<(), RuntimeException> {
        self.setDictionary(&dictionary[_rangeOf(dictionary.len(), offset, length)?])
    }

    /// As `setDictionary`, with the bytes that remain in the buffer, whose position goes
    /// to its limit.
    pub fn setDictionary_ByteBuffer(&mut self, dictionary: &mut ByteBuffer) -> Result<(), RuntimeException> {
        self.setDictionary(&dictionary.array()[remainingOf(dictionary)])?;
        skip(dictionary, dictionary.remaining());
        Ok(())
    }

    /// How many bytes of the input were not used, as the ones after the end of the
    /// data.
    pub fn getRemaining(&self) -> i32 {
        (self.input.len() - self.inputPosition) as i32
    }

    pub fn needsInput(&self) -> bool {
        self.getRemaining() == 0
    }

    pub fn needsDictionary(&self) -> bool {
        self.dictionaryNeeded
    }

    /// True after the end of the compressed data.
    pub fn finished(&self) -> bool {
        self.ended
    }

    /// Gives the number of bytes written to `output`. The error is
    /// `DataFormatException` when the data are damaged, and `NullPointerException`
    /// after `end`.
    pub fn inflate(&mut self, output: &mut [u8]) -> Result<i32, Exception> {
        let stream = self.stream.as_deref_mut().ok_or_else(closedException)?;
        let (status, used, written) = stream.decode(&self.input[self.inputPosition..], output);
        // Also of damaged data, as in Java
        self.inputPosition += used;
        self.bytesRead += used as i64;
        self.bytesWritten += written as i64;
        match status {
            _InflateStatus::Ended => self.ended = true,
            _InflateStatus::DictionaryNeeded => self.dictionaryNeeded = true,
            _InflateStatus::Paused => {}
            _InflateStatus::Damaged => return Err(DataFormatException::new(stream.getMessage()).into()),
        }
        Ok(written as i32)
    }

    /// As `inflate`, to the `length` bytes of `output` from `offset`; the error is
    /// `ArrayIndexOutOfBoundsException` when they are not in it.
    pub fn inflate_int_int(&mut self, output: &mut [u8], offset: i32, length: i32) -> Result<i32, Exception> {
        let range = _rangeOf(output.len(), offset, length)?;
        self.inflate(&mut output[range])
    }

    /// As `inflate`, to what remains in the buffer, and advances its position, also over the
    /// bytes before the damaged ones.
    pub fn inflate_ByteBuffer(&mut self, output: &mut ByteBuffer) -> Result<i32, Exception> {
        let before = self.bytesWritten;
        let range = remainingOf(output);
        let result = self.inflate(&mut output.array_mut()[range]);
        skip(output, (self.bytesWritten - before) as i32);
        result
    }

    /// The ADLER-32 of the bytes given, or the one of the dictionary that is needed.
    pub fn getAdler(&self) -> Result<i32, NullPointerException> {
        Ok(self.ensureOpen()?.getAdler() as i32)
    }

    /// `getBytesRead`, for less than 2 GB.
    pub fn getTotalIn(&self) -> Result<i32, NullPointerException> {
        Ok(self.getBytesRead()? as i32)
    }

    /// How many compressed bytes were used.
    pub fn getBytesRead(&self) -> Result<i64, NullPointerException> {
        self.ensureOpen()?;
        Ok(self.bytesRead)
    }

    /// `getBytesWritten`, for less than 2 GB.
    pub fn getTotalOut(&self) -> Result<i32, NullPointerException> {
        Ok(self.getBytesWritten()? as i32)
    }

    /// How many bytes were given.
    pub fn getBytesWritten(&self) -> Result<i64, NullPointerException> {
        self.ensureOpen()?;
        Ok(self.bytesWritten)
    }

    /// To begin with other data.
    pub fn reset(&mut self) -> Result<(), NullPointerException> {
        self.stream.as_deref_mut().ok_or_else(closedException)?.reset();
        self.input.clear();
        self.inputPosition = 0;
        self.ended = false;
        self.dictionaryNeeded = false;
        self.bytesRead = 0;
        self.bytesWritten = 0;
        Ok(())
    }

    /// Frees the memory of the decoder: the object can not be used any more.
    pub fn end(&mut self) {
        self.stream = None;
        self.input = Vec::new();
        self.inputPosition = 0;
    }
}

/// The place of the bytes that remain in a buffer.
fn remainingOf(buffer: &ByteBuffer) -> Range<usize> {
    buffer.position() as usize..buffer.limit() as usize
}

/// Advances the position of a buffer, at most to its limit.
fn skip(buffer: &mut ByteBuffer, count: i32) {
    let position = buffer.position() + count;
    buffer.position_int(position).expect("The position is in the buffer");
}

fn closedException() -> NullPointerException {
    NullPointerException::new("Inflater has been closed")
}
