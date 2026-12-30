#include <cmath>

#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/VSDKFatalException.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/media/calligraphic/Calligraphic2DBuffer.h"
#include "vsdk/toolkit/media/image/Image.h"
#include "vsdk/toolkit/media/image/RGBImageUncompressed.h"
#include "vsdk/toolkit/media/image/RGBPixel.h"
#include "vsdk/toolkit/environment/geometry/element/Vertex2D.h"
#include "vsdk/toolkit/environment/geometry/surface/polygon/_Polygon2DContour.h"
#include "vsdk/toolkit/render/raster/Rasterizer2D.h"
void Rasterizer2D::sortFillEdges(java::ArrayList<FillEdge>& edges)
{
    for (size_t i = 1; i < static_cast<size_t>(edges.size()); ++i) {
        FillEdge key = edges.get(i);
        size_t j = i;
        while (j > 0) {
            const FillEdge& prev = edges.get(j - 1);
            bool shouldMove =
                prev.xAtCurrentY > key.xAtCurrentY ||
                (prev.xAtCurrentY == key.xAtCurrentY &&
                    (prev.inverseSlope > key.inverseSlope ||
                        (prev.inverseSlope == key.inverseSlope &&
                            prev.sortOrder > key.sortOrder)));
            if (!shouldMove) {
                break;
            }
            edges.get(j) = prev;
            --j;
        }
        edges.get(j) = key;
    }
}

void Rasterizer2D::drawLine(Image* imgRef, int x0, int y0, int x1, int y1, const RGBPixel& p)
{
    if (imgRef == 0) return;
    double dx = (double)(x1 - x0);
    double dy = (double)(y1 - y0);
    int x, y;
    double xx, yy;

    if (std::abs(dx) > VSDK::EPSILON && std::abs(dy / dx) <= 1.0 && x1 > x0) {
        double dydx = dy / dx;
        for (x = x0, yy = (double)y0; x <= x1; x++) {
            y = (int)yy;
            if (x >= 0 && x < imgRef->getXSize() && y >= 0 && y < imgRef->getYSize()) {
                RGBPixel c(p);
                imgRef->putPixelRgb(x, y, &c);
            }
            yy += dydx;
        }
    }
    else if (std::abs(dx) > VSDK::EPSILON && std::abs(dy / dx) <= 1.0 && x1 < x0) {
        double dydx = dy / dx;
        for (x = x1, yy = (double)y1; x <= x0; x++) {
            y = (int)yy;
            if (x >= 0 && x < imgRef->getXSize() && y >= 0 && y < imgRef->getYSize()) {
                RGBPixel c(p);
                imgRef->putPixelRgb(x, y, &c);
            }
            yy += dydx;
        }
    }
    else if (std::abs(dy) > VSDK::EPSILON && y1 > y0) {
        double dxdy = dx / dy;
        for (y = y0, xx = (double)x0; y <= y1; y++) {
            x = (int)xx;
            if (x >= 0 && x < imgRef->getXSize() && y >= 0 && y < imgRef->getYSize()) {
                RGBPixel c(p);
                imgRef->putPixelRgb(x, y, &c);
            }
            xx += dxdy;
        }
    }
    else if (std::abs(dy) > VSDK::EPSILON && y1 < y0) {
        double dxdy = dx / dy;
        for (y = y1, xx = (double)x1; y <= y0; y++) {
            x = (int)xx;
            if (x >= 0 && x < imgRef->getXSize() && y >= 0 && y < imgRef->getYSize()) {
                RGBPixel c(p);
                imgRef->putPixelRgb(x, y, &c);
            }
            xx += dxdy;
        }
    }
}

void Rasterizer2D::drawPolygon(Image* imgRef, Polygon2D& p, const RGBPixel& color)
{
    if (imgRef == 0) return;
    for (long int i = 0; i < p.getLoops().size(); i++) {
        /// BORROW: element of a list; valid in this function; never deleted here.
        _Polygon2DContour* contourRef = p.getLoops().get(i);
        if (contourRef->getVertices().size() < 2) continue;
        Vertex2D va(0, 0), vb(0, 0);
        for (long int j = 0; j + 1 < contourRef->getVertices().size(); j++) {
            va = contourRef->getVertices().get(j);
            vb = contourRef->getVertices().get(j + 1);
            drawLine(imgRef, (int)va.getX(), (int)va.getY(), (int)vb.getX(), (int)vb.getY(), color);
        }
        va = vb;
        vb = contourRef->getVertices().get(0);
        drawLine(imgRef, (int)va.getX(), (int)va.getY(), (int)vb.getX(), (int)vb.getY(), color);
    }
}

void Rasterizer2D::exportRgbImage(const Calligraphic2DBuffer* lineSetRef,
    RGBImageUncompressed* inOutRasterViewportRef)
{
    double xt = inOutRasterViewportRef->getXSize();
    double yt = inOutRasterViewportRef->getYSize();

    /// OWN: deleted in this function.
    Vector3Dd* e0;
    /// OWN: deleted in this function.
    Vector3Dd* e1;
    int x0, y0, x1, y1;
    RGBPixel pixel((char)255, (char)255, (char)255);

    for (int j = 0; j < lineSetRef->getNumLines(); j++) {
        e0 = lineSetRef->get2DLinePoint0(j);
        e1 = lineSetRef->get2DLinePoint1(j);

        x0 = (int)((xt - 1) * ((e0->x() + 1.0) / 2.0));
        y0 = (int)((yt - 1) * (1.0 - ((e0->y() + 1.0) / 2.0)));
        x1 = (int)((xt - 1) * ((e1->x() + 1.0) / 2.0));
        y1 = (int)((yt - 1) * (1.0 - ((e1->y() + 1.0) / 2.0)));
        drawLine(inOutRasterViewportRef, x0, y0, x1, y1, pixel);

        delete e0;
        delete e1;
    }
}

int Rasterizer2D::clamp(int value, int minValue, int maxValue)
{
    if (value < minValue) {
        return minValue;
    }
    if (value > maxValue) {
        return maxValue;
    }
    return value;
}

void Rasterizer2D::addFillEdge(java::ArrayList< java::ArrayList<FillEdge> >& buckets,
    const Vertex2D& a, const Vertex2D& b, int imageHeight, int yRangeRef[2],
    int sortOrder)
{
    double dx = b.getX() - a.getX();
    double dy = b.getY() - a.getY();

    if (std::abs(dx) < VSDK::EPSILON && std::abs(dy) < VSDK::EPSILON) {
        return;
    }
    if (std::abs(dy) < VSDK::EPSILON) {
        return;
    }

    /// BORROW: `a`, `b`; valid in this function; never deleted here.
    const Vertex2D* topRef = &a;
    /// BORROW: `a`, `b`; valid in this function; never deleted here.
    const Vertex2D* bottomRef = &b;
    if (a.getY() > b.getY()) {
        topRef = &b;
        bottomRef = &a;
        dx = -dx;
        dy = -dy;
    }

    double inverseSlope = dx / dy;
    int yMin = (int)std::ceil(topRef->getY());
    int yMaxExclusive = (int)std::ceil(bottomRef->getY());

    if (yMin >= yMaxExclusive) {
        return;
    }

    int clippedYMin = clamp(yMin, 0, imageHeight);
    int clippedYMaxExclusive = clamp(yMaxExclusive, 0, imageHeight);

    if (clippedYMin >= clippedYMaxExclusive) {
        return;
    }

    FillEdge edge;
    edge.yMin = clippedYMin;
    edge.yMaxExclusive = clippedYMaxExclusive;
    edge.inverseSlope = inverseSlope;
    edge.xAtCurrentY = topRef->getX() + (((double)clippedYMin) - topRef->getY()) * inverseSlope;
    edge.sortOrder = sortOrder;

    buckets.get(clippedYMin).add(edge);
    if (clippedYMin < yRangeRef[0]) {
        yRangeRef[0] = clippedYMin;
    }
    if (clippedYMaxExclusive > yRangeRef[1]) {
        yRangeRef[1] = clippedYMaxExclusive;
    }
}

void Rasterizer2D::rasterizePolygonSpans(Image* imgRef, Polygon2D& polygon,
    SpanShader& shader)
{
    int imageWidth = imgRef->getXSize();
    int imageHeight = imgRef->getYSize();

    if (imageWidth <= 0 || imageHeight <= 0) {
        return;
    }

    java::ArrayList< java::ArrayList<FillEdge> > buckets(imageHeight);
    for (int i = 0; i < imageHeight; i++) {
        buckets.add(java::ArrayList<FillEdge>());
    }
    int yRange[2] = {imageHeight, 0};
    int sortOrder = 0;

    for (long int i = 0; i < polygon.getLoops().size(); i++) {
        /// BORROW: element of a list; valid in this function; never deleted here.
        _Polygon2DContour* contourRef = polygon.getLoops().get(i);
        long int vertexCount = contourRef->getVertices().size();
        if (vertexCount < 2) {
            continue;
        }

        for (long int j = 0; j < vertexCount; j++) {
            const Vertex2D& a = contourRef->getVertices().get(j);
            const Vertex2D& b = contourRef->getVertices().get((j + 1) % vertexCount);
            addFillEdge(buckets, a, b, imageHeight, yRange, sortOrder);
            sortOrder++;
        }
    }

    if (yRange[0] >= yRange[1]) {
        return;
    }

    java::ArrayList<FillEdge> activeEdges;

    for (int y = yRange[0]; y < yRange[1]; y++) {
        java::ArrayList<FillEdge>& bucket = buckets.get(y);
        for (long int i = 0; i < bucket.size(); i++) {
            activeEdges.add(bucket.get(i));
        }

        for (int i = (int)activeEdges.size() - 1; i >= 0; i--) {
            if (y >= activeEdges.get((size_t)i).yMaxExclusive) {
                activeEdges.remove(i);
            }
        }

        if (activeEdges.size() < 2) {
            for (size_t i = 0; i < static_cast<size_t>(activeEdges.size()); i++) {
                activeEdges.get(i).xAtCurrentY += activeEdges.get(i).inverseSlope;
            }
            continue;
        }

        sortFillEdges(activeEdges);

        for (size_t i = 0; i + 1 < static_cast<size_t>(activeEdges.size()); i += 2) {
            double xLeft = activeEdges.get(i).xAtCurrentY;
            double xRight = activeEdges.get(i + 1).xAtCurrentY;

            if (xLeft > xRight) {
                double tmp = xLeft;
                xLeft = xRight;
                xRight = tmp;
            }

            int xStart = (int)std::ceil(xLeft);
            int xEndExclusive = (int)std::ceil(xRight);

            if (xEndExclusive <= 0 || xStart >= imageWidth) {
                continue;
            }

            xStart = clamp(xStart, 0, imageWidth);
            xEndExclusive = clamp(xEndExclusive, 0, imageWidth);

            if (xStart < xEndExclusive) {
                shader.shade(imgRef, polygon, y, xStart, xEndExclusive);
            }
        }

        for (size_t i = 0; i < static_cast<size_t>(activeEdges.size()); i++) {
            activeEdges.get(i).xAtCurrentY += activeEdges.get(i).inverseSlope;
        }
    }
}

void Rasterizer2D::fillPolygon(Image* imgRef, Polygon2D& p, const RGBPixel& color)
{
    if (imgRef == 0) return;
    class SolidSpanShader : public SpanShader {
    public:
        explicit SolidSpanShader(const RGBPixel& color) : color(color) {}

        /// BORROW: `imgRef`: valid during the call; never deleted here.
        virtual void shade(Image* imgRef, Polygon2D& polygon, int y, int xStart,
            int xEndExclusive)
        {
            (void)polygon;
            for (int x = xStart; x < xEndExclusive; x++) {
                RGBPixel c(color);
                imgRef->putPixelRgb(x, y, &c);
            }
        }

    private:
        RGBPixel color;
    };

    SolidSpanShader shader(color);
    rasterizePolygonSpans(imgRef, p, shader);
}

void Rasterizer2D::fillSmoothPolygonCalculateColor(
    Polygon2D& p, double x, double y, RGBPixel& outPixel)
{
    double outR = 0.0, outG = 0.0, outB = 0.0;
    double totaldistance = 0.0;

    for (long int i = 0; i < p.getLoops().size(); i++) {
        for (long int j = 0; j < p.getLoops().get(i)->getVertices().size(); j++) {
            const Vertex2D& va = p.getLoops().get(i)->getVertices().get(j);
            double distance = 1.0 / (1.0 + std::sqrt((va.getX() - x) * (va.getX() - x) + (va.getY() - y) * (va.getY() - y)));
            totaldistance += distance;
            outR += va.getColor().r() * distance;
            outG += va.getColor().g() * distance;
            outB += va.getColor().b() * distance;
        }
    }
    if (totaldistance <= VSDK::EPSILON) {
        outPixel.setR(0); outPixel.setG(0); outPixel.setB(0);
        return;
    }
    double normalizedR = outR / totaldistance;
    double normalizedG = outG / totaldistance;
    double normalizedB = outB / totaldistance;
    double clippedR = java::Math::max(0.0, java::Math::min(1.0, normalizedR));
    double clippedG = java::Math::max(0.0, java::Math::min(1.0, normalizedG));
    double clippedB = java::Math::max(0.0, java::Math::min(1.0, normalizedB));
    int rr = (int)(clippedR * 255.0);
    int gg = (int)(clippedG * 255.0);
    int bb = (int)(clippedB * 255.0);
    outPixel.setR((char)(rr & 0xFF));
    outPixel.setG((char)(gg & 0xFF));
    outPixel.setB((char)(bb & 0xFF));
}

void Rasterizer2D::fillSmoothPolygon(Image* imgRef, Polygon2D& p)
{
    if (imgRef == 0) return;
    class SmoothSpanShader : public SpanShader {
    public:
        /// BORROW: `imgRef`: valid during the call; never deleted here.
        virtual void shade(Image* imgRef, Polygon2D& polygon, int y, int xStart,
            int xEndExclusive)
        {
            RGBPixel color;
            for (int x = xStart; x < xEndExclusive; x++) {
                Rasterizer2D::fillSmoothPolygonCalculateColor(
                    polygon, x, y, color);
                imgRef->putPixelRgb(x, y, &color);
            }
        }
    };

    SmoothSpanShader shader;
    rasterizePolygonSpans(imgRef, p, shader);
}
