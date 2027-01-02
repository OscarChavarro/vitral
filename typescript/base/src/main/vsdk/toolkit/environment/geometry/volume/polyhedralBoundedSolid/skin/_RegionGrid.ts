import { Double } from "../../../../../../../java/lang/Double.js";
import { Math as JavaMath } from "../../../../../../../java/lang/Math.js";
import { ArrayList } from "../../../../../../../java/util/ArrayList.js";
import { Vector2Dd } from "../../../../../mathCore/linealAlgebra/Vector2Dd.js";
import type { PolygonTriangulator } from "../../../geometricProcessing/polygonTriangulation/PolygonTriangulator.js";
import { DelaunayTriangulator } from "../../../geometricProcessing/polygonTriangulation/delaunay/DelaunayTriangulator.js";
import { RefinedTriangulator } from "../../../geometricProcessing/polygonTriangulation/delaunayRefinement/RefinedTriangulator.js";
import { _PlanarContours } from "./_PlanarContours.js";

/**
The lines that divide a region. When it has only right angles they go in two
directions, and cross the whole region; if not, there are only points in its
border.
*/
export class _RegionGrid {
    private readonly tolerance: number;
    /// In the directions of the lines, when there are only right angles
    /// OWN: the lists belong to this object; released with it.
    private readonly contours: ArrayList<ArrayList<Vector2Dd>>;
    /// The first direction of the lines, or null when there are other angles
    private readonly axis: Vector2Dd | null;
    /// Sorted: the lines of constant first coordinate, and the ones of the second
    /// OWN: the lists belong to this object; released with it.
    private readonly lines: ArrayList<ArrayList<number>>;
    private readonly bounds: number[];

    /**
    @param ends receives the points where its lines meet its border
    */
    /// BORROW: `region`, `ends`: valid during the call.
    public constructor(region: ArrayList<ArrayList<Vector2Dd>>, tolerance: number, ends: ArrayList<Vector2Dd>) {
        this.tolerance = tolerance;
        this.axis = _RegionGrid.findAxis(region, tolerance);
        this.lines = new ArrayList<ArrayList<number>>();
        this.lines.add(new ArrayList<number>());
        this.lines.add(new ArrayList<number>());
        this.contours = new ArrayList<ArrayList<Vector2Dd>>();
        for (let i = 0; i < region.size(); i++) {
            const contour = new ArrayList<Vector2Dd>();
            for (let j = 0; j < region.get(i).size(); j++) {
                contour.add(this.axis === null ? region.get(i).get(j) : this.turned(region.get(i).get(j)));
            }
            this.contours.add(contour);
        }
        this.bounds = _PlanarContours.boundsOf(this.contours);
        for (let i = 0; i < region.size(); i++) {
            for (let j = 0; j < region.get(i).size(); j++) {
                if (this.axis === null) {
                    ends.add(region.get(i).get(j));
                } else {
                    this.addLine(0, this.contours.get(i).get(j).x(), ends);
                    this.addLine(1, this.contours.get(i).get(j).y(), ends);
                }
            }
        }
    }

    /**
    Makes a corner in a point, when it is in the border of the region.

    @param ends receives the points where the new lines meet the border
    */
    /// BORROW: `ends`: valid during the call.
    public addBorderPoint(point: Vector2Dd, ends: ArrayList<Vector2Dd>): void {
        const place = this.axis === null ? point : this.turned(point);
        if (
            place.x() < this.bounds[0]! - this.tolerance ||
            place.x() > this.bounds[2]! + this.tolerance ||
            place.y() < this.bounds[1]! - this.tolerance ||
            place.y() > this.bounds[3]! + this.tolerance
        ) {
            return;
        }
        for (let i = 0; i < this.contours.size(); i++) {
            const contour = this.contours.get(i);
            for (let j = 0; j < contour.size(); j++) {
                const start = contour.get(j);
                const end = _PlanarContours.next(contour, j);
                if (
                    _PlanarContours.distanceToSegment(place, start, end) > this.tolerance ||
                    Vector2Dd.distance(place, start) <= this.tolerance ||
                    Vector2Dd.distance(place, end) <= this.tolerance
                ) {
                    continue;
                }
                if (this.axis === null) {
                    contour.add(j + 1, place);
                    return;
                }
                if (JavaMath.abs(end.x() - start.x()) > JavaMath.abs(end.y() - start.y())) {
                    this.addLine(0, place.x(), ends);
                } else {
                    this.addLine(1, place.y(), ends);
                }
            }
        }
    }

    /**
    @param largestSize 0 for any
    @param largestProportion 0 for any
    @param smallestSize length of the parts that the proportion can ask for
    @return rectangles or triangles, counterclockwise
    */
    /// OWN (return): new object; the caller holds it.
    public divide(
        largestSize: number,
        largestProportion: number,
        smallestSize: number,
    ): ArrayList<ArrayList<Vector2Dd>> {
        if (this.axis === null) {
            return this.triangulate(largestSize);
        }
        let first = _RegionGrid.divideIntervals(this.lines.get(0), largestSize);
        let second = _RegionGrid.divideIntervals(this.lines.get(1), largestSize);
        if (largestProportion > 0.0) {
            const firstLimit = JavaMath.max(smallestSize, largestProportion * _RegionGrid.smallestInterval(second));
            second = _RegionGrid.divideIntervals(
                second,
                JavaMath.max(smallestSize, largestProportion * _RegionGrid.smallestInterval(first)),
            );
            first = _RegionGrid.divideIntervals(first, firstLimit);
        }

        const rectangles = new ArrayList<ArrayList<Vector2Dd>>();
        for (let i = 1; i < first.size(); i++) {
            for (let j = 1; j < second.size(); j++) {
                const left = first.get(i - 1);
                const right = first.get(i);
                const bottom = second.get(j - 1);
                const top = second.get(j);
                if (
                    _PlanarContours.contains(this.contours, new Vector2Dd((left + right) / 2.0, (bottom + top) / 2.0))
                ) {
                    const rectangle = new ArrayList<Vector2Dd>();
                    rectangle.add(this.returned(left, bottom));
                    rectangle.add(this.returned(right, bottom));
                    rectangle.add(this.returned(right, top));
                    rectangle.add(this.returned(left, top));
                    rectangles.add(rectangle);
                }
            }
        }
        return rectangles;
    }

    private triangulate(largestSize: number): ArrayList<ArrayList<Vector2Dd>> {
        const polygon = _PlanarContours.toPolygon(this.contours);
        const triangulator: PolygonTriangulator =
            largestSize > 0.0 ? new RefinedTriangulator(largestSize) : new DelaunayTriangulator();
        const mesh = triangulator.triangulate(polygon);
        const triangles = new ArrayList<ArrayList<Vector2Dd>>();
        for (let i = 0; i < mesh.getTriangleCount(); i++) {
            const triangle = new ArrayList<Vector2Dd>();
            for (let j = 0; j < 3; j++) {
                triangle.add(mesh.getTriangleVertex(i, j));
            }
            triangles.add(triangle);
        }
        return triangles;
    }

    /// BORROW: `region`: valid during the call.
    private static findAxis(region: ArrayList<ArrayList<Vector2Dd>>, tolerance: number): Vector2Dd | null {
        let longest = new Vector2Dd();
        for (let i = 0; i < region.size(); i++) {
            for (let j = 0; j < region.get(i).size(); j++) {
                const side = _PlanarContours.next(region.get(i), j).subtract(region.get(i).get(j));
                if (side.length() > longest.length()) {
                    longest = side;
                }
            }
        }
        let direction = longest.multiply(1.0 / longest.length());
        // In the first quarter, so that turned regions of one face agree
        for (let i = 0; i < 3 && (direction.x() <= 0.0 || direction.y() < 0.0); i++) {
            direction = new Vector2Dd(-direction.y(), direction.x());
        }
        for (let i = 0; i < region.size(); i++) {
            for (let j = 0; j < region.get(i).size(); j++) {
                const side = _PlanarContours.next(region.get(i), j).subtract(region.get(i).get(j));
                if (
                    JavaMath.abs(_PlanarContours.cross(direction, side)) > tolerance &&
                    JavaMath.abs(_PlanarContours.dot(direction, side)) > tolerance
                ) {
                    return null;
                }
            }
        }
        return direction;
    }

    /// BORROW: `ends`: valid during the call.
    private addLine(direction: number, value: number, ends: ArrayList<Vector2Dd>): void {
        const values = this.lines.get(direction);
        let place = 0;
        while (place < values.size() && values.get(place) < value - this.tolerance) {
            place++;
        }
        if (place < values.size() && values.get(place) <= value + this.tolerance) {
            return;
        }
        values.add(place, value);
        for (let i = 0; i < this.contours.size(); i++) {
            for (let j = 0; j < this.contours.get(i).size(); j++) {
                const start = this.contours.get(i).get(j);
                const end = _PlanarContours.next(this.contours.get(i), j);
                const from = direction === 0 ? start.x() : start.y();
                const to = direction === 0 ? end.x() : end.y();
                if (
                    JavaMath.abs(to - from) > this.tolerance &&
                    value > JavaMath.min(from, to) - this.tolerance &&
                    value < JavaMath.max(from, to) + this.tolerance
                ) {
                    ends.add(direction === 0 ? this.returned(value, start.y()) : this.returned(start.x(), value));
                }
            }
        }
    }

    /** Java narrowing conversion `(int)double`. */
    private static toInt(value: number): number {
        if (Number.isNaN(value)) {
            return 0;
        }
        return Math.trunc(JavaMath.max(-2147483648, JavaMath.min(2147483647, value)));
    }

    /// BORROW: `values`: valid during the call.
    private static divideIntervals(values: ArrayList<number>, limit: number): ArrayList<number> {
        const result = new ArrayList<number>();
        result.add(values.get(0));
        for (let i = 1; i < values.size(); i++) {
            const length = values.get(i) - values.get(i - 1);
            const count = limit > 0.0 ? JavaMath.max(1, _RegionGrid.toInt(JavaMath.ceil(length / limit - 1.0e-6))) : 1;
            for (let j = 1; j < count; j++) {
                result.add(values.get(i - 1) + (length * j) / count);
            }
            result.add(values.get(i));
        }
        return result;
    }

    /// BORROW: `values`: valid during the call.
    private static smallestInterval(values: ArrayList<number>): number {
        let smallest = Double.MAX_VALUE;
        for (let i = 1; i < values.size(); i++) {
            smallest = JavaMath.min(smallest, values.get(i) - values.get(i - 1));
        }
        return smallest;
    }

    private turned(point: Vector2Dd): Vector2Dd {
        return new Vector2Dd(_PlanarContours.dot(this.axis!, point), _PlanarContours.cross(this.axis!, point));
    }

    private returned(first: number, second: number): Vector2Dd {
        return new Vector2Dd(
            this.axis!.x() * first - this.axis!.y() * second,
            this.axis!.y() * first + this.axis!.x() * second,
        );
    }
}
