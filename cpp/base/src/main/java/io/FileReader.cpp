#include "java/io/FileReader.h"
namespace java {

FileReader::FileReader(const File &file):
    stream(file.getPath().c_str())
{
}

FileReader::FileReader(const char *pathRef):
    stream(pathRef)
{
}

FileReader::~FileReader() {
}

int
FileReader::read() {
    return stream.read();
}

int
FileReader::read(char *bufferRef, int offset, int length) {
    return stream.read(reinterpret_cast<unsigned char *>(bufferRef), offset, length);
}

void
FileReader::close() {
    stream.close();
}

}
