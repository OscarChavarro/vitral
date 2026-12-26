#include "java/io/FileInputStream.h"
#include "java/lang/IllegalStateException.h"
#include "java/security/SecureRandom.h"

namespace java {

void
SecureRandom::nextBytes(unsigned char *bytesRef, int length)
{
    FileInputStream source("/dev/urandom");
    if ( length > 0 && source.read(bytesRef, 0, length) != length ) {
        throw IllegalStateException("There is no source of random bytes");
    }
}

}
