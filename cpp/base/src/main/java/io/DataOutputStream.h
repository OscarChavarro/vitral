#ifndef __JAVA_DATA_OUTPUT_STREAM__
#define __JAVA_DATA_OUTPUT_STREAM__

#include "java/io/OutputStream.h"

namespace java {

/**
Emulation of `java.io.DataOutputStream`: writes the primitive values of Java,
big endian, to another stream.
*/
class DataOutputStream : public OutputStream {
  private:
    /// BORROW: stream of the caller; must outlive this one; closed in `close`, never deleted here.
    OutputStream *outputRef;

    DataOutputStream(const DataOutputStream &other);
    DataOutputStream &operator=(const DataOutputStream &other);

  public:
    /// BORROW: `outputRef`: stream of the caller; must outlive this one; never deleted here.
    explicit DataOutputStream(OutputStream *outputRef);
    ~DataOutputStream() override;

    void
    write(int value) override;

    /// BORROW: `bufferRef`: valid during the call; never deleted here.
    void
    write(const unsigned char *bufferRef, int offset, int length) override;

    /**
    Writes the 8 lowest bits of the value.
    */
    void
    writeByte(int value);

    void
    writeBoolean(bool value);

    void
    writeInt(int value);

    void
    writeLong(long long value);

    void
    flush() override;

    /**
    Closes also the other stream.
    */
    void
    close() override;
};

}

#endif
