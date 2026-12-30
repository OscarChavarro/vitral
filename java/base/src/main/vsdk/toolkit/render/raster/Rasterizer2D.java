//= References:                                                             =
//= [BRES1965] Bresenham, J.E. "Algorithm for computer control of a digital =
//=            plotter" IBM Syst. J. 4, 1 (1965), 25-30.                    =
//= [FOLE1992] Foley, vanDam, Feiner, Hughes. "Computer Graphics, princi-   =
//=            ples and practice" - second edition, Addison Wesley, 1992.   =

package vsdk.toolkit.render.raster;

import java.util.ArrayList;
import java.util.Collections;
import java.util.Comparator;
import java.util.List;

import vsdk.toolkit.common.VSDK;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.element.Vertex2D;
import vsdk.toolkit.media.image.RGBPixel;
import vsdk.toolkit.media.image.Image;
import vsdk.toolkit.media.calligraphic.Calligraphic2DBuffer;
import vsdk.toolkit.media.image.RGBImageUncompressed;
import vsdk.toolkit.environment.geometry.surface.polygon.Polygon2D;
import vsdk.toolkit.environment.geometry.surface.polygon._Polygon2DContour;
import vsdk.toolkit.render.RenderingElement;

public class Rasterizer2D extends RenderingElement
{
    private static final class FillEdge
    {
        private int yMin;
        private int yMaxExclusive;
        private double xAtCurrentY;
        private double inverseSlope;
        private int sortOrder;

        void setYMin(int yMin)
        {
            this.yMin = yMin;
        }

        int getYMaxExclusive()
        {
            return yMaxExclusive;
        }

        void setYMaxExclusive(int yMaxExclusive)
        {
            this.yMaxExclusive = yMaxExclusive;
        }

        double getXAtCurrentY()
        {
            return xAtCurrentY;
        }

        void setXAtCurrentY(double xAtCurrentY)
        {
            this.xAtCurrentY = xAtCurrentY;
        }

        double getInverseSlope()
        {
            return inverseSlope;
        }

        void setInverseSlope(double inverseSlope)
        {
            this.inverseSlope = inverseSlope;
        }

        int getSortOrder()
        {
            return sortOrder;
        }

        void setSortOrder(int sortOrder)
        {
            this.sortOrder = sortOrder;
        }
    }

    private interface SpanShader
    {
        /// BORROW: `imgRef`: valid during the call.
        void shade(Image imgRef, Polygon2D polygon, int y, int xStart,
            int xEndExclusive);
    }

    private static final Comparator<FillEdge> ACTIVE_EDGE_COMPARATOR =
        new Comparator<FillEdge>() {
            @Override
            public int compare(FillEdge a, FillEdge b)
            {
                int cmp = Double.compare(a.getXAtCurrentY(), b.getXAtCurrentY());
                if ( cmp != 0 ) {
                    return cmp;
                }

                cmp = Double.compare(a.getInverseSlope(), b.getInverseSlope());
                if ( cmp != 0 ) {
                    return cmp;
                }

                return Integer.compare(a.getSortOrder(), b.getSortOrder());
            }
        };

    /**
    This algorithm implements the Bresenham line algoritm with NO CLIPPING!
    See [BRES1965].
    Note that this is a currently naive implementation that makes use
    of double floating point arithmetic, while original Bresenham algorithm
    make use of most efficient integer line arithmetic.
    */
    /// BORROW: `imgRef`: valid during the call.
    public static void drawLine(Image imgRef, int x0, int y0, int x1, int y1, RGBPixel p)
    {
        double dx, dy;
        double dxdy;
        double dydx;
        int x, y;
        double xx, yy;

        dx = (double)(x1-x0);
        dy = (double)(y1-y0);

        if ( Math.abs(dx) > VSDK.EPSILON && Math.abs(dy/dx) <= 1 && x1 > x0 ) {
            // Slope between -1 and 1
            dydx = dy/dx;
            for ( x = x0, yy = (double)y0; x <= x1; x++ ) {
                y = (int)yy;
                if ( x >= 0 && x < imgRef.getXSize() &&
                     y >= 0 && y < imgRef.getYSize() ) {
                    imgRef.putPixelRgb(x, y, p);
                }
                yy += dydx;
            }
          }
          else if ( Math.abs(dx) > VSDK.EPSILON && Math.abs(dy/dx) <= 1 && x1 < x0 ) {
            // Slope between -1 and 1
            dydx = dy/dx;
            for ( x = x1, yy = (double)y1; x <= x0; x++ ) {
                y = (int)yy;
                if ( x >= 0 && x < imgRef.getXSize() &&
                     y >= 0 && y < imgRef.getYSize() ) {
                    imgRef.putPixelRgb(x, y, p);
                }
                yy += dydx;
            }
          }
          else if ( Math.abs(dy) > VSDK.EPSILON && y1 > y0 ) {
            // Slope greater than 1 or less than -1
            dxdy = dx/dy;
            for ( y = y0, xx = (double)x0; y <= y1; y++ ) {
                x = (int)xx;
                if ( x >= 0 && x < imgRef.getXSize() &&
                     y >= 0 && y < imgRef.getYSize() ) {
                    imgRef.putPixelRgb(x, y, p);
                }
                xx += dxdy;
            }
          }
          else if ( Math.abs(dy) > VSDK.EPSILON && y1 < y0 ) {
            // Slope greater than 1 or less than -1
            dxdy = dx/dy;
            for ( y = y1, xx = (double)x1; y <= y0; y++ ) {
                x = (int)xx;
                if ( x >= 0 && x < imgRef.getXSize() &&
                     y >= 0 && y < imgRef.getYSize() ) {
                    imgRef.putPixelRgb(x, y, p);
                }
                xx += dxdy;
            }
        }
    }

    /**
    Rasterizes all the lines of a calligraphic buffer into a raster image,
    using white color. Line coordinates are expected in the range
    <-1, -1> to <1, 1>, and are mapped to the full image viewport.
    */
    /// BORROW: `lineSetRef`, `inOutRasterViewportRef`: valid during the call.
    public static void exportRgbImage(Calligraphic2DBuffer lineSetRef,
        RGBImageUncompressed inOutRasterViewportRef)
    {
        double xt = inOutRasterViewportRef.getXSize();
        double yt = inOutRasterViewportRef.getYSize();

        /// OWN: used only in this method; released at its end.
        Vector3Dd e0;
        /// OWN: used only in this method; released at its end.
        Vector3Dd e1;
        int x0, y0, x1, y1;
        RGBPixel pixel = new RGBPixel((byte)255, (byte)255, (byte)255);

        for ( int j = 0; j < lineSetRef.getNumLines(); j++ ) {
            Vector3Dd[] segment = lineSetRef.get2DLine(j);
            e0 = segment[0];
            e1 = segment[1];
            x0 = (int)((xt-1)*((e0.x()+1)/2));
            y0 = (int)((yt-1)*(1-((e0.y()+1)/2)));
            x1 = (int)((xt-1)*((e1.x()+1)/2));
            y1 = (int)((yt-1)*(1-((e1.y()+1)/2)));
            drawLine(inOutRasterViewportRef, x0, y0, x1, y1, pixel);
        }
    }

    /**
    Draws a lines outline from a given polygon.
    */
    /// BORROW: `imgRef`: valid during the call.
    public static void drawPolygon(Image imgRef, Polygon2D p, RGBPixel color)
    {
        Vertex2D va;
        Vertex2D vb = null;
        int i;
        int j;

        for ( i = 0; i < p.getLoops().size(); i++ ) {
            /// BORROW: element of a list; valid in this method.
            _Polygon2DContour contourRef = p.getLoops().get(i);
            if ( contourRef.getVertices().size() < 2 ) {
                continue;
            }
            for ( j = 0; j < contourRef.getVertices().size() - 1; j++ ) {
                va = contourRef.getVertices().get(j);
                vb = contourRef.getVertices().get(j + 1);
                drawLine(imgRef, (int)va.getX(), (int)va.getY(),
                              (int)vb.getX(), (int)vb.getY(), color);
            }
            va = vb;
            vb = contourRef.getVertices().get(0);
            drawLine(imgRef, (int)va.getX(), (int)va.getY(),
                          (int)vb.getX(), (int)vb.getY(), color);
        }
    }

    private static int clamp(int value, int minValue, int maxValue)
    {
        if ( value < minValue ) {
            return minValue;
        }
        if ( value > maxValue ) {
            return maxValue;
        }
        return value;
    }

    /// BORROW: `yRangeRef`: valid during the call.
    private static void addFillEdge(List<List<FillEdge>> buckets,
        Vertex2D a, Vertex2D b, int imageHeight, int[] yRangeRef, int sortOrder)
    {
        double dx = b.getX() - a.getX();
        double dy = b.getY() - a.getY();

        if ( Math.abs(dx) < VSDK.EPSILON && Math.abs(dy) < VSDK.EPSILON ) {
            return;
        }
        if ( Math.abs(dy) < VSDK.EPSILON ) {
            return;
        }

        /// BORROW: `a`, `b`; valid in this method.
        Vertex2D topRef = a;
        /// BORROW: `a`, `b`; valid in this method.
        Vertex2D bottomRef = b;
        if ( a.getY() > b.getY() ) {
            topRef = b;
            bottomRef = a;
            dx = -dx;
            dy = -dy;
        }

        double inverseSlope = dx / dy;
        int yMin = (int)Math.ceil(topRef.getY());
        int yMaxExclusive = (int)Math.ceil(bottomRef.getY());

        if ( yMin >= yMaxExclusive ) {
            return;
        }

        int clippedYMin = clamp(yMin, 0, imageHeight);
        int clippedYMaxExclusive = clamp(yMaxExclusive, 0, imageHeight);

        if ( clippedYMin >= clippedYMaxExclusive ) {
            return;
        }

        FillEdge edge = new FillEdge();
        edge.setYMin(clippedYMin);
        edge.setYMaxExclusive(clippedYMaxExclusive);
        edge.setInverseSlope(inverseSlope);
        edge.setXAtCurrentY(topRef.getX() + (((double)clippedYMin) - topRef.getY()) * inverseSlope);
        edge.setSortOrder(sortOrder);

        buckets.get(clippedYMin).add(edge);
        yRangeRef[0] = Math.min(yRangeRef[0], clippedYMin);
        yRangeRef[1] = Math.max(yRangeRef[1], clippedYMaxExclusive);
    }

    /// BORROW: `imgRef`: valid during the call.
    private static void rasterizePolygonSpans(Image imgRef, Polygon2D polygon,
        SpanShader shader)
    {
        int imageWidth = imgRef.getXSize();
        int imageHeight = imgRef.getYSize();

        if ( imageWidth <= 0 || imageHeight <= 0 ) {
            return;
        }

        List<List<FillEdge>> buckets = new ArrayList<List<FillEdge>>(imageHeight);
        int y;
        for ( y = 0; y < imageHeight; y++ ) {
            buckets.add(new ArrayList<FillEdge>());
        }

        int[] yRange = {imageHeight, 0};
        int sortOrder = 0;
        int i;
        int j;

        for ( i = 0; i < polygon.getLoops().size(); i++ ) {
            /// BORROW: element of a list; valid in this method.
            _Polygon2DContour contourRef = polygon.getLoops().get(i);
            int vertexCount = contourRef.getVertices().size();
            if ( vertexCount < 2 ) {
                continue;
            }

            for ( j = 0; j < vertexCount; j++ ) {
                Vertex2D a = contourRef.getVertices().get(j);
                Vertex2D b = contourRef.getVertices().get((j + 1) % vertexCount);
                addFillEdge(buckets, a, b, imageHeight, yRange, sortOrder);
                sortOrder++;
            }
        }

        if ( yRange[0] >= yRange[1] ) {
            return;
        }

        List<FillEdge> activeEdges = new ArrayList<FillEdge>();

        for ( y = yRange[0]; y < yRange[1]; y++ ) {
            List<FillEdge> bucket = buckets.get(y);
            if ( !bucket.isEmpty() ) {
                activeEdges.addAll(bucket);
            }

            for ( i = activeEdges.size() - 1; i >= 0; i-- ) {
                if ( y >= activeEdges.get(i).getYMaxExclusive() ) {
                    activeEdges.remove(i);
                }
            }

            if ( activeEdges.size() < 2 ) {
                for ( i = 0; i < activeEdges.size(); i++ ) {
                    activeEdges.get(i).setXAtCurrentY(
                    activeEdges.get(i).getXAtCurrentY() + activeEdges.get(i).getInverseSlope());
                }
                continue;
            }

            Collections.sort(activeEdges, ACTIVE_EDGE_COMPARATOR);

            for ( i = 0; i + 1 < activeEdges.size(); i += 2 ) {
                double xLeft = activeEdges.get(i).getXAtCurrentY();
                double xRight = activeEdges.get(i + 1).getXAtCurrentY();

                if ( xLeft > xRight ) {
                    double tmp = xLeft;
                    xLeft = xRight;
                    xRight = tmp;
                }

                int xStart = (int)Math.ceil(xLeft);
                int xEndExclusive = (int)Math.ceil(xRight);

                if ( xEndExclusive <= 0 || xStart >= imageWidth ) {
                    continue;
                }

                xStart = clamp(xStart, 0, imageWidth);
                xEndExclusive = clamp(xEndExclusive, 0, imageWidth);

                if ( xStart < xEndExclusive ) {
                    shader.shade(imgRef, polygon, y, xStart, xEndExclusive);
                }
            }

            for ( i = 0; i < activeEdges.size(); i++ ) {
                activeEdges.get(i).setXAtCurrentY(
                    activeEdges.get(i).getXAtCurrentY() + activeEdges.get(i).getInverseSlope());
            }
        }
    }

    /**
    Current polygon filling rasterizer (scan-line) algorithm is a NAIVE
    implementation of the general macro-algorithm outlined at [FOLE1992].3.6.

    This implementation is working but inefficient, due to the fact that
    neither scanline coherence nor edge coherence is taken into account. This
    means that for each scanline, all polygon edges are intersected 
    analitically. This is the "brute-force technique" recommended to be
    avoided in [FOLE1992].3.6.3, but it is provided as reference to
    compare efficiency with other (clever) aproaches that makes use of
    mid-point algoritms for intersection finding, or "active edge tables"
    (AETs) for efficient edge-coherence based traversals.
    */
    /// BORROW: `imgRef`: valid during the call.
    public static void fillPolygon(Image imgRef, Polygon2D p, final RGBPixel color)
    {
        rasterizePolygonSpans(imgRef, p, new SpanShader() {
            /// BORROW: `imageRef`: valid during the call.
            @Override
            public void shade(Image imageRef, Polygon2D polygon, int y, int xStart,
                int xEndExclusive)
            {
                int x;
                for ( x = xStart; x < xEndExclusive; x++ ) {
                    imageRef.putPixelRgb(x, y, color);
                }
            }
        });
    }

    /**
    Given the current polygon `p` and the coordinate of a pixel (x, y),
    this method gives the interpolated color `outColor`.
    */
    public static void
    fillSmoothPolygonCalculateColor(
        Polygon2D p,
        double x,
        double y,
        RGBPixel outPixel)
    {
        Vertex2D va;
        int i;
        int j;
        double distance;
        double totaldistance = 0.0;

        double outR = 0.0;
        double outG = 0.0;
        double outB = 0.0;

        for ( i = 0; i < p.getLoops().size(); i++ ) {
            for ( j = 0; j < p.getLoops().get(i).getVertices().size(); j++ ) {
                va = p.getLoops().get(i).getVertices().get(j);
                distance = 1.0/(1.0+Math.sqrt((va.getX()-x)*(va.getX()-x) + 
                                              (va.getY()-y)*(va.getY()-y)));
                totaldistance += distance;
                outR += va.getColor().r() * distance;
                outG += va.getColor().g() * distance;
                outB += va.getColor().b() * distance;
            }
        }

        double normalizedR = outR / totaldistance;
        double normalizedG = outG / totaldistance;
        double normalizedB = outB / totaldistance;
        double clippedR = Math.max(0.0, Math.min(1.0, normalizedR));
        double clippedG = Math.max(0.0, Math.min(1.0, normalizedG));
        double clippedB = Math.max(0.0, Math.min(1.0, normalizedB));
        int rr = (int)(clippedR * 255.0);
        int gg = (int)(clippedG * 255.0);
        int bb = (int)(clippedB * 255.0);

        outPixel.setR(VSDK.unsigned8BitInteger2signedByte(rr));
        outPixel.setG(VSDK.unsigned8BitInteger2signedByte(gg));
        outPixel.setB(VSDK.unsigned8BitInteger2signedByte(bb));
    }

    /**
    Current polygon filling rasterizer (scan-line) algorithm is a NAIVE
    implementation of the general macro-algorithm outlined at [FOLE1992].3.6.

    This implementation is working but inefficient, due to the fact that
    neither scanline coherence nor edge coherence is taken into account. This
    means that for each scanline, all polygon edges are intersected 
    analitically. This is the "brute-force technique" recommended to be
    avoided in [FOLE1992].3.6.3, but it is provided as reference to
    compare efficiency with other (clever) aproaches that makes use of
    mid-point algoritms for intersection finding, or "active edge tables"
    (AETs) for efficient edge-coherence based traversals.
    */
    /// BORROW: `imgRef`: valid during the call.
    public static void fillSmoothPolygon(Image imgRef, Polygon2D p)
    {
        rasterizePolygonSpans(imgRef, p, new SpanShader() {
            /// BORROW: `imageRef`: valid during the call.
            @Override
            public void shade(Image imageRef, Polygon2D polygon, int y, int xStart,
                int xEndExclusive)
            {
                RGBPixel color = new RGBPixel();
                int x;
                for ( x = xStart; x < xEndExclusive; x++ ) {
                    fillSmoothPolygonCalculateColor(polygon, x, y, color);
                    imageRef.putPixelRgb(x, y, color);
                }
            }
        });
    }

}
