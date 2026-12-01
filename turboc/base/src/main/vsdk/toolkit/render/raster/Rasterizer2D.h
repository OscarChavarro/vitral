#ifndef __RASTERIZER_2_D__
#define __RASTERIZER_2_D__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/environment/geometry/surface/polygon/Polygon2D.h"
#include "vsdk/toolkit/render/RenderingElement.h"
class Calligraphic2DBuffer;
class Image;
class RGBImageUncompressed;
class RGBPixel;
class Vertex2D;

class Rasterizer2D : public RenderingElement {
public:
    static void drawLine(Image* img, int x0, int y0, int x1, int y1, const RGBPixel& p);
    static void drawPolygon(Image* img, Polygon2D& p, const RGBPixel& color);
    static void fillPolygon(Image* img, Polygon2D& p, const RGBPixel& color);
    static void fillSmoothPolygon(Image* img, Polygon2D& p);

    /**
    Rasterizes all the lines of a calligraphic buffer into a raster image,
    using white color. Line coordinates are expected in the range
    <-1, -1> to <1, 1>, and are mapped to the full image viewport.
    */
    static void exportRgbImage(const Calligraphic2DBuffer* lineSet,
        RGBImageUncompressed* inOutRasterViewport);

private:
    struct FillEdge {
        int yMin;
        int yMaxExclusive;
        double xAtCurrentY;
        double inverseSlope;
        int sortOrder;
    };

    class SpanShader {
    public:
        virtual ~SpanShader() {}
        virtual void shade(Image* img, Polygon2D& polygon, int y, int xStart,
            int xEndExclusive) = 0;
    };

    static int clamp(int value, int minValue, int maxValue);
    static void sortFillEdges(ArrayList<FillEdge>& edges);
    static void addFillEdge(ArrayList< ArrayList<FillEdge> >& buckets,
        const Vertex2D& a, const Vertex2D& b, int imageHeight, int yRange[2],
        int sortOrder);
    static void rasterizePolygonSpans(Image* img, Polygon2D& polygon,
        SpanShader& shader);
#ifdef __TURBOC__
    // TCC 3.0 does not grant a local shader class the enclosing member
    // function's access rights.  The shader in fillSmoothPolygon needs this
    // helper, so expose it only for that compiler.
public:
#endif
    static void fillSmoothPolygonCalculateColor(
        Polygon2D& p,
        double x,
        double y,
        RGBPixel& outPixel);
};

#endif
