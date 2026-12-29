#ifndef __JAVA_INFLATER_INPUT_STREAM__
#define __JAVA_INFLATER_INPUT_STREAM__

#include "java/io/InputStream.h"
#include "java/util/zip/Inflater.h"

namespace java {

/**
Emulation of `java.util.zip.InflaterInputStream`: gives the bytes that were
compressed in another stream in the format DEFLATE, inside the one of zlib or
as the given `Inflater` says.

C++ port notes:
- The layer has no `FilterInputStream`, the superclass in Java.
- The destructor frees the memory, but does not close the other stream.
- Without zlib (`VITRAL_WITH_ZLIB`), the constructors that make an `Inflater`
  throw `UnsupportedOperationException`.
*/
class InflaterInputStream : public InputStream {
  private:
    /// OWN: deleted in the destructor; null when the caller gave one.
    Inflater *ownInflater;
    const int bufferSize;
    bool closed;
    bool endReached;

    InflaterInputStream(const InflaterInputStream &other);
    InflaterInputStream &operator=(const InflaterInputStream &other);

  protected:
    static const int DEFAULT_SIZE = 512;

    /// BORROW: stream of the caller; must outlive this one, which closes it but never deletes it.
    InputStream *inputRef;
    /// BORROW: the one of the caller, that must outlive this object, or `ownInflater`; never deleted by it.
    Inflater *inflaterRef;
    /// OWN: the compressed bytes that were read; deleted in the destructor.
    unsigned char *buffer;
    /// How many bytes `buffer` has
    int bufferLength;

    /// For the subclasses that have an inflater of their own
    /// BORROW: `inputRef`: stream of the caller; must outlive this one; never deleted here.
    InflaterInputStream(InputStream *inputRef, bool nowrap, int size);

    /// @throws IOException when this stream is closed
    void
    ensureOpen() const;

    /**
    Reads more compressed bytes and gives them to the inflater
    @throws EOFException when the other stream has no more
    */
    virtual void
    fill();

  public:
    /**
    Data in the format of zlib
    @throws NullPointerException without a stream
    */
    /// BORROW: `inputRef`: stream of the caller; must outlive this one; never deleted here.
    explicit InflaterInputStream(InputStream *inputRef);

    /// The caller ends the inflater: `close` does not
    /// BORROW: `inputRef`, `inflaterRef`: objects of the caller; must outlive this one; never deleted here.
    InflaterInputStream(InputStream *inputRef, Inflater *inflaterRef);

    /**
    @param size how many compressed bytes are read each time
    @throws NullPointerException without a stream or an inflater
    @throws IllegalArgumentException when the size is not positive
    */
    /// BORROW: `inputRef`, `inflaterRef`: objects of the caller; must outlive this one; never deleted here.
    InflaterInputStream(InputStream *inputRef, Inflater *inflaterRef, int size);

    ~InflaterInputStream() override;

    int
    read() override;

    /**
    @return the number of bytes given, or -1 after the end of the compressed
    data, or when they need a dictionary
    @throws EOFException when the other stream ends before the compressed data
    @throws ZipException when the data are damaged
    @throws IOException when this stream is closed
    */
    /// BORROW: `bufferRef`: valid during the call; never deleted here.
    int
    read(unsigned char *bufferRef, int offset, int length) override;

    /// @return 0 after the end was found, or 1
    int
    available() override;

    /// @throws IllegalArgumentException when the count is negative
    long
    skip(long count) override;

    /// Closes also the other stream
    void
    close() override;

    /// @return false: `mark` does nothing
    virtual bool
    markSupported() const;

    virtual void
    mark(int readAheadLimit);

    /// @throws IOException always
    virtual void
    reset();
};

}

#endif
