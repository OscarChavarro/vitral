package vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.hierarchy;

import java.util.ArrayList;
import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.discontinuities.DiscontinuitySegment;

/**
Splitting of a leaf triangle element into children
(doc/discontinuityMeshing.md, "Splitting", [LISC1993] figure 2 with
triangles). An element that holds discontinuity segments is cut along the
line of one of them: contact lines first, then by ascending source level,
then the one that splits the area most evenly, ties by segment index. The
line leaves a triangle and a quadrilateral, split along its shorter
diagonal (3 children), or two triangles when it passes through a vertex.
An element without segments, or whose cut would leave a child below the
minimum area or degenerate, is bisected from the midpoint of its longest
edge (2 children). The segments of the parent are clipped to the children.
The split depends only on the element, so it is idempotent and
deterministic. The children start with the radiance of the parent.
Stateless.
*/
public final class TriangleSplitter {
    private static final int MAXIMUM_CHILDREN = 3;
    // A child below this fraction of its longest edge squared is degenerate
    private static final double MINIMUM_SHAPE = 1.0e-3;

    private TriangleSplitter() {
    }

    private static double signedDistance(Vector2Dd point, Vector2Dd origin, Vector2Dd direction) {
        final Vector2Dd p = point.subtract(origin);
        return direction.x() * p.y() - direction.y() * p.x();
    }

    private static double triangleArea(Vector2Dd a, Vector2Dd b, Vector2Dd c) {
        final Vector2Dd ab = b.subtract(a);
        final Vector2Dd ac = c.subtract(a);
        return 0.5 * (ab.x() * ac.y() - ab.y() * ac.x());
    }

    private static boolean acceptable(Vector2Dd a, Vector2Dd b, Vector2Dd c, double minimumArea) {
        final double area = triangleArea(a, b, c);
        double longest = b.subtract(a).lengthSquared();
        longest = Math.max(longest, c.subtract(b).lengthSquared());
        longest = Math.max(longest, a.subtract(c).lengthSquared());
        return area >= minimumArea && area >= MINIMUM_SHAPE * longest;
    }

    /**
    Children of the cut along the line, or 0 when the line does not cut the
    element in acceptable children. The direction is a unit vector
    */
    /// BORROW: `elementRef`, `childrenRef`: valid during the call.
    private static int cutAlongLine(
        TriangleElement elementRef,
        Vector2Dd origin,
        Vector2Dd direction,
        double minimumArea,
        double tolerance,
        Vector2Dd[][] childrenRef) {
        final Vector2Dd[] v = new Vector2Dd[3];
        final double[] s = new double[3];
        for ( int i = 0; i < 3; i++ ) {
            v[i] = elementRef.getPlaneVertex(i);
            s[i] = signedDistance(v[i], origin, direction);
            if ( Math.abs(s[i]) <= tolerance ) {
                s[i] = 0.0;
            }
        }
        // Make the vertex order counter clockwise
        if ( triangleArea(v[0], v[1], v[2]) < 0.0 ) {
            final Vector2Dd t = v[1];
            v[1] = v[2];
            v[2] = t;
            final double d = s[1];
            s[1] = s[2];
            s[2] = d;
        }
        int count = 0;
        for ( int k = 0; k < 3; k++ ) {
            final int k1 = (k + 1) % 3;
            final int k2 = (k + 2) % 3;
            if ( s[k] == 0.0 && s[k1] * s[k2] < 0.0 ) {
                // Through vertex k: two triangles
                final Vector2Dd x = v[k1].add(v[k2].subtract(v[k1]).multiply(s[k1] / (s[k1] - s[k2])));
                childrenRef[0][0] = v[k]; childrenRef[0][1] = v[k1]; childrenRef[0][2] = x;
                childrenRef[1][0] = v[k]; childrenRef[1][1] = x; childrenRef[1][2] = v[k2];
                count = 2;
                break;
            }
            if ( s[k] != 0.0 && s[k] * s[k1] < 0.0 && s[k] * s[k2] < 0.0 ) {
                // Vertex k alone on its side: a triangle and a quadrilateral
                final Vector2Dd x1 = v[k].add(v[k1].subtract(v[k]).multiply(s[k] / (s[k] - s[k1])));
                final Vector2Dd x2 = v[k].add(v[k2].subtract(v[k]).multiply(s[k] / (s[k] - s[k2])));
                childrenRef[0][0] = v[k]; childrenRef[0][1] = x1; childrenRef[0][2] = x2;
                if ( v[k2].subtract(x1).lengthSquared() <= x2.subtract(v[k1]).lengthSquared() ) {
                    childrenRef[1][0] = x1; childrenRef[1][1] = v[k1]; childrenRef[1][2] = v[k2];
                    childrenRef[2][0] = x1; childrenRef[2][1] = v[k2]; childrenRef[2][2] = x2;
                }
                else {
                    childrenRef[1][0] = x1; childrenRef[1][1] = v[k1]; childrenRef[1][2] = x2;
                    childrenRef[2][0] = v[k1]; childrenRef[2][1] = v[k2]; childrenRef[2][2] = x2;
                }
                count = 3;
                break;
            }
        }
        for ( int i = 0; i < count; i++ ) {
            if ( !acceptable(childrenRef[i][0], childrenRef[i][1], childrenRef[i][2], minimumArea) ) {
                return 0;
            }
        }
        return count;
    }

    /**
    How unevenly the line of the segment splits the area: |1/2 - the fraction of
    the area on its left|; 1 when it does not cut the element
    */
    /// BORROW: `elementRef`: valid during the call.
    private static double balanceOf(TriangleElement elementRef, DiscontinuitySegment segment, double tolerance) {
        final Vector2Dd origin = segment.getStart();
        final Vector2Dd direction = segment.getEnd().subtract(origin).multiply(
            1.0 / segment.getEnd().subtract(origin).length());
        final Vector2Dd[][] children = new Vector2Dd[MAXIMUM_CHILDREN][3];
        final int count = cutAlongLine(elementRef, origin, direction, 0.0, tolerance, children);
        if ( count == 0 ) {
            return 1.0;
        }
        double left = 0.0;
        for ( int i = 0; i < count; i++ ) {
            final Vector2Dd centroid = children[i][0].add(children[i][1]).add(children[i][2]).multiply(1.0 / 3.0);
            if ( signedDistance(centroid, origin, direction) > 0.0 ) {
                left += triangleArea(children[i][0], children[i][1], children[i][2]);
            }
        }
        return Math.abs(0.5 - left / elementRef.getArea());
    }

    /// BORROW: `elementRef`, `childrenRef`: valid during the call.
    private static int bisect(TriangleElement elementRef, Vector2Dd[][] childrenRef) {
        int longest = 0;
        double longestLength = -1.0;
        for ( int i = 0; i < 3; i++ ) {
            final double length =
                elementRef.getPlaneVertex((i + 1) % 3).subtract(elementRef.getPlaneVertex(i)).lengthSquared();
            if ( length > longestLength ) {
                longestLength = length;
                longest = i;
            }
        }
        final Vector2Dd a = elementRef.getPlaneVertex(longest);
        final Vector2Dd b = elementRef.getPlaneVertex((longest + 1) % 3);
        final Vector2Dd c = elementRef.getPlaneVertex((longest + 2) % 3);
        final Vector2Dd middle = a.add(b).multiply(0.5);
        childrenRef[0][0] = a; childrenRef[0][1] = middle; childrenRef[0][2] = c;
        childrenRef[1][0] = middle; childrenRef[1][1] = b; childrenRef[1][2] = c;
        return 2;
    }

    /**
    Splits a leaf element; does nothing to an element that has children.
    @param nextElementIdRef id of the next element (nextElementId[0]); advanced by the children
    @param minimumArea no cut along a segment leaves a child smaller than this
    @param tolerance length tolerance in the frame of the patch
    */
    /// ARENA: `elementRef`: element of the tree of its `PatchMesh`; released with the patch mesh.
    /// BORROW: `nextElementIdRef`: valid during the call.
    public static void split(TriangleElement elementRef, int[] nextElementIdRef, double minimumArea, double tolerance) {
        if ( !elementRef.isLeaf() ) {
            return;
        }
        final Vector2Dd[][] corners = new Vector2Dd[MAXIMUM_CHILDREN][3];
        int count = 0;

        // The segment: contact lines first, then ascending level, then the most even cut, then the index
        int best = -1;
        int bestClass = 0;
        int bestLevel = 0;
        double bestBalance = 0.0;
        for ( int i = 0; i < elementRef.getNumberOfSegments(); i++ ) {
            final DiscontinuitySegment segment = elementRef.getSegment(i);
            final int segmentClass = segment.getType() == DiscontinuitySegment.Type.D0 ? 0 : 1;
            final double balance = balanceOf(elementRef, segment, tolerance);
            if ( balance >= 1.0 ) {
                continue;
            }
            if ( best < 0
              || segmentClass < bestClass
              || (segmentClass == bestClass && segment.getLevel() < bestLevel)
              || (segmentClass == bestClass && segment.getLevel() == bestLevel && balance < bestBalance) ) {
                best = i;
                bestClass = segmentClass;
                bestLevel = segment.getLevel();
                bestBalance = balance;
            }
        }
        if ( best >= 0 ) {
            final DiscontinuitySegment segment = elementRef.getSegment(best);
            final Vector2Dd origin = segment.getStart();
            final Vector2Dd direction = segment.getEnd().subtract(origin).multiply(
                1.0 / segment.getEnd().subtract(origin).length());
            count = cutAlongLine(elementRef, origin, direction, minimumArea, tolerance, corners);
        }
        if ( count == 0 ) {
            count = bisect(elementRef, corners);
        }

        final ArrayList<DiscontinuitySegment> parentSegments = new ArrayList<>();
        for ( int i = 0; i < elementRef.getNumberOfSegments(); i++ ) {
            parentSegments.add(elementRef.getSegment(i));
        }
        /// OWN: new elements; ownership passes to the split element in `setChildren`.
        final TriangleElement[] children = new TriangleElement[MAXIMUM_CHILDREN];
        for ( int i = 0; i < count; i++ ) {
            children[i] = new TriangleElement(
                nextElementIdRef[0]++, elementRef.getMesh(), elementRef, corners[i][0], corners[i][1], corners[i][2]);
            children[i].setRadiance(elementRef.getRadiance());
            children[i].setSegments(parentSegments, tolerance);
        }
        elementRef.setChildren(children, count);
    }
}
