#include <cctype>
#include <cstdio>
#include <cstring>

#include "java/io/File.h"
#include "ImageExporter.h"
#include "vsdk/toolkit/media/RGBImageUncompressed.h"
#include "vsdk/toolkit/io/image/ImagePersistence.h"
// PNG is used when an exporter is available; otherwise a .png name becomes
// a .ppm one, the built-in PPM writer being the fallback.
static java::String withAvailableFormat(const java::String& outputFileName)
{
    java::String lower = outputFileName;
    for (size_t i = 0; i < lower.size(); i++) {
        lower[i] = std::tolower((unsigned char)lower[i]);
    }
    if ( lower.size() < 4 || lower.substr(lower.size()-4) != ".png" ||
         ImagePersistence::isPngExportAvailable() ) {
        return outputFileName;
    }
    java::String ppmName = outputFileName.substr(0, outputFileName.size()-4) + ".ppm";
    printf("PNG export is not available, using PPM: \"%s\"\n", ppmName.c_str());
    return ppmName;
}

bool ImageExporter::exportImage(const java::String& requestedFileName, RGBImageUncompressed* image)
{
    java::String outputFileName = withAvailableFormat(requestedFileName);
    java::File outFile(outputFileName.c_str());
    printf("Exporting result image to file \"%s\": ", outputFileName.c_str());

    java::String lower = outputFileName;
    for (size_t i = 0; i < lower.size(); i++) {
        lower[i] = std::tolower((unsigned char)lower[i]);
    }

    bool ok = false;
    if ( lower.size() >= 4 && lower.substr(lower.size()-4) == ".png" ) {
        ok = ImagePersistence::exportPNG(outFile, image);
    }
    else if ( (lower.size() >= 4 && lower.substr(lower.size()-4) == ".jpg") ||
              (lower.size() >= 5 && lower.substr(lower.size()-5) == ".jpeg") ) {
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
