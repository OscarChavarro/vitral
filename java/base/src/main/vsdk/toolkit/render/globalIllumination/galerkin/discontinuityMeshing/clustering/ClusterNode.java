package vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.clustering;

import java.util.ArrayList;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.hierarchy.PatchMesh;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.hierarchy.TriangleElement;

/** Solver-owned grouping node. Patch meshes and their triangles are borrowed. */
public final class ClusterNode {
    private static final int NUMBER_OF_SAMPLES = 4;
    private int id;
    private ClusterNode parent;
    private final ArrayList<ClusterNode> children;
    private final PatchMesh mesh;
    private int firstFace;
    private int lastFace;
    private double area;
    private Vector3Dd minimum;
    private Vector3Dd maximum;
    private boolean hasBounds;
    private ColorRgb radiance;
    private ColorRgb minimumRadiance;
    private ColorRgb maximumRadiance;
    private ColorRgb maximumReflectance;
    private ColorRgb receivedRadiance;
    private ColorRgb accumulatedReceived;
    private final TriangleElement[] samples;
    private int numberOfSamples;
    private boolean discontinuities;
    private boolean sourcePolygons;

    public ClusterNode() {
        this(null);
    }

    public ClusterNode(PatchMesh inMesh) {
        id = -1;
        parent = null;
        children = new ArrayList<>();
        mesh = inMesh;
        firstFace = -1;
        lastFace = -1;
        area = 0.0;
        minimum = new Vector3Dd();
        maximum = new Vector3Dd();
        hasBounds = false;
        radiance = new ColorRgb();
        minimumRadiance = new ColorRgb();
        maximumRadiance = new ColorRgb();
        maximumReflectance = new ColorRgb();
        receivedRadiance = new ColorRgb();
        accumulatedReceived = new ColorRgb();
        samples = new TriangleElement[NUMBER_OF_SAMPLES];
        numberOfSamples = 0;
        discontinuities = false;
        sourcePolygons = false;
    }

    /** The counterpart of the C++ destructor: unbinds the meshes from their nodes */
    public void destroy() {
        for ( int i = 0; i < children.size(); i++ ) {
            children.get(i).destroy();
        }
        if ( mesh != null && mesh.getClusterNode() == this ) {
            mesh.setClusterNode(null);
        }
    }

    public void addChild(ClusterNode child) {
        child.parent = this;
        children.add(child);
    }

    public void setId(int value) {
        id = value;
    }

    private void includePoint(Vector3Dd p) {
        if ( !hasBounds ) {
            minimum = p;
            maximum = p;
            hasBounds = true;
            return;
        }
        minimum = new Vector3Dd(p.x() < minimum.x() ? p.x() : minimum.x(),
            p.y() < minimum.y() ? p.y() : minimum.y(), p.z() < minimum.z() ? p.z() : minimum.z());
        maximum = new Vector3Dd(p.x() > maximum.x() ? p.x() : maximum.x(),
            p.y() > maximum.y() ? p.y() : maximum.y(), p.z() > maximum.z() ? p.z() : maximum.z());
    }

    private void includeBounds(ClusterNode child) {
        if ( child.hasBounds ) {
            includePoint(child.minimum);
            includePoint(child.maximum);
        }
    }

    public void finish() {
        if ( mesh != null ) {
            firstFace = mesh.getFaceIndex();
            lastFace = firstFace;
            maximumReflectance = mesh.getReflectance();
            for ( int i = 0; i < mesh.getNumberOfRoots(); i++ ) {
                final TriangleElement triangle = mesh.getRoot(i);
                area += triangle.getArea();
                for ( int k = 0; k < 3; k++ ) {
                    includePoint(triangle.getSpaceVertex(k));
                }
            }
        }
        else {
            for ( int i = 0; i < children.size(); i++ ) {
                final ClusterNode child = children.get(i);
                child.finish();
                if ( i == 0 ) {
                    firstFace = child.firstFace;
                }
                lastFace = child.lastFace;
                area += child.area;
                maximumReflectance = maximumReflectance.maximum(child.maximumReflectance);
                includeBounds(child);
            }
        }
        if ( area > 0.0 ) {
            for ( int i = 0; i < NUMBER_OF_SAMPLES; i++ ) {
                samples[i] = triangleAtArea(area * ((i + 0.5) / NUMBER_OF_SAMPLES));
            }
            numberOfSamples = NUMBER_OF_SAMPLES;
        }
    }

    private TriangleElement triangleAtArea(double offset) {
        if ( mesh != null ) {
            for ( int i = 0; i < mesh.getNumberOfRoots(); i++ ) {
                final TriangleElement triangle = mesh.getRoot(i);
                if ( offset < triangle.getArea() ) {
                    return triangle;
                }
                offset -= triangle.getArea();
            }
        }
        else {
            for ( int i = 0; i < children.size(); i++ ) {
                final ClusterNode child = children.get(i);
                if ( offset < child.area ) {
                    return child.triangleAtArea(offset);
                }
                offset -= child.area;
            }
        }
        return null;
    }

    /** Range of the leaf radiances below element; range[0] low, range[1] high, first[0] none yet */
    private static void leafRange(TriangleElement element, ColorRgb[] range, boolean[] first) {
        if ( element.isLeaf() ) {
            if ( first[0] ) {
                range[0] = element.getRadiance();
                range[1] = element.getRadiance();
                first[0] = false;
            }
            else {
                range[0] = range[0].minimum(element.getRadiance());
                range[1] = range[1].maximum(element.getRadiance());
            }
            return;
        }
        for ( int i = 0; i < element.getNumberOfChildren(); i++ ) {
            leafRange(element.getChild(i), range, first);
        }
    }

    public void updateRadiance() {
        ColorRgb sum = new ColorRgb();
        final boolean[] first = {true};
        if ( mesh != null ) {
            final ColorRgb[] range = {minimumRadiance, maximumRadiance};
            for ( int i = 0; i < mesh.getNumberOfRoots(); i++ ) {
                final TriangleElement triangle = mesh.getRoot(i);
                if ( triangle.getArea() <= 0.0 ) {
                    continue;
                }
                sum = sum.addScaled(triangle.getArea(), triangle.getRadiance());
                leafRange(triangle, range, first);
            }
            minimumRadiance = range[0];
            maximumRadiance = range[1];
        }
        else {
            for ( int i = 0; i < children.size(); i++ ) {
                final ClusterNode child = children.get(i);
                child.updateRadiance();
                if ( child.area <= 0.0 ) {
                    continue;
                }
                sum = sum.addScaled(child.area, child.radiance);
                if ( first[0] ) {
                    minimumRadiance = child.minimumRadiance;
                    maximumRadiance = child.maximumRadiance;
                    first[0] = false;
                }
                else {
                    minimumRadiance = minimumRadiance.minimum(child.minimumRadiance);
                    maximumRadiance = maximumRadiance.maximum(child.maximumRadiance);
                }
            }
        }
        radiance = area > 0.0 ? sum.multiply(1.0 / area) : new ColorRgb();
        if ( first[0] ) {
            minimumRadiance = new ColorRgb();
            maximumRadiance = new ColorRgb();
        }
    }

    public void pushReceived(ColorRgb incoming) {
        accumulatedReceived = incoming.add(receivedRadiance);
        for ( int i = 0; i < children.size(); i++ ) {
            children.get(i).pushReceived(accumulatedReceived);
        }
    }

    public int getId() {
        return id;
    }

    public ClusterNode getParent() {
        return parent;
    }

    public int getNumberOfChildren() {
        return children.size();
    }

    public ClusterNode getChild(int index) {
        return children.get(index);
    }

    public PatchMesh getMesh() {
        return mesh;
    }

    public int getFirstFace() {
        return firstFace;
    }

    public int getLastFace() {
        return lastFace;
    }

    public double getArea() {
        return area;
    }

    public boolean hasBoundingBox() {
        return hasBounds;
    }

    public Vector3Dd getMinimum() {
        return minimum;
    }

    public Vector3Dd getMaximum() {
        return maximum;
    }

    public ColorRgb getRadiance() {
        return radiance;
    }

    public ColorRgb getMinimumRadiance() {
        return minimumRadiance;
    }

    public ColorRgb getMaximumRadiance() {
        return maximumRadiance;
    }

    public ColorRgb getMaximumReflectance() {
        return maximumReflectance;
    }

    public ColorRgb getReceivedRadiance() {
        return receivedRadiance;
    }

    public ColorRgb getAccumulatedReceived() {
        return accumulatedReceived;
    }

    public void setReceivedRadiance(ColorRgb value) {
        receivedRadiance = value;
    }

    public int getNumberOfSamples() {
        return numberOfSamples;
    }

    /**
    After the discontinuity location: records, for this node and its
    descendants, whether some descendant patch holds discontinuity segments
    and whether some descendant patch lies on a source polygon
    */
    public void markDiscontinuities() {
        discontinuities = false;
        sourcePolygons = false;
        if ( mesh != null ) {
            discontinuities = mesh.getDiscontinuities().getNumberOfSegments() > 0;
            sourcePolygons = mesh.getSourcePolygonIndex() >= 0;
        }
        for ( int i = 0; i < children.size(); i++ ) {
            final ClusterNode child = children.get(i);
            child.markDiscontinuities();
            discontinuities = discontinuities || child.discontinuities;
            sourcePolygons = sourcePolygons || child.sourcePolygons;
        }
    }

    public boolean hasDiscontinuities() {
        return discontinuities;
    }

    public boolean containsSourcePolygon() {
        return sourcePolygons;
    }

    public TriangleElement getSample(int index) {
        return samples[index];
    }
}
