#ifndef __IMAGE_EXPORTER__
#define __IMAGE_EXPORTER__

#include "java/lang/String.h"

class RGBImageUncompressed;

class ImageExporter {
  public:
    /// Writes a PNG file. Throws a VSDKFatalException if it is not possible.
    static void exportImage(RGBImageUncompressed& image, const java::String& outputFileName);
};

#endif
