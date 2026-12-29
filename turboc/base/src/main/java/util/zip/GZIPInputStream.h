#ifndef __GZIP_INPUT_STREAM__
#define __GZIP_INPUT_STREAM__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/zip/CRC32.h"
#include "java/util/zip/InflaterInputStream.h"

/**
Emulation of `java.util.zip.GZIPInputStream`: gives the bytes compressed in a
stream with the GZIP format (RFC 1952), one member or several ones.

C++ port note: without zlib (`VITRAL_WITH_ZLIB`), the constructor throws
`UnsupportedOperationException`. Where a `throw` ends the program
(`VSDK_WITHOUT_EXCEPTIONS`), so do damaged data.
*/
class GZIPInputStream : public InflaterInputStream {
  private:
    // How many of the last bytes of `buffer` go before the ones of the other
    // stream, for the trailer of a member and the header of the next one
    int leftover;

    GZIPInputStream(const GZIPInputStream &other);
    GZIPInputStream &operator=(const GZIPInputStream &other);

    int
    nextByte();

    unsigned int
    nextShort();

    unsigned long
    nextNumber();

    int
    nextHeaderByte();

    void
    readHeader();

    BOOLEAN
    readTrailer();

  protected:
    /// Of the bytes given of the current member
    CRC32 crc;
    /// The end of the last member was found
    BOOLEAN eos;

  public:
    enum { GZIP_MAGIC = 0x8b1f };

    /**
    Reads the header of the first member.
    @throws EOFException when the stream ends in it
    @throws ZipException when it is not the one of the GZIP format
    */
    /// BORROW: `inputRef`: stream of the caller; must outlive this one; never deleted here.
    explicit GZIPInputStream(InputStream *inputRef);

    /**
    @param size how many compressed bytes are read each time
    @throws IllegalArgumentException when the size is not positive
    */
    /// BORROW: `inputRef`: stream of the caller; must outlive this one; never deleted here.
    GZIPInputStream(InputStream *inputRef, int size);

    int
    read();

    /**
    @throws EOFException when the stream ends inside a member
    @throws ZipException when the data are damaged
    @throws IOException when this stream is closed
    */
    /// BORROW: `bufferRef`: valid during the call; never deleted here.
    int
    read(unsigned char *bufferRef, int offset, int length);

    /// Closes also the other stream
    void
    close();
};

#endif
