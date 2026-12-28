#ifndef __IMAGE_PERSISTENCE_RAW__
#define __IMAGE_PERSISTENCE_RAW__

#include "java/io/File.h"
#include "java/lang/String.h"
#include "vsdk/toolkit/io/PersistenceElement.h"
class Image;

/**
Reads the images that have only the bytes of their pixels (`.raw`), without
their size: gray levels, or red, green and blue, or those three and alpha. The
first row of the file is the top one of the image (y = 0).
*/
class ImagePersistenceRaw {
  private:
    ImagePersistenceRaw();

  public:
    /**
    @param name of the image, for the message
    @param bytesPerPixel 1 for an `IndexedColorImageUncompressed` of gray levels, 2 for a
    `GrayAlphaImageUncompressed`, 3 for a `RGBImageUncompressed`, 4 for a
    `RGBAImageUncompressed`
    */
    /// OWN (return): new object, or null if the data have another size (reported to the `Logger`);
    /// the caller deletes it.
    static Image *importImage(PersistenceElement &element, const java::String &name, int width, int height,
                              int bytesPerPixel);
    /// OWN (return): new object, or null if the file has another size (reported to the `Logger`);
    /// the caller deletes it.
    static Image *importImage(const java::File &file, int width, int height, int bytesPerPixel);
};

#endif
