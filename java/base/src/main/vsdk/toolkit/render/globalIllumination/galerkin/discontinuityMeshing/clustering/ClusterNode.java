package vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.clustering;

import java.util.ArrayList;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.hierarchy.PatchMesh;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.hierarchy.TriangleElement;

/** Solver-owned grouping node. Patch meshes and their triangles are borrowed. */
public final class ClusterNode {
    private static final int NUMBER_OF_SAMPLES = 4;
    private int id;
    /// ARENA: node that owns this one in its `children`; null at the root.
    private ClusterNode parentRef;
    /// OWN: the elements belong to this object; released with it.
    private final ArrayList<ClusterNode> children;
    /// BORROW: patch mesh of the caller of the solver; must outlive this node.
    private final PatchMesh meshRef;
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
    /// ARENA: triangle elements of the patch meshes below this node; released with their patch
    /// mesh.
    private final TriangleElement[] samplesRef;
    private int numberOfSamples;
    private boolean discontinuities;
    private boolean sourcePolygons;

    public ClusterNode() {
        this(null);
    }

    /// BORROW: `inMeshRef`: kept in attribute `meshRef` (see its owner).
    public ClusterNode(PatchMesh inMeshRef) {
        id = -1;
        parentRef = null;
        children = new ArrayList<>();
        meshRef = inMeshRef;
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
        samplesRef = new TriangleElement[NUMBER_OF_SAMPLES];
        numberOfSamples = 0;
        discontinuities = false;
        sourcePolygons = false;
    }

    /** The counterpart of the C++ destructor: unbinds the meshes from their nodes */
    public void destroy() {
        for ( int i = 0; i < children.size(); i++ ) {
            children.get(i).destroy();
        }
        if ( meshRef != null && meshRef.getClusterNode() == this ) {
            meshRef.setClusterNode(null);
        }
    }

    /// OWN: `child`: ownership passes to `children` of this node; released with it.
    public void addChild(ClusterNode child) {
        child.parentRef = this;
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

    /// BORROW: `childRef`: valid during the call.
    private void includeBounds(ClusterNode childRef) {
        if ( childRef.hasBounds ) {
            includePoint(childRef.minimum);
            includePoint(childRef.maximum);
        }
    }

    public void finish() {
        if ( meshRef != null ) {
            firstFace = meshRef.getFaceIndex();
            lastFace = firstFace;
            maximumReflectance = meshRef.getReflectance();
            for ( int i = 0; i < meshRef.getNumberOfRoots(); i++ ) {
                /// BORROW: result of `PatchMesh.getRoot`; valid in this method.
                final TriangleElement triangleRef = meshRef.getRoot(i);
                area += triangleRef.getArea();
                for ( int k = 0; k < 3; k++ ) {
                    includePoint(triangleRef.getSpaceVertex(k));
                }
            }
        }
        else {
            for ( int i = 0; i < children.size(); i++ ) {
                /// BORROW: element of `children`; valid in this method.
                final ClusterNode childRef = children.get(i);
                childRef.finish();
                if ( i == 0 ) {
                    firstFace = childRef.firstFace;
                }
                lastFace = childRef.lastFace;
                area += childRef.area;
                maximumReflectance = maximumReflectance.maximum(childRef.maximumReflectance);
                includeBounds(childRef);
            }
        }
        if ( area > 0.0 ) {
            for ( int i = 0; i < NUMBER_OF_SAMPLES; i++ ) {
                samplesRef[i] = triangleAtArea(area * ((i + 0.5) / NUMBER_OF_SAMPLES));
            }
            numberOfSamples = NUMBER_OF_SAMPLES;
        }
    }

    /// ARENA (return): element of the tree of its `PatchMesh`; released with the patch mesh.
    private TriangleElement triangleAtArea(double offset) {
        if ( meshRef != null ) {
            for ( int i = 0; i < meshRef.getNumberOfRoots(); i++ ) {
                /// BORROW: result of `PatchMesh.getRoot`; valid in this method.
                final TriangleElement triangleRef = meshRef.getRoot(i);
                if ( offset < triangleRef.getArea() ) {
                    return triangleRef;
                }
                offset -= triangleRef.getArea();
            }
        }
        else {
            for ( int i = 0; i < children.size(); i++ ) {
                /// BORROW: element of `children`; valid in this method.
                final ClusterNode childRef = children.get(i);
                if ( offset < childRef.area ) {
                    return childRef.triangleAtArea(offset);
                }
                offset -= childRef.area;
            }
        }
        return null;
    }

    /** Range of the leaf radiances below element; range[0] low, range[1] high, first[0] none yet */
    /// BORROW: `elementRef`, `firstRef`: valid during the call.
    private static void leafRange(TriangleElement elementRef, ColorRgb[] range, boolean[] firstRef) {
        if ( elementRef.isLeaf() ) {
            if ( firstRef[0] ) {
                range[0] = elementRef.getRadiance();
                range[1] = elementRef.getRadiance();
                firstRef[0] = false;
            }
            else {
                range[0] = range[0].minimum(elementRef.getRadiance());
                range[1] = range[1].maximum(elementRef.getRadiance());
            }
            return;
        }
        for ( int i = 0; i < elementRef.getNumberOfChildren(); i++ ) {
            leafRange(elementRef.getChild(i), range, firstRef);
        }
    }

    public void updateRadiance() {
        ColorRgb sum = new ColorRgb();
        final boolean[] first = {true};
        if ( meshRef != null ) {
            final ColorRgb[] range = {minimumRadiance, maximumRadiance};
            for ( int i = 0; i < meshRef.getNumberOfRoots(); i++ ) {
                /// BORROW: result of `PatchMesh.getRoot`; valid in this method.
                final TriangleElement triangleRef = meshRef.getRoot(i);
                if ( triangleRef.getArea() <= 0.0 ) {
                    continue;
                }
                sum = sum.addScaled(triangleRef.getArea(), triangleRef.getRadiance());
                leafRange(triangleRef, range, first);
            }
            minimumRadiance = range[0];
            maximumRadiance = range[1];
        }
        else {
            for ( int i = 0; i < children.size(); i++ ) {
                /// BORROW: element of `children`; valid in this method.
                final ClusterNode childRef = children.get(i);
                childRef.updateRadiance();
                if ( childRef.area <= 0.0 ) {
                    continue;
                }
                sum = sum.addScaled(childRef.area, childRef.radiance);
                if ( first[0] ) {
                    minimumRadiance = childRef.minimumRadiance;
                    maximumRadiance = childRef.maximumRadiance;
                    first[0] = false;
                }
                else {
                    minimumRadiance = minimumRadiance.minimum(childRef.minimumRadiance);
                    maximumRadiance = maximumRadiance.maximum(childRef.maximumRadiance);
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

    /// ARENA (return): node of the `ClusterHierarchy` of the solver; released with the hierarchy.
    public ClusterNode getParent() {
        return parentRef;
    }

    public int getNumberOfChildren() {
        return children.size();
    }

    /// ARENA (return): node of the `ClusterHierarchy` of the solver; released with the hierarchy.
    public ClusterNode getChild(int index) {
        return children.get(index);
    }

    /// BORROW (return): attribute `meshRef`.
    public PatchMesh getMesh() {
        return meshRef;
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
        if ( meshRef != null ) {
            discontinuities = meshRef.getDiscontinuities().getNumberOfSegments() > 0;
            sourcePolygons = meshRef.getSourcePolygonIndex() >= 0;
        }
        for ( int i = 0; i < children.size(); i++ ) {
            /// BORROW: element of `children`; valid in this method.
            final ClusterNode childRef = children.get(i);
            childRef.markDiscontinuities();
            discontinuities = discontinuities || childRef.discontinuities;
            sourcePolygons = sourcePolygons || childRef.sourcePolygons;
        }
    }

    public boolean hasDiscontinuities() {
        return discontinuities;
    }

    public boolean containsSourcePolygon() {
        return sourcePolygons;
    }

    /// ARENA (return): element of the tree of its `PatchMesh`; released with the patch mesh.
    public TriangleElement getSample(int index) {
        return samplesRef[index];
    }
}
