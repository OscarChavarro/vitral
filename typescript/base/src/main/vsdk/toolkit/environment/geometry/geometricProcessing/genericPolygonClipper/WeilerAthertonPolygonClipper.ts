// References: [WEIL1977] Kevin Weiler and Peter Atherton, "Hidden Surface
// Removal Using Polygon Area Sorting", Cornell University, 1977.
import { Polygon2D } from "../../surface/polygon/Polygon2D.js";
import { _CircularDoubleLinkedList } from "./_CircularDoubleLinkedList.js";
import { _DoubleLinkedListNode } from "./_DoubleLinkedListNode.js";
import { _Polygon2DContourWA } from "./_Polygon2DContourWA.js";
import { _Polygon2DWA } from "./_Polygon2DWA.js";
import { _VertexNode2D } from "./_VertexNode2D.js";
import { PolygonTopologicalMerger } from "./PolygonTopologicalMerger.js";

function clippingScale(a: Polygon2D, b: Polygon2D): number {
    let found = false;
    let minX = 0;
    let minY = 0;
    let maxX = 0;
    let maxY = 0;
    const polygons = [a, b];
    for (let p = 0; p < 2; ++p) {
        for (let i = 0; i < polygons[p]!.loops.length; ++i) {
            const loop = polygons[p]!.loops[i]!;
            for (let j = 0; j < loop.vertices.length; ++j) {
                const v = loop.vertices[j]!;
                if (!found) {
                    minX = maxX = v.x;
                    minY = maxY = v.y;
                    found = true;
                } else {
                    if (v.x < minX) minX = v.x;
                    if (v.x > maxX) maxX = v.x;
                    if (v.y < minY) minY = v.y;
                    if (v.y > maxY) maxY = v.y;
                }
            }
        }
    }
    return Math.sqrt((maxX - minX) * (maxX - minX) + (maxY - minY) * (maxY - minY));
}

/**
 * Weiler-Atherton clipping for convex/non-convex polygons and holes.
 * Distances for vertex merging, collinearity and contact tests are fractions
 * of the diagonal of the combined bounding box of the operands.
 */
export class WeilerAthertonPolygonClipper {
    private static readonly CONTACT_FRACTION = 0.0001;
    // Flag of the nodes which are cuts of an edge, and not vertices of the
    // operand (the flags 0x01 and 0x02 are the ones of the traversals).
    private static readonly INSERTED_CUT = 0x04;
    private contactDistance = WeilerAthertonPolygonClipper.CONTACT_FRACTION;
    private clipPolyWA: _Polygon2DWA | null = null;
    private subjectPolyWA: _Polygon2DWA | null = null;
    // Contacts of the edges under test while building the intersection graph.
    private readonly coincidentPoints = [false, false, false, false];
    private readonly topologicalMerger = new PolygonTopologicalMerger();
    // True when the last traversal had to be abandoned (see
    // `isLastClipAbandoned`).
    private lastClipAbandoned = false;

    public unionPolygons(a: Polygon2D | null, b: Polygon2D | null, out: Polygon2D | null): void {
        if (a === null || b === null || out === null) return;
        const aMinusB = new Polygon2D();
        const bMinusA = new Polygon2D();
        const intersectionAB = new Polygon2D();
        const temp = new Polygon2D();
        this.clipPolygons(b, a, intersectionAB, aMinusB);
        this.clipPolygons(a, b, temp, bMinusA);
        WeilerAthertonPolygonClipper.resetOutputPolygon(out);
        WeilerAthertonPolygonClipper.appendNonEmptyContours(aMinusB, out);
        WeilerAthertonPolygonClipper.appendNonEmptyContours(bMinusA, out);
        WeilerAthertonPolygonClipper.appendNonEmptyContours(intersectionAB, out);
        this.topologicalMerger.mergeInPlace(out);
    }

    public clipPolygons(clip: Polygon2D, subject: Polygon2D, inner: Polygon2D | null, outer: Polygon2D | null): void {
        if (inner === null || outer === null) return;
        const exits: _DoubleLinkedListNode<_VertexNode2D>[] = [];
        const entries: _DoubleLinkedListNode<_VertexNode2D>[] = [];
        let emptyInner = true;
        let emptyOuter = true;
        let traversalLimit: number;
        let steps: number;
        this.lastClipAbandoned = false;
        const scale = clippingScale(clip, subject);
        this.contactDistance = WeilerAthertonPolygonClipper.CONTACT_FRACTION * scale;
        this.clipPolyWA = new _Polygon2DWA(clip, true, scale);
        this.subjectPolyWA = new _Polygon2DWA(subject, true, scale);

        // Find all intersections and populate the entry/exit lists.
        for (const clipContour of this.clipPolyWA.loops) {
            clipContour.isClipped = false;
            const firstClipNode = clipContour.vertices.getHead();
            if (clipContour.vertices.size() > 1 && firstClipNode !== null) {
                let clipNode = firstClipNode;
                do {
                    const clipPrevious = WeilerAthertonPolygonClipper.previousVertex(clipNode);
                    for (const subjectContour of this.subjectPolyWA.loops) {
                        const subjectHead = subjectContour.vertices.getHead();
                        if (subjectContour.vertices.size() > 1 && subjectHead !== null) {
                            // A cut before the head is the new head
                            const firstSubjectNode = WeilerAthertonPolygonClipper.previousVertex(subjectHead);
                            let subjectNode = firstSubjectNode;
                            do {
                                const subjectPrevious = WeilerAthertonPolygonClipper.previousVertex(subjectNode);
                                const intersection = new _VertexNode2D();
                                if (
                                    this.intersecLineLine2D(
                                        clipPrevious.data,
                                        clipNode.data,
                                        subjectPrevious.data,
                                        subjectNode.data,
                                        intersection,
                                        this.coincidentPoints,
                                    )
                                ) {
                                    this.makeCut(
                                        clipContour,
                                        subjectContour,
                                        clipPrevious,
                                        clipNode,
                                        subjectPrevious,
                                        subjectNode,
                                        intersection,
                                        exits,
                                        entries,
                                    );
                                }
                                subjectNode = WeilerAthertonPolygonClipper.nextVertex(subjectNode);
                            } while (subjectNode !== firstSubjectNode);
                        }
                    }
                    clipNode = WeilerAthertonPolygonClipper.nextVertex(clipNode);
                } while (clipNode !== firstClipNode);
            }
        }

        // A traversal visits each vertex node at most once (once in each
        // direction): a longer one is caught in a cycle that does not pass
        // again by its start, as some degenerate contacts can produce.
        traversalLimit =
            2 *
                (WeilerAthertonPolygonClipper.countVertexNodes(this.clipPolyWA) +
                    WeilerAthertonPolygonClipper.countVertexNodes(this.subjectPolyWA)) +
            4;
        // Inner polygons.
        for (const start of exits) {
            if ((start.data.flags & 0x01) === 0) {
                if (emptyInner) emptyInner = false;
                else inner.nextLoop();
                let iterator = start;
                steps = 0;
                do {
                    if (++steps > traversalLimit) {
                        this.lastClipAbandoned = true;
                        break;
                    }
                    iterator.data.flags |= 0x01;
                    this.addNode(inner, iterator);
                    iterator = iterator.next;
                    iterator.data.flags |= 0x01;
                    if (iterator.data.pairNode !== null) iterator = iterator.data.pairNode;
                } while (iterator !== start && iterator.data.pairNode !== start);
            }
        }
        // Outer polygons.
        for (const start of entries) {
            if ((start.data.flags & 0x02) === 0) {
                if (emptyOuter) emptyOuter = false;
                else outer.nextLoop();
                let iterator = start;
                let isSubject = true;
                steps = 0;
                do {
                    if (++steps > traversalLimit) {
                        this.lastClipAbandoned = true;
                        break;
                    }
                    iterator.data.flags |= 0x02;
                    this.addNode(outer, iterator);
                    iterator = isSubject ? iterator.next : iterator.previous;
                    iterator.data.flags |= 0x02;
                    if (iterator.data.pairNode !== null) {
                        iterator = iterator.data.pairNode;
                        isSubject = !isSubject;
                    }
                } while (iterator !== start && iterator.data.pairNode !== start);
            }
        }

        if (this.lastClipAbandoned) {
            WeilerAthertonPolygonClipper.resetOutputPolygon(inner);
            WeilerAthertonPolygonClipper.resetOutputPolygon(outer);
            return;
        }
        this.classifyHolesAndContours(this.clipPolyWA);
        this.classifyHolesAndContours(this.subjectPolyWA);
        // Non-intersecting clip contours entirely inside the subject.
        for (const clipContour of this.clipPolyWA.loops) {
            if (clipContour.isClipped) continue;
            const head = clipContour.vertices.getHead();
            if (head === null) continue;
            let inside = false;
            for (const subjectContour of this.subjectPolyWA.loops) {
                if (this.isContourInside(clipContour.vertices, subjectContour.vertices, false)) inside = !inside;
            }
            if (inside) {
                if (emptyInner) emptyInner = false;
                else inner.nextLoop();
                if (emptyOuter) emptyOuter = false;
                else outer.nextLoop();
                let node: _DoubleLinkedListNode<_VertexNode2D> = head;
                do {
                    this.addNode(inner, node);
                    node = node.next;
                } while (node !== head);
                node = head;
                do {
                    this.addNode(outer, node);
                    node = node.previous;
                } while (node !== head);
            }
        }
        // Non-intersecting subject contours.
        for (const subjectContour of this.subjectPolyWA.loops) {
            if (subjectContour.isClipped) continue;
            const head = subjectContour.vertices.getHead();
            if (head === null) continue;
            let inside = false;
            for (const clipContour of this.clipPolyWA.loops) {
                if (this.isContourInside(subjectContour.vertices, clipContour.vertices, true)) inside = !inside;
            }
            if (inside) {
                if (emptyInner) emptyInner = false;
                else inner.nextLoop();
            } else {
                if (emptyOuter) emptyOuter = false;
                else outer.nextLoop();
            }
            let node: _DoubleLinkedListNode<_VertexNode2D> = head;
            do {
                this.addNode(inside ? inner : outer, node);
                node = node.next;
            } while (node !== head);
        }
    }

    private addNode(out: Polygon2D, node: _DoubleLinkedListNode<_VertexNode2D>): void {
        const v = node.data;
        out.addVertex(v.x, v.y, v.color.r(), v.color.g(), v.color.b());
    }

    private makeCut(
        clipContour: _Polygon2DContourWA,
        subjectContour: _Polygon2DContourWA,
        clipPrevious: _DoubleLinkedListNode<_VertexNode2D>,
        clipNode: _DoubleLinkedListNode<_VertexNode2D>,
        subjectPrevious: _DoubleLinkedListNode<_VertexNode2D>,
        subjectNode: _DoubleLinkedListNode<_VertexNode2D>,
        intersection: _VertexNode2D,
        exits: _DoubleLinkedListNode<_VertexNode2D>[],
        entries: _DoubleLinkedListNode<_VertexNode2D>[],
    ): void {
        if (!this.coincidentPoints[0] && !this.coincidentPoints[2]) {
            const cutOut =
                this.crossProductSegments(subjectPrevious.data, subjectNode.data, clipPrevious.data, clipNode.data) < 0;
            this.updatePolygonsAndListsWithCuts(
                clipContour,
                subjectContour,
                clipPrevious,
                clipNode,
                subjectPrevious,
                subjectNode,
                intersection,
                cutOut,
                exits,
                entries,
            );
            return;
        }
        // Each first point is a contact by itself, unless it is the second
        // point of the other edge (then it is processed with the edge which
        // starts there).
        const contactC = this.coincidentPoints[0]! && !this.areCoincident(clipPrevious.data, subjectNode.data);
        const contactS = this.coincidentPoints[2]! && !this.areCoincident(subjectPrevious.data, clipNode.data);
        const cut = (): void =>
            this.cutAtFirstPoints(
                clipContour,
                subjectContour,
                clipPrevious,
                clipNode,
                subjectPrevious,
                subjectNode,
                intersection,
                exits,
                entries,
            );

        if (this.areCoincident(clipPrevious.data, subjectPrevious.data)) {
            this.coincidentPoints[0] = true;
            this.coincidentPoints[2] = true;
            cut();
            return;
        }
        if (contactC) {
            this.coincidentPoints[0] = true;
            this.coincidentPoints[2] = false;
            cut();
        }
        if (contactS) {
            this.coincidentPoints[0] = false;
            this.coincidentPoints[2] = true;
            cut();
        }
    }

    private areCoincident(a: _VertexNode2D, b: _VertexNode2D): boolean {
        const dx = a.x - b.x;
        const dy = a.y - b.y;
        return dx * dx + dy * dy < this.contactDistance * this.contactDistance;
    }

    /** The vertex of the operand before a node: the cuts of its edge are skipped. */
    private static previousVertex(node: _DoubleLinkedListNode<_VertexNode2D>): _DoubleLinkedListNode<_VertexNode2D> {
        let vertex = node;
        do {
            vertex = vertex.previous;
        } while ((vertex.data.flags & WeilerAthertonPolygonClipper.INSERTED_CUT) !== 0);
        return vertex;
    }

    /** The vertex of the operand after a node: the cuts of its edge are skipped. */
    private static nextVertex(node: _DoubleLinkedListNode<_VertexNode2D>): _DoubleLinkedListNode<_VertexNode2D> {
        let vertex = node;
        do {
            vertex = vertex.next;
        } while ((vertex.data.flags & WeilerAthertonPolygonClipper.INSERTED_CUT) !== 0);
        return vertex;
    }

    /**
     * Cuts the contours at the first point of one or both edges, when the
     * clip contour crosses the subject contour there.
     *
     * The part of the clip contour over an edge of the subject contour, in any
     * direction, is outside the subject polygon: an overlap is a contact at
     * each one of its ends, and the clip contour crosses in one of them when
     * it goes on inside.
     */
    private cutAtFirstPoints(
        clipContour: _Polygon2DContourWA,
        subjectContour: _Polygon2DContourWA,
        clipPrevious: _DoubleLinkedListNode<_VertexNode2D>,
        clipNode: _DoubleLinkedListNode<_VertexNode2D>,
        subjectPrevious: _DoubleLinkedListNode<_VertexNode2D>,
        subjectNode: _DoubleLinkedListNode<_VertexNode2D>,
        intersection: _VertexNode2D,
        exits: _DoubleLinkedListNode<_VertexNode2D>[],
        entries: _DoubleLinkedListNode<_VertexNode2D>[],
    ): void {
        const contact = this.coincidentPoints[0] ? clipPrevious.data : subjectPrevious.data;
        const beforeC = this.coincidentPoints[0]
            ? WeilerAthertonPolygonClipper.previousVertex(clipPrevious).data
            : clipPrevious.data;
        const beforeS = this.coincidentPoints[2]
            ? WeilerAthertonPolygonClipper.previousVertex(subjectPrevious).data
            : subjectPrevious.data;
        const comesFromInside = this.isEdgeInside(contact, beforeC, beforeS, subjectNode.data);
        const goesInside = this.isEdgeInside(contact, clipNode.data, beforeS, subjectNode.data);
        if (comesFromInside !== goesInside) {
            this.updatePolygonsAndListsWithCuts(
                clipContour,
                subjectContour,
                clipPrevious,
                clipNode,
                subjectPrevious,
                subjectNode,
                intersection,
                comesFromInside,
                exits,
                entries,
            );
        }
    }

    /**
     * Tells if the part of a clip edge from a contact to its point `end` is
     * inside the subject polygon, whose contour passes by the contact from
     * `before` to `after` with its interior at the left. A part over the
     * contour is outside.
     */
    private isEdgeInside(
        contact: _VertexNode2D,
        end: _VertexNode2D,
        before: _VertexNode2D,
        after: _VertexNode2D,
    ): boolean {
        if (this.areOverlapped(contact, end, before) || this.areOverlapped(contact, end, after)) return false;
        const afterAtLeft = this.crossProductSegments(contact, after, contact, end) > 0;
        const beforeAtLeft = this.crossProductSegments(contact, end, contact, before) > 0;
        if (this.crossProductSegments(contact, after, contact, before) > 0) return afterAtLeft && beforeAtLeft;
        return afterAtLeft || beforeAtLeft;
    }

    /**
     * Tells if two edges from a contact, with ends `a` and `b`, go one over
     * the other up to the end of the shortest one. The test is the one of the
     * contacts, a distance and not an angle: two long edges with a small angle
     * are apart at their ends, and there is no contact there.
     */
    private areOverlapped(contact: _VertexNode2D, a: _VertexNode2D, b: _VertexNode2D): boolean {
        return this.isPointNearSegment(a, contact, b) || this.isPointNearSegment(b, contact, a);
    }

    private updatePolygonsAndListsWithCuts(
        clipContour: _Polygon2DContourWA,
        subjectContour: _Polygon2DContourWA,
        clipPrevious: _DoubleLinkedListNode<_VertexNode2D>,
        clipNode: _DoubleLinkedListNode<_VertexNode2D>,
        subjectPrevious: _DoubleLinkedListNode<_VertexNode2D>,
        subjectNode: _DoubleLinkedListNode<_VertexNode2D>,
        intersection: _VertexNode2D,
        cutOut: boolean,
        exits: _DoubleLinkedListNode<_VertexNode2D>[],
        entries: _DoubleLinkedListNode<_VertexNode2D>[],
    ): void {
        let cutC: _DoubleLinkedListNode<_VertexNode2D>;
        let cutS: _DoubleLinkedListNode<_VertexNode2D>;
        if (this.coincidentPoints[0]) cutC = clipPrevious;
        else {
            const point = this.coincidentPoints[2] ? subjectPrevious.data : intersection;
            cutC = this.insertCut(clipContour.vertices, clipPrevious, clipNode, new _VertexNode2D(point));
        }
        if (this.coincidentPoints[2]) cutS = subjectPrevious;
        else {
            const point = this.coincidentPoints[0] ? clipPrevious.data : intersection;
            cutS = this.insertCut(subjectContour.vertices, subjectPrevious, subjectNode, new _VertexNode2D(point));
        }
        cutC.data.pairNode = cutS;
        cutS.data.pairNode = cutC;
        subjectContour.isClipped = true;
        clipContour.isClipped = true;
        if (cutOut) exits.push(cutS);
        else entries.push(cutS);
    }

    private classifyHolesAndContours(polygon: _Polygon2DWA): void {
        for (const test of polygon.loops) {
            for (const contour of polygon.loops) {
                if (contour === test) continue;
                if (this.isContourInside(test.vertices, contour.vertices, true)) test.isHole = !test.isHole;
            }
        }
    }

    /**
     * Tells if a contour is inside another one, when they do not cross.
     *
     * They can touch, and the points of a contact can be at any side of the
     * other contour, so the first vertex which is not there decides, or else
     * the first middle of an edge (i.e. a square with its vertices on the
     * edges of another one).
     * @param insideWhenOver what to answer for a contour which is completely
     * over the other one
     */
    private isContourInside(
        contour: _CircularDoubleLinkedList<_VertexNode2D>,
        other: _CircularDoubleLinkedList<_VertexNode2D>,
        insideWhenOver: boolean,
    ): boolean {
        const head = contour.getHead();
        if (head === null) return false;
        let node = head;
        do {
            if (!this.isPointNearContour(node.data, other)) return this.isPointInPolygon2D(node.data, other) === 1;
            node = node.next;
        } while (node !== head);
        do {
            const middle = new _VertexNode2D(
                (node.data.x + node.next.data.x) / 2,
                (node.data.y + node.next.data.y) / 2,
            );
            if (!this.isPointNearContour(middle, other)) return this.isPointInPolygon2D(middle, other) === 1;
            node = node.next;
        } while (node !== head);
        return insideWhenOver;
    }

    // Franklin point-in-polygon test with the Java boundary extension.
    private isPointInPolygon2D(point: _VertexNode2D, polygon: _CircularDoubleLinkedList<_VertexNode2D>): number {
        let node = polygon.getHead();
        if (node === null) return -1;
        let inside = false;
        do {
            let value = node.data.y - node.next.data.y;
            if (
                Math.abs(value) < this.contactDistance &&
                Math.abs(point.y - (node.next.data.y + value / 2)) < this.contactDistance &&
                (node.next.data.x - point.x) * (point.x - node.data.x) >= 0
            )
                return 0;
            if (point.y < node.data.y !== point.y < node.next.data.y) {
                value =
                    ((node.next.data.x - node.data.x) * (point.y - node.data.y)) / (node.next.data.y - node.data.y) +
                    node.data.x;
                if (Math.abs(point.x - value) < this.contactDistance) return 0;
                if (point.x < value) inside = !inside;
            }
            node = node.next;
        } while (node !== polygon.getHead());
        return inside ? 1 : -1;
    }

    private isPointNearSegment(point: _VertexNode2D, a: _VertexNode2D, b: _VertexNode2D): boolean {
        let dx = b.x - a.x;
        let dy = b.y - a.y;
        const length2 = dx * dx + dy * dy;
        let t = 0;

        if (length2 > 0) {
            t = ((point.x - a.x) * dx + (point.y - a.y) * dy) / length2;
            t = Math.max(0, Math.min(1, t));
        }
        dx = a.x + t * dx - point.x;
        dy = a.y + t * dy - point.y;
        return dx * dx + dy * dy < this.contactDistance * this.contactDistance;
    }

    /**
     * Tells if a point is on the boundary of a contour, at less than the
     * distance used to consider two points as coincident.
     */
    private isPointNearContour(point: _VertexNode2D, polygon: _CircularDoubleLinkedList<_VertexNode2D>): boolean {
        let node = polygon.getHead();
        if (node === null) return false;
        do {
            if (this.isPointNearSegment(point, node.data, node.next.data)) return true;
            node = node.next;
        } while (node !== polygon.getHead());
        return false;
    }

    private crossProductSegments(a1: _VertexNode2D, a2: _VertexNode2D, b1: _VertexNode2D, b2: _VertexNode2D): number {
        return (a2.x - a1.x) * (b2.y - b1.y) - (a2.y - a1.y) * (b2.x - b1.x);
    }

    private insertCut(
        list: _CircularDoubleLinkedList<_VertexNode2D>,
        node: _DoubleLinkedListNode<_VertexNode2D>,
        next: _DoubleLinkedListNode<_VertexNode2D>,
        intersection: _VertexNode2D,
    ): _DoubleLinkedListNode<_VertexNode2D> {
        let iterator = node.next;
        intersection.flags = WeilerAthertonPolygonClipper.INSERTED_CUT;
        if (Math.abs(node.data.x - next.data.x) > Math.abs(node.data.y - next.data.y)) {
            const sign = (next.data.x - node.data.x) / Math.abs(next.data.x - node.data.x);
            while (iterator.data.x * sign < intersection.x * sign && iterator !== next) iterator = iterator.next;
        } else {
            const sign = (next.data.y - node.data.y) / Math.abs(next.data.y - node.data.y);
            while (iterator.data.y * sign < intersection.y * sign && iterator !== next) iterator = iterator.next;
        }
        return list.insertBefore(intersection, iterator)!;
    }

    /**
     * Computes the intersection between two 2D line segments.
     *
     * A point of a segment at less than the tolerance of the other segment is
     * a contact, and it is the same for any other segment which has the point.
     * Only the contacts of `p0` and `p2` are considered a clipping event by
     * this implementation: the ones of the other points are found with the
     * next edge of their contour.
     */
    public intersecLineLine2D(
        p0: _VertexNode2D,
        p1: _VertexNode2D,
        p2: _VertexNode2D,
        p3: _VertexNode2D,
        out: _VertexNode2D,
        coincident: boolean[],
    ): boolean {
        coincident[0] = this.isPointNearSegment(p0, p2, p3);
        coincident[1] = this.isPointNearSegment(p1, p2, p3);
        coincident[2] = this.isPointNearSegment(p2, p0, p1);
        coincident[3] = this.isPointNearSegment(p3, p0, p1);
        if (coincident[0] || coincident[1] || coincident[2] || coincident[3]) {
            return (coincident[0] && !this.areCoincident(p0, p3)) || (coincident[2] && !this.areCoincident(p2, p1));
        }
        const side0 = this.crossProductSegments(p2, p3, p2, p0);
        const side1 = this.crossProductSegments(p2, p3, p2, p1);
        const side2 = this.crossProductSegments(p0, p1, p0, p2);
        const side3 = this.crossProductSegments(p0, p1, p0, p3);
        if (side0 < 0 === side1 < 0 || side2 < 0 === side3 < 0) return false;
        const t = side0 / (side0 - side1);
        out.x = p0.x + t * (p1.x - p0.x);
        out.y = p0.y + t * (p1.y - p0.y);
        return true;
    }

    /**
     * @return true if a traversal of the last call to `clipPolygons`
     * was caught in a cycle and abandoned, so its output is not complete.
     * This is only possible with degenerate contacts between the contours.
     */
    public isLastClipAbandoned(): boolean {
        return this.lastClipAbandoned;
    }

    private static countVertexNodes(polygon: _Polygon2DWA): number {
        let count = 0;
        for (const loop of polygon.loops) {
            count += loop.vertices.size();
        }
        return count;
    }

    public getClipPolyWA(): _Polygon2DWA | null {
        return this.clipPolyWA;
    }
    public getSubjectPolyWA(): _Polygon2DWA | null {
        return this.subjectPolyWA;
    }

    private static resetOutputPolygon(polygon: Polygon2D): void {
        polygon.loops.length = 0;
        polygon.nextLoop();
    }
    private static appendNonEmptyContours(source: Polygon2D, target: Polygon2D): void {
        let hasOutput = WeilerAthertonPolygonClipper.hasAnyVertex(target);
        for (const contour of source.loops) {
            if (contour.vertices.length === 0) continue;
            if (hasOutput) target.nextLoop();
            for (const v of contour.vertices) target.addVertex(v.x, v.y, v.color.r(), v.color.g(), v.color.b());
            hasOutput = true;
        }
    }
    private static hasAnyVertex(polygon: Polygon2D): boolean {
        return polygon.loops.some((contour) => contour.vertices.length !== 0);
    }
}
