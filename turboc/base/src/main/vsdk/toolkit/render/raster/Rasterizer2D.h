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
    /// BORROW: `imgRef`: valid during the call; never deleted here.
    static void drawLine(Image* imgRef, int x0, int y0, int x1, int y1, const RGBPixel& p);
    /// BORROW: `imgRef`: valid during the call; never deleted here.
    static void drawPolygon(Image* imgRef, Polygon2D& p, const RGBPixel& color);
    /// BORROW: `imgRef`: valid during the call; never deleted here.
    static void fillPolygon(Image* imgRef, Polygon2D& p, const RGBPixel& color);
    /// BORROW: `imgRef`: valid during the call; never deleted here.
    static void fillSmoothPolygon(Image* imgRef, Polygon2D& p);

    /**
    Rasterizes all the lines of a calligraphic buffer into a raster image,
    using white color. Line coordinates are expected in the range
    <-1, -1> to <1, 1>, and are mapped to the full image viewport.
    */
    /// BORROW: `lineSetRef`, `inOutRasterViewportRef`: valid during the call; never deleted here.
    static void exportRgbImage(const Calligraphic2DBuffer* lineSetRef,
        RGBImageUncompressed* inOutRasterViewportRef);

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
        /// BORROW: `imgRef`: valid during the call; never deleted here.
        virtual void shade(Image* imgRef, Polygon2D& polygon, int y, int xStart,
            int xEndExclusive) = 0;
    };

    static int clamp(int value, int minValue, int maxValue);
    static void sortFillEdges(ArrayList<FillEdge>& edges);
    /// BORROW: `yRangeRef`: valid during the call; never deleted here.
    static void addFillEdge(ArrayList< ArrayList<FillEdge> >& buckets,
        const Vertex2D& a, const Vertex2D& b, int imageHeight, int yRangeRef[2],
        int sortOrder);
    /// BORROW: `imgRef`: valid during the call; never deleted here.
    static void rasterizePolygonSpans(Image* imgRef, Polygon2D& polygon,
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
