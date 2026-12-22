#include <stdio.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "java/io/File.h"
#include "ImageExporter.h"
#include "vsdk/toolkit/media/image/RGBImageUncompressed.h"
#include "vsdk/toolkit/io/image/ImagePersistence.h"
// PNG is used when the library was compiled with it (WITH_PNG); otherwise
// (the DOS guests, which lack libpng) a .png name becomes a .ppm one, the
// built-in PPM writer being the fallback.
static String withAvailableFormat(const String& outputFileName)
{
    if ( !outputFileName.toLowerCase().endsWith(String(".png")) ||
         ImagePersistence::isPngExportAvailable() ) {
        return outputFileName;
    }
    String ppmName = outputFileName.substring(0, outputFileName.length() - 4) + ".ppm";
    printf("PNG export is not available, using PPM: \"%s\"\n", ppmName.c_str());
    return ppmName;
}

BOOLEAN ImageExporter::exportImage(const String& requestedFileName, RGBImageUncompressed* image)
{
    String outputFileName = withAvailableFormat(requestedFileName);
    File outFile(outputFileName.c_str());
    printf("Exporting result image to file \"%s\": ", outputFileName.c_str());

    // JPEG is not used here: it needs an optional library unavailable in the
    // DOS guests
    BOOLEAN ok;
    if ( outputFileName.toLowerCase().endsWith(String(".png")) ) {
        ok = ImagePersistence::exportPNG(outFile, image);
    }
    else {
        ok = ImagePersistence::exportPPM(outFile, image);
    }

    if ( ok ) {
        printf(" OK!\n");
    }
    return ok;
}
