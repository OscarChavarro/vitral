package vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.hierarchy;

import java.util.ArrayList;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.common.linealAlgebra.Vector2Dd;
import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.discontinuities.DiscontinuitySegment;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.geometry.PlanarClipping;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.linking.TriangleLink;

/**
A triangle of the element tree of one patch, with a constant radiance
(constant basis, decision 8 of doc/discontinuityMeshing.md). Its vertices
are kept in the frame of the patch (PatchFrame) and in space. It owns its
children (2 or 3, or none for a leaf) and the links that have it as their
receiver. It keeps the discontinuity segments of its patch that cross its
interior, clipped to it: they decide where it is split, and an element
without the segments of a source lies in one shadow region of that source.
*/
public final class TriangleElement {
    private static final int MAXIMUM_CHILDREN = 3;

    private final int id;
    private final PatchMesh mesh;
    private final TriangleElement parent;
    private final TriangleElement[] children;
    private int numberOfChildren;
    private final Vector2Dd[] planeVertex;
    private final Vector3Dd[] spaceVertex;
    private final double area;
    private ColorRgb radiance;
    private ColorRgb receivedRadiance;
    private ColorRgb clusterReceived;
    private boolean splitRequested; // Written only by the serial split phase
    private final ArrayList<DiscontinuitySegment> segments;
    private final ArrayList<TriangleLink> links; // This element is their receiver

    /**
    @param inId unique id of the element in the solve
    @param inMesh the patch the element lies on
    @param inParent null for a root element
    @param a the first vertex in the frame of the patch, counter clockwise
    @param b the second vertex
    @param c the third vertex
    */
    public TriangleElement(
        int inId,
        PatchMesh inMesh,
        TriangleElement inParent,
        Vector2Dd a,
        Vector2Dd b,
        Vector2Dd c) {
        id = inId;
        mesh = inMesh;
        parent = inParent;
        children = new TriangleElement[MAXIMUM_CHILDREN];
        numberOfChildren = 0;
        planeVertex = new Vector2Dd[] {a, b, c};
        spaceVertex = new Vector3Dd[3];
        radiance = new ColorRgb();
        receivedRadiance = new ColorRgb();
        clusterReceived = new ColorRgb();
        splitRequested = false;
        segments = new ArrayList<>();
        links = new ArrayList<>();
        for ( int i = 0; i < 3; i++ ) {
            spaceVertex[i] = mesh.getFrame().toSpace(planeVertex[i]);
        }
        final Vector2Dd ab = b.subtract(a);
        final Vector2Dd ac = c.subtract(a);
        area = 0.5 * Math.abs(ab.x() * ac.y() - ab.y() * ac.x());
    }

    public int getId() {
        return id;
    }

    public PatchMesh getMesh() {
        return mesh;
    }

    public TriangleElement getParent() {
        return parent;
    }

    public boolean isLeaf() {
        return numberOfChildren == 0;
    }

    public int getNumberOfChildren() {
        return numberOfChildren;
    }

    public TriangleElement getChild(int index) {
        return children[index];
    }

    /** Gives the element its children, once. They become owned by it */
    public void setChildren(TriangleElement[] newChildren, int count) {
        for ( int i = 0; i < count && i < MAXIMUM_CHILDREN; i++ ) {
            children[i] = newChildren[i];
        }
        numberOfChildren = count < MAXIMUM_CHILDREN ? count : MAXIMUM_CHILDREN;
    }

    public Vector2Dd getPlaneVertex(int index) {
        return planeVertex[index];
    }

    public Vector3Dd getSpaceVertex(int index) {
        return spaceVertex[index];
    }

    public double getArea() {
        return area;
    }

    /** Point in space of the coordinates (u, v) of the standard triangle: a + u (b - a) + v (c - a) */
    public Vector3Dd spacePointAt(double u, double v) {
        return spaceVertex[0]
            .add(spaceVertex[1].subtract(spaceVertex[0]).multiply(u))
            .add(spaceVertex[2].subtract(spaceVertex[0]).multiply(v));
    }

    /** Whether the point of the frame of the patch lies in the closed triangle, up to tolerance */
    public boolean contains(Vector2Dd point, double tolerance) {
        // Signed areas of the point against each edge, relative to the triangle size
        for ( int i = 0; i < 3; i++ ) {
            final Vector2Dd p = planeVertex[i];
            final Vector2Dd q = planeVertex[(i + 1) % 3];
            final Vector2Dd edge = q.subtract(p);
            final Vector2Dd toPoint = point.subtract(p);
            final double cross = edge.x() * toPoint.y() - edge.y() * toPoint.x();
            if ( cross < -tolerance * edge.length() ) {
                return false;
            }
        }
        return true;
    }

    /** The leaf containing the point of the frame of the patch, or null when the point is outside */
    public TriangleElement leafAt(Vector2Dd point, double tolerance) {
        if ( !contains(point, tolerance) ) {
            return null;
        }
        TriangleElement element = this;
        while ( !element.isLeaf() ) {
            TriangleElement next = null;
            for ( int i = 0; i < element.numberOfChildren && next == null; i++ ) {
                if ( element.children[i].contains(point, tolerance) ) {
                    next = element.children[i];
                }
            }
            if ( next == null ) {
                // On a shared edge, out by rounding: the first child is as good as any
                next = element.children[0];
            }
            element = next;
        }
        return element;
    }

    public ColorRgb getRadiance() {
        return radiance;
    }

    public void setRadiance(ColorRgb value) {
        radiance = value;
    }

    public ColorRgb getReceivedRadiance() {
        return receivedRadiance;
    }

    public void setReceivedRadiance(ColorRgb value) {
        receivedRadiance = value;
    }

    public ColorRgb getClusterReceived() {
        return clusterReceived;
    }

    public void setClusterReceived(ColorRgb value) {
        clusterReceived = value;
    }

    public Vector2Dd getPlaneCentroid() {
        return planeVertex[0].add(planeVertex[1]).add(planeVertex[2]).multiply(1.0 / 3.0);
    }

    public int getNumberOfSegments() {
        return segments.size();
    }

    public DiscontinuitySegment getSegment(int i) {
        return segments.get(i);
    }

    /** Whether some of its segments come from the source polygon */
    public boolean hasSegmentsOf(int source) {
        for ( int i = 0; i < segments.size(); i++ ) {
            if ( segments.get(i).getSource() == source ) {
                return true;
            }
        }
        return false;
    }

    /**
    Whether it holds segments that bound the light of the source polygon
    (a negative index: a patch on no source polygon): its own VE and EV
    segments, and the contact lines (D0), which bound the light of any source
    */
    public boolean hasRelevantSegments(int source) {
        for ( int i = 0; i < segments.size(); i++ ) {
            final DiscontinuitySegment segment = segments.get(i);
            if ( segment.getType() == DiscontinuitySegment.Type.D0 || (source >= 0 && segment.getSource() == source) ) {
                return true;
            }
        }
        return false;
    }

    /**
    Keeps the segments that cross the interior of the element, clipped to it
    (the ones on its boundary are dropped)
    */
    public void setSegments(ArrayList<DiscontinuitySegment> candidates, double tolerance) {
        final ArrayList<Vector2Dd> outline = new ArrayList<>(3);
        for ( int i = 0; i < 3; i++ ) {
            outline.add(planeVertex[i]);
        }
        PlanarClipping.makeCounterClockwise(outline);
        segments.clear();
        for ( int i = 0; i < candidates.size(); i++ ) {
            final Vector2Dd a = new Vector2Dd(candidates.get(i).getStart());
            final Vector2Dd b = new Vector2Dd(candidates.get(i).getEnd());
            if ( !PlanarClipping.clipSegmentToConvex(outline, a, b, 0.0) ) {
                continue;
            }
            if ( b.subtract(a).length() <= tolerance || PlanarClipping.liesOnConvexBoundary(outline, a, b, tolerance) ) {
                continue;
            }
            segments.add(candidates.get(i).withEnds(a, b));
        }
    }

    public boolean isSplitRequested() {
        return splitRequested;
    }

    public void setSplitRequested(boolean value) {
        splitRequested = value;
    }

    public int getNumberOfLinks() {
        return links.size();
    }

    public TriangleLink getLink(int index) {
        return links.get(index);
    }

    public void addLink(TriangleLink link) {
        links.add(link);
    }

    /** Removes the links from the list without destroying them: the caller takes them */
    public void releaseLinks(ArrayList<TriangleLink> taken) {
        taken.addAll(links);
        links.clear();
    }
}
