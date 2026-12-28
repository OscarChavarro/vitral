#include "vsdk/toolkit/io/image/exr/_ExrLibraryReader.h"

BOOLEAN _ExrLibraryReader::isAvailable()
{
    return FALSE;
}

RGBAImageHDRUncompressed* _ExrLibraryReader::readImage(PersistenceElement&, const String&, String* reasonRef)
{
    *reasonRef = String("The OpenEXR library is unavailable");
    return NULL;
}
