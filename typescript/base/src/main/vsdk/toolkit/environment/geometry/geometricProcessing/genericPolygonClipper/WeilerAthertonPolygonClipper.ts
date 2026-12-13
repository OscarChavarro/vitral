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
            let clipNode = clipContour.vertices.getHead();
            if (clipContour.vertices.size() > 1 && clipNode !== null) {
                do {
                    const clipPrevious = clipNode.previous;
                    for (const subjectContour of this.subjectPolyWA.loops) {
                        let subjectNode = subjectContour.vertices.getHead();
                        if (subjectContour.vertices.size() > 1 && subjectNode !== null) {
                            do {
                                const subjectPrevious = subjectNode.previous;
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
                                subjectNode = subjectNode.next;
                            } while (subjectNode !== subjectContour.vertices.getHead());
                        }
                    }
                    clipNode = clipNode.next;
                } while (clipNode !== clipContour.vertices.getHead());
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
                let node: _DoubleLinkedListNode<_VertexNode2D> = head;
                let pointInPolygon = false;
                do {
                    if (this.isPointInPolygon2D(node.data, subjectContour.vertices) === 1) {
                        pointInPolygon = true;
                        break;
                    }
                    node = node.next;
                } while (node !== head);
                if (pointInPolygon) inside = !inside;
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
                let node: _DoubleLinkedListNode<_VertexNode2D> = head;
                let pointInPolygon = false;
                let allOnContour = true;
                do {
                    if (this.isPointInPolygon2D(node.data, clipContour.vertices) === 1) {
                        pointInPolygon = true;
                        break;
                    }
                    if (!this.isPointNearContour(node.data, clipContour.vertices)) allOnContour = false;
                    node = node.next;
                } while (node !== head);
                if (!pointInPolygon && allOnContour) {
                    // The vertices do not tell the side: i.e. a rectangle
                    // with three of its edges on the other contour.
                    const interior = this.findInteriorPoint(head);
                    pointInPolygon = this.isPointInPolygon2D(interior, clipContour.vertices) === 1;
                }
                if (pointInPolygon) inside = !inside;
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
                true,
            );
            return;
        }
        const dot = this.dotProductNorm2D(clipPrevious.data, clipNode.data, subjectPrevious.data, subjectNode.data);
        if (dot >= 0.9999 && dot <= 1.0001) {
            const parallel = new _VertexNode2D(
                clipNode.data.x - clipPrevious.data.x,
                clipNode.data.y - clipPrevious.data.y,
            );
            const negative = new _VertexNode2D(-parallel.x, -parallel.y);
            const away1C = this.coincidentPoints[0]
                ? new _VertexNode2D(
                      clipPrevious.previous.data.x - clipPrevious.data.x,
                      clipPrevious.previous.data.y - clipPrevious.data.y,
                  )
                : new _VertexNode2D(negative.x, negative.y);
            const away1S = this.coincidentPoints[2]
                ? new _VertexNode2D(
                      subjectPrevious.previous.data.x - subjectPrevious.data.x,
                      subjectPrevious.previous.data.y - subjectPrevious.data.y,
                  )
                : new _VertexNode2D(negative.x, negative.y);
            const away2C = this.coincidentPoints[1]
                ? new _VertexNode2D(clipNode.next.data.x - clipNode.data.x, clipNode.next.data.y - clipNode.data.y)
                : new _VertexNode2D(parallel.x, parallel.y);
            const away2S = this.coincidentPoints[3]
                ? new _VertexNode2D(
                      subjectNode.next.data.x - subjectNode.data.x,
                      subjectNode.next.data.y - subjectNode.data.y,
                  )
                : new _VertexNode2D(parallel.x, parallel.y);
            if (this.are3VectorsOrderedCounterclockwise2D(parallel, away1C, away1S) === 1) {
                this.updatePolygonsAndListsWithCuts(
                    clipContour,
                    subjectContour,
                    clipPrevious,
                    clipNode,
                    subjectPrevious,
                    subjectNode,
                    intersection,
                    true,
                    exits,
                    entries,
                    true,
                );
            }
            if (this.are3VectorsOrderedCounterclockwise2D(negative, away2S, away2C) === 1) {
                this.updatePolygonsAndListsWithCuts(
                    clipContour,
                    subjectContour,
                    clipPrevious,
                    clipNode,
                    subjectPrevious,
                    subjectNode,
                    intersection,
                    false,
                    exits,
                    entries,
                    false,
                );
            }
        } else {
            // Each first point is a contact by itself, unless it is the second
            // point of the other edge (then it is processed with the edge
            // which starts there).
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
    }

    private areCoincident(a: _VertexNode2D, b: _VertexNode2D): boolean {
        const dx = a.x - b.x;
        const dy = a.y - b.y;
        return dx * dx + dy * dy < this.contactDistance * this.contactDistance;
    }

    private haveSameDirection(a: _VertexNode2D, b: _VertexNode2D): boolean {
        return this.dotProduct2D(a, b) > 0.9999 * Math.sqrt(this.dotProduct2D(a, a) * this.dotProduct2D(b, b));
    }

    /**
     * Cuts the contours at the first point of one or both edges, when the
     * clip contour crosses the subject contour there.
     *
     * An edge of the clip contour over an edge of the subject contour in the
     * opposite direction is outside the subject polygon.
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
        const ac = new _VertexNode2D(clipNode.data.x - clipPrevious.data.x, clipNode.data.y - clipPrevious.data.y);
        const bc = this.coincidentPoints[0]
            ? new _VertexNode2D(
                  clipPrevious.previous.data.x - clipPrevious.data.x,
                  clipPrevious.previous.data.y - clipPrevious.data.y,
              )
            : new _VertexNode2D(-ac.x, -ac.y);
        const as = new _VertexNode2D(
            subjectNode.data.x - subjectPrevious.data.x,
            subjectNode.data.y - subjectPrevious.data.y,
        );
        const bs = this.coincidentPoints[2]
            ? new _VertexNode2D(
                  subjectPrevious.previous.data.x - subjectPrevious.data.x,
                  subjectPrevious.previous.data.y - subjectPrevious.data.y,
              )
            : new _VertexNode2D(-as.x, -as.y);
        const orderAC = this.haveSameDirection(ac, bs) ? -1 : this.are3VectorsOrderedCounterclockwise2D(as, ac, bs);
        const orderBC = this.haveSameDirection(bc, as) ? -1 : this.are3VectorsOrderedCounterclockwise2D(as, bc, bs);
        if (orderAC !== 0 && orderBC !== 0 && (orderAC === 1) !== (orderBC === 1)) {
            const cutOut = orderAC === -1;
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
                true,
            );
        }
    }

    private updatePolygonsAndListsWithCuts(
        clipContour: _Polygon2DContourWA,
        subjectContour: _Polygon2DContourWA,
        clipPrevious: _DoubleLinkedListNode<_VertexNode2D>,
        clipNode: _DoubleLinkedListNode<_VertexNode2D>,
        subjectPrevious: _DoubleLinkedListNode<_VertexNode2D>,
        subjectNode: _DoubleLinkedListNode<_VertexNode2D>,
        intersectionS: _VertexNode2D,
        cutOut: boolean,
        exits: _DoubleLinkedListNode<_VertexNode2D>[],
        entries: _DoubleLinkedListNode<_VertexNode2D>[],
        firstPoints: boolean,
    ): void {
        let cutS: _DoubleLinkedListNode<_VertexNode2D> | null = null;
        if (!this.coincidentPoints[0] && !this.coincidentPoints[2]) {
            const intersectionC = new _VertexNode2D(intersectionS);
            intersectionS.pairNode = this.insertOrderedNodeBetweenTwoNodes(
                clipContour.vertices,
                clipPrevious,
                clipNode,
                intersectionC,
            );
            intersectionC.pairNode = subjectContour.vertices.insertBefore(intersectionS, subjectNode);
            cutS = intersectionC.pairNode;
        } else if (firstPoints) {
            if (this.coincidentPoints[0]) {
                if (this.coincidentPoints[2]) {
                    clipPrevious.data.pairNode = subjectPrevious;
                    subjectPrevious.data.pairNode = clipPrevious;
                    cutS = subjectPrevious;
                } else {
                    const intersection = new _VertexNode2D(clipPrevious.data);
                    clipPrevious.data.pairNode = subjectContour.vertices.insertBefore(intersection, subjectNode);
                    intersection.pairNode = clipPrevious;
                    cutS = clipPrevious.data.pairNode;
                }
            } else if (this.coincidentPoints[2]) {
                const intersection = new _VertexNode2D(subjectPrevious.data);
                subjectPrevious.data.pairNode = this.insertOrderedNodeBetweenTwoNodes(
                    clipContour.vertices,
                    clipPrevious,
                    clipNode,
                    intersection,
                );
                intersection.pairNode = subjectPrevious;
                cutS = subjectPrevious;
            }
        } else if (this.coincidentPoints[1]) {
            if (this.coincidentPoints[3]) {
                clipNode.data.pairNode = subjectNode;
                subjectNode.data.pairNode = clipNode;
                cutS = subjectNode;
            } else {
                const intersection = new _VertexNode2D(clipNode.data);
                clipNode.data.pairNode = subjectContour.vertices.insertBefore(intersection, subjectNode);
                intersection.pairNode = clipNode;
                cutS = clipNode.data.pairNode;
            }
        } else if (this.coincidentPoints[3]) {
            const intersection = new _VertexNode2D(subjectNode.data);
            subjectNode.data.pairNode = this.insertOrderedNodeBetweenTwoNodes(
                clipContour.vertices,
                clipPrevious,
                clipNode,
                intersection,
            );
            intersection.pairNode = subjectNode;
            cutS = subjectNode;
        }
        if (cutS === null) {
            // The Java decision tree reaches this point only after establishing
            // one of the endpoint configurations above; a null is the same
            // invalid internal state that would produce a NullPointerException.
            throw new TypeError("Cut classification did not establish a subject traversal node");
        }
        subjectContour.isClipped = true;
        clipContour.isClipped = true;
        if (cutOut) exits.push(cutS);
        else entries.push(cutS);
    }

    private classifyHolesAndContours(polygon: _Polygon2DWA): void {
        for (const test of polygon.loops) {
            for (const contour of polygon.loops) {
                if (contour === test) continue;
                const head = test.vertices.getHead();
                if (head === null) continue;
                let node = head;
                let inside = false;
                do {
                    if (this.isPointInPolygon2D(node.data, contour.vertices) === 1) {
                        inside = true;
                        break;
                    }
                    node = node.next;
                } while (node !== head);
                if (inside) test.isHole = !test.isHole;
            }
        }
    }

    private are3VectorsOrderedCounterclockwise2D(a: _VertexNode2D, b: _VertexNode2D, c: _VertexNode2D): number {
        let length = Math.hypot(a.x, a.y);
        a.x /= length;
        a.y /= length;
        length = Math.hypot(b.x, b.y);
        b.x /= length;
        b.y /= length;
        length = Math.hypot(c.x, c.y);
        c.x /= length;
        c.y /= length;
        let value = this.dotProduct2D(a, b);
        if (value > 0.9999 && value < 1.0001) return 0;
        value = this.dotProduct2D(b, c);
        if (value > 0.9999 && value < 1.0001) return 0;
        value = this.dotProduct2D(a, c);
        if (value > 0.9999 && value < 1.0001) return 0;
        if (this.crossProduct2D(a, c) < 0) {
            if (this.crossProduct2D(b, c) >= 0) return 1;
            if (this.crossProduct2D(a, b) > 0) return 1;
            return -1;
        }
        if (this.crossProduct2D(b, c) <= 0) return -1;
        if (this.crossProduct2D(b, a) > 0) return -1;
        return 1;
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

    /**
     * Returns a point in the interior of a contour without self-intersections:
     * the middle of the first span of the horizontal line which passes between
     * its lowest vertex and the next one in height.
     */
    private findInteriorPoint(head: _DoubleLinkedListNode<_VertexNode2D>): _VertexNode2D {
        let lowest = Number.MAX_VALUE;
        let next = Number.MAX_VALUE;
        let firstX = Number.MAX_VALUE;
        let secondX = Number.MAX_VALUE;
        let node = head;

        do {
            lowest = Math.min(lowest, node.data.y);
            node = node.next;
        } while (node !== head);
        do {
            if (node.data.y > lowest + this.contactDistance) next = Math.min(next, node.data.y);
            node = node.next;
        } while (node !== head);
        if (next === Number.MAX_VALUE) return head.data; // Contour without area.
        const y = (lowest + next) / 2;
        do {
            const a = node.data;
            const b = node.next.data;
            if (y < a.y !== y < b.y) {
                const x = a.x + ((b.x - a.x) * (y - a.y)) / (b.y - a.y);
                if (x < firstX) {
                    secondX = firstX;
                    firstX = x;
                } else if (x < secondX) secondX = x;
            }
            node = node.next;
        } while (node !== head);
        return new _VertexNode2D((firstX + secondX) / 2, y);
    }

    private crossProductSegments(a1: _VertexNode2D, a2: _VertexNode2D, b1: _VertexNode2D, b2: _VertexNode2D): number {
        return (a2.x - a1.x) * (b2.y - b1.y) - (a2.y - a1.y) * (b2.x - b1.x);
    }
    private crossProduct2D(a: _VertexNode2D, b: _VertexNode2D): number {
        return a.x * b.y - a.y * b.x;
    }
    private dotProduct2D(a: _VertexNode2D, b: _VertexNode2D): number {
        return a.x * b.x + a.y * b.y;
    }
    private dotProductNorm2D(a1: _VertexNode2D, a2: _VertexNode2D, b1: _VertexNode2D, b2: _VertexNode2D): number {
        let x1 = a2.x - a1.x;
        let y1 = a2.y - a1.y;
        let x2 = b2.x - b1.x;
        let y2 = b2.y - b1.y;
        let length = Math.hypot(x1, y1);
        x1 /= length;
        y1 /= length;
        length = Math.hypot(x2, y2);
        x2 /= length;
        y2 /= length;
        return x1 * x2 + y1 * y2;
    }

    private insertOrderedNodeBetweenTwoNodes(
        list: _CircularDoubleLinkedList<_VertexNode2D>,
        node: _DoubleLinkedListNode<_VertexNode2D>,
        next: _DoubleLinkedListNode<_VertexNode2D>,
        intersection: _VertexNode2D,
    ): _DoubleLinkedListNode<_VertexNode2D> | null {
        let iterator = node;
        if (Math.abs(node.data.x - next.data.x) > Math.abs(node.data.y - next.data.y)) {
            const sign = (next.data.x - node.data.x) / Math.abs(next.data.x - node.data.x);
            while (iterator.data.x * sign < intersection.x * sign && iterator !== next) iterator = iterator.next;
        } else {
            const sign = (next.data.y - node.data.y) / Math.abs(next.data.y - node.data.y);
            while (iterator.data.y * sign < intersection.y * sign && iterator !== next) iterator = iterator.next;
        }
        return list.insertBefore(intersection, iterator);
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
