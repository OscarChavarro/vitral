#ifndef __OUTPUT_STREAM__
#define __OUTPUT_STREAM__

#include "java/io/Closeable.h"
#include "java/io/Flushable.h"

namespace java {

class OutputStream : public Closeable, public Flushable {
  public:
    virtual void write(int value) = 0;
    /// BORROW: `bufferRef`: valid during the call; never deleted here.
    virtual void write(const unsigned char *bufferRef, int offset, int length) = 0;
    void flush() override = 0;
    void close() override = 0;
    virtual void dispose() {}
    ~OutputStream() override {}
};

}

#endif
