#ifndef __DATA_OUTPUT_STREAM__
#define __DATA_OUTPUT_STREAM__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/io/OutputStream.h"

/**
Emulation of `java.io.DataOutputStream`: writes the primitive values of Java,
big endian, to another stream.
*/
class DataOutputStream : public OutputStream {
  private:
    /// BORROW: stream of the caller; must outlive this one; closed in `close`, never deleted here.
    OutputStream *outputRef;
    BOOLEAN closed;

    DataOutputStream(const DataOutputStream &other);
    DataOutputStream &operator=(const DataOutputStream &other);

  public:
    /// BORROW: `outputRef`: stream of the caller; must outlive this one; never deleted here.
    explicit DataOutputStream(OutputStream *outputRef);
    ~DataOutputStream();

    void
    write(int value);

    /// BORROW: `bufferRef`: valid during the call; never deleted here.
    void
    write(const unsigned char *bufferRef, int offset, int length);

    /**
    Writes the 8 lowest bits of the value.
    */
    void
    writeByte(int value);

    void
    writeBoolean(BOOLEAN value);

    void
    writeInt(long value);

    void
    writeLong(long long value);

    void
    flush();

    /**
    Closes also the other stream, even when it can not be flushed.
    */
    void
    close();
};

#endif
