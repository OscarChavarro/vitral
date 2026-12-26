#ifndef __JAVA_OBJECT_INPUT_STREAM__
#define __JAVA_OBJECT_INPUT_STREAM__

#include "jackson/databind/JsonNode.h"
#include "java/io/InputStream.h"

namespace java {

/**
Emulation of `java.io.ObjectInputStream` for portable values: reads the objects
written by the `ObjectOutputStream` of this port or of the TypeScript one, a
tree of JSON values in each line.
*/
class ObjectInputStream {
  private:
    /// BORROW: stream of the caller; must outlive this one; closed in `close`, never deleted here.
    InputStream *inputRef;

    ObjectInputStream(const ObjectInputStream &other);
    ObjectInputStream &operator=(const ObjectInputStream &other);

  public:
    /// BORROW: `inputRef`: stream of the caller; must outlive this one; never deleted here.
    explicit ObjectInputStream(InputStream *inputRef);
    ~ObjectInputStream();

    /**
    @throws EOFException when there are no more objects
    @throws IOException when the next one is not JSON
    */
    jackson::databind::JsonNode
    readObject();

    /**
    Closes also the other stream.
    */
    void
    close();
};

}

#endif
