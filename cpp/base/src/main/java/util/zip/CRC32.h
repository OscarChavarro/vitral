#ifndef __JAVA_CRC32__
#define __JAVA_CRC32__

#include "java/util/zip/Checksum.h"

namespace java {

/**
Emulation of `java.util.zip.CRC32`, the checksum of the GZIP and ZIP formats.
It does not need zlib.
*/
class CRC32 : public Checksum {
  private:
    unsigned int crc;

  public:
    CRC32() : crc(0) {}

    void
    update(int value) override;

    /**
    @throws NullPointerException without an array
    @throws ArrayIndexOutOfBoundsException when the offset or the length are
    negative
    */
    /// BORROW: `bytesRef`: valid during the call; never deleted here.
    void
    update(const unsigned char *bytesRef, int offset, int length) override;

    /// The whole array
    /// BORROW: `bytesRef`: valid during the call; never deleted here.
    void
    update(const unsigned char *bytesRef, int length);

    /// @return from 0 to 0xFFFFFFFF
    long long
    getValue() const override;

    void
    reset() override;
};

}

#endif
