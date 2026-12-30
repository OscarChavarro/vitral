//= References:                                                             =
//= [BRES1965] Bresenham, J.E. "Algorithm for computer control of a digital =
//=            plotter" IBM Syst. J. 4, 1 (1965), 25-30.                    =
//= [FOLE1992] Foley, vanDam, Feiner, Hughes. "Computer Graphics, princi-   =
//=            ples and practice" - second edition, Addison Wesley, 1992.   =

import { Collections } from "../../../../java/util/Collections.js";
import type { Comparator } from "../../../../java/util/Comparator.js";
import { Double } from "../../../../java/lang/Double.js";
import { Integer } from "../../../../java/lang/Integer.js";
import { VSDK } from "../../common/VSDK.js";
import type { Vector3Dd } from "../../mathCore/linealAlgebra/Vector3Dd.js";
import { Vertex2D } from "../../environment/geometry/element/Vertex2D.js";
import { RGBPixel } from "../../media/image/RGBPixel.js";
import { Image } from "../../media/image/Image.js";
import type { Calligraphic2DBuffer } from "../../media/calligraphic/Calligraphic2DBuffer.js";
import type { RGBImageUncompressed } from "../../media/image/RGBImageUncompressed.js";
import { Polygon2D } from "../../environment/geometry/surface/polygon/Polygon2D.js";
import { _Polygon2DContour } from "../../environment/geometry/surface/polygon/_Polygon2DContour.js";
import { RenderingElement } from "../RenderingElement.js";

class FillEdge {
    private yMin = 0;
    private yMaxExclusive = 0;
    private xAtCurrentY = 0;
    private inverseSlope = 0;
    private sortOrder = 0;

    public setYMin(value: number): void {
        this.yMin = value;
    }

    public getYMaxExclusive(): number {
        return this.yMaxExclusive;
    }

    public setYMaxExclusive(value: number): void {
        this.yMaxExclusive = value;
    }

    public getXAtCurrentY(): number {
        return this.xAtCurrentY;
    }

    public setXAtCurrentY(value: number): void {
        this.xAtCurrentY = value;
    }

    public getInverseSlope(): number {
        return this.inverseSlope;
    }

    public setInverseSlope(value: number): void {
        this.inverseSlope = value;
    }

    public getSortOrder(): number {
        return this.sortOrder;
    }

    public setSortOrder(value: number): void {
        this.sortOrder = value;
    }
}

interface SpanShader {
    /// BORROW: `imgRef`: valid during the call
    shade(imgRef: Image, polygon: Polygon2D, y: number, xStart: number, xEndExclusive: number): void;
}

export class Rasterizer2D extends RenderingElement {
    private static readonly ACTIVE_EDGE_COMPARATOR: Comparator<FillEdge> = {
        compare(a: FillEdge, b: FillEdge): number {
            let cmp = Double.compare(a.getXAtCurrentY(), b.getXAtCurrentY());
            if (cmp !== 0) {
                return cmp;
            }

            cmp = Double.compare(a.getInverseSlope(), b.getInverseSlope());
            if (cmp !== 0) {
                return cmp;
            }

            return Integer.compare(a.getSortOrder(), b.getSortOrder());
        },
    };

    /**
    This algorithm implements the Bresenham line algoritm with NO CLIPPING!
    See [BRES1965].
    Note that this is a currently naive implementation that makes use
    of double floating point arithmetic, while original Bresenham algorithm
    make use of most efficient integer line arithmetic.
    */
    /// BORROW: `imgRef`: valid during the call
    public static drawLine(imgRef: Image, x0: number, y0: number, x1: number, y1: number, p: RGBPixel): void {
        let dx: number, dy: number;
        let dxdy: number;
        let dydx: number;
        let x: number, y: number;
        let xx: number, yy: number;

        dx = x1 - x0;
        dy = y1 - y0;

        if (Math.abs(dx) > VSDK.EPSILON && Math.abs(dy / dx) <= 1 && x1 > x0) {
            // Slope between -1 and 1
            dydx = dy / dx;
            for (x = x0, yy = y0; x <= x1; x++) {
                y = Math.trunc(yy);
                if (x >= 0 && x < imgRef.getXSize() && y >= 0 && y < imgRef.getYSize()) {
                    imgRef.putPixelRgb(x, y, p);
                }
                yy += dydx;
            }
        } else if (Math.abs(dx) > VSDK.EPSILON && Math.abs(dy / dx) <= 1 && x1 < x0) {
            // Slope between -1 and 1
            dydx = dy / dx;
            for (x = x1, yy = y1; x <= x0; x++) {
                y = Math.trunc(yy);
                if (x >= 0 && x < imgRef.getXSize() && y >= 0 && y < imgRef.getYSize()) {
                    imgRef.putPixelRgb(x, y, p);
                }
                yy += dydx;
            }
        } else if (Math.abs(dy) > VSDK.EPSILON && y1 > y0) {
            // Slope greater than 1 or less than -1
            dxdy = dx / dy;
            for (y = y0, xx = x0; y <= y1; y++) {
                x = Math.trunc(xx);
                if (x >= 0 && x < imgRef.getXSize() && y >= 0 && y < imgRef.getYSize()) {
                    imgRef.putPixelRgb(x, y, p);
                }
                xx += dxdy;
            }
        } else if (Math.abs(dy) > VSDK.EPSILON && y1 < y0) {
            // Slope greater than 1 or less than -1
            dxdy = dx / dy;
            for (y = y1, xx = x1; y <= y0; y++) {
                x = Math.trunc(xx);
                if (x >= 0 && x < imgRef.getXSize() && y >= 0 && y < imgRef.getYSize()) {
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
    /// BORROW: `lineSetRef`, `inOutRasterViewportRef`: valid during the call
    public static exportRgbImage(lineSetRef: Calligraphic2DBuffer, inOutRasterViewportRef: RGBImageUncompressed): void {
        const xt: number = inOutRasterViewportRef.getXSize();
        const yt: number = inOutRasterViewportRef.getYSize();

        let e0: Vector3Dd;
        let e1: Vector3Dd;
        let x0: number, y0: number, x1: number, y1: number;
        const pixel: RGBPixel = new RGBPixel(-1, -1, -1);

        for (let j = 0; j < lineSetRef.getNumLines(); j++) {
            const segment: [Vector3Dd, Vector3Dd] = lineSetRef.get2DLine(j);
            e0 = segment[0];
            e1 = segment[1];
            x0 = Math.trunc((xt - 1) * ((e0.x() + 1) / 2));
            y0 = Math.trunc((yt - 1) * (1 - (e0.y() + 1) / 2));
            x1 = Math.trunc((xt - 1) * ((e1.x() + 1) / 2));
            y1 = Math.trunc((yt - 1) * (1 - (e1.y() + 1) / 2));
            Rasterizer2D.drawLine(inOutRasterViewportRef, x0, y0, x1, y1, pixel);
        }
    }

    /**
    Draws a lines outline from a given polygon.
    */
    /// BORROW: `imgRef`: valid during the call
    public static drawPolygon(imgRef: Image, p: Polygon2D, color: RGBPixel): void {
        let va: Vertex2D;
        let vb: Vertex2D | null = null;
        let i: number;
        let j: number;

        for (i = 0; i < p.getLoops().length; i++) {
            /// BORROW: element of `p.getLoops()`; valid in this function
            const contourRef: _Polygon2DContour = p.getLoops()[i]!;
            if (contourRef.getVertices().length < 2) {
                continue;
            }
            for (j = 0; j < contourRef.getVertices().length - 1; j++) {
                va = contourRef.getVertices()[j]!;
                vb = contourRef.getVertices()[j + 1]!;
                Rasterizer2D.drawLine(
                    imgRef,
                    Math.trunc(va.getX()),
                    Math.trunc(va.getY()),
                    Math.trunc(vb.getX()),
                    Math.trunc(vb.getY()),
                    color,
                );
            }
            va = vb!;
            vb = contourRef.getVertices()[0]!;
            Rasterizer2D.drawLine(
                imgRef,
                Math.trunc(va.getX()),
                Math.trunc(va.getY()),
                Math.trunc(vb.getX()),
                Math.trunc(vb.getY()),
                color,
            );
        }
    }

    private static clamp(value: number, minValue: number, maxValue: number): number {
        if (value < minValue) {
            return minValue;
        }
        if (value > maxValue) {
            return maxValue;
        }
        return value;
    }

    /// BORROW: `yRangeRef`: valid during the call
    private static addFillEdge(
        buckets: FillEdge[][],
        a: Vertex2D,
        b: Vertex2D,
        imageHeight: number,
        yRangeRef: number[],
        sortOrder: number,
    ): void {
        let dx = b.getX() - a.getX();
        let dy = b.getY() - a.getY();

        if (Math.abs(dx) < VSDK.EPSILON && Math.abs(dy) < VSDK.EPSILON) {
            return;
        }
        if (Math.abs(dy) < VSDK.EPSILON) {
            return;
        }

        let top = a;
        let bottom = b;
        if (a.getY() > b.getY()) {
            top = b;
            bottom = a;
            dx = -dx;
            dy = -dy;
        }

        const inverseSlope = dx / dy;
        const yMin = Math.trunc(Math.ceil(top.getY()));
        const yMaxExclusive = Math.trunc(Math.ceil(bottom.getY()));

        if (yMin >= yMaxExclusive) {
            return;
        }

        const clippedYMin = Rasterizer2D.clamp(yMin, 0, imageHeight);
        const clippedYMaxExclusive = Rasterizer2D.clamp(yMaxExclusive, 0, imageHeight);

        if (clippedYMin >= clippedYMaxExclusive) {
            return;
        }

        const edge = new FillEdge();
        edge.setYMin(clippedYMin);
        edge.setYMaxExclusive(clippedYMaxExclusive);
        edge.setInverseSlope(inverseSlope);
        edge.setXAtCurrentY(top.getX() + (clippedYMin - top.getY()) * inverseSlope);
        edge.setSortOrder(sortOrder);

        buckets[clippedYMin]!.push(edge);
        yRangeRef[0] = Math.min(yRangeRef[0]!, clippedYMin);
        yRangeRef[1] = Math.max(yRangeRef[1]!, clippedYMaxExclusive);
    }

    /// BORROW: `imgRef`: valid during the call
    private static rasterizePolygonSpans(imgRef: Image, polygon: Polygon2D, shader: SpanShader): void {
        const imageWidth = imgRef.getXSize();
        const imageHeight = imgRef.getYSize();

        if (imageWidth <= 0 || imageHeight <= 0) {
            return;
        }

        const buckets: FillEdge[][] = [];
        let y: number;
        for (y = 0; y < imageHeight; y++) {
            buckets.push([]);
        }

        const yRange: number[] = [imageHeight, 0];
        let sortOrder = 0;
        let i: number;
        let j: number;

        for (i = 0; i < polygon.getLoops().length; i++) {
            /// BORROW: element of `polygon.getLoops()`; valid in this function
            const contourRef: _Polygon2DContour = polygon.getLoops()[i]!;
            const vertexCount = contourRef.getVertices().length;
            if (vertexCount < 2) {
                continue;
            }

            for (j = 0; j < vertexCount; j++) {
                const a: Vertex2D = contourRef.getVertices()[j]!;
                const b: Vertex2D = contourRef.getVertices()[(j + 1) % vertexCount]!;
                Rasterizer2D.addFillEdge(buckets, a, b, imageHeight, yRange, sortOrder);
                sortOrder++;
            }
        }

        if (yRange[0]! >= yRange[1]!) {
            return;
        }

        const activeEdges: FillEdge[] = [];

        for (y = yRange[0]!; y < yRange[1]!; y++) {
            const bucket: FillEdge[] = buckets[y]!;
            if (bucket.length !== 0) {
                activeEdges.push(...bucket);
            }

            for (i = activeEdges.length - 1; i >= 0; i--) {
                if (y >= activeEdges[i]!.getYMaxExclusive()) {
                    activeEdges.splice(i, 1);
                }
            }

            if (activeEdges.length < 2) {
                for (i = 0; i < activeEdges.length; i++) {
                    activeEdges[i]!.setXAtCurrentY(
                        activeEdges[i]!.getXAtCurrentY() + activeEdges[i]!.getInverseSlope(),
                    );
                }
                continue;
            }

            Collections.sort(activeEdges, Rasterizer2D.ACTIVE_EDGE_COMPARATOR);

            for (i = 0; i + 1 < activeEdges.length; i += 2) {
                let xLeft = activeEdges[i]!.getXAtCurrentY();
                let xRight = activeEdges[i + 1]!.getXAtCurrentY();

                if (xLeft > xRight) {
                    const tmp = xLeft;
                    xLeft = xRight;
                    xRight = tmp;
                }

                let xStart = Math.trunc(Math.ceil(xLeft));
                let xEndExclusive = Math.trunc(Math.ceil(xRight));

                if (xEndExclusive <= 0 || xStart >= imageWidth) {
                    continue;
                }

                xStart = Rasterizer2D.clamp(xStart, 0, imageWidth);
                xEndExclusive = Rasterizer2D.clamp(xEndExclusive, 0, imageWidth);

                if (xStart < xEndExclusive) {
                    shader.shade(imgRef, polygon, y, xStart, xEndExclusive);
                }
            }

            for (i = 0; i < activeEdges.length; i++) {
                activeEdges[i]!.setXAtCurrentY(activeEdges[i]!.getXAtCurrentY() + activeEdges[i]!.getInverseSlope());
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
    /// BORROW: `imgRef`: valid during the call
    public static fillPolygon(imgRef: Image, p: Polygon2D, color: RGBPixel): void {
        Rasterizer2D.rasterizePolygonSpans(imgRef, p, {
            shade(image: Image, polygon: Polygon2D, y: number, xStart: number, xEndExclusive: number): void {
                let x: number;
                for (x = xStart; x < xEndExclusive; x++) {
                    image.putPixelRgb(x, y, color);
                }
            },
        });
    }

    /**
    Given the current polygon `p` and the coordinate of a pixel (x, y),
    this method gives the interpolated color `outColor`.
    */
    public static fillSmoothPolygonCalculateColor(p: Polygon2D, x: number, y: number, outPixel: RGBPixel): void {
        let va: Vertex2D;
        let i: number;
        let j: number;
        let distance: number;
        let totaldistance = 0.0;

        let outR = 0.0;
        let outG = 0.0;
        let outB = 0.0;

        for (i = 0; i < p.getLoops().length; i++) {
            for (j = 0; j < p.getLoops()[i]!.getVertices().length; j++) {
                va = p.getLoops()[i]!.getVertices()[j]!;
                distance =
                    1.0 / (1.0 + Math.sqrt((va.getX() - x) * (va.getX() - x) + (va.getY() - y) * (va.getY() - y)));
                totaldistance += distance;
                outR += va.getColor().r() * distance;
                outG += va.getColor().g() * distance;
                outB += va.getColor().b() * distance;
            }
        }

        const normalizedR = outR / totaldistance;
        const normalizedG = outG / totaldistance;
        const normalizedB = outB / totaldistance;
        const clippedR = Math.max(0.0, Math.min(1.0, normalizedR));
        const clippedG = Math.max(0.0, Math.min(1.0, normalizedG));
        const clippedB = Math.max(0.0, Math.min(1.0, normalizedB));
        const rr = Math.trunc(clippedR * 255.0);
        const gg = Math.trunc(clippedG * 255.0);
        const bb = Math.trunc(clippedB * 255.0);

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
    /// BORROW: `imgRef`: valid during the call
    public static fillSmoothPolygon(imgRef: Image, p: Polygon2D): void {
        Rasterizer2D.rasterizePolygonSpans(imgRef, p, {
            shade(image: Image, polygon: Polygon2D, y: number, xStart: number, xEndExclusive: number): void {
                const color = new RGBPixel();
                let x: number;
                for (x = xStart; x < xEndExclusive; x++) {
                    Rasterizer2D.fillSmoothPolygonCalculateColor(polygon, x, y, color);
                    image.putPixelRgb(x, y, color);
                }
            },
        });
    }
}
