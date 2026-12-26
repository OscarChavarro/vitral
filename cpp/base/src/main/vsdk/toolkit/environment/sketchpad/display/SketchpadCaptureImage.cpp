#include "java/util/ArrayList.txx"

#include "vsdk/toolkit/environment/sketchpad/display/SketchpadCaptureImage.h"
#include "vsdk/toolkit/environment/sketchpad/display/SketchpadDisplayFile.h"
#include "vsdk/toolkit/environment/sketchpad/display/SketchpadStrokeRaster.h"
#include "vsdk/toolkit/io/image/ImagePersistence.h"
#include "vsdk/toolkit/media/image/RGBImageUncompressed.h"

// Ink over white paper, by class of stroke
static const int INKS[SketchpadStrokeClass::COUNT][3] = {
    {0, 0, 0}, {60, 130, 200}, {200, 90, 0}, {0, 0, 0}, {220, 0, 0}, {150, 150, 150}, {90, 90, 90}};
static const int PAPER[3] = {255, 255, 255};
static const double INK_WIDTH = 1.2;

bool
SketchpadCaptureImage::writePng(const SketchpadDisplayFile &file, int size, java::OutputStream &outStream)
{
    RGBImageUncompressed image;
    if ( size < 2 || !image.initNoFill(size, size) ) {
        return false;
    }
    SketchpadStrokeRaster::fillRectangle(image, 0, 0, size, size, PAPER);
    const double scale = 0.5 * (size - 1);
    for ( long i = 0; i < file.getStrokes().size(); i++ ) {
        const SketchpadStroke &stroke = file.getStrokes().get(i);
        SketchpadStrokeRaster::drawLine(image, (stroke.getStartX() + 1.0) * scale, (1.0 - stroke.getStartY()) * scale,
            (stroke.getEndX() + 1.0) * scale, (1.0 - stroke.getEndY()) * scale, INK_WIDTH,
            INKS[stroke.getStrokeClass()], 0.4 + 0.6 * stroke.getIntensity());
    }
    return ImagePersistence::exportPNG(outStream, &image);
}
