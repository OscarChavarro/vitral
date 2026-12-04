#ifndef __POLYGON_IMAGE_EXPORTER__
#define __POLYGON_IMAGE_EXPORTER__

#include "java/lang/String.h"

class RGBImageUncompressed;

class ImageExporter {
  public:
    /// Writes a PNG file, or a PPM one (with that extension) if the library does not
    /// have PNG support. Throws a VSDKFatalException if it is not possible.
    static void exportImage(RGBImageUncompressed& image, const String& outputFileName);
};

#endif
