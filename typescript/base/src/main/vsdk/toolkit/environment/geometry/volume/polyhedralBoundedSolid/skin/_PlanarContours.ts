import { ArithmeticException } from "../../../../../../../java/lang/ArithmeticException.js";
import { Double } from "../../../../../../../java/lang/Double.js";
import { Math as JavaMath } from "../../../../../../../java/lang/Math.js";
import { ArrayList } from "../../../../../../../java/util/ArrayList.js";
import { Vector2Dd } from "../../../../../mathCore/linealAlgebra/Vector2Dd.js";
import { WeilerAthertonPolygonClipper } from "../../../geometricProcessing/polygonClippers/genericPolygonClipper/WeilerAthertonPolygonClipper.js";
import { Polygon2D } from "../../../surface/polygon/Polygon2D.js";

/**
Operations over sets of closed contours of a plane. The inside is at the left
of each contour: the outer ones are counterclockwise, and the holes clockwise.
*/
export class _PlanarContours {
    private static readonly MINIMUM_CONTACT_FRACTION = 1.0e-9;
    /// How far from a contour its inside is looked for, in tolerances
    private static readonly PROBE_STEPS = 4.0;

    private constructor() {}

    public static cross(first: Vector2Dd, second: Vector2Dd): number {
        return first.x() * second.y() - first.y() * second.x();
    }

    public static dot(first: Vector2Dd, second: Vector2Dd): number {
        return first.x() * second.x() + first.y() * second.y();
    }

    public static direction(from: Vector2Dd, to: Vector2Dd): Vector2Dd {
        const offset = to.subtract(from);
        return offset.multiply(1.0 / offset.length());
    }

    /// BORROW: `contour`: valid during the call.
    public static next(contour: ArrayList<Vector2Dd>, index: number): Vector2Dd {
        return contour.get((index + 1) % contour.size());
    }

    /// BORROW: `contour`: valid during the call.
    public static previous(contour: ArrayList<Vector2Dd>, index: number): Vector2Dd {
        return contour.get((index + contour.size() - 1) % contour.size());
    }

    /**
    @return the area, negative for a hole
    */
    /// BORROW: `contour`: valid during the call.
    public static signedArea(contour: ArrayList<Vector2Dd>): number {
        let sum = 0.0;
        for (let i = 2; i < contour.size(); i++) {
            sum += _PlanarContours.cross(
                contour.get(i - 1).subtract(contour.get(0)),
                contour.get(i).subtract(contour.get(0)),
            );
        }
        return sum / 2.0;
    }

    /// BORROW: `contours`: valid during the call.
    public static areaOf(contours: ArrayList<ArrayList<Vector2Dd>>): number {
        let sum = 0.0;
        for (let i = 0; i < contours.size(); i++) {
            sum += _PlanarContours.signedArea(contours.get(i));
        }
        return sum;
    }

    public static distanceToSegment(point: Vector2Dd, start: Vector2Dd, end: Vector2Dd): number {
        const side = end.subtract(start);
        const squaredLength = side.lengthSquared();
        const position =
            squaredLength === 0.0
                ? 0.0
                : JavaMath.max(
                      0.0,
                      JavaMath.min(1.0, _PlanarContours.dot(point.subtract(start), side) / squaredLength),
                  );
        return Vector2Dd.distance(point, start.add(side.multiply(position)));
    }

    /**
    @return whether the point is inside of an odd number of contours. In a
    border the answer can be any
    */
    /// BORROW: `contours`: valid during the call.
    public static contains(contours: ArrayList<ArrayList<Vector2Dd>>, point: Vector2Dd): boolean {
        let isInside = false;
        for (let i = 0; i < contours.size(); i++) {
            if (_PlanarContours.isInsideContour(contours.get(i), point)) {
                isInside = !isInside;
            }
        }
        return isInside;
    }

    /// BORROW: `contour`: valid during the call.
    private static isInsideContour(contour: ArrayList<Vector2Dd>, point: Vector2Dd): boolean {
        let isInside = false;
        for (let i = 0; i < contour.size(); i++) {
            const start = contour.get(i);
            const end = _PlanarContours.next(contour, i);
            if (
                start.y() > point.y() !== end.y() > point.y() &&
                point.x() < start.x() + ((end.x() - start.x()) * (point.y() - start.y())) / (end.y() - start.y())
            ) {
                isInside = !isInside;
            }
        }
        return isInside;
    }

    /// BORROW: `contours`: valid during the call.
    public static isInBorder(contours: ArrayList<ArrayList<Vector2Dd>>, point: Vector2Dd, tolerance: number): boolean {
        for (let i = 0; i < contours.size(); i++) {
            for (let j = 0; j < contours.get(i).size(); j++) {
                if (
                    _PlanarContours.distanceToSegment(
                        point,
                        contours.get(i).get(j),
                        _PlanarContours.next(contours.get(i), j),
                    ) <= tolerance
                ) {
                    return true;
                }
            }
        }
        return false;
    }

    /**
    @return the smallest coordinates of the contours and then the largest ones
    */
    /// BORROW: `contours`: valid during the call.
    /// OWN (return): new object; the caller holds it.
    public static boundsOf(contours: ArrayList<ArrayList<Vector2Dd>>): number[] {
        const bounds: number[] = [Double.MAX_VALUE, Double.MAX_VALUE, -Double.MAX_VALUE, -Double.MAX_VALUE];
        for (let i = 0; i < contours.size(); i++) {
            for (let j = 0; j < contours.get(i).size(); j++) {
                const point = contours.get(i).get(j);
                bounds[0] = JavaMath.min(bounds[0]!, point.x());
                bounds[1] = JavaMath.min(bounds[1]!, point.y());
                bounds[2] = JavaMath.max(bounds[2]!, point.x());
                bounds[3] = JavaMath.max(bounds[3]!, point.y());
            }
        }
        return bounds;
    }

    /// BORROW: `first`, `second`: valid during the call.
    public static areApart(first: number[], second: number[], tolerance: number): boolean {
        return (
            first[0]! > second[2]! + tolerance ||
            second[0]! > first[2]! + tolerance ||
            first[1]! > second[3]! + tolerance ||
            second[1]! > first[3]! + tolerance
        );
    }

    /**
    Divides the contours of `subject` by the ones of `clip`.

    @param inner receives the points that are in both
    @param outer receives the points that are only in the subject
    */
    /// BORROW: `clip`, `subject`, `inner`, `outer`: valid during the call.
    public static divide(
        clip: ArrayList<ArrayList<Vector2Dd>>,
        subject: ArrayList<ArrayList<Vector2Dd>>,
        tolerance: number,
        inner: ArrayList<ArrayList<Vector2Dd>>,
        outer: ArrayList<ArrayList<Vector2Dd>>,
    ): void {
        const innerPolygon = new Polygon2D();
        const outerPolygon = new Polygon2D();
        const clipper = _PlanarContours.newClipper(clip, subject, tolerance);
        clipper.clipPolygons(
            _PlanarContours.toPolygon(clip),
            _PlanarContours.toPolygon(subject),
            innerPolygon,
            outerPolygon,
        );
        if (clipper.isLastClipAbandoned()) {
            throw new ArithmeticException("A face cannot be divided by a claim");
        }
        _PlanarContours.addContours(innerPolygon, tolerance, inner);
        _PlanarContours.addContours(outerPolygon, tolerance, outer);
    }

    /// BORROW: `first`, `second`: valid during the call.
    /// OWN (return): new object; the caller holds it.
    public static unite(
        first: ArrayList<ArrayList<Vector2Dd>>,
        second: ArrayList<ArrayList<Vector2Dd>>,
        tolerance: number,
    ): ArrayList<ArrayList<Vector2Dd>> {
        const result = new ArrayList<ArrayList<Vector2Dd>>();
        const polygon = new Polygon2D();
        const clipper = _PlanarContours.newClipper(first, second, tolerance);
        clipper.unionPolygons(_PlanarContours.toPolygon(first), _PlanarContours.toPolygon(second), polygon);
        if (clipper.isLastClipAbandoned()) {
            throw new ArithmeticException("Two regions of a face cannot be joined");
        }
        _PlanarContours.addContours(polygon, tolerance, result);
        return result;
    }

    /**
    @return each connected part, with its outline first and then its holes
    */
    /// BORROW: `contours`: valid during the call.
    /// OWN (return): new object; the caller holds it.
    public static separate(
        contours: ArrayList<ArrayList<Vector2Dd>>,
        tolerance: number,
    ): ArrayList<ArrayList<ArrayList<Vector2Dd>>> {
        const parts = new ArrayList<ArrayList<ArrayList<Vector2Dd>>>();
        for (let i = 0; i < contours.size(); i++) {
            if (_PlanarContours.signedArea(contours.get(i)) > 0.0) {
                const part = new ArrayList<ArrayList<Vector2Dd>>();
                part.add(contours.get(i));
                parts.add(part);
            }
        }
        for (let i = 0; i < contours.size(); i++) {
            if (_PlanarContours.signedArea(contours.get(i)) <= 0.0) {
                const owner = _PlanarContours.findOwner(parts, contours.get(i), tolerance);
                if (owner < 0) {
                    throw new ArithmeticException("A hole is out of every outline");
                }
                parts.get(owner).add(contours.get(i));
            }
        }
        return parts;
    }

    /**
    @return the smallest outline around a hole, or -1
    */
    /// BORROW: `parts`, `hole`: valid during the call.
    private static findOwner(
        parts: ArrayList<ArrayList<ArrayList<Vector2Dd>>>,
        hole: ArrayList<Vector2Dd>,
        tolerance: number,
    ): number {
        const probe = _PlanarContours.pointAtLeft(hole, tolerance);
        let owner = -1;
        for (let i = 0; i < parts.size(); i++) {
            const outline = parts.get(i).get(0);
            if (
                _PlanarContours.isInsideContour(outline, probe) &&
                (owner < 0 || _PlanarContours.signedArea(outline) < _PlanarContours.signedArea(parts.get(owner).get(0)))
            ) {
                owner = i;
            }
        }
        return owner;
    }

    /**
    @return the contour without the corners where it goes straight
    */
    /// BORROW: `contour`: valid during the call.
    /// OWN (return): new object; the caller holds it.
    public static straightened(contour: ArrayList<Vector2Dd>, tolerance: number): ArrayList<Vector2Dd> {
        const result = new ArrayList<Vector2Dd>(contour);
        let i = 0;
        while (i < result.size() && result.size() > 3) {
            if (
                _PlanarContours.distanceToSegment(
                    result.get(i),
                    _PlanarContours.previous(result, i),
                    _PlanarContours.next(result, i),
                ) <= tolerance
            ) {
                result.remove(i);
                i = JavaMath.max(i - 1, 0);
            } else {
                i++;
            }
        }
        return result;
    }

    /// OWN (return): new object; the caller holds it.
    /// BORROW: `contours`: valid during the call.
    public static toPolygon(contours: ArrayList<ArrayList<Vector2Dd>>): Polygon2D {
        const polygon = new Polygon2D();
        for (let i = 0; i < contours.size(); i++) {
            if (i > 0) {
                polygon.nextLoop();
            }
            for (let j = 0; j < contours.get(i).size(); j++) {
                polygon.addVertex(contours.get(i).get(j).x(), contours.get(i).get(j).y());
            }
        }
        return polygon;
    }

    /**
    @return a point near the longest side of the contour, at its left
    */
    /// BORROW: `contour`: valid during the call.
    private static pointAtLeft(contour: ArrayList<Vector2Dd>, tolerance: number): Vector2Dd {
        let longest = 0;
        let length = 0.0;
        for (let i = 0; i < contour.size(); i++) {
            const each = Vector2Dd.distance(contour.get(i), _PlanarContours.next(contour, i));
            if (each > length) {
                length = each;
                longest = i;
            }
        }
        const along = _PlanarContours.direction(contour.get(longest), _PlanarContours.next(contour, longest));
        const middle = contour.get(longest).add(_PlanarContours.next(contour, longest)).multiply(0.5);
        return middle.add(new Vector2Dd(-along.y(), along.x()).multiply(_PlanarContours.PROBE_STEPS * tolerance));
    }

    /// Without the contours that are only a line
    /// BORROW: `polygon`, `result`: valid during the call.
    private static addContours(polygon: Polygon2D, tolerance: number, result: ArrayList<ArrayList<Vector2Dd>>): void {
        for (let i = 0; i < polygon.getLoops().length; i++) {
            /// BORROW: element of a list; valid in this method.
            const loopRef = polygon.getLoops()[i]!;
            const contour = new ArrayList<Vector2Dd>();
            let perimeter = 0.0;
            for (let j = 0; j < loopRef.getVertices().length; j++) {
                contour.add(new Vector2Dd(loopRef.getVertices()[j]!.getX(), loopRef.getVertices()[j]!.getY()));
            }
            for (let j = 0; j < contour.size(); j++) {
                perimeter += Vector2Dd.distance(contour.get(j), _PlanarContours.next(contour, j));
            }
            if (JavaMath.abs(_PlanarContours.signedArea(contour)) > tolerance * perimeter) {
                result.add(contour);
            }
        }
    }

    /// BORROW: `first`, `second`: valid during the call.
    /// OWN (return): new object; the caller holds it.
    private static newClipper(
        first: ArrayList<ArrayList<Vector2Dd>>,
        second: ArrayList<ArrayList<Vector2Dd>>,
        tolerance: number,
    ): WeilerAthertonPolygonClipper {
        const box1 = _PlanarContours.boundsOf(first);
        const box2 = _PlanarContours.boundsOf(second);
        const width = JavaMath.max(box1[2]!, box2[2]!) - JavaMath.min(box1[0]!, box2[0]!);
        const height = JavaMath.max(box1[3]!, box2[3]!) - JavaMath.min(box1[1]!, box2[1]!);
        const fraction = tolerance / JavaMath.sqrt(width * width + height * height);
        return new WeilerAthertonPolygonClipper(
            JavaMath.max(_PlanarContours.MINIMUM_CONTACT_FRACTION, JavaMath.min(0.5, fraction)),
        );
    }
}
