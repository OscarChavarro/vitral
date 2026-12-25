#ifndef __IMAGE_EXPORTER__
#define __IMAGE_EXPORTER__

#include "java/lang/String.h"

class RGBImageUncompressed;

/**
Saves an image as PNG, JPEG or PPM (chosen by the file extension; PPM
otherwise), creating the missing parent directories.
*/
class ImageExporter {
  public:
    static bool exportImage(
        const java::String &outputFileName, RGBImageUncompressed *image);

  private:
    static void createParentDirectories(const java::String &fileName);
};

#endif
