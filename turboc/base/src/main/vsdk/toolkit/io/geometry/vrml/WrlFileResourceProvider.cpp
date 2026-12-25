#include "vsdk/toolkit/common/VSDK.h"
#include "java/io/File.h"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/GzipPersistenceElement.h"
#include "vsdk/toolkit/io/geometry/vrml/WrlFileResourceProvider.h"
#include "vsdk/toolkit/io/image/ImagePersistence.h"
#include "vsdk/toolkit/media/image/RGBAImageUncompressed.h"

String
WrlFileResourceProvider::pathOf(const String &url)
{
    if ( url.startsWith("file://") ) {
        return url.substring(7);
    }
    if ( url.startsWith("file:") ) {
        return url.substring(5);
    }
    // A scheme is two or more letters before ':'; one letter is a drive (C:)
    int colon = url.indexOf(':');
    if ( colon > 1 ) {
        BOOLEAN scheme = TRUE;
        for ( int i = 0; i < colon && scheme; i++ ) {
            char c = url.charAt(i);
            scheme = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (i > 0 && ((c >= '0' && c <= '9') ||
                c == '+' || c == '-' || c == '.'));
        }
        if ( scheme ) {
            return String();
        }
    }
    return url;
}

PersistenceElement *
WrlFileResourceProvider::open(const String &url)
{
    String path = pathOf(url);
    if ( path.isEmpty() ) {
        return NULL;
    }
    /// OWN: deleted in this function, handed to `compressed`, returned to the caller.
    FilePersistenceElement *file = FilePersistenceElement::open(path.c_str(), FilePersistenceElement::OPEN_READ);
    if ( file == NULL || !GzipPersistenceElement::startsWithGzipMagic(file) ) {
        return file;
    }
    // nullptr (the file closed) when this build has no zlib
    return GzipPersistenceElement::of(file);
}

Image *
WrlFileResourceProvider::readImage(const String &url)
{
    String path = pathOf(url);
    if ( path.isEmpty() || !File(path.c_str()).exists() ) {
        return NULL;
    }
    return ImagePersistence::importRGBA(File(path.c_str()));
}
