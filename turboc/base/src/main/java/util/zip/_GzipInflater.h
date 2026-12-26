#ifndef __GZIP_INFLATER__
#define __GZIP_INFLATER__

#include <zlib.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "java/io/InputStream.h"

/**
The members of a stream with the GZIP format (internal to `GZIPInputStream`).
*/
class _GzipInflater {
  private:
    enum { BLOCK = 512 };

    /// BORROW: stream of the caller; must outlive this object; never deleted here.
    InputStream *inputRef;
    z_stream stream;
    unsigned char input[BLOCK];
    unsigned long checksum;
    unsigned long count;
    // Checksum of the header being read
    unsigned long headerChecksum;
    // The data of the member ended, and its trailer was not read yet
    BOOLEAN memberEnded;

    _GzipInflater(const _GzipInflater &other);
    _GzipInflater &operator=(const _GzipInflater &other);

    BOOLEAN
    fill();

    int
    nextByte();

    int
    nextHeaderByte();

    unsigned long
    nextTrailerNumber();

    void
    readHeader();

    BOOLEAN
    readTrailer();

  public:
    /// BORROW: `inputRef`: stream of the caller; must outlive this object; never deleted here.
    explicit _GzipInflater(InputStream *inputRef);
    ~_GzipInflater();

    /**
    @return the bytes given, or -1 at the end of the last member
    */
    /// BORROW: `bufferRef`: valid during the call; never deleted here.
    int
    read(unsigned char *bufferRef, int length);
};

#endif
