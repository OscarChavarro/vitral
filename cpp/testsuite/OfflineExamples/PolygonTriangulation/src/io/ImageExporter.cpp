#include <cstdio>

#include "java/io/File.h"
#include "vsdk/toolkit/io/image/ImagePersistence.h"
#include "vsdk/toolkit/media/image/RGBImageUncompressed.h"
#include "ErrorReporter.h"
#include "io/ImageExporter.h"

void
ImageExporter::exportImage(RGBImageUncompressed& image, const java::String& outputFileName)
{
    if (!ImagePersistence::exportPNG(java::File(outputFileName.c_str()), &image)) {
        ErrorReporter::fail("exportImage", java::String("failed writing PNG file: ").concat(outputFileName));
    }
    std::printf("Image written to: %s\n", outputFileName.c_str());
}
