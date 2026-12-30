import type { Bounds2Di } from "../../../mathCore/linealAlgebra/Bounds2Di.js";
import { FixedPoint } from "../../../mathCore/numericalAnalysis/fixedPointArithmetic/FixedPoint.js";
import { FixedPointDefs } from "../../../mathCore/numericalAnalysis/fixedPointArithmetic/FixedPointDefs.js";
import { LookUpTableTrigonometric } from "../../../mathCore/numericalAnalysis/lookUpTables/LookUpTableTrigonometric.js";
import { LookUpTableTrigonometricDefs } from "../../../mathCore/numericalAnalysis/lookUpTables/LookUpTableTrigonometricDefs.js";
import type { DoomDirectedLine } from "./DoomDirectedLine.js";

/**
Geometric queries on the map plane, in the fixed point of the Doom engine.
They only depend on their parameters: the physics, the sound, the
artificial intelligence and the renderers use them, and they give exactly
the results of the original games, so demos stay in sync.

The C++ `int` arithmetic is kept: sums and differences wrap to 32 bits
(`| 0`), the binary angles are unsigned (`>>> 0`) and the sides, which C++
returns from comparisons, are 0 or 1.
*/
export class DoomPlanarGeometry {
    // The directions of a line, to classify boxes against it
    public static readonly HORIZONTAL = 0;
    public static readonly VERTICAL = 1;
    public static readonly POSITIVE = 2;
    public static readonly NEGATIVE = 3;

    /**
    Angle of the vector from (x1, y1) to (x2, y2); 0 when both points are
    the same one.

    To get a global angle from cartesian coordinates, the coordinates are
    flipped until they are in the first octant of the coordinate system, then
    the y (<=x) is scaled and divided by x to get a tangent (slope) value which
    is looked up in the tantoangle[] table.
    */
    public static pointToAngle(x1: number, y1: number, x2: number, y2: number): number {
        const tantoangle = LookUpTableTrigonometric.tantoangle;
        let x = (x2 - x1) | 0;
        let y = (y2 - y1) | 0;

        if (!x && !y) {
            return 0;
        }

        if (x >= 0) {
            // x >=0
            if (y >= 0) {
                // y>= 0

                if (x > y) {
                    // octant 0
                    return tantoangle[LookUpTableTrigonometric.slopeDiv(y, x)]!;
                } else {
                    // octant 1
                    return (
                        (LookUpTableTrigonometricDefs.ANG90 -
                            1 -
                            tantoangle[LookUpTableTrigonometric.slopeDiv(x, y)]!) >>>
                        0
                    );
                }
            } else {
                // y<0
                y = -y | 0;

                if (x > y) {
                    // octant 8
                    return -tantoangle[LookUpTableTrigonometric.slopeDiv(y, x)]! >>> 0;
                } else {
                    // octant 7
                    return (
                        (LookUpTableTrigonometricDefs.ANG270 + tantoangle[LookUpTableTrigonometric.slopeDiv(x, y)]!) >>>
                        0
                    );
                }
            }
        } else {
            // x<0
            x = -x | 0;

            if (y >= 0) {
                // y>= 0
                if (x > y) {
                    // octant 3
                    return (
                        (LookUpTableTrigonometricDefs.ANG180 -
                            1 -
                            tantoangle[LookUpTableTrigonometric.slopeDiv(y, x)]!) >>>
                        0
                    );
                } else {
                    // octant 2
                    return (
                        (LookUpTableTrigonometricDefs.ANG90 + tantoangle[LookUpTableTrigonometric.slopeDiv(x, y)]!) >>>
                        0
                    );
                }
            } else {
                // y<0
                y = -y | 0;

                if (x > y) {
                    // octant 4
                    return (
                        (LookUpTableTrigonometricDefs.ANG180 + tantoangle[LookUpTableTrigonometric.slopeDiv(y, x)]!) >>>
                        0
                    );
                } else {
                    // octant 5
                    return (
                        (LookUpTableTrigonometricDefs.ANG270 -
                            1 -
                            tantoangle[LookUpTableTrigonometric.slopeDiv(x, y)]!) >>>
                        0
                    );
                }
            }
        }
    }

    /**
    Length of the segment from (x1, y1) to (x2, y2).
    */
    public static pointToDist(x1: number, y1: number, x2: number, y2: number): number {
        let dx = Math.abs((x2 - x1) | 0) | 0;
        let dy = Math.abs((y2 - y1) | 0) | 0;

        if (dy > dx) {
            const temp = dx;
            dx = dy;
            dy = temp;
        }

        // both points are the same one: crashes in udm1.wad
        let frac: number;
        if (dx !== 0) {
            frac = FixedPoint.fixedDiv(dy, dx);
        } else {
            frac = 0;
        }

        const angle =
            ((LookUpTableTrigonometric.tantoangle[frac >> LookUpTableTrigonometricDefs.DBITS]! +
                LookUpTableTrigonometricDefs.ANG90) >>>
                0) >>>
            LookUpTableTrigonometricDefs.ANGLETOFINESHIFT;

        // use as cosine
        const dist = FixedPoint.fixedDiv(dx, LookUpTableTrigonometric.finesine[angle]!);

        return dist;
    }

    /**
    Side of the line that passes through (lineX, lineY) with the direction
    (lineDx, lineDy) where the point (x, y) is: 0 (front) or 1 (back).
    */
    public static pointOnSide(
        x: number,
        y: number,
        lineX: number,
        lineY: number,
        lineDx: number,
        lineDy: number,
    ): number {
        if (!lineDx) {
            if (x <= lineX) {
                return lineDy > 0 ? 1 : 0;
            }

            return lineDy < 0 ? 1 : 0;
        }
        if (!lineDy) {
            if (y <= lineY) {
                return lineDx < 0 ? 1 : 0;
            }

            return lineDx > 0 ? 1 : 0;
        }

        const dx = (x - lineX) | 0;
        const dy = (y - lineY) | 0;

        // Try to quickly decide by looking at sign bits.
        if (((lineDy ^ lineDx ^ dx ^ dy) & 0x80000000) !== 0) {
            if (((lineDy ^ dx) & 0x80000000) !== 0) {
                // (left is negative)
                return 1;
            }
            return 0;
        }

        const left = FixedPoint.fixedMul(lineDy >> FixedPointDefs.FRACBITS, dx);
        const right = FixedPoint.fixedMul(dy, lineDx >> FixedPointDefs.FRACBITS);

        if (right < left) {
            // front side
            return 0;
        }
        // back side
        return 1;
    }

    /**
    An estimation of the distance of a vector, which is not exact
    */
    public static aproxDistance(dx: number, dy: number): number {
        dx = Math.abs(dx) | 0;
        dy = Math.abs(dy) | 0;
        if (dx < dy) {
            return (dx + dy - (dx >> 1)) | 0;
        }
        return (dx + dy - (dy >> 1)) | 0;
    }

    /**
    The direction (HORIZONTAL, VERTICAL, POSITIVE or NEGATIVE) of a line
    */
    public static slopeOf(dx: number, dy: number): number {
        if (!dx) {
            return DoomPlanarGeometry.VERTICAL;
        } else if (!dy) {
            return DoomPlanarGeometry.HORIZONTAL;
        } else if (FixedPoint.fixedDiv(dy, dx) > 0) {
            return DoomPlanarGeometry.POSITIVE;
        } else {
            return DoomPlanarGeometry.NEGATIVE;
        }
    }

    /**
    Side of the line of a wall, from (lineX, lineY) along (lineDx, lineDy),
    where the point (x, y) is: 0 (front) or 1 (back).  It is not
    pointOnSide: it is less precise, and the engine uses both.
    */
    public static pointOnLineSide(
        x: number,
        y: number,
        lineX: number,
        lineY: number,
        lineDx: number,
        lineDy: number,
    ): number {
        if (!lineDx) {
            if (x <= lineX) {
                return lineDy > 0 ? 1 : 0;
            }

            return lineDy < 0 ? 1 : 0;
        }
        if (!lineDy) {
            if (y <= lineY) {
                return lineDx < 0 ? 1 : 0;
            }

            return lineDx > 0 ? 1 : 0;
        }

        const dx = (x - lineX) | 0;
        const dy = (y - lineY) | 0;

        const left = FixedPoint.fixedMul(lineDy >> FixedPointDefs.FRACBITS, dx);
        const right = FixedPoint.fixedMul(dy, lineDx >> FixedPointDefs.FRACBITS);

        if (right < left) {
            return 0; // front side
        }
        return 1; // back side
    }

    /**
    Side of the infinite line of a wall, of the given direction (slopeOf),
    where the box is: 0, 1, or -1 when the box crosses the line
    */
    public static boxOnLineSide(
        box: Bounds2Di,
        lineX: number,
        lineY: number,
        lineDx: number,
        lineDy: number,
        slope: number,
    ): number {
        let p1 = 0;
        let p2 = 0;

        switch (slope) {
            case DoomPlanarGeometry.HORIZONTAL:
                p1 = box.getMaximum().y() > lineY ? 1 : 0;
                p2 = box.getMinimum().y() > lineY ? 1 : 0;
                if (lineDx < 0) {
                    p1 ^= 1;
                    p2 ^= 1;
                }
                break;

            case DoomPlanarGeometry.VERTICAL:
                p1 = box.getMaximum().x() < lineX ? 1 : 0;
                p2 = box.getMinimum().x() < lineX ? 1 : 0;
                if (lineDy < 0) {
                    p1 ^= 1;
                    p2 ^= 1;
                }
                break;

            case DoomPlanarGeometry.POSITIVE:
                p1 = DoomPlanarGeometry.pointOnLineSide(
                    box.getMinimum().x(),
                    box.getMaximum().y(),
                    lineX,
                    lineY,
                    lineDx,
                    lineDy,
                );
                p2 = DoomPlanarGeometry.pointOnLineSide(
                    box.getMaximum().x(),
                    box.getMinimum().y(),
                    lineX,
                    lineY,
                    lineDx,
                    lineDy,
                );
                break;

            case DoomPlanarGeometry.NEGATIVE:
                p1 = DoomPlanarGeometry.pointOnLineSide(
                    box.getMaximum().x(),
                    box.getMaximum().y(),
                    lineX,
                    lineY,
                    lineDx,
                    lineDy,
                );
                p2 = DoomPlanarGeometry.pointOnLineSide(
                    box.getMinimum().x(),
                    box.getMinimum().y(),
                    lineX,
                    lineY,
                    lineDx,
                    lineDy,
                );
                break;
        }

        if (p1 === p2) {
            return p1;
        }
        return -1;
    }

    /**
    Side of a line where the point (x, y) is: 0 (front) or 1 (back)
    */
    /// BORROW: `lineRef`: valid during the call
    public static pointOnDivlineSide(x: number, y: number, lineRef: DoomDirectedLine): number {
        if (!lineRef.getDirectionX()) {
            if (x <= lineRef.getX()) {
                return lineRef.getDirectionY() > 0 ? 1 : 0;
            }

            return lineRef.getDirectionY() < 0 ? 1 : 0;
        }
        if (!lineRef.getDirectionY()) {
            if (y <= lineRef.getY()) {
                return lineRef.getDirectionX() < 0 ? 1 : 0;
            }

            return lineRef.getDirectionX() > 0 ? 1 : 0;
        }

        const dx = (x - lineRef.getX()) | 0;
        const dy = (y - lineRef.getY()) | 0;

        // try to quickly decide by looking at sign bits
        if (((lineRef.getDirectionY() ^ lineRef.getDirectionX() ^ dx ^ dy) & 0x80000000) !== 0) {
            if (((lineRef.getDirectionY() ^ dx) & 0x80000000) !== 0) {
                return 1; // (left is negative)
            }
            return 0;
        }

        const left = FixedPoint.fixedMul(lineRef.getDirectionY() >> 8, dx >> 8);
        const right = FixedPoint.fixedMul(dy >> 8, lineRef.getDirectionX() >> 8);

        if (right < left) {
            return 0; // front side
        }
        return 1; // back side
    }

    /**
    The fraction of the first line where it crosses the second one; 0 when
    they are parallel
    */
    /// BORROW: `v2Ref`, `v1Ref`: valid during the call
    public static interceptVector(v2Ref: DoomDirectedLine, v1Ref: DoomDirectedLine): number {
        const den =
            (FixedPoint.fixedMul(v1Ref.getDirectionY() >> 8, v2Ref.getDirectionX()) -
                FixedPoint.fixedMul(v1Ref.getDirectionX() >> 8, v2Ref.getDirectionY())) |
            0;

        if (den === 0) {
            return 0;
        }
        //  I_Error ("P_InterceptVector: parallel");

        const num =
            (FixedPoint.fixedMul(((v1Ref.getX() - v2Ref.getX()) | 0) >> 8, v1Ref.getDirectionY()) +
                FixedPoint.fixedMul(((v2Ref.getY() - v1Ref.getY()) | 0) >> 8, v1Ref.getDirectionX())) |
            0;

        const frac = FixedPoint.fixedDiv(num, den);

        return frac;
    }
}
