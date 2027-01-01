import { ColorRgb } from "../../../../../common/color/ColorRgb.js";
import { _DoubleLinkedListNode } from "./_DoubleLinkedListNode.js";

/** Mutable clipping vertex, including the cross-polygon intersection link. */
export class _VertexNode2D {
    private x: number;
    private y: number;
    private color: ColorRgb;
    private flags: number;
    /// ARENA: node of a contour of the other `_Polygon2DWA`; released with that polygon
    private pairNodeRef: _DoubleLinkedListNode<_VertexNode2D> | null;

    public constructor();
    public constructor(x: number, y: number);
    public constructor(x: number, y: number, r: number, g: number, b: number);
    public constructor(other: _VertexNode2D);
    public constructor(a: number | _VertexNode2D = 0, b = 0, r?: number, g?: number, blue?: number) {
        if (a instanceof _VertexNode2D) {
            this.x = a.x;
            this.y = a.y;
            this.color = new ColorRgb(a.color);
            this.flags = a.flags;
            this.pairNodeRef = a.pairNodeRef;
            return;
        }
        this.x = a;
        this.y = b;
        this.color = r === undefined ? new ColorRgb() : new ColorRgb(r, g!, blue!);
        this.flags = 0;
        this.pairNodeRef = null;
    }

    public getX(): number {
        return this.x;
    }

    public getY(): number {
        return this.y;
    }

    public getColor(): ColorRgb {
        return this.color;
    }

    public getFlags(): number {
        return this.flags;
    }

    public setFlags(value: number): void {
        this.flags = value;
    }

    /// ARENA (return): node of a contour of the other `_Polygon2DWA`; released with that polygon
    public getPairNode(): _DoubleLinkedListNode<_VertexNode2D> | null {
        return this.pairNodeRef;
    }

    /// ARENA: `valueRef`: node of a contour of the other `_Polygon2DWA`; released with that polygon
    public setPairNode(valueRef: _DoubleLinkedListNode<_VertexNode2D> | null): void {
        this.pairNodeRef = valueRef;
    }
}
