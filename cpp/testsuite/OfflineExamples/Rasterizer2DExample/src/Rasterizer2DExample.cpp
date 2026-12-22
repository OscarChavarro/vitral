#include <cmath>
#include <cstdio>

#include "java/io/File.h"
#include "java/lang/String.h"
#include "vsdk/toolkit/media/image/RGBImageUncompressed.h"
#include "vsdk/toolkit/media/image/RGBPixel.h"
#include "vsdk/toolkit/environment/geometry/surface/polygon/Polygon2D.h"
#include "vsdk/toolkit/io/image/ImagePersistence.h"
#include "vsdk/toolkit/render/raster/Rasterizer2D.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineParser.h"
#include "Rasterizer2DOptions.h"

static int runLineTest(const java::String& outputFileName, int outputWidth, int outputHeight)
{
    RGBImageUncompressed img;
    img.init(outputWidth, outputHeight);
    RGBPixel color((char)0xFF, 0, 0);

    for (double a = 0; a < 360.0; a += 15.0) {
        int x = 320 + (int)(200.0 * std::cos(a * M_PI / 180.0));
        int y = 240 + (int)(200.0 * std::sin(a * M_PI / 180.0));
        Rasterizer2D::drawLine(&img, 320, 240, x, y, color);
    }

    java::File out(outputFileName.c_str());
    bool ok = ImagePersistence::exportPNG(out, &img);
    std::printf("Resulting image has been written to \"%s\"\n", outputFileName.c_str());
    return ok ? 0 : 1;
}

static int runPolygonTest(const java::String& outputFileName, int outputWidth, int outputHeight)
{
    RGBImageUncompressed img;
    img.init(outputWidth, outputHeight);

    RGBPixel fillcolor((char)0xFF, 0, 0);
    RGBPixel bordercolor((char)0xFF, (char)0xFF, 0);

    Polygon2D pol;
    pol.addVertex(70, 50);
    pol.addVertex(400, 200);
    pol.addVertex(100, 300);
    pol.nextLoop();
    pol.addVertex(120, 150);
    pol.addVertex(250, 150);
    pol.addVertex(230, 220);

    Rasterizer2D::fillPolygon(&img, pol, fillcolor);
    Rasterizer2D::drawPolygon(&img, pol, bordercolor);

    java::File out(outputFileName.c_str());
    bool ok = ImagePersistence::exportPNG(out, &img);
    std::printf("Resulting image has been written to \"%s\"\n", outputFileName.c_str());
    return ok ? 0 : 1;
}

static int runSmoothPolygonTest(const java::String& outputFileName, int outputWidth, int outputHeight)
{
    RGBImageUncompressed img;
    img.init(outputWidth, outputHeight);
    img.createTestPattern();

    RGBPixel bordercolor((char)0xFF, (char)0xFF, 0);
    Polygon2D pol;
    pol.addVertex(70, 50, 1.0, 0.0, 0.0);
    pol.addVertex(400, 200, 0.0, 1.0, 0.0);
    pol.addVertex(100, 300, 0.0, 0.0, 1.0);
    pol.nextLoop();
    pol.addVertex(120, 150, 1.0, 1.0, 0.0);
    pol.addVertex(250, 150, 0.0, 1.0, 1.0);
    pol.addVertex(230, 220, 1.0, 0.0, 1.0);

    Rasterizer2D::fillSmoothPolygon(&img, pol);
    Rasterizer2D::drawPolygon(&img, pol, bordercolor);

    java::File out(outputFileName.c_str());
    bool ok = ImagePersistence::exportPNG(out, &img);
    std::printf("Resulting image has been written to \"%s\"\n", outputFileName.c_str());
    return ok ? 0 : 1;
}

int main(int argc, char** argv)
{
    Rasterizer2DOptions options;
    CommandLineParser parser("Rasterizer2DExample", "[options]");
    options.configure(parser);
    const CommandLineParseResult result = parser.parse(argc, argv);
    int exitCode = 0;
    if (CommandLineParser::reportOutcome(parser, result, &exitCode)) {
        return exitCode;
    }

    const java::String& outputFileName = options.getOutputFile();
    const int outputWidth = options.getWidth();
    const int outputHeight = options.getHeight();
    switch (options.getMode()) {
      case Rasterizer2DOptions::POLYGON:
        return runPolygonTest(outputFileName, outputWidth, outputHeight);
      case Rasterizer2DOptions::SMOOTH:
        return runSmoothPolygonTest(outputFileName, outputWidth, outputHeight);
      case Rasterizer2DOptions::LINE:
      default:
        return runLineTest(outputFileName, outputWidth, outputHeight);
    }
}
