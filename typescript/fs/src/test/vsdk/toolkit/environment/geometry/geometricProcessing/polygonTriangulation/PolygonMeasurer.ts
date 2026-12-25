import { JavaMath, type Polygon2D, type Vertex2D } from "@vitral/base";

export class BoundingBox2D {
    public constructor(
        public readonly minX: number,
        public readonly minY: number,
        public readonly maxX: number,
        public readonly maxY: number,
    ) {}

    public width(): number {
        return this.maxX - this.minX;
    }

    public height(): number {
        return this.maxY - this.minY;
    }
}

class Segment {
    public constructor(
        public readonly low: Vertex2D,
        public readonly high: Vertex2D,
    ) {}

    public xAt(y: number): number {
        return (
            this.low.getX() +
            (this.high.getX() - this.low.getX()) * ((y - this.low.getY()) / (this.high.getY() - this.low.getY()))
        );
    }
}

/**
Properties of a polygon whose interior is defined by the even-odd rule. They do
not depend on any triangulation, so they are used to verify them.
*/
export class PolygonMeasurer {
    private static collectNonHorizontalSegments(polygon: Polygon2D): Segment[] {
        const segments: Segment[] = [];
        for (const contour of polygon.getLoops()) {
            const loop = contour.getVertices();
            for (let j = 0; j < loop.length; ++j) {
                const a = loop[j]!;
                const b = loop[(j + 1) % loop.length]!;
                if (a.getY() < b.getY()) {
                    segments.push(new Segment(a, b));
                } else if (b.getY() < a.getY()) {
                    segments.push(new Segment(b, a));
                }
            }
        }
        return segments;
    }

    private static addCrossingHeight(s: Segment, t: Segment, heights: number[]): void {
        const yMin = JavaMath.max(s.low.getY(), t.low.getY());
        const yMax = JavaMath.min(s.high.getY(), t.high.getY());
        if (yMin >= yMax) {
            return;
        }
        const lowGap = s.xAt(yMin) - t.xAt(yMin);
        const highGap = s.xAt(yMax) - t.xAt(yMax);
        if ((lowGap < 0.0 && highGap > 0.0) || (lowGap > 0.0 && highGap < 0.0)) {
            heights.push(yMin + (yMax - yMin) * (lowGap / (lowGap - highGap)));
        }
    }

    public static boundingBox(polygon: Polygon2D): BoundingBox2D {
        const minMax = polygon.getMinMax();
        return new BoundingBox2D(minMax[0]!, minMax[1]!, minMax[3]!, minMax[4]!);
    }

    /**
    The polygon is cut in horizontal slabs, at its vertices and at the crossings of
    its edges. Inside a slab, every piece of the polygon is a trapezoid.
    */
    public static area(polygon: Polygon2D): number {
        const segments = PolygonMeasurer.collectNonHorizontalSegments(polygon);
        const heights: number[] = [];
        for (let i = 0; i < segments.length; ++i) {
            heights.push(segments[i]!.low.getY());
            heights.push(segments[i]!.high.getY());
            for (let j = i + 1; j < segments.length; ++j) {
                PolygonMeasurer.addCrossingHeight(segments[i]!, segments[j]!, heights);
            }
        }
        heights.sort((a, b) => a - b);

        let area = 0.0;
        const crossings: number[] = [];
        for (let i = 0; i + 1 < heights.length; ++i) {
            const slabHeight = heights[i + 1]! - heights[i]!;
            if (slabHeight === 0.0) {
                continue;
            }
            const y = heights[i]! + slabHeight / 2.0;
            crossings.length = 0;
            for (const segment of segments) {
                if (segment.low.getY() <= y && y < segment.high.getY()) {
                    crossings.push(segment.xAt(y));
                }
            }
            crossings.sort((a, b) => a - b);
            for (let j = 0; j + 1 < crossings.length; j += 2) {
                area += (crossings[j + 1]! - crossings[j]!) * slabHeight;
            }
        }
        return area;
    }

    public static contains(polygon: Polygon2D, x: number, y: number): boolean {
        let inside = false;
        for (const segment of PolygonMeasurer.collectNonHorizontalSegments(polygon)) {
            if (segment.low.getY() <= y && y < segment.high.getY() && x < segment.xAt(y)) {
                inside = !inside;
            }
        }
        return inside;
    }
}
