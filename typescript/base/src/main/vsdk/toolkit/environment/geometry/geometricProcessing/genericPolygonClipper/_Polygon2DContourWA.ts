import { _CircularDoubleLinkedList } from "./_CircularDoubleLinkedList.js";
import { _VertexNode2D } from "./_VertexNode2D.js";

/** Weiler--Atherton contour representation. */
export class _Polygon2DContourWA {
    private vertices = new _CircularDoubleLinkedList<_VertexNode2D>();
    private clipped = false;
    private hole = false;

    public addVertex(x: number, y: number, r?: number, g?: number, b?: number): void {
        this.vertices.add(r === undefined ? new _VertexNode2D(x, y) : new _VertexNode2D(x, y, r, g!, b!));
    }
    public removeVertex(ind: number): void {
        this.vertices.remove(ind);
    }

    public getVertices(): _CircularDoubleLinkedList<_VertexNode2D> {
        return this.vertices;
    }

    public isClipped(): boolean {
        return this.clipped;
    }

    public setClipped(value: boolean): void {
        this.clipped = value;
    }

    public isHole(): boolean {
        return this.hole;
    }

    public setHole(value: boolean): void {
        this.hole = value;
    }
}
