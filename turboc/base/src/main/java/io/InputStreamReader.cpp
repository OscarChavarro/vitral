#include "java/io/InputStreamReader.h"

InputStreamReader::InputStreamReader(InputStream &source):
    source(source)
{
}

InputStreamReader::~InputStreamReader() {
}

int
InputStreamReader::read() {
    return source.read();
}

int
InputStreamReader::read(char *buffer, int offset, int length) {
    return source.read(((unsigned char *)(buffer)), offset, length);
}

void
InputStreamReader::close() {
    source.close();
}

