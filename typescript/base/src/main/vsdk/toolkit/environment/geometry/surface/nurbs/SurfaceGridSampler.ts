import { ArrayList } from "../../../../../../java/util/ArrayList.js";
import { Vector3Dd } from "../../../../mathCore/linealAlgebra/Vector3Dd.js";
import type { DifferentiableSurface } from "./DifferentiableSurface.js";

/// Longest side of a cell of the grid, compared with the shortest one
const LONGEST_CELL = 4.0;
const MAXIMUM_BISECTIONS = 6;
/// Times that the cells are checked again after adding lines
const MAXIMUM_REFINEMENTS = 4;
const MAXIMUM_PARTS = 64;
/// Lines of the surface that are examined to divide the other direction
const EXAMINED_LINES = 7;

/**
Chooses the lines of constant u and v of a grid that approximates a rectangle
of the parametric plane of a surface, and gives the normals at its points. It
only evaluates the surface: it knows nothing about borders or solids.

The lines are close enough for the normal to turn less than an angle, and the
surface to be closer than a distance to the chords, between two of them. This
is checked on some lines of the other direction, not in the whole cell:
`refineCells` checks the cells.
*/
export class SurfaceGridSampler {
    private uFirst = 0.0;
    private uLast = 0.0;
    private vFirst = 0.0;
    private vLast = 0.0;
    private uLength = 0.0;
    private vLength = 0.0;
    private uScale = 0.0;
    private vScale = 0.0;
    private uLines = new ArrayList<number>();
    private vLines = new ArrayList<number>();

    /**
    @param surfaceRef surface to approximate
    @param angularDeflection largest angle, in radians, that the normal turns
    between two lines
    @param linearDeflection largest distance to the chords, in the units of
    the surface
    */
    /// BORROW: `surfaceRef`: kept in attribute `surfaceRef`
    public constructor(
        private readonly surfaceRef: DifferentiableSurface,
        private readonly angularDeflection: number,
        private readonly linearDeflection: number,
    ) {}

    /**
    Sets the rectangle to approximate, without lines in its interior.
    */
    public setRange(uFirst: number, uLast: number, vFirst: number, vLast: number): void {
        this.uFirst = uFirst;
        this.uLast = uLast;
        this.vFirst = vFirst;
        this.vLast = vLast;
        this.uLines = new ArrayList<number>([uFirst, uLast]);
        this.vLines = new ArrayList<number>([vFirst, vLast]);
        this.uLength = this.averageLength(true, uFirst, uLast, vFirst, vLast);
        this.vLength = this.averageLength(false, vFirst, vLast, uFirst, uLast);
        this.uScale = this.uLength / (uLast - uFirst);
        this.vScale = this.vLength / (vLast - vFirst);
    }

    /**
    Chooses the lines of the current range.
    @param uBreaks increasing parameters where the surface may have a corner
    in the direction of u: there is a line in each one inside of the range
    @param vBreaks the same for v
    */
    public divide(uBreaks: ArrayList<number>, vBreaks: ArrayList<number>): void {
        this.uLines = this.divideDirection(true, this.uFirst, this.uLast, this.vFirst, this.vLast, uBreaks);
        this.vLines = this.divideDirection(false, this.vFirst, this.vLast, this.uFirst, this.uLast, vBreaks);
        if (this.uLines.size() <= 2 && this.vLines.size() <= 2) {
            return;
        }
        const uCell = this.uLength / (this.uLines.size() - 1);
        const vCell = this.vLength / (this.vLines.size() - 1);
        if (uCell > LONGEST_CELL * vCell && vCell > 0.0) {
            this.uLines = SurfaceGridSampler.refineEvenly(
                this.uLines,
                Math.min(MAXIMUM_PARTS, Math.ceil(uCell / (LONGEST_CELL * vCell))),
            );
        } else if (vCell > LONGEST_CELL * uCell && uCell > 0.0) {
            this.vLines = SurfaceGridSampler.refineEvenly(
                this.vLines,
                Math.min(MAXIMUM_PARTS, Math.ceil(vCell / (LONGEST_CELL * uCell))),
            );
        }
        this.uScale = (this.uLines.size() - 1) / (this.uLast - this.uFirst);
        this.vScale = (this.vLines.size() - 1) / (this.vLast - this.vFirst);
    }

    /**
    Adds lines where the center of a cell, or the one of any of the triangles
    made with its diagonal from (u, v) to the next u and v, is farther than
    the linear deflection from the surface.
    */
    public refineCells(): void {
        const outAlongU = [true];
        for (let refinement = 0; refinement < MAXIMUM_REFINEMENTS; refinement++) {
            const uMarks = new ArrayList<boolean>();
            const vMarks = new ArrayList<boolean>();
            for (let i = 0; i + 1 < this.uLines.size(); i++) {
                uMarks.add(false);
            }
            for (let j = 0; j + 1 < this.vLines.size(); j++) {
                vMarks.add(false);
            }
            let close = true;
            for (let i = 0; i + 1 < this.uLines.size(); i++) {
                for (let j = 0; j + 1 < this.vLines.size(); j++) {
                    if (
                        !this.isCellClose(
                            this.uLines.get(i),
                            this.uLines.get(i + 1),
                            this.vLines.get(j),
                            this.vLines.get(j + 1),
                            outAlongU,
                        )
                    ) {
                        close = false;
                        if (outAlongU[0]!) {
                            uMarks.set(i, true);
                        } else {
                            vMarks.set(j, true);
                        }
                    }
                }
            }
            if (close) {
                return;
            }
            this.uLines = SurfaceGridSampler.halve(this.uLines, uMarks);
            this.vLines = SurfaceGridSampler.halve(this.vLines, vMarks);
        }
    }

    /// Parameters of the lines, with the ends of the range
    public getULines(): ArrayList<number> {
        return this.uLines;
    }

    public getVLines(): ArrayList<number> {
        return this.vLines;
    }

    /// Factors that make squares of side 1 of the cells; without interior lines, the average lengths of the surface
    public getUScale(): number {
        return this.uScale;
    }

    public getVScale(): number {
        return this.vScale;
    }

    /**
    @return the unit normal of the surface, or the one of a point very close
    to it, towards the center of the range, where the surface has none (the
    pole of a sphere, the apex of a cone)
    */
    public evaluateNormal(u: number, v: number): Vector3Dd {
        const step = 1.0e-3;
        const closerU = u + step * ((this.uFirst + this.uLast) / 2.0 - u);
        const closerV = v + step * ((this.vFirst + this.vLast) / 2.0 - v);
        return (
            this.computeNormal(u, v) ??
            this.computeNormal(u, closerV) ??
            this.computeNormal(closerU, v) ??
            this.computeNormal(closerU, closerV) ??
            new Vector3Dd(0, 0, 1)
        );
    }

    /**
    This method and `computeFirstDerivatives` are the only two evaluations of
    the surface. A derived class can replace them when it has the same surface
    moved to another place, or a faster way.
    */
    protected evaluatePoint(u: number, v: number): Vector3Dd {
        return this.surfaceRef.evaluatePoint(u, v);
    }

    protected computeFirstDerivatives(u: number, v: number): DifferentiableSurface.ValuesUpToFirstDerivative {
        return this.surfaceRef.computeUpToFirstDerivative(u, v);
    }

    /**
    @return the unit normal, or null where the derivatives are null or
    parallel
    */
    private computeNormal(u: number, v: number): Vector3Dd | null {
        const derivatives = this.computeFirstDerivatives(u, v);
        const derivativeU = derivatives.getFirstDerivativeU();
        const derivativeV = derivatives.getFirstDerivativeV();
        const normal = derivativeU.crossProduct(derivativeV);
        const length = normal.length();
        if (length <= 1.0e-9 * (derivativeU.lengthSquared() + derivativeV.lengthSquared()) || length <= 0.0) {
            return null;
        }
        return normal.divide(length);
    }

    /**
    @return true if a stretch of a line of the surface is well replaced by a
    segment: its normal turns less than the angular deflection, and its points
    are closer to it than the linear one
    */
    private isNearlyFlat(alongU: boolean, first: number, last: number, other: number): boolean {
        const points: Vector3Dd[] = [];
        let firstNormal: Vector3Dd | null = null;
        const limit = Math.cos(this.angularDeflection * 1.001);
        for (let i = 0; i < 5; i++) {
            const parameter = first + ((last - first) * i) / 4.0;
            const u = alongU ? parameter : other;
            const v = alongU ? other : parameter;
            points.push(this.evaluatePoint(u, v));
            const normal = this.computeNormal(u, v);
            if (normal === null) {
                continue;
            }
            if (firstNormal === null) {
                firstNormal = normal;
            } else if (firstNormal.dotProduct(normal) < limit) {
                return false;
            }
        }
        for (let i = 1; i < 4; i++) {
            if (SurfaceGridSampler.deflectionOfChord(points[0]!, points[4]!, points[i]!) > this.linearDeflection) {
                return false;
            }
        }
        return true;
    }

    /**
    @return true if all the equal parts of a stretch are nearly flat, on all
    the examined lines
    */
    private areNearlyFlat(
        alongU: boolean,
        first: number,
        last: number,
        parts: number,
        otherFirst: number,
        otherLast: number,
    ): boolean {
        for (let part = 0; part < parts; part++) {
            const start = first + ((last - first) * part) / parts;
            const end = first + ((last - first) * (part + 1)) / parts;
            for (let line = 0; line < EXAMINED_LINES; line++) {
                const other = otherFirst + ((otherLast - otherFirst) * (line + 0.5)) / EXAMINED_LINES;
                if (!this.isNearlyFlat(alongU, start, end, other)) {
                    return false;
                }
            }
        }
        return true;
    }

    /**
    @param outAlongU receives the direction to divide when the result is
    false: the one whose middle line is farther from its chord, or the longest
    one if the cell is only twisted
    */
    private isCellClose(uStart: number, uEnd: number, vStart: number, vEnd: number, outAlongU: boolean[]): boolean {
        const origin = this.evaluatePoint(uStart, vStart);
        const uCorner = this.evaluatePoint(uEnd, vStart);
        const vCorner = this.evaluatePoint(uStart, vEnd);
        const opposite = this.evaluatePoint(uEnd, vEnd);
        const uMiddle = (uStart + uEnd) / 2.0;
        const vMiddle = (vStart + vEnd) / 2.0;
        const center = this.evaluatePoint(uMiddle, vMiddle);

        let close = SurfaceGridSampler.deflectionOfChord(origin, opposite, center) <= this.linearDeflection;
        for (let i = 0; i < 2 && close; i++) {
            // The center of the triangle with the origin, the opposite corner and this one
            const corner = i === 0 ? uCorner : vCorner;
            const uCenter = i === 0 ? (uStart + 2.0 * uEnd) / 3.0 : (2.0 * uStart + uEnd) / 3.0;
            const vCenter = i === 0 ? (2.0 * vStart + vEnd) / 3.0 : (vStart + 2.0 * vEnd) / 3.0;
            const normal = corner.subtract(origin).crossProduct(opposite.subtract(origin));
            const length = normal.length();
            // Without area, its points are the ones of the chords
            if (length > 0.0) {
                const toPoint = this.evaluatePoint(uCenter, vCenter).subtract(origin);
                close = Math.abs(toPoint.dotProduct(normal)) / length <= this.linearDeflection;
            }
        }
        if (close) {
            return true;
        }
        const uDeflection = SurfaceGridSampler.deflectionOfChord(
            this.evaluatePoint(uStart, vMiddle),
            this.evaluatePoint(uEnd, vMiddle),
            center,
        );
        const vDeflection = SurfaceGridSampler.deflectionOfChord(
            this.evaluatePoint(uMiddle, vStart),
            this.evaluatePoint(uMiddle, vEnd),
            center,
        );
        if (Math.max(uDeflection, vDeflection) > this.linearDeflection / 4.0) {
            outAlongU[0] = uDeflection >= vDeflection;
        } else {
            outAlongU[0] =
                origin.distance(uCorner) + vCorner.distance(opposite) >=
                origin.distance(vCorner) + uCorner.distance(opposite);
        }
        return false;
    }

    private static deflectionOfChord(start: Vector3Dd, end: Vector3Dd, point: Vector3Dd): number {
        const chord = end.subtract(start);
        const toPoint = point.subtract(start);
        const length = chord.length();
        return length > 0.0 ? chord.crossProduct(toPoint).length() / length : toPoint.length();
    }

    /**
    @return the parameters, with a new one in the middle of each marked
    interval
    */
    private static halve(parameters: ArrayList<number>, marks: ArrayList<boolean>): ArrayList<number> {
        const result = new ArrayList<number>();
        for (let i = 0; i < parameters.size(); i++) {
            result.add(parameters.get(i));
            if (i < marks.size() && marks.get(i)) {
                result.add((parameters.get(i) + parameters.get(i + 1)) / 2.0);
            }
        }
        return result;
    }

    private divideDirection(
        alongU: boolean,
        first: number,
        last: number,
        otherFirst: number,
        otherLast: number,
        breaks: ArrayList<number>,
    ): ArrayList<number> {
        const stretches = new ArrayList<number>();
        stretches.add(first);
        const margin = 1.0e-6 * (last - first);
        for (let i = 0; i < breaks.size(); i++) {
            if (breaks.get(i) > stretches.get(stretches.size() - 1) + margin && breaks.get(i) < last - margin) {
                stretches.add(breaks.get(i));
            }
        }
        stretches.add(last);

        const result = new ArrayList<number>();
        result.add(first);
        for (let i = 0; i + 1 < stretches.size(); i++) {
            // The same number of parts in all the stretch: twice the previous one until all of them are flat
            const start = stretches.get(i);
            const end = stretches.get(i + 1);
            // Where a stretch ends at a corner, the normal is the one of this side
            const inside = 1.0e-9 * (end - start);
            const examinedStart = i > 0 ? start + inside : start;
            const examinedEnd = i + 2 < stretches.size() ? end - inside : end;
            let parts = 1;
            for (let bisection = 0; bisection < MAXIMUM_BISECTIONS; bisection++) {
                if (this.areNearlyFlat(alongU, examinedStart, examinedEnd, parts, otherFirst, otherLast)) {
                    break;
                }
                parts *= 2;
            }
            for (let part = 1; part <= parts; part++) {
                result.add(start + ((end - start) * part) / parts);
            }
        }
        return result;
    }

    private averageLength(alongU: boolean, first: number, last: number, otherFirst: number, otherLast: number): number {
        let sum = 0.0;
        for (let line = 0; line < 3; line++) {
            const other = otherFirst + ((otherLast - otherFirst) * (line + 0.5)) / 3.0;
            let previous: Vector3Dd | null = null;
            for (let i = 0; i <= 8; i++) {
                const parameter = first + ((last - first) * i) / 8.0;
                const point: Vector3Dd = alongU
                    ? this.evaluatePoint(parameter, other)
                    : this.evaluatePoint(other, parameter);
                if (previous !== null) {
                    sum += point.distance(previous) / 3.0;
                }
                previous = point;
            }
        }
        return sum;
    }

    private static refineEvenly(parameters: ArrayList<number>, parts: number): ArrayList<number> {
        const result = new ArrayList<number>();
        result.add(parameters.get(0));
        for (let i = 0; i + 1 < parameters.size(); i++) {
            const start = parameters.get(i);
            const end = parameters.get(i + 1);
            for (let part = 1; part <= parts; part++) {
                result.add(start + ((end - start) * part) / parts);
            }
        }
        return result;
    }
}
