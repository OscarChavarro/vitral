#ifndef __JAVA_GZIP_INPUT_STREAM__
#define __JAVA_GZIP_INPUT_STREAM__

#include "java/io/InputStream.h"

namespace java {

class _GzipInflater;

/**
Emulation of `java.util.zip.GZIPInputStream` over zlib: gives the bytes
compressed in a stream with the GZIP format, one member or several ones.

C++ port note: without zlib (`VITRAL_WITH_ZLIB`), the constructor throws
`UnsupportedOperationException`.
*/
class GZIPInputStream : public InputStream {
  private:
    /// BORROW: stream of the caller, null once closed; must outlive this one; never deleted here.
    InputStream *inputRef;
    /// OWN: deleted in the destructor, or in the constructor when it throws.
    _GzipInflater *inflater;
    bool ended;

    GZIPInputStream(const GZIPInputStream &other);
    GZIPInputStream &operator=(const GZIPInputStream &other);

    void
    requireOpen() const;

  public:
    /**
    Reads the header of the first member.
    @throws EOFException when the stream ends in it
    @throws ZipException when it is not the one of the GZIP format
    */
    /// BORROW: `inputRef`: stream of the caller; must outlive this one; never deleted here.
    explicit GZIPInputStream(InputStream *inputRef);
    ~GZIPInputStream() override;

    int
    read() override;

    /**
    @throws EOFException when the stream ends inside a member
    @throws ZipException when the data are damaged
    @throws IOException when this stream is closed
    */
    /// BORROW: `bufferRef`: valid during the call; never deleted here.
    int
    read(unsigned char *bufferRef, int offset, int length) override;

    /**
    @return 0 after the end was found, or 1
    */
    int
    available() override;

    /**
    Closes also the other stream.
    */
    void
    close() override;

    void
    dispose() override;
};

}

#endif
