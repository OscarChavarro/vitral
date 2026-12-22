#include <cctype>
#include <cstdio>
#include <cstring>

#include "java/io/File.h"
#include "ImageExporter.h"
#include "vsdk/toolkit/media/image/RGBImageUncompressed.h"
#include "vsdk/toolkit/io/image/ImagePersistence.h"
// PNG is used when an exporter is available; otherwise a .png name becomes
// a .ppm one, the built-in PPM writer being the fallback.
static java::String withAvailableFormat(const java::String& outputFileName)
{
    java::String lower = outputFileName;
    lower = lower.toLowerCase();
    if ( lower.length() < 4 || !lower.substring(lower.length()-4).equals(".png") ||
         ImagePersistence::isPngExportAvailable() ) {
        return outputFileName;
    }
    java::String ppmName = outputFileName.substring(0, outputFileName.length()-4) + ".ppm";
    printf("PNG export is not available, using PPM: \"%s\"\n", ppmName.c_str());
    return ppmName;
}

bool ImageExporter::exportImage(const java::String& requestedFileName, RGBImageUncompressed* image)
{
    java::String outputFileName = withAvailableFormat(requestedFileName);
    java::File outFile(outputFileName.c_str());
    printf("Exporting result image to file \"%s\": ", outputFileName.c_str());

    java::String lower = outputFileName;
    lower = lower.toLowerCase();

    bool ok = false;
    if ( lower.length() >= 4 && lower.substring(lower.length()-4).equals(".png") ) {
        ok = ImagePersistence::exportPNG(outFile, image);
    }
    else if ( (lower.length() >= 4 && lower.substring(lower.length()-4).equals(".jpg")) ||
              (lower.length() >= 5 && lower.substring(lower.length()-5).equals(".jpeg")) ) {
        ok = ImagePersistence::exportJPEG(outFile, image);
    }
    else {
        ok = ImagePersistence::exportPPM(outFile, image);
    }

    if ( ok ) {
        printf(" OK!\n");
    }
    return ok;
}
