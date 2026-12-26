#ifndef __JAVA_OBJECT_OUTPUT_STREAM__
#define __JAVA_OBJECT_OUTPUT_STREAM__

#include "jackson/databind/JsonNode.h"
#include "java/io/OutputStream.h"

namespace java {

/**
Emulation of `java.io.ObjectOutputStream` for portable values.

Deviation from Java: it does not write the binary format of Java, which needs
its classes. As in the TypeScript port, each object is a tree of JSON values,
written in a line; `ObjectInputStream` reads the ones of both ports.
*/
class ObjectOutputStream {
  private:
    /// BORROW: stream of the caller; must outlive this one; closed in `close`, never deleted here.
    OutputStream *outputRef;

    ObjectOutputStream(const ObjectOutputStream &other);
    ObjectOutputStream &operator=(const ObjectOutputStream &other);

  public:
    /// BORROW: `outputRef`: stream of the caller; must outlive this one; never deleted here.
    explicit ObjectOutputStream(OutputStream *outputRef);
    ~ObjectOutputStream();

    void
    writeObject(const jackson::databind::JsonNode &value);

    void
    flush();

    /**
    Closes also the other stream.
    */
    void
    close();
};

}

#endif
