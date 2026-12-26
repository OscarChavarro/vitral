#include <cmath>

#include "java/lang/Math.h"

#include "vsdk/toolkit/environment/sketchpad/display/SketchpadStrokeRaster.h"
#include "vsdk/toolkit/media/calligraphic/Calligraphic2DBuffer.h"
#include "vsdk/toolkit/media/font/VectorFont.h"
#include "vsdk/toolkit/media/image/RGBImageUncompressed.h"
#include "vsdk/toolkit/media/image/RGBPixel.h"

static void
blend(RGBImageUncompressed &image, int x, int y, const int color[3], double opacity)
{
    const RGBPixel *pixelRef = image.getPixel(x, y);
    const int under[3] = {static_cast<unsigned char>(pixelRef->getR()),
        static_cast<unsigned char>(pixelRef->getG()), static_cast<unsigned char>(pixelRef->getB())};
    char result[3];
    for ( int k = 0; k < 3; k++ ) {
        result[k] = static_cast<char>(static_cast<unsigned char>(under[k] + opacity * (color[k] - under[k]) + 0.5));
    }
    image.putPixel(x, y, result[0], result[1], result[2]);
}

void
SketchpadStrokeRaster::drawLine(RGBImageUncompressed &image, double x0, double y0, double x1, double y1,
    double width, const int color[3], double opacity)
{
    const double dx = x1 - x0;
    const double dy = y1 - y0;
    const double squared = dx * dx + dy * dy;
    const bool steep = java::Math::abs(dy) > java::Math::abs(dx);
    const double main0 = steep ? y0 : x0;
    const double mainLength = steep ? dy : dx;
    const double cross0 = steep ? x0 : y0;
    const double slope = mainLength == 0.0 ? 0.0 : (steep ? dx : dy) / mainLength;
    const int mainSize = steep ? image.getYSize() : image.getXSize();
    const int crossSize = steep ? image.getXSize() : image.getYSize();
    const int reach = static_cast<int>(std::ceil(width)) + 1;
    const int first = static_cast<int>(std::floor(java::Math::min(main0, main0 + mainLength))) - reach;
    const int last = static_cast<int>(std::ceil(java::Math::max(main0, main0 + mainLength))) + reach;
    for ( int i = java::Math::max(0, first); i <= java::Math::min(mainSize - 1, last); i++ ) {
        const double along = java::Math::max(java::Math::min(main0, main0 + mainLength),
            java::Math::min(java::Math::max(main0, main0 + mainLength), static_cast<double>(i)));
        const int middle = static_cast<int>(std::floor(cross0 + slope * (along - main0) + 0.5));
        for ( int j = java::Math::max(0, middle - reach); j <= java::Math::min(crossSize - 1, middle + reach); j++ ) {
            const int x = steep ? j : i;
            const int y = steep ? i : j;
            const double t = squared == 0.0 ? 0.0 :
                java::Math::max(0.0, java::Math::min(1.0, ((x - x0) * dx + (y - y0) * dy) / squared));
            const double ex = x - x0 - t * dx;
            const double ey = y - y0 - t * dy;
            const double coverage =
                java::Math::min(1.0, 0.5 * width + 0.5 - std::sqrt(ex * ex + ey * ey)) * opacity;
            if ( coverage > 0.0 ) {
                blend(image, x, y, color, coverage);
            }
        }
    }
}

void
SketchpadStrokeRaster::fillRectangle(RGBImageUncompressed &image, int x, int y, int width, int height,
    const int color[3])
{
    for ( int j = java::Math::max(0, y); j < java::Math::min(image.getYSize(), y + height); j++ ) {
        for ( int i = java::Math::max(0, x); i < java::Math::min(image.getXSize(), x + width); i++ ) {
            image.putPixel(i, j, static_cast<char>(color[0]), static_cast<char>(color[1]),
                static_cast<char>(color[2]));
        }
    }
}

double
SketchpadStrokeRaster::getTextWidth(const java::String &text, double height)
{
    return VectorFont::getTextWidth(text, height);
}

double
SketchpadStrokeRaster::drawText(RGBImageUncompressed &image, const java::String &text, double x, double y,
    double height, double lineWidth, const int color[3])
{
    // The font has y up, and the image y down
    Calligraphic2DBuffer lines;
    VectorFont::addText(text, x, -0.5 * height, height, lines);
    double x0;
    double y0;
    double x1;
    double y1;
    for ( int i = 0; lines.get2DLine(i, x0, y0, x1, y1); i++ ) {
        drawLine(image, x0, y - y0, x1, y - y1, lineWidth, color, 1.0);
    }
    return x + getTextWidth(text, height);
}
