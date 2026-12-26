#ifndef __JAVA_GZIP_INFLATER__
#define __JAVA_GZIP_INFLATER__

#include <zlib.h>

#include "java/io/InputStream.h"

namespace java {

/**
The members of a stream with the GZIP format (internal to `GZIPInputStream`).
*/
class _GzipInflater {
  private:
    static const int BLOCK = 512;

    /// BORROW: stream of the caller; must outlive this object; never deleted here.
    InputStream *inputRef;
    z_stream stream;
    unsigned char input[BLOCK];
    unsigned long checksum;
    unsigned long count;
    // Checksum of the header being read
    unsigned long headerChecksum;
    // The data of the member ended, and its trailer was not read yet
    bool memberEnded;

    _GzipInflater(const _GzipInflater &other);
    _GzipInflater &operator=(const _GzipInflater &other);

    bool
    fill();

    int
    nextByte();

    int
    nextHeaderByte();

    unsigned long
    nextTrailerNumber();

    void
    readHeader();

    bool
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

}

#endif
