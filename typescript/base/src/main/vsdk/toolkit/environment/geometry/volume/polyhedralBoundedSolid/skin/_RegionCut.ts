import { Math as JavaMath } from "../../../../../../../java/lang/Math.js";
import { ArrayList } from "../../../../../../../java/util/ArrayList.js";
import { Vector2Dd } from "../../../../../mathCore/linealAlgebra/Vector2Dd.js";
import { _PlanarContours } from "./_PlanarContours.js";

/**
A segment inside of a region, from a corner where it is concave to another
place of its border.
*/
export class _RegionCut {
    private static readonly ANGLE_TOLERANCE = 1.0e-6;

    private readonly startContour: number;
    private readonly startIndex: number;
    private readonly end: Vector2Dd;
    private readonly length: number;
    /// Place of the end: a corner, or the side that begins in it
    private readonly endContour: number;
    private readonly endIndex: number;
    private readonly isEndCorner: boolean;
    private readonly isSolvingBoth: boolean;

    private constructor(
        startContour: number,
        startIndex: number,
        end: Vector2Dd,
        length: number,
        endContour: number,
        endIndex: number,
        isEndCorner: boolean,
        isSolvingBoth: boolean,
    ) {
        this.startContour = startContour;
        this.startIndex = startIndex;
        this.end = end;
        this.length = length;
        this.endContour = endContour;
        this.endIndex = endIndex;
        this.isEndCorner = isEndCorner;
        this.isSolvingBoth = isSolvingBoth;
    }

    /**
    @return null when the region is concave nowhere
    */
    /// BORROW: `region`: valid during the call.
    /// OWN (return): new object; the caller holds it.
    public static findBest(region: ArrayList<ArrayList<Vector2Dd>>, tolerance: number): _RegionCut | null {
        /// OWN: new object; returned to the caller.
        let best: _RegionCut | null = null;
        for (let i = 0; i < region.size(); i++) {
            const contour = region.get(i);
            for (let j = 0; j < contour.size(); j++) {
                if (!_RegionCut.isConcave(contour, j, tolerance)) {
                    continue;
                }
                const corner = contour.get(j);
                const cuts: (_RegionCut | null)[] = [
                    _RegionCut.shoot(
                        region,
                        i,
                        j,
                        _PlanarContours.direction(_PlanarContours.previous(contour, j), corner),
                        tolerance,
                    ),
                    _RegionCut.shoot(
                        region,
                        i,
                        j,
                        _PlanarContours.direction(_PlanarContours.next(contour, j), corner),
                        tolerance,
                    ),
                ];
                for (let k = 0; k < cuts.length; k++) {
                    if (cuts[k] !== null && (best === null || cuts[k]!.isBetterThan(best, tolerance))) {
                        best = cuts[k]!;
                    }
                }
            }
        }
        return best;
    }

    /**
    Cuts the region.

    @param parts receives the two parts, or only one when the cut joins two
    contours
    */
    /// BORROW: `region`, `parts`: valid during the call.
    public apply(
        region: ArrayList<ArrayList<Vector2Dd>>,
        tolerance: number,
        parts: ArrayList<ArrayList<ArrayList<Vector2Dd>>>,
    ): void {
        const first = _RegionCut.rotated(region.get(this.startContour), this.startIndex);
        if (this.startContour === this.endContour) {
            // From the start to the end, and from the end to the start
            const count = region.get(this.startContour).size();
            const place = (this.endIndex - this.startIndex + count) % count;
            const before = new ArrayList<Vector2Dd>(first.subList(0, place + 1));
            const after = new ArrayList<Vector2Dd>(first.subList(place + 1, count));
            if (!this.isEndCorner) {
                before.add(this.end);
            }
            after.add(0, this.end);
            after.add(first.get(0));
            // When the contour is a hole, one of them is still a hole
            const contours = new ArrayList<ArrayList<Vector2Dd>>();
            contours.add(before);
            contours.add(after);
            for (let i = 0; i < region.size(); i++) {
                if (i !== this.startContour) {
                    contours.add(region.get(i));
                }
            }
            parts.addAll(_PlanarContours.separate(contours, tolerance));
            return;
        }
        const second = _RegionCut.rotated(region.get(this.endContour), this.endIndex);
        const joined = new ArrayList<Vector2Dd>();
        joined.add(first.get(0));
        joined.add(this.end);
        joined.addAll(second.subList(1, second.size()));
        if (!this.isEndCorner) {
            joined.add(second.get(0));
        }
        joined.add(this.end);
        joined.addAll(first);
        const part = new ArrayList<ArrayList<Vector2Dd>>();
        part.add(joined);
        for (let i = 0; i < region.size(); i++) {
            if (i !== this.startContour && i !== this.endContour) {
                part.add(region.get(i));
            }
        }
        parts.add(part);
    }

    /// BORROW: `other`: valid during the call.
    private isBetterThan(other: _RegionCut, tolerance: number): boolean {
        if (this.isSolvingBoth !== other.isSolvingBoth) {
            return this.isSolvingBoth;
        }
        return this.length < other.length - tolerance;
    }

    /// BORROW: `contour`: valid during the call.
    private static isConcave(contour: ArrayList<Vector2Dd>, index: number, tolerance: number): boolean {
        const corner = contour.get(index);
        const before = _PlanarContours.previous(contour, index);
        const after = _PlanarContours.next(contour, index);
        if (Vector2Dd.distance(before, corner) <= tolerance || Vector2Dd.distance(corner, after) <= tolerance) {
            return false;
        }
        return (
            _RegionCut.turn(_PlanarContours.direction(corner, after), _PlanarContours.direction(corner, before)) >
            JavaMath.PI + _RegionCut.ANGLE_TOLERANCE
        );
    }

    /**
    @return the angle from one direction to another, counterclockwise, more
    than 0 and up to one turn
    */
    private static turn(from: Vector2Dd, to: Vector2Dd): number {
        const angle = JavaMath.atan2(_PlanarContours.cross(from, to), _PlanarContours.dot(from, to));
        return angle <= _RegionCut.ANGLE_TOLERANCE ? angle + 2.0 * JavaMath.PI : angle;
    }

    /**
    @return whether a direction that leaves a corner goes into the region
    */
    /// BORROW: `contour`: valid during the call.
    private static isGoingInside(contour: ArrayList<Vector2Dd>, index: number, direction: Vector2Dd): boolean {
        const corner = contour.get(index);
        const after = _PlanarContours.direction(corner, _PlanarContours.next(contour, index));
        const before = _PlanarContours.direction(corner, _PlanarContours.previous(contour, index));
        const angle = _RegionCut.turn(after, direction);
        return (
            angle < 2.0 * JavaMath.PI - _RegionCut.ANGLE_TOLERANCE &&
            angle < _RegionCut.turn(after, before) - _RegionCut.ANGLE_TOLERANCE
        );
    }

    /// BORROW: `region`: valid during the call.
    private static shoot(
        region: ArrayList<ArrayList<Vector2Dd>>,
        startContour: number,
        startIndex: number,
        direction: Vector2Dd,
        tolerance: number,
    ): _RegionCut | null {
        const start = region.get(startContour).get(startIndex);
        /// OWN: new object; returned to the caller.
        let nearest: _RegionCut | null = null;
        if (!_RegionCut.isGoingInside(region.get(startContour), startIndex, direction)) {
            return null;
        }
        for (let i = 0; i < region.size(); i++) {
            const contour = region.get(i);
            for (let j = 0; j < contour.size(); j++) {
                const corner = contour.get(j);
                const after = _PlanarContours.next(contour, j);
                const side1 = _PlanarContours.cross(direction, corner.subtract(start));
                const side2 = _PlanarContours.cross(direction, after.subtract(start));
                let distance: number;
                if (JavaMath.abs(side1) <= tolerance) {
                    distance = _PlanarContours.dot(direction, corner.subtract(start));
                    if (
                        distance > tolerance &&
                        (nearest === null || distance < nearest.length - tolerance) &&
                        _RegionCut.isGoingInside(contour, j, direction.multiply(-1.0))
                    ) {
                        nearest = new _RegionCut(
                            startContour,
                            startIndex,
                            corner,
                            distance,
                            i,
                            j,
                            true,
                            _RegionCut.isSolving(contour, j, direction.multiply(-1.0), tolerance),
                        );
                    }
                } else if (side1 < 0.0 && side2 > tolerance) {
                    // A side that has the start at its left
                    const point = corner.add(after.subtract(corner).multiply(side1 / (side1 - side2)));
                    distance = _PlanarContours.dot(direction, point.subtract(start));
                    if (distance > tolerance && (nearest === null || distance < nearest.length - tolerance)) {
                        nearest = new _RegionCut(startContour, startIndex, point, distance, i, j, false, false);
                    }
                }
            }
        }
        return nearest;
    }

    /**
    @return whether a cut in this direction leaves a concave corner convex
    */
    /// BORROW: `contour`: valid during the call.
    private static isSolving(
        contour: ArrayList<Vector2Dd>,
        index: number,
        direction: Vector2Dd,
        tolerance: number,
    ): boolean {
        if (!_RegionCut.isConcave(contour, index, tolerance)) {
            return false;
        }
        const corner = contour.get(index);
        const after = _PlanarContours.direction(corner, _PlanarContours.next(contour, index));
        const before = _PlanarContours.direction(corner, _PlanarContours.previous(contour, index));
        return (
            _RegionCut.turn(after, direction) <= JavaMath.PI + _RegionCut.ANGLE_TOLERANCE &&
            _RegionCut.turn(direction, before) <= JavaMath.PI + _RegionCut.ANGLE_TOLERANCE
        );
    }

    /// BORROW: `contour`: valid during the call.
    private static rotated(contour: ArrayList<Vector2Dd>, first: number): ArrayList<Vector2Dd> {
        const result = new ArrayList<Vector2Dd>();
        for (let i = 0; i < contour.size(); i++) {
            result.add(contour.get((first + i) % contour.size()));
        }
        return result;
    }
}
