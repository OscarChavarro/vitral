#include "java/io/ObjectOutputStream.h"
#include "java/lang/String.h"
#include "vsdk/toolkit/io/json/JsonWriter.h"

ObjectOutputStream::ObjectOutputStream(OutputStream *outputRef) : outputRef(outputRef) {
}

ObjectOutputStream::~ObjectOutputStream() {
}

void
ObjectOutputStream::writeObject(const JsonNode &value) {
    String line = JsonWriter::toString(value);
    line += "\n";
    outputRef->write(((const unsigned char *)(line.c_str())), 0, line.length());
}

void
ObjectOutputStream::flush() {
    outputRef->flush();
}

void
ObjectOutputStream::close() {
    outputRef->flush();
    outputRef->close();
}
