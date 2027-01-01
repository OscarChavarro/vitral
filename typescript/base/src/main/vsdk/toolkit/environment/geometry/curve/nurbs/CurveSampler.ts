import { ArrayList } from "../../../../../../java/util/ArrayList.js";
import type { Vector3Dd } from "../../../../mathCore/linealAlgebra/Vector3Dd.js";
import type { DifferentiableCurve } from "./DifferentiableCurve.js";

const MAXIMUM_BISECTIONS = 10;
/// Parts of a segment that are examined
const EXAMINED_PARTS = 4;

/**
Approximates a stretch of a curve with a polyline: between two of its points
the tangent turns less than an angle, and the curve is closer than a distance
to the segment.
*/
export class CurveSampler {
    private readonly parameters = new ArrayList<number>();
    private readonly points = new ArrayList<Vector3Dd>();

    /**
    @param curveRef curve to approximate
    @param angularDeflection largest angle, in radians, that the tangent turns
    between two points
    @param linearDeflection largest distance to the segments, in the units of
    the curve
    */
    /// BORROW: `curveRef`: kept in attribute `curveRef`
    public constructor(
        private readonly curveRef: DifferentiableCurve,
        private readonly angularDeflection: number,
        private readonly linearDeflection: number,
    ) {}

    /**
    Replaces the points by the ones of a stretch.
    @param breaks increasing parameters where the curve may have a corner:
    there is a point in each one inside of the stretch
    */
    public divide(first: number, last: number, breaks: ArrayList<number>): void {
        this.parameters.clear();
        this.points.clear();
        this.parameters.add(first);
        this.points.add(this.curveRef.evaluatePoint(first));
        const margin = 1.0e-6 * (last - first);
        for (let i = 0; i < breaks.size(); i++) {
            const start = this.parameters.get(this.parameters.size() - 1);
            if (breaks.get(i) > start + margin && breaks.get(i) < last - margin) {
                this.addStretch(start, breaks.get(i), 0);
            }
        }
        this.addStretch(this.parameters.get(this.parameters.size() - 1), last, 0);
    }

    /// Parameters of the points, increasing, with the ends of the stretch
    public getParameters(): ArrayList<number> {
        return this.parameters;
    }

    public getPoints(): ArrayList<Vector3Dd> {
        return this.points;
    }

    /**
    Adds the points of a stretch but the first one.
    */
    private addStretch(first: number, last: number, bisections: number): void {
        if (bisections < MAXIMUM_BISECTIONS && !this.isNearlyStraight(first, last)) {
            const middle = (first + last) / 2.0;
            this.addStretch(first, middle, bisections + 1);
            this.addStretch(middle, last, bisections + 1);
            return;
        }
        this.parameters.add(last);
        this.points.add(this.curveRef.evaluatePoint(last));
    }

    private isNearlyStraight(first: number, last: number): boolean {
        const start = this.curveRef.evaluatePoint(first);
        const chord = this.curveRef.evaluatePoint(last).subtract(start);
        const length = chord.length();
        for (let i = 1; i < EXAMINED_PARTS; i++) {
            const toPoint = this.curveRef.evaluatePoint(first + ((last - first) * i) / EXAMINED_PARTS).subtract(start);
            const distance = length > 0.0 ? chord.crossProduct(toPoint).length() / length : toPoint.length();
            if (distance > this.linearDeflection) {
                return false;
            }
        }

        // The tangents are taken inside of the parts, because the ends of the stretch can be corners. They turn a bit
        // less than the ones of the ends
        const limit = Math.cos((this.angularDeflection * (EXAMINED_PARTS - 1)) / EXAMINED_PARTS);
        let firstTangent: Vector3Dd | null = null;
        for (let i = 0; i < EXAMINED_PARTS; i++) {
            const tangent = this.curveRef
                .evaluateUpToFirstDerivative(first + ((last - first) * (i + 0.5)) / EXAMINED_PARTS)
                .getFirstDerivative();
            const tangentLength = tangent.length();
            if (!(tangentLength > 0.0)) {
                continue;
            }
            const unitVectorTangent = tangent.divide(tangentLength);
            if (firstTangent === null) {
                firstTangent = unitVectorTangent;
            } else if (firstTangent.dotProduct(unitVectorTangent) < limit) {
                return false;
            }
        }
        return true;
    }
}
