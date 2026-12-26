#include "jackson/databind/ObjectMapper.h"
#include "java/io/EOFException.h"
#include "java/io/ObjectInputStream.h"
#include "java/lang/String.h"
#include "java/lang/StringBuilder.h"

ObjectInputStream::ObjectInputStream(InputStream *inputRef) : inputRef(inputRef) {
}

ObjectInputStream::~ObjectInputStream() {
}

JsonNode
ObjectInputStream::readObject() {
    StringBuilder line;
    int value = inputRef->read();
    while ( value >= 0 && value != '\n' ) {
        line.append(((char)(value)));
        value = inputRef->read();
    }
    if ( value < 0 && line.length() == 0 ) {
        throw EOFException();
    }
    ObjectMapper mapper;
    JsonNode node = mapper.readTree(line.toString());
    if ( node.isMissingNode() ) {
        throw IOException(String("The object is not JSON: ") + mapper.getReadProblem());
    }
    return node;
}

void
ObjectInputStream::close() {
    inputRef->close();
}
