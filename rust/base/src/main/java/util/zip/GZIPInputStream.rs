use crate::java::io::{EOFException, IOException, InputStream};
use crate::java::lang::{Exception, NullPointerException, ThrowableType};
use crate::java::util::zip::{_asIOException, _checkSkipLength, _discard, CRC32, InflaterInputStream, ZipException};

// The bits of the flags of a header
const HEADER_CHECKSUM: i32 = 2;
const EXTRA_FIELD: i32 = 4;
const FILE_NAME: i32 = 8;
const COMMENT: i32 = 16;
/// The trailer of a member, and the smallest header and trailer of another one
const SMALLEST_REST: i32 = 26;

/// Emulation of `java.util.zip.GZIPInputStream`: gives the bytes compressed in a
/// stream with the GZIP format (RFC 1952), one member or several ones.
///
/// Rust port note: its superclass `InflaterInputStream` is an attribute.
pub struct GZIPInputStream<I> {
    superclass: InflaterInputStream<I>,
    /// How many of the last bytes of the buffer go before the ones of the other
    /// stream, for the trailer of a member and the header of the next one
    leftover: usize,
    /// Of the bytes given of the current member
    crc: CRC32,
    /// The end of the last member was found
    eos: bool,
}

impl<I: InputStream> GZIPInputStream<I> {
    pub const GZIP_MAGIC: i32 = 0x8b1f;

    /// Reads the header of the first member. The error is `EOFException` when the
    /// stream ends in it, and `ZipException` when it is not the one of the GZIP
    /// format.
    pub fn new(input: I) -> Result<GZIPInputStream<I>, IOException> {
        GZIPInputStream::start(InflaterInputStream::_new_nowrap(input))
    }

    /// `size`: how many compressed bytes are read each time; the error is
    /// `IllegalArgumentException` when it is not positive, or one of `new`.
    pub fn new_int(input: I, size: i32) -> Result<GZIPInputStream<I>, Exception> {
        Ok(GZIPInputStream::start(InflaterInputStream::_new_nowrap_int(
            input, size,
        )?)?)
    }

    fn start(superclass: InflaterInputStream<I>) -> Result<GZIPInputStream<I>, IOException> {
        let mut stream = GZIPInputStream {
            superclass,
            leftover: 0,
            crc: CRC32::new(),
            eos: false,
        };
        stream.readHeader()?;
        Ok(stream)
    }

    fn nextByte(&mut self) -> Result<i32, IOException> {
        if self.leftover > 0 {
            let buffer = self.superclass._getBuffer();
            let value = buffer[buffer.len() - self.leftover];
            self.leftover -= 1;
            return Ok(i32::from(value));
        }
        let value = self.superclass._getInput().read()?;
        if value == -1 {
            return Err(EOFException::default().into());
        }
        Ok(value)
    }

    fn nextShort(&mut self) -> Result<i32, IOException> {
        let low = self.nextByte()?;
        Ok(self.nextByte()? << 8 | low)
    }

    fn nextNumber(&mut self) -> Result<i64, IOException> {
        let low = i64::from(self.nextShort()?);
        Ok(i64::from(self.nextShort()?) << 16 | low)
    }

    fn nextHeaderByte(&mut self) -> Result<i32, IOException> {
        let value = self.nextByte()?;
        self.crc.update(value);
        Ok(value)
    }

    fn nextHeaderShort(&mut self) -> Result<i32, IOException> {
        let low = self.nextHeaderByte()?;
        Ok(self.nextHeaderByte()? << 8 | low)
    }

    fn readHeader(&mut self) -> Result<(), IOException> {
        self.crc.reset();
        if self.nextHeaderShort()? != GZIPInputStream::<I>::GZIP_MAGIC {
            return Err(ZipException::new("Not in GZIP format").into());
        }
        if self.nextHeaderByte()? != 8 {
            return Err(ZipException::new("Unsupported compression method").into());
        }
        let flags = self.nextHeaderByte()?;
        // Time, extra flags and operating system
        for _ in 0..6 {
            self.nextHeaderByte()?;
        }
        if flags & EXTRA_FIELD != 0 {
            for _ in 0..self.nextHeaderShort()? {
                self.nextHeaderByte()?;
            }
        }
        // Both end with a zero
        for flag in [FILE_NAME, COMMENT] {
            while flags & flag != 0 && self.nextHeaderByte()? != 0 {}
        }
        if flags & HEADER_CHECKSUM != 0 {
            let expected = (self.crc.getValue() & 0xFFFF) as i32;
            if self.nextShort()? != expected {
                return Err(ZipException::new("Corrupt GZIP header").into());
            }
        }
        self.crc.reset();
        Ok(())
    }

    /// Checks the end of a member. True when no other one follows; other bytes are
    /// ignored, as in Java.
    fn readTrailer(&mut self) -> Result<bool, IOException> {
        let remaining = self.superclass._getInflater().getRemaining();
        self.leftover = remaining as usize;
        let size = self
            .superclass
            ._getInflater()
            .getBytesWritten()
            .map_err(closedInflater)?;
        // The checksum and the size, modulo 2^32
        if self.nextNumber()? != self.crc.getValue() || self.nextNumber()? != size & 0xFFFFFFFF {
            return Err(ZipException::new("Corrupt GZIP trailer").into());
        }
        if self.superclass._getInput().available()? <= 0 && remaining <= SMALLEST_REST {
            return Ok(true);
        }
        if self.readHeader().is_err() {
            return Ok(true);
        }
        self.superclass
            ._restart(std::mem::take(&mut self.leftover))
            .map_err(closedInflater)?;
        Ok(false)
    }

    pub fn read(&mut self) -> Result<i32, IOException> {
        let mut value = [0];
        Ok(if self.read_bytes(&mut value, 0, 1)? == -1 {
            -1
        } else {
            i32::from(value[0])
        })
    }

    /// The error is `EOFException` when the stream ends inside a member,
    /// `ZipException` when the data are damaged, and `IOException` when this stream
    /// is closed.
    pub fn read_bytes(&mut self, buffer: &mut [u8], offset: i32, length: i32) -> Result<i32, IOException> {
        self.superclass._ensureOpen()?;
        while !self.eos {
            let count = self.superclass.read_bytes(buffer, offset, length)?;
            if count != -1 {
                self.crc
                    .update_array(&buffer[offset as usize..(offset + count) as usize]);
                return Ok(count);
            }
            self.eos = self.readTrailer()?;
        }
        Ok(-1)
    }

    pub fn available(&mut self) -> Result<i32, IOException> {
        self.superclass.available()
    }

    /// As `InflaterInputStream.skip`.
    pub fn skip(&mut self, count: i64) -> Result<i64, Exception> {
        _checkSkipLength(count)?;
        self.superclass._ensureOpen()?;
        let (skipped, isAtEnd) = _discard(self, count)?;
        if isAtEnd {
            self.superclass._setEndReached();
        }
        Ok(skipped)
    }

    /// Closes also the other stream.
    pub fn close(&mut self) -> Result<(), IOException> {
        self.superclass.close()?;
        self.eos = true;
        Ok(())
    }

    /// False: `mark` does nothing.
    pub fn markSupported(&self) -> bool {
        self.superclass.markSupported()
    }

    pub fn mark(&mut self, readAheadLimit: i32) {
        self.superclass.mark(readAheadLimit);
    }

    /// Always an error.
    pub fn reset(&mut self) -> Result<(), IOException> {
        self.superclass.reset()
    }
}

/// The inflater is ended only by a `close` that failed, whose stream is not closed.
fn closedInflater(problem: NullPointerException) -> IOException {
    IOException::new(problem.getMessage())
}

impl<I: InputStream> InputStream for GZIPInputStream<I> {
    fn read(&mut self) -> Result<i32, IOException> {
        GZIPInputStream::read(self)
    }

    fn read_bytes(&mut self, buffer: &mut [u8], offset: i32, length: i32) -> Result<i32, IOException> {
        GZIPInputStream::read_bytes(self, buffer, offset, length)
    }

    fn close(&mut self) -> Result<(), IOException> {
        GZIPInputStream::close(self)
    }

    /// Panics when the count is negative.
    fn skip(&mut self, count: i64) -> Result<i64, IOException> {
        GZIPInputStream::skip(self, count).map_err(_asIOException)
    }

    fn available(&mut self) -> Result<i32, IOException> {
        GZIPInputStream::available(self)
    }
}
