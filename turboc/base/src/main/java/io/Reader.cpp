#include "java/io/Reader.h"

Reader::~Reader() {
}

int
Reader::read() {
    char c;
    return read(&c, 0, 1) == -1 ? -1 : ((int)((unsigned char)(c)));
}
