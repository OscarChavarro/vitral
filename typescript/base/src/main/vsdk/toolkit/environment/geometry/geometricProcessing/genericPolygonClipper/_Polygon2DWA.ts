import { Vertex2D } from "../../element/Vertex2D.js";
import { Polygon2D } from "../../surface/polygon/Polygon2D.js";
import { _Polygon2DContourWA } from "./_Polygon2DContourWA.js";

/** Polygon representation consumed by the Weiler--Atherton implementation. */
export class _Polygon2DWA {
    public loops: _Polygon2DContourWA[] = [];
    private currentLoop!: _Polygon2DContourWA;

    public constructor();
    public constructor(polyToCopy: Polygon2D, copyClean: boolean);
    public constructor(polyToCopy?: Polygon2D, copyClean = false) {
        if (polyToCopy === undefined) {
            this.nextLoop();
            return;
        }
        let oneOrMoreLoops = false;
        for (const contour of polyToCopy.loops) {
            oneOrMoreLoops = true;
            this.nextLoop();
            if (contour.vertices.length === 0) continue;
            if (contour.vertices.length === 1) {
                const vertex = contour.vertices[0]!;
                this.addVertex(vertex.x, vertex.y, vertex.color.r(), vertex.color.g(), vertex.color.b());
                continue;
            }
            let previousVertex = contour.vertices[contour.vertices.length - 1]!;
            let previousPreviousVertex = contour.vertices[contour.vertices.length - 2]!;
            let removeLast = false;
            let isFirst = true;
            for (const vertex of contour.vertices) {
                if (!copyClean) {
                    this.addVertex(vertex.x, vertex.y, vertex.color.r(), vertex.color.g(), vertex.color.b());
                } else if (
                    Math.abs(previousVertex.x - vertex.x) > 0.0001 ||
                    Math.abs(previousVertex.y - vertex.y) > 0.0001
                ) {
                    this.addVertex(vertex.x, vertex.y, vertex.color.r(), vertex.color.g(), vertex.color.b());
                    if (this.areCollinearAndOposite2DVectors(previousPreviousVertex, previousVertex, vertex)) {
                        if (isFirst) removeLast = true;
                        else this.currentLoop.removeVertex(this.currentLoop.vertices.size() - 2);
                    } else previousPreviousVertex = previousVertex;
                    previousVertex = vertex;
                }
                isFirst = false;
            }
            if (removeLast) this.currentLoop.removeVertex(this.currentLoop.vertices.size() - 1);
            if (this.currentLoop.vertices.size() === 0) {
                const vertex = contour.vertices[0]!;
                this.addVertex(vertex.x, vertex.y, vertex.color.r(), vertex.color.g(), vertex.color.b());
            }
        }
        if (!oneOrMoreLoops) this.nextLoop();
    }

    public addVertex(x: number, y: number, r?: number, g?: number, b?: number): void {
        this.currentLoop.addVertex(x, y, r, g, b);
    }
    public pushVertex(x: number, y: number): void {
        this.currentLoop.pushVertex(x, y);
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
        const ax = endA.x - startAB.x;
        const ay = endA.y - startAB.y;
        const bx = endB.x - startAB.x;
        const by = endB.y - startAB.y;
        const length = Math.sqrt((bx - ax) * (bx - ax) + (by - ay) * (by - ay));
        return ax * bx + ay * by < 0 && Math.abs(ax * by - ay * bx) <= 0.000001 * length;
    }
}
