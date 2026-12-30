import { Vector2Dd } from "../../../../../mathCore/linealAlgebra/Vector2Dd.js";
import { DiscontinuitySegment } from "../discontinuities/DiscontinuitySegment.js";
import { TriangleElement } from "./TriangleElement.js";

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
TypeScript: the id counter of the C++ (int *) is a one element array.
*/
export class TriangleSplitter {
    private static readonly MAXIMUM_CHILDREN = 3;
    // A child below this fraction of its longest edge squared is degenerate
    private static readonly MINIMUM_SHAPE = 1.0e-3;

    private constructor() {}

    private static signedDistance(point: Vector2Dd, origin: Vector2Dd, direction: Vector2Dd): number {
        const p = point.subtract(origin);
        return direction.x() * p.y() - direction.y() * p.x();
    }

    private static triangleArea(a: Vector2Dd, b: Vector2Dd, c: Vector2Dd): number {
        const ab = b.subtract(a);
        const ac = c.subtract(a);
        return 0.5 * (ab.x() * ac.y() - ab.y() * ac.x());
    }

    private static acceptable(a: Vector2Dd, b: Vector2Dd, c: Vector2Dd, minimumArea: number): boolean {
        const area = TriangleSplitter.triangleArea(a, b, c);
        let longest = b.subtract(a).lengthSquared();
        longest = Math.max(longest, c.subtract(b).lengthSquared());
        longest = Math.max(longest, a.subtract(c).lengthSquared());
        return area >= minimumArea && area >= TriangleSplitter.MINIMUM_SHAPE * longest;
    }

    private static newCorners(): Vector2Dd[][] {
        const corners: Vector2Dd[][] = [];
        for (let i = 0; i < TriangleSplitter.MAXIMUM_CHILDREN; i++) {
            corners.push([new Vector2Dd(), new Vector2Dd(), new Vector2Dd()]);
        }
        return corners;
    }

    /**
    Children of the cut along the line, or 0 when the line does not cut the
    element in acceptable children. The direction is a unit vector
    */
    /// BORROW: `elementRef`, `childrenRef`: valid during the call
    private static cutAlongLine(
        elementRef: TriangleElement,
        origin: Vector2Dd,
        direction: Vector2Dd,
        minimumArea: number,
        tolerance: number,
        childrenRef: Vector2Dd[][],
    ): number {
        const v: Vector2Dd[] = [];
        const s: number[] = [];
        for (let i = 0; i < 3; i++) {
            v.push(elementRef.getPlaneVertex(i));
            s.push(TriangleSplitter.signedDistance(v[i]!, origin, direction));
            if (Math.abs(s[i]!) <= tolerance) {
                s[i] = 0.0;
            }
        }
        // Make the vertex order counter clockwise
        if (TriangleSplitter.triangleArea(v[0]!, v[1]!, v[2]!) < 0.0) {
            const t = v[1]!;
            v[1] = v[2]!;
            v[2] = t;
            const d = s[1]!;
            s[1] = s[2]!;
            s[2] = d;
        }
        let count = 0;
        for (let k = 0; k < 3; k++) {
            const k1 = (k + 1) % 3;
            const k2 = (k + 2) % 3;
            if (s[k] === 0.0 && s[k1]! * s[k2]! < 0.0) {
                // Through vertex k: two triangles
                const x = v[k1]!.add(v[k2]!.subtract(v[k1]!).multiply(s[k1]! / (s[k1]! - s[k2]!)));
                childrenRef[0] = [v[k]!, v[k1]!, x];
                childrenRef[1] = [v[k]!, x, v[k2]!];
                count = 2;
                break;
            }
            if (s[k] !== 0.0 && s[k]! * s[k1]! < 0.0 && s[k]! * s[k2]! < 0.0) {
                // Vertex k alone on its side: a triangle and a quadrilateral
                const x1 = v[k]!.add(v[k1]!.subtract(v[k]!).multiply(s[k]! / (s[k]! - s[k1]!)));
                const x2 = v[k]!.add(v[k2]!.subtract(v[k]!).multiply(s[k]! / (s[k]! - s[k2]!)));
                childrenRef[0] = [v[k]!, x1, x2];
                if (v[k2]!.subtract(x1).lengthSquared() <= x2.subtract(v[k1]!).lengthSquared()) {
                    childrenRef[1] = [x1, v[k1]!, v[k2]!];
                    childrenRef[2] = [x1, v[k2]!, x2];
                } else {
                    childrenRef[1] = [x1, v[k1]!, x2];
                    childrenRef[2] = [v[k1]!, v[k2]!, x2];
                }
                count = 3;
                break;
            }
        }
        for (let i = 0; i < count; i++) {
            const corners = childrenRef[i]!;
            if (!TriangleSplitter.acceptable(corners[0]!, corners[1]!, corners[2]!, minimumArea)) {
                return 0;
            }
        }
        return count;
    }

    /**
    How unevenly the line of the segment splits the area: |1/2 - the fraction of
    the area on its left|; 1 when it does not cut the element
    */
    /// BORROW: `elementRef`: valid during the call
    private static balanceOf(elementRef: TriangleElement, segment: DiscontinuitySegment, tolerance: number): number {
        const origin = segment.getStart();
        const direction = segment
            .getEnd()
            .subtract(origin)
            .multiply(1.0 / segment.getEnd().subtract(origin).length());
        const children = TriangleSplitter.newCorners();
        const count = TriangleSplitter.cutAlongLine(elementRef, origin, direction, 0.0, tolerance, children);
        if (count === 0) {
            return 1.0;
        }
        let left = 0.0;
        for (let i = 0; i < count; i++) {
            const c = children[i]!;
            const centroid = c[0]!
                .add(c[1]!)
                .add(c[2]!)
                .multiply(1.0 / 3.0);
            if (TriangleSplitter.signedDistance(centroid, origin, direction) > 0.0) {
                left += TriangleSplitter.triangleArea(c[0]!, c[1]!, c[2]!);
            }
        }
        return Math.abs(0.5 - left / elementRef.getArea());
    }

    /// BORROW: `elementRef`, `childrenRef`: valid during the call
    private static bisect(elementRef: TriangleElement, childrenRef: Vector2Dd[][]): number {
        let longest = 0;
        let longestLength = -1.0;
        for (let i = 0; i < 3; i++) {
            const length = elementRef
                .getPlaneVertex((i + 1) % 3)
                .subtract(elementRef.getPlaneVertex(i))
                .lengthSquared();
            if (length > longestLength) {
                longestLength = length;
                longest = i;
            }
        }
        const a = elementRef.getPlaneVertex(longest);
        const b = elementRef.getPlaneVertex((longest + 1) % 3);
        const c = elementRef.getPlaneVertex((longest + 2) % 3);
        const middle = a.add(b).multiply(0.5);
        childrenRef[0] = [a, middle, c];
        childrenRef[1] = [middle, b, c];
        return 2;
    }

    /**
    Splits a leaf element; does nothing to an element that has children.
    @param nextElementIdRef id of the next element; advanced by the children
    @param minimumArea no cut along a segment leaves a child smaller than this
    @param tolerance length tolerance in the frame of the patch
    */
    /// ARENA: `elementRef`: element of the tree of its `PatchMesh`; released with the patch mesh
    /// BORROW: `nextElementIdRef`: valid during the call
    public static split(
        elementRef: TriangleElement,
        nextElementIdRef: number[],
        minimumArea: number,
        tolerance: number,
    ): void {
        if (!elementRef.isLeaf()) {
            return;
        }
        const corners = TriangleSplitter.newCorners();
        let count = 0;

        // The segment: contact lines first, then ascending level, then the most even cut, then the index
        let best = -1;
        let bestClass = 0;
        let bestLevel = 0;
        let bestBalance = 0.0;
        for (let i = 0; i < elementRef.getNumberOfSegments(); i++) {
            const segment = elementRef.getSegment(i);
            const segmentClass = segment.getType() === DiscontinuitySegment.Type.D0 ? 0 : 1;
            const balance = TriangleSplitter.balanceOf(elementRef, segment, tolerance);
            if (balance >= 1.0) {
                continue;
            }
            if (
                best < 0 ||
                segmentClass < bestClass ||
                (segmentClass === bestClass && segment.getLevel() < bestLevel) ||
                (segmentClass === bestClass && segment.getLevel() === bestLevel && balance < bestBalance)
            ) {
                best = i;
                bestClass = segmentClass;
                bestLevel = segment.getLevel();
                bestBalance = balance;
            }
        }
        if (best >= 0) {
            const segment = elementRef.getSegment(best);
            const origin = segment.getStart();
            const direction = segment
                .getEnd()
                .subtract(origin)
                .multiply(1.0 / segment.getEnd().subtract(origin).length());
            count = TriangleSplitter.cutAlongLine(elementRef, origin, direction, minimumArea, tolerance, corners);
        }
        if (count === 0) {
            count = TriangleSplitter.bisect(elementRef, corners);
        }

        const parentSegments: DiscontinuitySegment[] = [];
        for (let i = 0; i < elementRef.getNumberOfSegments(); i++) {
            parentSegments.push(elementRef.getSegment(i));
        }
        /// OWN: new elements; ownership passes to the split element in `setChildren`
        const children: TriangleElement[] = [];
        for (let i = 0; i < count; i++) {
            const c = corners[i]!;
            const id = nextElementIdRef[0]!;
            nextElementIdRef[0] = id + 1;
            /// OWN: handed to list `children`
            const child = new TriangleElement(id, elementRef.getMesh(), elementRef, c[0]!, c[1]!, c[2]!);
            child.setRadiance(elementRef.getRadiance());
            child.setSegments(parentSegments, tolerance);
            children.push(child);
        }
        elementRef.setChildren(children, count);
    }
}
