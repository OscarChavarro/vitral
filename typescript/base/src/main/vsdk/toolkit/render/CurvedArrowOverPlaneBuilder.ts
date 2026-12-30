import { VSDK } from "../common/VSDK.js";
import type { Vector3Dd } from "../mathCore/linealAlgebra/Vector3Dd.js";

/**
Port of `vsdk.toolkit.render.CurvedArrowOverPlaneBuilder`.

Builds the segments of an arrow that goes from a point towards another one,
curved over a plane (half a period of a sine, away from the straight line
between them), with a head of two segments at its tip. The debug
presentations of boundary representations draw the half edges of a loop
with them, so the side of the face they belong to is seen.
*/
export class CurvedArrowOverPlaneBuilder {
    /// Number of segments of the body of the arrow
    public static readonly SEGMENTS = 10;
    private static readonly MINIMUM_LENGTH = 1.0e-12;

    private constructor() {}

    /**
    @return how far from the straight line the arrow is, at a distance along
    it
    */
    public static curveFactor(axisDistance: number, fullLength: number, curveOffsetPercent: number): number {
        const percent = axisDistance / fullLength;
        return curveOffsetPercent * fullLength * Math.sin(percent * Math.PI);
    }

    /**
    @return the derivative of `curveFactor` along the straight line
    */
    public static curveSlope(axisDistance: number, fullLength: number, curveOffsetPercent: number): number {
        const percent = axisDistance / fullLength;
        return curveOffsetPercent * Math.PI * Math.cos(percent * Math.PI);
    }

    /**
    @param startPoint where the arrow starts
    @param endPoint where the straight line of the arrow would end
    @param planeNormal normal of the plane the arrow is curved over
    @param invert 1 or -1, side of the straight line the arrow is curved to
    @param sizePercent fraction of the straight line the arrow covers
    (clamped to (0, 1])
    @param curveOffsetPercent maximum distance of the arrow to the straight
    line, as a fraction of its length (clamped to [0, 1])
    @return the two ends of each segment of the arrow: the straight line
    when the plane does not define a side, nothing when the points are the
    same
    */
    public static buildSegments(
        startPoint: Vector3Dd,
        endPoint: Vector3Dd,
        planeNormal: Vector3Dd,
        invert: number,
        sizePercent: number,
        curveOffsetPercent: number,
    ): Vector3Dd[] {
        const segments: Vector3Dd[] = [];
        const axis = endPoint.subtract(startPoint);
        const fullLength = axis.length();
        const SEGMENTS = CurvedArrowOverPlaneBuilder.SEGMENTS;
        const MINIMUM_LENGTH = CurvedArrowOverPlaneBuilder.MINIMUM_LENGTH;

        if (fullLength <= MINIMUM_LENGTH) {
            return segments;
        }
        sizePercent = Math.min(1.0, Math.max(VSDK.EPSILON, sizePercent));
        curveOffsetPercent = Math.min(1.0, Math.max(0.0, curveOffsetPercent));

        const factor = fullLength * sizePercent;
        const delta = factor / SEGMENTS;
        const tangentAxis = axis.normalized();
        let curveAxis = tangentAxis.crossProduct(planeNormal);

        if (curveAxis.length() <= MINIMUM_LENGTH) {
            segments.push(startPoint);
            segments.push(endPoint);
            return segments;
        }
        curveAxis = curveAxis.normalized();

        for (let i = 0; i < SEGMENTS; i++) {
            const t0 = i * delta;
            segments.push(
                CurvedArrowOverPlaneBuilder.point(
                    startPoint,
                    tangentAxis,
                    curveAxis,
                    invert,
                    t0,
                    fullLength,
                    curveOffsetPercent,
                ),
            );
            segments.push(
                CurvedArrowOverPlaneBuilder.point(
                    startPoint,
                    tangentAxis,
                    curveAxis,
                    invert,
                    t0 + delta,
                    fullLength,
                    curveOffsetPercent,
                ),
            );
        }

        //- Head ----------------------------------------------------------
        const tip = CurvedArrowOverPlaneBuilder.point(
            startPoint,
            tangentAxis,
            curveAxis,
            invert,
            factor,
            fullLength,
            curveOffsetPercent,
        );
        let tangent = tangentAxis.add(
            curveAxis.multiply(invert * CurvedArrowOverPlaneBuilder.curveSlope(factor, fullLength, curveOffsetPercent)),
        );
        if (tangent.length() <= MINIMUM_LENGTH) {
            tangent = tangentAxis;
        }
        tangent = tangent.normalized();

        let headSide = tangent.crossProduct(planeNormal);
        if (headSide.length() <= MINIMUM_LENGTH) {
            headSide = curveAxis;
        }
        headSide = headSide.normalized();

        const headLength = factor * 0.1;
        const headHalfWidth = fullLength * curveOffsetPercent * 0.5;
        const headBase = tip.subtract(tangent.multiply(headLength));

        segments.push(tip);
        segments.push(headBase.add(headSide.multiply(headHalfWidth)));
        segments.push(tip);
        segments.push(headBase.add(headSide.multiply(-headHalfWidth)));
        return segments;
    }

    private static point(
        startPoint: Vector3Dd,
        tangentAxis: Vector3Dd,
        curveAxis: Vector3Dd,
        invert: number,
        axisDistance: number,
        fullLength: number,
        curveOffsetPercent: number,
    ): Vector3Dd {
        return startPoint.add(
            tangentAxis
                .multiply(axisDistance)
                .add(
                    curveAxis.multiply(
                        invert * CurvedArrowOverPlaneBuilder.curveFactor(axisDistance, fullLength, curveOffsetPercent),
                    ),
                ),
        );
    }
}
