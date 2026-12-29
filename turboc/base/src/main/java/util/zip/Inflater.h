#ifndef __INFLATER__
#define __INFLATER__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/nio/ByteBuffer.h"

struct z_stream_s;

/**
Emulation of `java.util.zip.Inflater` over zlib: decompresses data in the
format DEFLATE (RFC 1951), inside the one of zlib (RFC 1950) or alone. The
input is given in pieces of any size, and the output is taken in pieces of any
size too:

    Inflater inflater;
    inflater.setInput(compressed, compressedLength);
    const int count = inflater.inflate(result, resultLength);
    inflater.end();

`inflate` gives 0 bytes when it needs more input (`needsInput`), when it needs
a dictionary (`needsDictionary`) or after the end (`finished`).

C++ port notes:
- An array has no length of its own, so it is a parameter, and only negative
  offsets and lengths are rejected.
- The input is not copied, as in Java: it must be valid until it was used.
- The destructor also does what `end` does.
- The counts of bytes are `long`, which has 32 bits in some platforms.
- An object is for one thread at a time: Java's one has a lock.
- Without zlib (`VITRAL_WITH_ZLIB`), the constructor throws
  `UnsupportedOperationException`. Where a `throw` ends the program
  (`VSDK_WITHOUT_EXCEPTIONS`), so do damaged data.
*/
class Inflater {
  private:
    /// OWN: deleted in `end`, called by the destructor; null after it.
    z_stream_s *stream;
    /// BORROW: array of the caller, or null; must outlive its use as input; never deleted here.
    const unsigned char *inputArrayRef;
    /// BORROW: buffer of the caller, or null with an array; must outlive its use as input; never deleted here.
    ByteBuffer *inputBufferRef;
    int inputPosition;
    int inputLimit;
    BOOLEAN ended;
    BOOLEAN dictionaryNeeded;
    long bytesRead;
    long bytesWritten;

    Inflater(const Inflater &other);
    Inflater &operator=(const Inflater &other);

    void
    ensureOpen() const;

    void
    advanceInput(int count);

  public:
    /// Data in the format of zlib (RFC 1950)
    Inflater();

    /**
    @param nowrap true for data without the header and the checksum of zlib, as
    the ones inside the formats GZIP and ZIP
    */
    explicit Inflater(BOOLEAN nowrap);

    virtual ~Inflater();

    /**
    Gives the next compressed bytes, when `needsInput`
    @throws ArrayIndexOutOfBoundsException when the offset or the length are
    negative
    */
    /// BORROW: `inputRef`: array of the caller; must outlive its use as input; never deleted here.
    void
    setInput(const unsigned char *inputRef, int offset, int length);

    /// BORROW: `inputRef`: array of the caller; must outlive its use as input; never deleted here.
    void
    setInput(const unsigned char *inputRef, int length);

    /**
    The bytes that remain in the buffer; `inflate` advances its position
    @throws NullPointerException without a buffer
    */
    /// BORROW: `inputRef`: buffer of the caller; must outlive its use as input; never deleted here.
    void
    setInput(ByteBuffer *inputRef);

    /**
    Gives the bytes that the compressor had as dictionary, when
    `needsDictionary`; `getAdler` tells which one it is.
    @throws IllegalArgumentException when it is not that one, or when no
    dictionary is needed
    @throws ArrayIndexOutOfBoundsException when the offset or the length are
    negative
    */
    /// BORROW: `dictionaryRef`: valid during the call; never deleted here.
    void
    setDictionary(const unsigned char *dictionaryRef, int offset, int length);

    /// BORROW: `dictionaryRef`: valid during the call; never deleted here.
    void
    setDictionary(const unsigned char *dictionaryRef, int length);

    /// The bytes that remain in the buffer, whose position goes to its limit
    void
    setDictionary(ByteBuffer &dictionary);

    /// @return how many bytes of the input were not used, as the ones after the end of the data
    int
    getRemaining() const;

    BOOLEAN
    needsInput() const;

    BOOLEAN
    needsDictionary() const;

    /// @return true after the end of the compressed data
    BOOLEAN
    finished() const;

    /**
    @return the number of bytes given
    @throws DataFormatException when the data are damaged
    @throws ArrayIndexOutOfBoundsException when the offset or the length are
    negative
    @throws NullPointerException after `end`
    */
    /// BORROW: `outputRef`: valid during the call; never deleted here.
    int
    inflate(unsigned char *outputRef, int offset, int length);

    /// BORROW: `outputRef`: valid during the call; never deleted here.
    int
    inflate(unsigned char *outputRef, int length);

    /// Fills what remains in the buffer, and advances its position
    int
    inflate(ByteBuffer &output);

    /// @return, as Java, a signed number of 32 bits: the ADLER-32 of the bytes given, or the one of the dictionary that is needed
    long
    getAdler() const;

    /// @return `getBytesRead`, for less than 2 GB
    int
    getTotalIn() const;

    /// @return how many compressed bytes were used
    long
    getBytesRead() const;

    /// @return `getBytesWritten`, for less than 2 GB
    int
    getTotalOut() const;

    /// @return how many bytes were given
    long
    getBytesWritten() const;

    /// To begin with other data
    void
    reset();

    /// Frees the memory of zlib: the object can not be used any more
    void
    end();
};

#endif
