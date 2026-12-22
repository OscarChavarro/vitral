#include <stdio.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "java/io/File.h"
#include "vsdk/toolkit/io/image/ImagePersistence.h"
#include "vsdk/toolkit/media/image/RGBImageUncompressed.h"
#include "ErrorReporter.h"
#include "io/ImageExporter.h"

// PNG is used when the library was compiled with it (WITH_PNG); otherwise (the
// DOS guests, which lack libpng) a .png name becomes a .ppm one, the built-in PPM
// writer being the fallback.
static String
withAvailableFormat(const String& fileName)
{
    if (!fileName.toLowerCase().endsWith(String(".png")) || ImagePersistence::isPngExportAvailable()) {
        return fileName;
    }
    return fileName.substring(0, fileName.length() - 4).concat(".ppm");
}

static BOOLEAN
writeImage(RGBImageUncompressed& image, const String& fileName)
{
    const File file(fileName.c_str());
    if (ImagePersistence::isPngExportAvailable()) {
        return ImagePersistence::exportPNG(file, &image);
    }
    return ImagePersistence::exportPPM(file, &image);
}

void
ImageExporter::exportImage(RGBImageUncompressed& image, const String& requestedFileName)
{
    const String outputFileName = withAvailableFormat(requestedFileName);
    if (!writeImage(image, outputFileName)) {
        ErrorReporter::fail("exportImage", String("failed writing PNG file: ").concat(outputFileName));
    }
    printf("Image written to: %s\n", outputFileName.c_str());
}
