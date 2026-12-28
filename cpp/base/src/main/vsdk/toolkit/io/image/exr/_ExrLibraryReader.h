#ifndef __EXR_LIBRARY_READER__
#define __EXR_LIBRARY_READER__

#include "vsdk/toolkit/io/PersistenceElement.h"
class RGBAImageHDRUncompressed;

/**
Reads the OpenEXR pictures with the OpenEXR library, when Vitral is compiled with it (`WITH_OPENEXR`): of any
compression, in rows or in tiles, with channels of 16 or 32 bits, of colors, of grays, or of luminance and two
smaller chroma channels.
*/
class _ExrLibraryReader {
  private:
    static const int LARGEST_SIDE = 16384;

    _ExrLibraryReader();

  public:
    /// @return false if Vitral was compiled without the library: then `readImage` reads nothing
    static bool isAvailable();
    /**
    @param element at the start of the picture
    @param reasonRef gets the message of the library when there is no image
    */
    /// BORROW: `reasonRef`: valid during the call; never deleted here.
    /// OWN (return): new object, or null; the caller deletes it.
    static RGBAImageHDRUncompressed *readImage(
        PersistenceElement &element, const java::String &name, java::String *reasonRef);
};

#endif
