import { Vertex2D } from "../../element/Vertex2D.js";
import { Polygon2D } from "../../surface/polygon/Polygon2D.js";
import { _Polygon2DContourWA } from "./_Polygon2DContourWA.js";

/** Polygon representation consumed by the Weiler--Atherton implementation. */
export class _Polygon2DWA {
    private loops: _Polygon2DContourWA[] = [];
    private static readonly MERGE_FRACTION = 0.0001;
    private static readonly COLLINEARITY_FRACTION = 0.000001;
    private currentLoop: _Polygon2DContourWA | null = null;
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
        for (const contour of polyToCopy.getLoops()) {
            oneOrMoreLoops = true;
            this.nextLoop();
            if (contour.getVertices().length === 0) {
                if (copyClean) {
                    this.loops.splice(this.loops.length - 1, 1);
                    this.currentLoop = null;
                }
                continue;
            }
            if (contour.getVertices().length === 1) {
                const vertex = contour.getVertices()[0]!;
                this.addVertex(
                    vertex.getX(),
                    vertex.getY(),
                    vertex.getColor().r(),
                    vertex.getColor().g(),
                    vertex.getColor().b(),
                );
            } else {
                let previousVertex = contour.getVertices()[contour.getVertices().length - 1]!;
                let previousPreviousVertex = contour.getVertices()[contour.getVertices().length - 2]!;
                let removeLast = false;
                let isFirst = true;
                for (const vertex of contour.getVertices()) {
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
                            else if (this.currentLoop!.getVertices().size() >= 2) {
                                this.currentLoop!.removeVertex(this.currentLoop!.getVertices().size() - 2);
                            }
                        } else previousPreviousVertex = previousVertex;
                        previousVertex = vertex;
                    }
                    isFirst = false;
                }
                if (removeLast && this.currentLoop!.getVertices().size() > 0) {
                    this.currentLoop!.removeVertex(this.currentLoop!.getVertices().size() - 1);
                }
                if (!copyClean && this.currentLoop!.getVertices().size() === 0) {
                    const vertex = contour.getVertices()[0]!;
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
                const head = this.currentLoop!.getVertices().getHead();
                if (head !== null) {
                    let node = head;
                    do {
                        area +=
                            (node.getData()!.getX() - head.getData()!.getX()) *
                                (node.getNext().getData()!.getY() - head.getData()!.getY()) -
                            (node.getData()!.getY() - head.getData()!.getY()) *
                                (node.getNext().getData()!.getX() - head.getData()!.getX());
                        node = node.getNext();
                    } while (node !== head);
                }
                if (this.currentLoop!.getVertices().size() < 3 || area === 0.0) {
                    this.loops.splice(this.loops.length - 1, 1);
                    this.currentLoop = null;
                }
            }
        }
        if (!oneOrMoreLoops) this.nextLoop();
    }

    public addVertex(x: number, y: number, r?: number, g?: number, b?: number): void {
        this.currentLoop!.addVertex(x, y, r, g, b);
    }
    public nextLoop(): void {
        this.currentLoop = new _Polygon2DContourWA();
        this.loops.push(this.currentLoop);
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
