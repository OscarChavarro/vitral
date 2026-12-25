import type { Polygon2D } from "../../../../surface/polygon/Polygon2D.js";
import { _ContourData } from "./_ContourData.js";
import { _FilledRegion } from "./_FilledRegion.js";
import { _IndexedVertex } from "./_IndexedVertex.js";

/**
Finds the pieces of the interior of a polygon from the nesting of its contours.
*/
export class _FilledRegionFinder {
    private static readonly EPSILON = 1e-9;
    private static readonly MINIMUM_SIZE = 1024;
    private static readonly MAXIMUM_COORDINATE = 268435456;

    private constructor() {}

    /**
    A contour inside of another one is a hole, and so on alternately. The
    contours without area are ignored.
    */
    public static find(polygon: Polygon2D): _FilledRegion[] {
        const contours = this.flattenContours(polygon);
        this.classifyContourHierarchy(contours);

        const regions: _FilledRegion[] = [];
        for (const contour of contours) {
            if (contour.getDepth() % 2 === 0) continue;
            const region = new _FilledRegion(this.prepareContour(contour, true));
            if (region.getOuter().length < 3) continue;
            for (const child of contour.getChildContours()) {
                const hole = this.prepareContour(contours[child]!, false);
                if (hole.length >= 3) region.getHoles().push(hole);
            }
            regions.push(region);
        }
        return regions;
    }

    private static prepareContour(contour: _ContourData, isCounterClockwise: boolean): _IndexedVertex[] {
        const vertices = [...contour.getVertices()];
        this.normalizeOrientation(vertices, isCounterClockwise);
        return this.removeConsecutiveDuplicates(vertices);
    }

    /**
    The triangulators compare the coordinates with fixed tolerances, so the
    contours are scaled to a similar size.
    @returns power of two, so that the scaled coordinates are exact
    */
    private static computeScale(input: Polygon2D): number {
        let minimumX = Infinity;
        let maximumX = -Infinity;
        let minimumY = Infinity;
        let maximumY = -Infinity;
        /// BORROW: element of `input.getLoops()`; valid in this function
        for (const contourRef of input.getLoops()) {
            for (const vertex of contourRef.getVertices()) {
                minimumX = Math.min(minimumX, vertex.getX());
                maximumX = Math.max(maximumX, vertex.getX());
                minimumY = Math.min(minimumY, vertex.getY());
                maximumY = Math.max(maximumY, vertex.getY());
            }
        }
        const size = Math.max(maximumX - minimumX, maximumY - minimumY);
        const farthest = Math.max(Math.abs(minimumX), Math.abs(maximumX), Math.abs(minimumY), Math.abs(maximumY));
        if (!(size > 0) || farthest === Infinity) return 1;

        let scale = 1;
        while (scale * size < this.MINIMUM_SIZE && scale * farthest < this.MAXIMUM_COORDINATE) scale *= 2;
        while (scale * farthest > this.MAXIMUM_COORDINATE) scale *= 0.5;
        return scale;
    }

    private static flattenContours(input: Polygon2D): _ContourData[] {
        const scale = this.computeScale(input);
        const result: _ContourData[] = [];
        let flattened = 0;
        /// BORROW: element of `input.getLoops()`; valid in this function
        for (const loopRef of input.getLoops()) {
            if (loopRef.getVertices().length === 0) continue;
            const contour = new _ContourData();
            for (const vertex of loopRef.getVertices())
                contour
                    .getVertices()
                    .push(new _IndexedVertex(scale * vertex.getX(), scale * vertex.getY(), flattened++));
            contour.setSignedArea(this.signedArea(contour.getVertices()));
            if (Math.abs(contour.getSignedArea()) > this.EPSILON) result.push(contour);
        }
        return result;
    }

    private static classifyContourHierarchy(contours: _ContourData[]): void {
        for (let i = 0; i < contours.length; i++) {
            const contour = contours[i]!,
                probe = contour.getVertices()[0]!;
            let best = Infinity;
            for (let j = 0; j < contours.length; j++) {
                if (i === j) continue;
                const candidate = contours[j]!,
                    area = Math.abs(candidate.getSignedArea());
                if (area <= Math.abs(contour.getSignedArea()) + this.EPSILON) continue;
                if (this.containsPoint(candidate.getVertices(), probe.getX(), probe.getY()) && area < best) {
                    best = area;
                    contour.setParentContour(j);
                }
            }
        }
        for (let i = 0; i < contours.length; i++) this.computeDepth(contours, i);
        for (let i = 0; i < contours.length; i++)
            if (contours[i]!.getParentContour() >= 0)
                contours[contours[i]!.getParentContour()]!.getChildContours().push(i);
    }

    private static computeDepth(contours: _ContourData[], index: number): number {
        const contour = contours[index]!;
        if (contour.getDepth() >= 0) return contour.getDepth();
        contour.setDepth(
            contour.getParentContour() < 0 ? 1 : this.computeDepth(contours, contour.getParentContour()) + 1,
        );
        return contour.getDepth();
    }

    private static normalizeOrientation(vertices: _IndexedVertex[], ccw: boolean): void {
        if ((ccw && this.signedArea(vertices) < 0) || (!ccw && this.signedArea(vertices) > 0)) vertices.reverse();
    }

    public static containsPoint(contour: _IndexedVertex[], x: number, y: number): boolean {
        let inside = false;
        for (let i = 0, j = contour.length - 1; i < contour.length; j = i++) {
            const a = contour[i]!,
                b = contour[j]!;
            if (this.pointOnSegment(x, y, a, b)) return true;
            if (
                a.getY() > y !== b.getY() > y &&
                x < ((b.getX() - a.getX()) * (y - a.getY())) / (b.getY() - a.getY()) + a.getX()
            )
                inside = !inside;
        }
        return inside;
    }

    public static pointOnSegment(x: number, y: number, a: _IndexedVertex, b: _IndexedVertex): boolean {
        const area = (b.getX() - a.getX()) * (y - a.getY()) - (b.getY() - a.getY()) * (x - a.getX());
        return (
            Math.abs(area) <= this.EPSILON &&
            x >= Math.min(a.getX(), b.getX()) - this.EPSILON &&
            x <= Math.max(a.getX(), b.getX()) + this.EPSILON &&
            y >= Math.min(a.getY(), b.getY()) - this.EPSILON &&
            y <= Math.max(a.getY(), b.getY()) + this.EPSILON
        );
    }

    public static samePoint(a: _IndexedVertex, b: _IndexedVertex): boolean {
        return Math.abs(a.getX() - b.getX()) <= this.EPSILON && Math.abs(a.getY() - b.getY()) <= this.EPSILON;
    }

    public static signedArea(vertices: _IndexedVertex[]): number {
        let area = 0;
        for (let i = 0; i < vertices.length; i++) {
            const next = vertices[(i + 1) % vertices.length]!;
            area += vertices[i]!.getX() * next.getY() - next.getX() * vertices[i]!.getY();
        }
        return area / 2;
    }

    public static removeConsecutiveDuplicates(polygon: _IndexedVertex[]): _IndexedVertex[] {
        const result: _IndexedVertex[] = [];
        for (const vertex of polygon)
            if (result.length === 0 || !this.samePoint(result[result.length - 1]!, vertex)) result.push(vertex);
        if (result.length > 1 && this.samePoint(result[0]!, result[result.length - 1]!)) result.pop();
        return result;
    }
}
