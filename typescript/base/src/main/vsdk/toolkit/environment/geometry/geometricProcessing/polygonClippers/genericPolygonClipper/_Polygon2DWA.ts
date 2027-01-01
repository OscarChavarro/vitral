import { Vertex2D } from "../../../element/Vertex2D.js";
import { Polygon2D } from "../../../surface/polygon/Polygon2D.js";
import { _Polygon2DContourWA } from "./_Polygon2DContourWA.js";

/** Polygon representation consumed by the Weiler--Atherton implementation. */
export class _Polygon2DWA {
    /// OWN: elements are part of this object; released with it
    private loops: _Polygon2DContourWA[] = [];
    private static readonly MERGE_FRACTION = 0.0001;
    private static readonly COLLINEARITY_FRACTION = 0.000001;
    /// ARENA: contour of `loops`; released with this polygon
    private currentLoopRef: _Polygon2DContourWA | null = null;
    private mergeDistance: number;
    private collinearityDistance: number;

    public constructor();
    public constructor(polyToCopy: Polygon2D, copyClean: boolean, scale?: number);
    public constructor(polyToCopy?: Polygon2D, copyClean = false, scale = 1.0) {
        if (polyToCopy === undefined) {
            this.mergeDistance = _Polygon2DWA.MERGE_FRACTION;
            this.collinearityDistance = _Polygon2DWA.COLLINEARITY_FRACTION;
            this.nextLoop();
            return;
        }
        this.mergeDistance = _Polygon2DWA.MERGE_FRACTION * scale;
        this.collinearityDistance = _Polygon2DWA.COLLINEARITY_FRACTION * scale;
        let oneOrMoreLoops = false;
        /// BORROW: element of `polyToCopy.getLoops()`; valid in this function
        for (const contourRef of polyToCopy.getLoops()) {
            oneOrMoreLoops = true;
            this.nextLoop();
            if (contourRef.getVertices().length === 0) {
                if (copyClean) {
                    this.loops.splice(this.loops.length - 1, 1);
                    this.currentLoopRef = null;
                }
                continue;
            }
            if (contourRef.getVertices().length === 1) {
                const vertex = contourRef.getVertices()[0]!;
                this.addVertex(
                    vertex.getX(),
                    vertex.getY(),
                    vertex.getColor().r(),
                    vertex.getColor().g(),
                    vertex.getColor().b(),
                );
            } else {
                let previousVertex = contourRef.getVertices()[contourRef.getVertices().length - 1]!;
                let previousPreviousVertex = contourRef.getVertices()[contourRef.getVertices().length - 2]!;
                let removeLast = false;
                let isFirst = true;
                for (const vertex of contourRef.getVertices()) {
                    if (!copyClean) {
                        this.addVertex(
                            vertex.getX(),
                            vertex.getY(),
                            vertex.getColor().r(),
                            vertex.getColor().g(),
                            vertex.getColor().b(),
                        );
                    } else if (
                        Math.abs(previousVertex.getX() - vertex.getX()) > this.mergeDistance ||
                        Math.abs(previousVertex.getY() - vertex.getY()) > this.mergeDistance
                    ) {
                        this.addVertex(
                            vertex.getX(),
                            vertex.getY(),
                            vertex.getColor().r(),
                            vertex.getColor().g(),
                            vertex.getColor().b(),
                        );
                        if (this.areCollinearAndOposite2DVectors(previousPreviousVertex, previousVertex, vertex)) {
                            if (isFirst) removeLast = true;
                            else if (this.currentLoopRef!.getVertices().size() >= 2) {
                                this.currentLoopRef!.removeVertex(this.currentLoopRef!.getVertices().size() - 2);
                            }
                        } else previousPreviousVertex = previousVertex;
                        previousVertex = vertex;
                    }
                    isFirst = false;
                }
                if (removeLast && this.currentLoopRef!.getVertices().size() > 0) {
                    this.currentLoopRef!.removeVertex(this.currentLoopRef!.getVertices().size() - 1);
                }
                if (!copyClean && this.currentLoopRef!.getVertices().size() === 0) {
                    const vertex = contourRef.getVertices()[0]!;
                    this.addVertex(
                        vertex.getX(),
                        vertex.getY(),
                        vertex.getColor().r(),
                        vertex.getColor().g(),
                        vertex.getColor().b(),
                    );
                }
            }
            if (copyClean) {
                let area = 0.0;
                /// BORROW: result of `_CircularDoubleLinkedList.getHead`; valid in this function
                const headRef = this.currentLoopRef!.getVertices().getHead();
                if (headRef !== null) {
                    /// BORROW: `headRef`, result of `_DoubleLinkedListNode.getNext`; valid in this function
                    let nodeRef = headRef;
                    do {
                        area +=
                            (nodeRef.getData()!.getX() - headRef.getData()!.getX()) *
                                (nodeRef.getNext().getData()!.getY() - headRef.getData()!.getY()) -
                            (nodeRef.getData()!.getY() - headRef.getData()!.getY()) *
                                (nodeRef.getNext().getData()!.getX() - headRef.getData()!.getX());
                        nodeRef = nodeRef.getNext();
                    } while (nodeRef !== headRef);
                }
                if (this.currentLoopRef!.getVertices().size() < 3 || area === 0.0) {
                    this.loops.splice(this.loops.length - 1, 1);
                    this.currentLoopRef = null;
                }
            }
        }
        if (!oneOrMoreLoops) this.nextLoop();
    }

    public addVertex(x: number, y: number, r?: number, g?: number, b?: number): void {
        this.currentLoopRef!.addVertex(x, y, r, g, b);
    }
    public nextLoop(): void {
        this.currentLoopRef = new _Polygon2DContourWA();
        this.loops.push(this.currentLoopRef);
    }

    /**
     * Tells if a vertex is between two others and on the line through them.
     * The test is a distance and not an angle: in a contour with many small
     * edges, as a circle, the angles are small but the vertices are needed.
     */
    private areCollinearAndOposite2DVectors(endA: Vertex2D, startAB: Vertex2D, endB: Vertex2D): boolean {
        const ax = endA.getX() - startAB.getX();
        const ay = endA.getY() - startAB.getY();
        const bx = endB.getX() - startAB.getX();
        const by = endB.getY() - startAB.getY();
        const length = Math.sqrt((bx - ax) * (bx - ax) + (by - ay) * (by - ay));
        return ax * bx + ay * by < 0 && Math.abs(ax * by - ay * bx) <= this.collinearityDistance * length;
    }

    public getLoops(): _Polygon2DContourWA[] {
        return this.loops;
    }
}
