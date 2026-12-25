#include <cstdio>

#include "io/ImageExporter.h"
#include "java/io/File.h"
#include "vsdk/toolkit/io/image/ImagePersistence.h"
#include "vsdk/toolkit/media/image/RGBImageUncompressed.h"

void
ImageExporter::createParentDirectories(const java::String &fileName)
{
    int slash = fileName.lastIndexOf('/');
    if (slash <= 0) {
        return;
    }
    java::File parent(fileName.substring(0, slash).c_str());
    if (!parent.exists()) {
        parent.mkdirs();
    }
}

bool
ImageExporter::exportImage(
    const java::String &outputFileName, RGBImageUncompressed *image)
{
    if (image == nullptr) {
        return false;
    }
    createParentDirectories(outputFileName);
    java::File outFile(outputFileName.c_str());
    printf("Exporting result image to file \"%s\": ", outputFileName.c_str());

    const java::String lower = outputFileName.toLowerCase();
    bool ok;
    if (lower.endsWith(".png")) {
        ok = ImagePersistence::exportPNG(outFile, image);
    }
    else if (lower.endsWith(".jpg") || lower.endsWith(".jpeg")) {
        ok = ImagePersistence::exportJPEG(outFile, image);
    }
    else {
        ok = ImagePersistence::exportPPM(outFile, image);
    }
    printf(ok ? "OK!\n" : "failed\n");
    return ok;
}
