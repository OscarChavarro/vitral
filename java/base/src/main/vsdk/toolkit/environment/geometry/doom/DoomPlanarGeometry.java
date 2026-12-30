package vsdk.toolkit.environment.geometry.doom;

import static vsdk.toolkit.mathCore.numericalAnalysis.fixedPointArithmetic.FixedPointDefs.FRACBITS;
import static vsdk.toolkit.mathCore.numericalAnalysis.lookUpTables.LookUpTableTrigonometricDefs.ANG180;
import static vsdk.toolkit.mathCore.numericalAnalysis.lookUpTables.LookUpTableTrigonometricDefs.ANG270;
import static vsdk.toolkit.mathCore.numericalAnalysis.lookUpTables.LookUpTableTrigonometricDefs.ANG90;
import static vsdk.toolkit.mathCore.numericalAnalysis.lookUpTables.LookUpTableTrigonometricDefs.ANGLETOFINESHIFT;
import static vsdk.toolkit.mathCore.numericalAnalysis.lookUpTables.LookUpTableTrigonometricDefs.DBITS;

import vsdk.toolkit.mathCore.linealAlgebra.Bounds2Di;
import vsdk.toolkit.mathCore.numericalAnalysis.fixedPointArithmetic.FixedPoint;
import vsdk.toolkit.mathCore.numericalAnalysis.lookUpTables.LookUpTableTrigonometric;

/**
Geometric queries on the map plane, in the fixed point of the Doom engine.
They only depend on their parameters: the physics, the sound, the
artificial intelligence and the renderers use them, and they give exactly
the results of the original games, so demos stay in sync.

The angles are unsigned binary angles of 32 bits kept in an `int`
(LookUpTableTrigonometricDefs).
*/
public final class DoomPlanarGeometry
{
    // The directions of a line, to classify boxes against it
    public static final int HORIZONTAL = 0;
    public static final int VERTICAL = 1;
    public static final int POSITIVE = 2;
    public static final int NEGATIVE = 3;

    private DoomPlanarGeometry()
    {
    }

    /**
    Angle of the vector from (x1, y1) to (x2, y2); 0 when both points are
    the same one.

    To get a global angle from cartesian coordinates, the coordinates are
    flipped until they are in the first octant of the coordinate system, then
    the y (<=x) is scaled and divided by x to get a tangent (slope) value which
    is looked up in the tantoangle[] table.
    */
    public static int pointToAngle(int x1, int y1, int x2, int y2)
    {
        int x = x2 - x1;
        int y = y2 - y1;

        if ( (x == 0) && (y == 0) ) {
            return 0;
        }

        if ( x >= 0 ) {
            // x >=0
            if ( y >= 0 ) {
                // y>= 0

                if ( x > y ) {
                    // octant 0
                    return LookUpTableTrigonometric.tantoangle[LookUpTableTrigonometric.slopeDiv(y, x)];
                }
                else {
                    // octant 1
                    return ANG90 - 1 - LookUpTableTrigonometric.tantoangle[LookUpTableTrigonometric.slopeDiv(x, y)];
                }
            }
            else {
                // y<0
                y = -y;

                if ( x > y ) {
                    // octant 8
                    return -LookUpTableTrigonometric.tantoangle[LookUpTableTrigonometric.slopeDiv(y, x)];
                }
                else {
                    // octant 7
                    return ANG270 + LookUpTableTrigonometric.tantoangle[LookUpTableTrigonometric.slopeDiv(x, y)];
                }
            }
        }
        else {
            // x<0
            x = -x;

            if ( y >= 0 ) {
                // y>= 0
                if ( x > y ) {
                    // octant 3
                    return ANG180 - 1 - LookUpTableTrigonometric.tantoangle[LookUpTableTrigonometric.slopeDiv(y, x)];
                }
                else {
                    // octant 2
                    return ANG90 + LookUpTableTrigonometric.tantoangle[LookUpTableTrigonometric.slopeDiv(x, y)];
                }
            }
            else {
                // y<0
                y = -y;

                if ( x > y ) {
                    // octant 4
                    return ANG180 + LookUpTableTrigonometric.tantoangle[LookUpTableTrigonometric.slopeDiv(y, x)];
                }
                else {
                    // octant 5
                    return ANG270 - 1 - LookUpTableTrigonometric.tantoangle[LookUpTableTrigonometric.slopeDiv(x, y)];
                }
            }
        }
    }

    /**
    Length of the segment from (x1, y1) to (x2, y2).
    */
    public static int pointToDist(int x1, int y1, int x2, int y2)
    {
        int angle;
        int dx;
        int dy;
        int temp;
        int dist;
        int frac;

        dx = Math.abs(x2 - x1);
        dy = Math.abs(y2 - y1);

        if ( dy > dx ) {
            temp = dx;
            dx = dy;
            dy = temp;
        }

        // both points are the same one: crashes in udm1.wad
        if ( dx != 0 ) {
            frac = FixedPoint.fixedDiv(dy, dx);
        }
        else {
            frac = 0;
        }

        // The sum is an unsigned angle: its shift is unsigned
        angle = (LookUpTableTrigonometric.tantoangle[frac >> DBITS] + ANG90) >>> ANGLETOFINESHIFT;

        // use as cosine
        dist = FixedPoint.fixedDiv(dx, LookUpTableTrigonometric.finesine[angle]);

        return dist;
    }

    /**
    Side of the line that passes through (lineX, lineY) with the direction
    (lineDx, lineDy) where the point (x, y) is: 0 (front) or 1 (back).
    */
    public static int pointOnSide(int x, int y, int lineX, int lineY, int lineDx, int lineDy)
    {
        int dx;
        int dy;
        int left;
        int right;

        if ( lineDx == 0 ) {
            if ( x <= lineX ) {
                return lineDy > 0 ? 1 : 0;
            }

            return lineDy < 0 ? 1 : 0;
        }
        if ( lineDy == 0 ) {
            if ( y <= lineY ) {
                return lineDx < 0 ? 1 : 0;
            }

            return lineDx > 0 ? 1 : 0;
        }

        dx = (x - lineX);
        dy = (y - lineY);

        // Try to quickly decide by looking at sign bits.
        if ( ((lineDy ^ lineDx ^ dx ^ dy) & 0x80000000) != 0 ) {
            if ( ((lineDy ^ dx) & 0x80000000) != 0 ) {
                // (left is negative)
                return 1;
            }
            return 0;
        }

        left = FixedPoint.fixedMul(lineDy >> FRACBITS, dx);
        right = FixedPoint.fixedMul(dy, lineDx >> FRACBITS);

        if ( right < left ) {
            // front side
            return 0;
        }
        // back side
        return 1;
    }

    /**
    An estimation of the distance of a vector, which is not exact
    */
    public static int aproxDistance(int dx, int dy)
    {
        dx = Math.abs(dx);
        dy = Math.abs(dy);
        if ( dx < dy ) {
            return dx + dy - (dx >> 1);
        }
        return dx + dy - (dy >> 1);
    }

    /**
    The direction (HORIZONTAL, VERTICAL, POSITIVE or NEGATIVE) of a line
    */
    public static int slopeOf(int dx, int dy)
    {
        if ( dx == 0 ) {
            return VERTICAL;
        }
        else if ( dy == 0 ) {
            return HORIZONTAL;
        }
        else if ( FixedPoint.fixedDiv(dy, dx) > 0 ) {
            return POSITIVE;
        }
        else {
            return NEGATIVE;
        }
    }

    /**
    Side of the line of a wall, from (lineX, lineY) along (lineDx, lineDy),
    where the point (x, y) is: 0 (front) or 1 (back).  It is not
    pointOnSide: it is less precise, and the engine uses both.
    */
    public static int pointOnLineSide(int x, int y, int lineX, int lineY, int lineDx, int lineDy)
    {
        int dx;
        int dy;
        int left;
        int right;

        if ( lineDx == 0 ) {
            if ( x <= lineX ) {
                return lineDy > 0 ? 1 : 0;
            }

            return lineDy < 0 ? 1 : 0;
        }
        if ( lineDy == 0 ) {
            if ( y <= lineY ) {
                return lineDx < 0 ? 1 : 0;
            }

            return lineDx > 0 ? 1 : 0;
        }

        dx = (x - lineX);
        dy = (y - lineY);

        left = FixedPoint.fixedMul(lineDy >> FRACBITS, dx);
        right = FixedPoint.fixedMul(dy, lineDx >> FRACBITS);

        if ( right < left ) {
            return 0; // front side
        }
        return 1;     // back side
    }

    /**
    Side of the infinite line of a wall, of the given direction (slopeOf),
    where the box is: 0, 1, or -1 when the box crosses the line
    */
    public static int boxOnLineSide(Bounds2Di box, int lineX, int lineY, int lineDx, int lineDy, int slope)
    {
        int p1 = 0;
        int p2 = 0;

        switch ( slope ) {
            case HORIZONTAL:
                p1 = box.getMaximum().y() > lineY ? 1 : 0;
                p2 = box.getMinimum().y() > lineY ? 1 : 0;
                if ( lineDx < 0 ) {
                    p1 ^= 1;
                    p2 ^= 1;
                }
                break;

            case VERTICAL:
                p1 = box.getMaximum().x() < lineX ? 1 : 0;
                p2 = box.getMinimum().x() < lineX ? 1 : 0;
                if ( lineDy < 0 ) {
                    p1 ^= 1;
                    p2 ^= 1;
                }
                break;

            case POSITIVE:
                p1 = pointOnLineSide(box.getMinimum().x(), box.getMaximum().y(), lineX, lineY, lineDx, lineDy);
                p2 = pointOnLineSide(box.getMaximum().x(), box.getMinimum().y(), lineX, lineY, lineDx, lineDy);
                break;

            case NEGATIVE:
                p1 = pointOnLineSide(box.getMaximum().x(), box.getMaximum().y(), lineX, lineY, lineDx, lineDy);
                p2 = pointOnLineSide(box.getMinimum().x(), box.getMinimum().y(), lineX, lineY, lineDx, lineDy);
                break;

            default:
                break;
        }

        if ( p1 == p2 ) {
            return p1;
        }
        return -1;
    }

    /**
    Side of a line where the point (x, y) is: 0 (front) or 1 (back)
    */
    /// BORROW: `lineRef`: valid during the call.
    public static int pointOnDivlineSide(int x, int y, DoomDirectedLine lineRef)
    {
        int dx;
        int dy;
        int left;
        int right;

        if ( lineRef.getDirectionX() == 0 ) {
            if ( x <= lineRef.getX() ) {
                return lineRef.getDirectionY() > 0 ? 1 : 0;
            }

            return lineRef.getDirectionY() < 0 ? 1 : 0;
        }
        if ( lineRef.getDirectionY() == 0 ) {
            if ( y <= lineRef.getY() ) {
                return lineRef.getDirectionX() < 0 ? 1 : 0;
            }

            return lineRef.getDirectionX() > 0 ? 1 : 0;
        }

        dx = (x - lineRef.getX());
        dy = (y - lineRef.getY());

        // try to quickly decide by looking at sign bits
        if ( ((lineRef.getDirectionY() ^ lineRef.getDirectionX() ^ dx ^ dy) & 0x80000000) != 0 ) {
            if ( ((lineRef.getDirectionY() ^ dx) & 0x80000000) != 0 ) {
                return 1; // (left is negative)
            }
            return 0;
        }

        left = FixedPoint.fixedMul(lineRef.getDirectionY() >> 8, dx >> 8);
        right = FixedPoint.fixedMul(dy >> 8, lineRef.getDirectionX() >> 8);

        if ( right < left ) {
            return 0; // front side
        }
        return 1;     // back side
    }

    /**
    The fraction of the first line where it crosses the second one; 0 when
    they are parallel
    */
    /// BORROW: `v2Ref`, `v1Ref`: valid during the call.
    public static int interceptVector(DoomDirectedLine v2Ref, DoomDirectedLine v1Ref)
    {
        int frac;
        int num;
        int den;

        den = FixedPoint.fixedMul(v1Ref.getDirectionY() >> 8, v2Ref.getDirectionX()) -
            FixedPoint.fixedMul(v1Ref.getDirectionX() >> 8, v2Ref.getDirectionY());

        if ( den == 0 ) {
            return 0;
        }
        //  I_Error ("P_InterceptVector: parallel");

        num = FixedPoint.fixedMul((v1Ref.getX() - v2Ref.getX()) >> 8, v1Ref.getDirectionY()) +
            FixedPoint.fixedMul((v2Ref.getY() - v1Ref.getY()) >> 8, v1Ref.getDirectionX());

        frac = FixedPoint.fixedDiv(num, den);

        return frac;
    }
}
