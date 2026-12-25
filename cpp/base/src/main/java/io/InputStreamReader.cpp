#include "java/io/InputStreamReader.h"
namespace java {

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
InputStreamReader::read(char *bufferRef, int offset, int length) {
    return source.read(reinterpret_cast<unsigned char *>(bufferRef), offset, length);
}

void
InputStreamReader::close() {
    source.close();
}

}
