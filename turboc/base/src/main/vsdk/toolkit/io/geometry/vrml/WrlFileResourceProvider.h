#ifndef __WRL_FILE_RESOURCE_PROVIDER__
#define __WRL_FILE_RESOURCE_PROVIDER__

#include "vsdk/toolkit/common/VSDK.h"

#include "java/lang/String.h"
#include "vsdk/toolkit/io/geometry/vrml/WrlResourceProvider.h"

/**
The resources of a VRML document from local files: a URL is a path, with
or without "file:", a file compressed with gzip is inflated by
`GzipPersistenceElement` (when VITRAL is built with zlib), and images are
decoded by `ImagePersistence` (with the formats it was built with). URLs of other schemes ("http:", "urn:")
give nothing.
*/
class WrlFileResourceProvider : public WrlResourceProvider {
  public:
    /// OWN (return): new element, or null when it can not be had; the caller deletes it.
    PersistenceElement *open(const String &url);
    /// OWN (return): new image, or null when it can not be had; the caller deletes it.
    Image *readImage(const String &url);

    /// The local path of a URL, without "file:" or "file://"; an empty text for another scheme
    static String pathOf(const String &url);
};

#endif
