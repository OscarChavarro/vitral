package vsdk.toolkit.environment.geometry.geometricProcessing.polygonClippers.genericPolygonClipper;

import vsdk.toolkit.common.color.ColorRgb;

/**
 * Similar to Vertex2D but is used in polygon clipping.
 */
public class _VertexNode2D {

    private double x;
    private double y;
    private ColorRgb color;
    private byte flags; //The first three bits are used
    /**
     * pairNode is the node in the other polygon(in the intersection)
     */
    /// ARENA: node of a contour of the other `_Polygon2DWA`; released with that polygon.
    private _DoubleLinkedListNode<_VertexNode2D> pairNodeRef;
    //public boolean isCut; ///
    //ListIterator<VertexNode2D> lstitVertNodeOtherPoly;

    public _VertexNode2D() {
        this.color = new ColorRgb();
        flags = 0;
        pairNodeRef = null;
//        isCut = false;
    }

    public _VertexNode2D(double x, double y) {
        this.x = x;
        this.y = y;
        this.color = new ColorRgb();
        flags = 0;
        pairNodeRef = null;
//        isCut = false;
    }

    public _VertexNode2D(double x, double y, double r, double g, double b) {
        this.x = x;
        this.y = y;
        this.color = new ColorRgb(r, g, b);
        flags = 0;
        pairNodeRef = null;
//        isCut = false;
    }

    public _VertexNode2D(_VertexNode2D other) {
        this.x = other.x;
        this.y = other.y;
        this.color = new ColorRgb(other.color.r(), other.color.g(), other.color.b());
        this.flags = other.flags;
        this.pairNodeRef = other.pairNodeRef;
//        isCut = other.isCut;
    }

    public double getX() {
        return x;
    }

    public double getY() {
        return y;
    }

    public ColorRgb getColor() {
        return color;
    }

    public byte getFlags() {
        return flags;
    }

    public void setFlags(byte value) {
        flags = value;
    }

    /// BORROW (return): attribute `pairNodeRef`.
    public _DoubleLinkedListNode<_VertexNode2D> getPairNode() {
        return pairNodeRef;
    }

    /// BORROW: `valueRef`: kept in attribute `pairNodeRef` (see its owner).
    public void setPairNode(_DoubleLinkedListNode<_VertexNode2D> valueRef) {
        pairNodeRef = valueRef;
    }
}
