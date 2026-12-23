package vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.hierarchy;

import java.util.ArrayList;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.common.linealAlgebra.Vector2Dd;
import vsdk.toolkit.environment.geometry.element.PlanarFace;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinFaceTable;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.clustering.ClusterNode;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.discontinuities.DiscontinuitySegment;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.discontinuities.DiscontinuityTable;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.geometry.PatchFrame;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.geometry.PlanarClipping;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.reconstruction.LocalMesh;

/**
The element trees of one patch (a face of the GalerkinFaceTable of the
solve, here called a patch): its face, the index of its twin face, the
identifier of its material (two patches share a material when their
identifiers are equal), its frame, its outline in the frame
(counter clockwise), its diffuse reflectance and self-emitted radiance, one
root triangle (triangle patch) or two (quadrilateral patch, split along its
shorter diagonal), its source level and source polygon, and its
discontinuities. Owns the roots and the discontinuities. The source data and
the discontinuities are set before the solve, each by the task that owns
the patch.
*/
public final class PatchMesh {
    private static final int MAXIMUM_ROOTS = 2;
    private static final double RELATIVE_TOLERANCE = 1.0e-7;

    private final PlanarFace face;
    private final int faceIndex;
    private final int twinFaceIndex; // -1: no twin
    private final int materialId; // -1: no material
    private final int index;
    private final PatchFrame frame;
    private final ColorRgb reflectance;
    private ColorRgb selfEmittedRadiance;
    private final TriangleElement[] roots;
    private int numberOfRoots;
    private final ArrayList<Vector2Dd> outline;
    private double size; // Largest distance between two vertices
    private int sourceLevel; // 0: not a source
    private boolean directlyLit; // Scratch of the level computation
    private int sourcePolygonIndex; // -1: not a source
    private final DiscontinuityTable discontinuities;
    private LocalMesh localMesh; // null without a local pass
    private ClusterNode clusterNode; // Borrowed from the solver's hierarchy

    /**
    @param faces the face table of the solve
    @param inFaceIndex the face of the patch in the table
    @param inMaterialId identifier of the material of the patch, -1 for none
    @param inIndex position of the patch in the method's patch table
    @param nextElementId id of the next element (nextElementId[0]); advanced by the roots created
    */
    public PatchMesh(GalerkinFaceTable faces, int inFaceIndex, int inMaterialId, int inIndex, int[] nextElementId) {
        face = faces.getFace(inFaceIndex);
        faceIndex = inFaceIndex;
        twinFaceIndex = faces.getTwin(inFaceIndex);
        materialId = inMaterialId;
        index = inIndex;
        frame = new PatchFrame(faces.getFace(inFaceIndex));
        reflectance = faces.getRd(inFaceIndex);
        selfEmittedRadiance = new ColorRgb();
        roots = new TriangleElement[MAXIMUM_ROOTS];
        numberOfRoots = 0;
        outline = new ArrayList<>();
        size = 0.0;
        sourceLevel = 0;
        directlyLit = false;
        sourcePolygonIndex = -1;
        discontinuities = new DiscontinuityTable();
        localMesh = null;
        clusterNode = null;

        // The face table keeps the emittance of the light sources (in units of power per area)
        if ( faces.isLightSource(faceIndex) ) {
            selfEmittedRadiance = faces.getEd(faceIndex).scaleInverse(Math.PI);
        }

        final Vector2Dd[] p = new Vector2Dd[4];
        final int n = face.getNumberOfVertices();
        for ( int i = 0; i < n && i < 4; i++ ) {
            p[i] = frame.toPlane(face.getPosition(i));
            outline.add(p[i]);
        }
        PlanarClipping.makeCounterClockwise(outline);
        for ( int i = 0; i < n && i < 4; i++ ) {
            for ( int j = i + 1; j < n && j < 4; j++ ) {
                final double d = p[j].subtract(p[i]).length();
                size = d > size ? d : size;
            }
        }
        if ( n == 3 ) {
            roots[0] = new TriangleElement(nextElementId[0]++, this, null, p[0], p[1], p[2]);
            numberOfRoots = 1;
        }
        else {
            // Shorter diagonal
            if ( p[2].subtract(p[0]).lengthSquared() <= p[3].subtract(p[1]).lengthSquared() ) {
                roots[0] = new TriangleElement(nextElementId[0]++, this, null, p[0], p[1], p[2]);
                roots[1] = new TriangleElement(nextElementId[0]++, this, null, p[0], p[2], p[3]);
            }
            else {
                roots[0] = new TriangleElement(nextElementId[0]++, this, null, p[0], p[1], p[3]);
                roots[1] = new TriangleElement(nextElementId[0]++, this, null, p[1], p[2], p[3]);
            }
            numberOfRoots = 2;
        }
        for ( int i = 0; i < numberOfRoots; i++ ) {
            roots[i].setRadiance(selfEmittedRadiance);
        }
    }

    public PlanarFace getFace() {
        return face;
    }

    public int getFaceIndex() {
        return faceIndex;
    }

    /** The face index of the twin of the patch, -1 when it has none */
    public int getTwinFaceIndex() {
        return twinFaceIndex;
    }

    public int getMaterialId() {
        return materialId;
    }

    public int getIndex() {
        return index;
    }

    public PatchFrame getFrame() {
        return frame;
    }

    public ColorRgb getReflectance() {
        return reflectance;
    }

    public ColorRgb getSelfEmittedRadiance() {
        return selfEmittedRadiance;
    }

    public int getNumberOfRoots() {
        return numberOfRoots;
    }

    public TriangleElement getRoot(int i) {
        return roots[i];
    }

    public ArrayList<Vector2Dd> getOutline() {
        return outline;
    }

    public double getSize() {
        return size;
    }

    public int getSourceLevel() {
        return sourceLevel;
    }

    public void setSourceLevel(int level) {
        sourceLevel = level;
    }

    public boolean isDirectlyLit() {
        return directlyLit;
    }

    public void setDirectlyLit(boolean value) {
        directlyLit = value;
    }

    public int getSourcePolygonIndex() {
        return sourcePolygonIndex;
    }

    public void setSourcePolygonIndex(int value) {
        sourcePolygonIndex = value;
    }

    /**
    The discontinuities of the patch. Java port note: the C++ port has a const
    getDiscontinuities and a writable getDiscontinuitiesForUpdate; Java has no
    const references, so this one getter serves both
    */
    public DiscontinuityTable getDiscontinuities() {
        return discontinuities;
    }

    /** Length tolerance in the frame of the patch, relative to its size */
    public double getLengthTolerance() {
        return RELATIVE_TOLERANCE * size;
    }

    /** The local pass of the last iteration, or null */
    public LocalMesh getLocalMesh() {
        return localMesh;
    }

    public LocalMesh getLocalMeshForUpdate() {
        return localMesh;
    }

    public ClusterNode getClusterNode() {
        return clusterNode;
    }

    public void setClusterNode(ClusterNode node) {
        clusterNode = node;
    }

    /** Replaces the local mesh (taking it) */
    public void setLocalMesh(LocalMesh value) {
        localMesh = value;
    }

    /** Gives every root element the segments of the patch that cross it */
    public void assignSegmentsToRoots() {
        final ArrayList<DiscontinuitySegment> segments = new ArrayList<>();
        for ( int i = 0; i < discontinuities.getNumberOfSegments(); i++ ) {
            segments.add(discontinuities.getSegment(i));
        }
        for ( int i = 0; i < numberOfRoots; i++ ) {
            roots[i].setSegments(segments, getLengthTolerance());
        }
    }

    /** The leaf at the point of the frame, the nearest root's when the point is outside by rounding */
    public TriangleElement leafAt(Vector2Dd point) {
        final double tolerance = face.getTolerance();
        for ( int i = 0; i < numberOfRoots; i++ ) {
            final TriangleElement leaf = roots[i].leafAt(point, tolerance);
            if ( leaf != null ) {
                return leaf;
            }
        }
        // Outside by rounding: retry with a wider tolerance, then give the first root's leaf
        for ( int i = 0; i < numberOfRoots; i++ ) {
            final TriangleElement leaf = roots[i].leafAt(point, 1.0e3 * tolerance);
            if ( leaf != null ) {
                return leaf;
            }
        }
        TriangleElement element = roots[0];
        while ( !element.isLeaf() ) {
            element = element.getChild(0);
        }
        return element;
    }
}
