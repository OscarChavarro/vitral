//= References:                                                             =
//= [FOLE1992] Foley, vanDam, Feiner, Hughes. "Computer Graphics,           =
//=          principles and practice" - second edition, Addison Wesley,     =
//=          1992.                                                          =
//= [APPE1967] Appel, Arthur. "The notion of quantitative invisivility and  =
//=          the machine rendering of solids". Proceedings, ACM National    =
//=          meeting 1967.                                                  =

package vsdk.toolkit.render.hiddenLine;

// Java classes
import java.util.ArrayList;
import java.util.Collections;
import java.util.IdentityHashMap;
import java.util.List;

// VitralSDK classes
import vsdk.toolkit.common.VSDK;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.environment.geometry.element.Ray;
import vsdk.toolkit.environment.geometry.element.Intersection;
import vsdk.toolkit.environment.geometry.element.Triangle;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.scene.SimpleBody;
import vsdk.toolkit.environment.geometry.Geometry;
import vsdk.toolkit.environment.geometry.surface.InfinitePlane;
import vsdk.toolkit.environment.geometry.volume.Volume;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolid;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidFace;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidEdge;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidLoop;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidHalfEdge;
import vsdk.toolkit.media.calligraphic.Calligraphic2DBuffer;
import vsdk.toolkit.media.calligraphic.Calligraphic3DBuffer;
import vsdk.toolkit.render.ClipSpaceLineProjector;
import vsdk.toolkit.render.RenderingElement;

class _AppelEdgeSegment extends RenderingElement implements Comparable <_AppelEdgeSegment>
{
    /// Distance from start to end with respect to line parameter
    private double lineParameter;
    /// Change in quantitative invisibility when the edge crosses this boundary,
    /// computed at detection from Appel's image-space side rule. Coincident
    /// crossings are merged by SUMMING their deltaQI so none is lost. 0 for the
    /// synthetic t=0 / t=1 bounds.
    private int deltaQI;

    @Override
    public int compareTo(_AppelEdgeSegment other)
    {
        if ( this.lineParameter < other.lineParameter - VSDK.EPSILON ) return -1;
        else if ( this.lineParameter > other.lineParameter + VSDK.EPSILON ) return 1;
        return 0;
    }

    public double getLineParameter()
    {
        return lineParameter;
    }

    public void setLineParameter(double lineParameter)
    {
        this.lineParameter = lineParameter;
    }

    public int getDeltaQI()
    {
        return deltaQI;
    }

    public void setDeltaQI(int deltaQI)
    {
        this.deltaQI = deltaQI;
    }
}

class _AppelEdgeCache extends RenderingElement
{
    public static final int HIDDEN_LINE = 0;
    public static final int VISIBLE_LINE = 1;
    public static final int CONTOUR_LINE = 2;

    private int edgeType;
    /// True if current line starts on the end of a previous one in the same
    /// solid and with the same quantitative invisibility. When this happens,
    /// quantitative invisibility can be acumulated in the edge sequence,
    /// otherwise must be calculated.
    private boolean onSequence;
    private Vector3Dd start;
    private Vector3Dd end;
    /// direction = end - start
    private Vector3Dd direction;
    /// BORROW: body of the scene of the caller; must outlive the rendering.
    private SimpleBody ownerBodyRef;
    /// `visibleEdgeForContourLineRef` contains an explicit reference to the
    /// planar surface marked as "S" on figure [APPE1967].5.
    /// ARENA: face of the B-rep solid of its body; released with the solid.
    private _PolyhedralBoundedSolidFace visibleEdgeForContourLineRef;
    /// BORROW: body of the scene of the caller; must outlive the rendering.
    private SimpleBody visibleEdgeBodyRef;
    /// ARENA: face of the B-rep solid of its body; released with the solid.
    private _PolyhedralBoundedSolidFace leftFaceRef;
    /// ARENA: face of the B-rep solid of its body; released with the solid.
    private _PolyhedralBoundedSolidFace rightFaceRef;
    private int edgeIndex;
    /// Position of the edge in the edge cache of its rendering: unlike
    /// `edgeIndex`, which counts the edges of one body, it is unique in the
    /// rendering, and the edge blocks of `ParallelHiddenLineRenderer` are
    /// ranges of it
    private int ordinal;

    public void setStart(Vector3Dd s)
    {
        start = new Vector3Dd(s);
    }

    public void setEnd(Vector3Dd e)
    {
        end = new Vector3Dd(e);
    }

    public int getEdgeType()
    {
        return edgeType;
    }

    public void setEdgeType(int value)
    {
        edgeType = value;
    }

    public boolean isOnSequence()
    {
        return onSequence;
    }

    public void setOnSequence(boolean value)
    {
        onSequence = value;
    }

    public Vector3Dd getStart()
    {
        return start;
    }

    public Vector3Dd getEnd()
    {
        return end;
    }

    public Vector3Dd getDirection()
    {
        return direction;
    }

    public void setDirection(Vector3Dd value)
    {
        direction = value;
    }

    /// BORROW (return): attribute `ownerBodyRef`.
    public SimpleBody getOwnerBody()
    {
        return ownerBodyRef;
    }

    /// BORROW: `valueRef`: kept in attribute `ownerBodyRef` (see its owner).
    public void setOwnerBody(SimpleBody valueRef)
    {
        ownerBodyRef = valueRef;
    }

    /// ARENA (return): face of the B-rep solid of its body; released with the solid.
    public _PolyhedralBoundedSolidFace getVisibleEdgeForContourLine()
    {
        return visibleEdgeForContourLineRef;
    }

    /// ARENA: `valueRef`: face of the B-rep solid of its body; released with the solid.
    public void setVisibleEdgeForContourLine(_PolyhedralBoundedSolidFace valueRef)
    {
        visibleEdgeForContourLineRef = valueRef;
    }

    /// BORROW (return): attribute `visibleEdgeBodyRef`.
    public SimpleBody getVisibleEdgeBody()
    {
        return visibleEdgeBodyRef;
    }

    /// BORROW: `valueRef`: kept in attribute `visibleEdgeBodyRef` (see its owner).
    public void setVisibleEdgeBody(SimpleBody valueRef)
    {
        visibleEdgeBodyRef = valueRef;
    }

    /// ARENA (return): face of the B-rep solid of its body; released with the solid.
    public _PolyhedralBoundedSolidFace getLeftFace()
    {
        return leftFaceRef;
    }

    /// ARENA: `valueRef`: face of the B-rep solid of its body; released with the solid.
    public void setLeftFace(_PolyhedralBoundedSolidFace valueRef)
    {
        leftFaceRef = valueRef;
    }

    /// ARENA (return): face of the B-rep solid of its body; released with the solid.
    public _PolyhedralBoundedSolidFace getRightFace()
    {
        return rightFaceRef;
    }

    /// ARENA: `valueRef`: face of the B-rep solid of its body; released with the solid.
    public void setRightFace(_PolyhedralBoundedSolidFace valueRef)
    {
        rightFaceRef = valueRef;
    }

    public int getEdgeIndex()
    {
        return edgeIndex;
    }

    public void setEdgeIndex(int value)
    {
        edgeIndex = value;
    }

    public int getOrdinal()
    {
        return ordinal;
    }

    public void setOrdinal(int value)
    {
        ordinal = value;
    }
}

/**
What one rendering of the Appel algorithm prepares before processing its
edges (a "render generation"): the bodies with a boundary representation,
the edge cache and the contour cache, the camera and its projection. Once
prepared, the edges only read it, so several threads may process disjoint
ranges of edges over one generation (see `ParallelHiddenLineRenderer`).
*/
final class _AppelRenderGeneration extends RenderingElement
{
    private final ArrayList<SimpleBody> solids = new ArrayList<SimpleBody>();
    /// BORROW: elements are solids of the bodies of the scene, or made for them; they must outlive
    /// the generation.
    /// BORROW: B-reps of the bodies, or solids exported from their volumes, which only this
    /// generation holds; valid while the generation lives.
    private final ArrayList<PolyhedralBoundedSolid> breps =
        new ArrayList<PolyhedralBoundedSolid>();
    /// The edges, in the order of their `ordinal`
    /// OWN: the elements belong to this object; released with it.
    private final ArrayList<_AppelEdgeCache> cache = new ArrayList<_AppelEdgeCache>();
    /// ARENA: edges of `cache` that are contours; released with `cache`.
    private final ArrayList<_AppelEdgeCache> contourCache =
        new ArrayList<_AppelEdgeCache>();
    /// BORROW: camera of the caller; must stay unchanged while this generation is used.
    private Camera cameraRef;
    /// Projection of `cameraRef`, computed once for every segment
    /// OWN: part of this object; released with it.
    private ClipSpaceLineProjector projector;
    private boolean collectDiagnostics;
    /// `HiddenLineRenderer.debugEdgeIndex` when the generation was prepared
    private int debugEdgeIndex;
    /// False when a body has a geometry other than a `PolyhedralBoundedSolid`
    /// (i.e. a `Box`, whose quantitative invisibility is not answered by its
    /// exported boundary representation)
    private boolean onlyPolyhedralBoundedSolids;

    public ArrayList<SimpleBody> getSolids()
    {
        return solids;
    }

    public ArrayList<PolyhedralBoundedSolid> getBreps()
    {
        return breps;
    }

    public ArrayList<_AppelEdgeCache> getCache()
    {
        return cache;
    }

    public ArrayList<_AppelEdgeCache> getContourCache()
    {
        return contourCache;
    }

    /// BORROW (return): attribute `cameraRef`.
    public Camera getCamera()
    {
        return cameraRef;
    }

    /// BORROW: `valueRef`: kept in attribute `cameraRef` (see its owner).
    public void setCamera(Camera valueRef)
    {
        cameraRef = valueRef;
    }

    /// BORROW (return): attribute `projector`.
    public ClipSpaceLineProjector getProjector()
    {
        return projector;
    }

    /// OWN: `value`: ownership passes to `projector`; released with this object.
    public void setProjector(ClipSpaceLineProjector value)
    {
        projector = value;
    }

    public boolean isCollectDiagnostics()
    {
        return collectDiagnostics;
    }

    public void setCollectDiagnostics(boolean value)
    {
        collectDiagnostics = value;
    }

    public int getDebugEdgeIndex()
    {
        return debugEdgeIndex;
    }

    public void setDebugEdgeIndex(int value)
    {
        debugEdgeIndex = value;
    }

    public boolean isOnlyPolyhedralBoundedSolids()
    {
        return onlyPolyhedralBoundedSolids;
    }

    public void setOnlyPolyhedralBoundedSolids(boolean value)
    {
        onlyPolyhedralBoundedSolids = value;
    }
}

/**
Where the processing of a range of edges reports its results: the three
sets of segments and, optionally, the diagnostics of each edge and the
messages of `HiddenLineRenderer.debugEdgeIndex`.
*/
final class _AppelEdgeOutput extends RenderingElement
{
    /// BORROW: line set of the caller or of a block; must outlive this output.
    private Calligraphic2DBuffer visibleContourLinesRef;
    /// BORROW: line set of the caller or of a block; must outlive this output.
    private Calligraphic2DBuffer visibleNonContourLinesRef;
    /// BORROW: line set of the caller or of a block; must outlive this output.
    private Calligraphic2DBuffer hiddenLinesRef;
    /// Diagnostics of each processed edge, in order, or null to not collect
    /// them
    /// BORROW: list of the caller or of a block, or null; must outlive this output.
    private ArrayList<HiddenLineRenderer.AppelEdgeDump> edgeDumpsRef;
    /// Messages of the edge `debugEdgeIndex`, in order, or null to print
    /// them right away
    /// BORROW: list of the caller or of a block, or null; must outlive this output.
    private ArrayList<String> debugMessagesRef;

    /// BORROW: `visibleContourLinesRef`: kept in attribute `visibleContourLinesRef` (see its
    /// owner).
    /// BORROW: `visibleNonContourLinesRef`: kept in attribute `visibleNonContourLinesRef` (see its
    /// owner).
    /// BORROW: `hiddenLinesRef`: kept in attribute `hiddenLinesRef` (see its owner).
    _AppelEdgeOutput(Calligraphic2DBuffer visibleContourLinesRef,
                     Calligraphic2DBuffer visibleNonContourLinesRef,
                     Calligraphic2DBuffer hiddenLinesRef)
    {
        this.visibleContourLinesRef = visibleContourLinesRef;
        this.visibleNonContourLinesRef = visibleNonContourLinesRef;
        this.hiddenLinesRef = hiddenLinesRef;
        this.edgeDumpsRef = null;
        this.debugMessagesRef = null;
    }

    /// BORROW (return): attribute `visibleContourLinesRef`.
    public Calligraphic2DBuffer getVisibleContourLines()
    {
        return visibleContourLinesRef;
    }

    /// BORROW (return): attribute `visibleNonContourLinesRef`.
    public Calligraphic2DBuffer getVisibleNonContourLines()
    {
        return visibleNonContourLinesRef;
    }

    /// BORROW (return): attribute `hiddenLinesRef`.
    public Calligraphic2DBuffer getHiddenLines()
    {
        return hiddenLinesRef;
    }

    /// BORROW (return): attribute `edgeDumpsRef`.
    public ArrayList<HiddenLineRenderer.AppelEdgeDump> getEdgeDumps()
    {
        return edgeDumpsRef;
    }

    /// BORROW: `valueRef`: kept in attribute `edgeDumpsRef` (see its owner).
    public void setEdgeDumps(ArrayList<HiddenLineRenderer.AppelEdgeDump> valueRef)
    {
        edgeDumpsRef = valueRef;
    }

    /// BORROW (return): attribute `debugMessagesRef`.
    public ArrayList<String> getDebugMessages()
    {
        return debugMessagesRef;
    }

    /// BORROW: `valueRef`: kept in attribute `debugMessagesRef` (see its owner).
    public void setDebugMessages(ArrayList<String> valueRef)
    {
        debugMessagesRef = valueRef;
    }
}

/**
Owners of the visibility-query caches of the solids
(`PolyhedralBoundedSolid.beginVisibilityQueries`), which belong to the
solids: a rendering that clears them (`endVisibilityQueries`) must not do it
while another one is still querying the same solid. Each rendering takes all
its solids before beginning their caches and gives them back after ending
them; one that needs a solid taken by another rendering waits for it.
*/
final class _AppelQueryCacheOwners
{
    /// BORROW: the keys are solids in use by a rendering, and the values the renderings; both
    /// removed in `release`. Guarded by its own lock.
    private static final IdentityHashMap<PolyhedralBoundedSolid, Object>
        OWNERS = new IdentityHashMap<PolyhedralBoundedSolid, Object>();

    private _AppelQueryCacheOwners()
    {
    }

    /**
    Takes the given solids for `ownerRef`, waiting while any of them belongs to
    another rendering. The wait is not interrupted: an interruption is kept
    in the interrupted status of the thread.
    */
    /// BORROW: `ownerRef`: kept in attribute `ownerRef` (see its owner).
    static void acquire(List<PolyhedralBoundedSolid> solids, Object ownerRef)
    {
        boolean interrupted = false;

        synchronized ( OWNERS ) {
            while ( isAnyTaken(solids, ownerRef) ) {
                try {
                    OWNERS.wait();
                }
                catch ( InterruptedException e ) {
                    interrupted = true;
                }
            }
            for ( int i = 0; i < solids.size(); i++ ) {
                OWNERS.put(solids.get(i), ownerRef);
            }
        }
        if ( interrupted ) {
            Thread.currentThread().interrupt();
        }
    }

    /// BORROW: `ownerRef`: valid during the call.
    static void release(List<PolyhedralBoundedSolid> solids, Object ownerRef)
    {
        synchronized ( OWNERS ) {
            for ( int i = 0; i < solids.size(); i++ ) {
                if ( OWNERS.get(solids.get(i)) == ownerRef ) {
                    OWNERS.remove(solids.get(i));
                }
            }
            OWNERS.notifyAll();
        }
    }

    /**
    @return true if a rendering is querying the given solid (its
    visibility-query caches are in use): it must not be edited until then
    */
    /// BORROW: `solidRef`: valid during the call.
    static boolean isTaken(PolyhedralBoundedSolid solidRef)
    {
        synchronized ( OWNERS ) {
            return OWNERS.containsKey(solidRef);
        }
    }

    /// BORROW: `ownerRef`: valid during the call.
    private static boolean isAnyTaken(List<PolyhedralBoundedSolid> solids,
                                      Object ownerRef)
    {
        for ( int i = 0; i < solids.size(); i++ ) {
            Object current = OWNERS.get(solids.get(i));
            if ( current != null && current != ownerRef ) {
                return true;
            }
        }
        return false;
    }
}

/**
This class implements the Appel's algorithm for hidden line rendering. :)

Its methods run on the calling thread; `ParallelHiddenLineRenderer` does the
same work with several threads, with the same results. Both prepare a
"render generation" (`prepareGeneration`) and process its edges with the
same code (`processEdgeRange`).

While a rendering runs, the visibility-query caches of its solids are in use
(see `PolyhedralBoundedSolid.beginVisibilityQueries`): renderings that share
a solid wait for each other, and the solids must not be edited until they
end (see `isQueryingSolid`).
*/
public class HiddenLineRenderer extends RenderingElement
{
    /// Diagnostic: when >= 0, processLineToBeDrawn logs the contour-crossing /
    /// segment-splitting decisions for the cached edge with this edgeIndex.
    private static int debugEdgeIndex = -1;
    /// `edgeIndex` of the free lines, which are not edges of any solid
    private static final int FREE_LINE_EDGE_INDEX = -2;

    /// BORROW: `outputRef`: valid during the call.
    private static void debugSplit(_AppelEdgeOutput outputRef,
                                   int debugEdge, int edgeIndex,
                                   String message)
    {
        if ( edgeIndex == debugEdge ) {
            String line = "[AppelSplit e" + edgeIndex + "] " + message;
            if ( outputRef != null && outputRef.getDebugMessages() != null ) {
                outputRef.getDebugMessages().add(line);
            }
            else {
                System.out.println(line);
            }
        }
    }

    public static final class AppelAlgorithmDump extends RenderingElement
    {
        private final ArrayList<AppelEdgeDump> edges = new ArrayList<AppelEdgeDump>();

        public ArrayList<AppelEdgeDump> getEdges()
        {
            return edges;
        }
    }

    public static final class AppelEdgeDump extends RenderingElement
    {
        private int edgeIndex;
        private int edgeType;
        private String edgeTypeName;
        private int face1Id;
        private int face2Id;
        private Vector3Dd start;
        private Vector3Dd end;
        private int initialQuantitativeInvisibility;
        private final ArrayList<AppelSegmentDump> segments =
            new ArrayList<AppelSegmentDump>();
        private final ArrayList<AppelEventDump> events =
            new ArrayList<AppelEventDump>();

        public int getEdgeIndex()
        {
            return edgeIndex;
        }

        public void setEdgeIndex(int value)
        {
            edgeIndex = value;
        }

        public int getEdgeType()
        {
            return edgeType;
        }

        public void setEdgeType(int value)
        {
            edgeType = value;
        }

        public String getEdgeTypeName()
        {
            return edgeTypeName;
        }

        public void setEdgeTypeName(String value)
        {
            edgeTypeName = value;
        }

        public int getFace1Id()
        {
            return face1Id;
        }

        public void setFace1Id(int value)
        {
            face1Id = value;
        }

        public int getFace2Id()
        {
            return face2Id;
        }

        public void setFace2Id(int value)
        {
            face2Id = value;
        }

        public Vector3Dd getStart()
        {
            return start;
        }

        public void setStart(Vector3Dd value)
        {
            start = value;
        }

        public Vector3Dd getEnd()
        {
            return end;
        }

        public void setEnd(Vector3Dd value)
        {
            end = value;
        }

        public int getInitialQuantitativeInvisibility()
        {
            return initialQuantitativeInvisibility;
        }

        public ArrayList<AppelSegmentDump> getSegments()
        {
            return segments;
        }

        public ArrayList<AppelEventDump> getEvents()
        {
            return events;
        }
    }

    public static final class AppelSegmentDump extends RenderingElement
    {
        private double tStart;
        private double tEnd;
        private Vector3Dd start;
        private Vector3Dd end;
        private Vector3Dd midpoint;
        private int midpointQuantitativeInvisibility;
        private final ArrayList<Integer> midpointContributorFaceIds =
            new ArrayList<Integer>();
        private String classification;

        public double getTStart()
        {
            return tStart;
        }

        public void setTStart(double value)
        {
            tStart = value;
        }

        public double getTEnd()
        {
            return tEnd;
        }

        public void setTEnd(double value)
        {
            tEnd = value;
        }

        public Vector3Dd getStart()
        {
            return start;
        }

        public void setStart(Vector3Dd value)
        {
            start = value;
        }

        public Vector3Dd getEnd()
        {
            return end;
        }

        public void setEnd(Vector3Dd value)
        {
            end = value;
        }

        public Vector3Dd getMidpoint()
        {
            return midpoint;
        }

        public void setMidpoint(Vector3Dd value)
        {
            midpoint = value;
        }

        public int getMidpointQuantitativeInvisibility()
        {
            return midpointQuantitativeInvisibility;
        }

        public void setMidpointQuantitativeInvisibility(int value)
        {
            midpointQuantitativeInvisibility = value;
        }

        public ArrayList<Integer> getMidpointContributorFaceIds()
        {
            return midpointContributorFaceIds;
        }

        public String getClassification()
        {
            return classification;
        }

        public void setClassification(String value)
        {
            classification = value;
        }
    }

    public static final class AppelEventDump extends RenderingElement
    {
        private double lineParameter;
        private int deltaQI;
        private int contourEdgeIndex;
        private int visibleFaceId;

        public double getLineParameter()
        {
            return lineParameter;
        }

        public int getDeltaQI()
        {
            return deltaQI;
        }

        public int getContourEdgeIndex()
        {
            return contourEdgeIndex;
        }

        public int getVisibleFaceId()
        {
            return visibleFaceId;
        }
    }

    /// BORROW: `faceRef`, `cameraRef`: valid during the call.
    public static int isFaceVisibleFromCamera(
        _PolyhedralBoundedSolidFace faceRef,
        Camera cameraRef)
    {
        Vector3Dd iv = new Vector3Dd(1, 0, 0);
        Vector3Dd viewingVector = cameraRef.getRotation().multiply(iv);
        Vector3Dd n = faceRef.getContainingPlane().getNormal().normalized();
        double dot;

        if ( cameraRef.getProjectionMode() == Camera.PROJECTION_MODE_ORTHOGONAL ) {
            viewingVector = viewingVector.normalized();
            dot = n.dotProduct(viewingVector);
            if ( dot > VSDK.EPSILON ) {
                return -1;
            }
            else if ( dot < -VSDK.EPSILON ) {
                return 1;
            }
            else {
                return 0;
            }
        }

        Vector3Dd cameraPosition = cameraRef.getPosition();
        for ( int i = 0; i < faceRef.getBoundariesList().size(); i++ ) {
            /// BORROW: result of `CircularArrayList.get`; valid in this method.
            _PolyhedralBoundedSolidLoop loopRef = faceRef.getBoundariesList().get(i);
            /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.next`, result of
            /// `_PolyhedralBoundedSolidLoop.getBoundaryStartHalfEdge`; valid in this method.
            _PolyhedralBoundedSolidHalfEdge heRef = loopRef.getBoundaryStartHalfEdge();
            /// BORROW: `heRef`; valid in this method.
            _PolyhedralBoundedSolidHalfEdge heStartRef = heRef;

            do {
                heRef = heRef.next();
                if ( heRef == null ) {
                    // Loop is not closed.
                    break;
                }
                Vector3Dd p = heRef.getStartingVertex().getPosition();
                Vector3Dd t = p.subtract(cameraPosition).multiply(-1).normalized();
                if ( t.dotProduct(n) > 0.0 ) {
                    return 1;
                }
            } while ( heRef != heStartRef );
        }
        return -1;
    }

    /// BORROW: `bodyRef`: valid during the call.
    private static Vector3Dd transformToWorld(SimpleBody bodyRef, Vector3Dd localPoint)
    {
        if ( bodyRef == null ) {
            return localPoint;
        }
        return bodyRef.getTransformationMatrix().multiply(localPoint);
    }

    /// BORROW: `bodyRef`: valid during the call.
    private static Vector3Dd transformToLocal(SimpleBody bodyRef, Vector3Dd worldPoint)
    {
        if ( bodyRef == null ) {
            return worldPoint;
        }
        if ( !bodyRef.supportsDecomposedPlacement() ) {
            // An affine placement with a shear: it has no rotation nor scale
            Matrix4x4d[] forward = new Matrix4x4d[1];
            Matrix4x4d[] inverse = new Matrix4x4d[1];
            bodyRef.queryAffinePlacement(forward, inverse);
            return inverse[0].multiply(worldPoint);
        }

        Vector3Dd translatedPoint = worldPoint.subtract(bodyRef.getPosition());
        Vector3Dd rotatedPoint = bodyRef.getRotationInverse().multiply(translatedPoint);
        Vector3Dd scale = bodyRef.getScale();

        return new Vector3Dd(
            Math.abs(scale.x()) > VSDK.EPSILON ? rotatedPoint.x() / scale.x() : 0.0,
            Math.abs(scale.y()) > VSDK.EPSILON ? rotatedPoint.y() / scale.y() : 0.0,
            Math.abs(scale.z()) > VSDK.EPSILON ? rotatedPoint.z() / scale.z() : 0.0);
    }

    /**
    World-space containing plane of a face, with a reliably OUTWARD normal.

    The orientation is taken from the face's maintained plane
    (`getContainingPlane()`, a Newell fit over the whole boundary loop), not
    from the cross product of the first three loop vertices: the latter flips to
    an inward normal at a reflex (concave) corner, which mislabels front/back
    faces and the occluding face of a contour. The outward object-space normal
    is mapped to world space with the body's normal transform (orientation
    preserving), and an arbitrary loop vertex provides the in-plane point.

    @param faceRef face whose world plane is requested
    @param bodyRef body the face belongs to (null = identity transform)
    @return the world-space plane with an outward normal, or null if undefined
    */
    /// BORROW: `faceRef`, `bodyRef`: valid during the call.
    /// OWN (return): new object; the caller holds it.
    private static InfinitePlane getWorldContainingPlane(
        _PolyhedralBoundedSolidFace faceRef,
        SimpleBody bodyRef)
    {
        if ( faceRef == null ) {
            return null;
        }

        /// OWN: used only in this method; released at its end.
        InfinitePlane localPlane = faceRef.getContainingPlane();
        if ( localPlane == null ) {
            return null;
        }

        Vector3Dd pointOnFace = null;
        for ( int i = 0; i < faceRef.getBoundariesList().size() && pointOnFace == null;
              i++ ) {
            /// BORROW: result of `CircularArrayList.get`; valid in this method.
            _PolyhedralBoundedSolidLoop loopRef = faceRef.getBoundariesList().get(i);
            /// BORROW: result of `_PolyhedralBoundedSolidLoop.getBoundaryStartHalfEdge`; valid in
            /// this method.
            _PolyhedralBoundedSolidHalfEdge heRef =
                loopRef != null ? loopRef.getBoundaryStartHalfEdge() : null;
            if ( heRef != null && heRef.getStartingVertex() != null ) {
                pointOnFace = heRef.getStartingVertex().getPosition();
            }
        }
        if ( pointOnFace == null ) {
            return null;
        }

        Vector3Dd worldPoint = transformToWorld(bodyRef, pointOnFace);
        Vector3Dd worldNormal = bodyRef == null ?
            localPlane.getNormal() :
            bodyRef.transformNormalToWorld(localPlane.getNormal());
        if ( worldNormal.length() <= VSDK.EPSILON ) {
            return null;
        }
        return new InfinitePlane(worldNormal.normalized(), worldPoint);
    }

    /// BORROW: `faceRef`, `bodyRef`, `cameraRef`: valid during the call.
    private static int isFaceVisibleFromCameraTransformed(
        _PolyhedralBoundedSolidFace faceRef,
        SimpleBody bodyRef,
        Camera cameraRef)
    {
        if ( faceRef == null || cameraRef == null ) {
            return 0;
        }

        Vector3Dd iv = new Vector3Dd(1, 0, 0);
        Vector3Dd viewingVector = cameraRef.getRotation().multiply(iv);
        /// OWN: used only in this method; released at its end.
        InfinitePlane plane = getWorldContainingPlane(faceRef, bodyRef);
        if ( plane == null ) {
            return 0;
        }
        Vector3Dd n = plane.getNormal().normalized();

        if ( cameraRef.getProjectionMode() == Camera.PROJECTION_MODE_ORTHOGONAL ) {
            viewingVector = viewingVector.normalized();
            double dot = n.dotProduct(viewingVector);
            if ( dot > VSDK.EPSILON ) {
                return -1;
            }
            else if ( dot < -VSDK.EPSILON ) {
                return 1;
            }
            return 0;
        }

        Vector3Dd cameraPosition = cameraRef.getPosition();
        for ( int i = 0; i < faceRef.getBoundariesList().size(); i++ ) {
            /// BORROW: result of `CircularArrayList.get`; valid in this method.
            _PolyhedralBoundedSolidLoop loopRef = faceRef.getBoundariesList().get(i);
            if ( loopRef == null || loopRef.getBoundaryStartHalfEdge() == null ) {
                continue;
            }
            /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.next`, result of
            /// `_PolyhedralBoundedSolidLoop.getBoundaryStartHalfEdge`; valid in this method.
            _PolyhedralBoundedSolidHalfEdge heRef = loopRef.getBoundaryStartHalfEdge();
            /// BORROW: `heRef`; valid in this method.
            _PolyhedralBoundedSolidHalfEdge heStartRef = heRef;
            do {
                heRef = heRef.next();
                if ( heRef == null || heRef.getStartingVertex() == null ) {
                    break;
                }
                Vector3Dd p = transformToWorld(bodyRef, heRef.getStartingVertex().getPosition());
                Vector3Dd t = p.subtract(cameraPosition).multiply(-1).normalized();
                if ( t.dotProduct(n) > 0.0 ) {
                    return 1;
                }
            } while ( heRef != heStartRef );
        }
        return -1;
    }

    /**
    Given a set of solids, this method computes the "edge cache": a list
    of edges, where every edge gets one of three classifications:
    HIDDEN_LINE, VISIBLE_LINE or CONTOUR_LINE.
    Edges are classified according to the visibility of its participating
    faces. Note that current implementation supposes that every given
    edge is shared by exactly two planar surfaces, and that no pair of
    edges intersects. This assumption is implied here by first converting
    the solid to a polyhedral bounded representation (BREP). As VitralSDK
    BREP ensures that assumptions, current implementation is solid with
    that data structure.

    Original [APPE1967] paper makes no assumption on data representation as
    long that the representation is able to answer the question of what pair
    or surfaces share an edge, so this Vitral SDK implementation is more
    restrictive that the one of the original paper, but it is expected to me
    also more robust.
    */
    /// BORROW: `bodyRef`: kept in attribute `bodyRef`, `ownerBodyRef`, `visibleEdgeBodyRef` (see
    /// its owner).
    /// BORROW: `cameraRef`: valid during the call.
    private static void buildCache(ArrayList <SimpleBody> solids,
                                   ArrayList <PolyhedralBoundedSolid> breps,
                                   SimpleBody bodyRef, 
                                   ArrayList <_AppelEdgeCache> cache,
                                   ArrayList <_AppelEdgeCache> contourCache,
                                   Camera cameraRef)
    {
        /// BORROW: geometry of the body, or the solid that its volume exports, which `breps` holds;
        /// valid in this method.
        Geometry gRef = bodyRef.getGeometry();

        if ( gRef == null ) {
            return;
        }

        if ( !(gRef instanceof Volume) ) {
            return;
        }
        if ( !(gRef instanceof PolyhedralBoundedSolid) ) {
            gRef = ((Volume)gRef).exportToPolyhedralBoundedSolid();
            if ( gRef == null ) {
                return;
            }
        }

        solids.add(bodyRef);
        /// BORROW: `gRef`; valid in this method.
        PolyhedralBoundedSolid solidRef = (PolyhedralBoundedSolid)gRef;
        breps.add(solidRef);

        int i;
        long l = 0;

        /// BORROW: result of `_PolyhedralBoundedSolidLoop.getParentFace`; valid in this method.
        _PolyhedralBoundedSolidFace face1Ref;
        /// BORROW: result of `_PolyhedralBoundedSolidLoop.getParentFace`; valid in this method.
        _PolyhedralBoundedSolidFace face2Ref;
        boolean f1, f2;
        _AppelEdgeCache materialLine;
        Vector3Dd prevEnd = new Vector3Dd();

        for ( i = 0; i < solidRef.getEdgesList().size(); i++ ) {
            /// ARENA: edge of the solid's `edgesList`; released with the solid.
            _PolyhedralBoundedSolidEdge eRef = solidRef.getEdgesList().get(i);

            int start, end;
            start = eRef.getStartingVertexId();
            end = eRef.getEndingVertexId();
            if ( start >= 0 && end >= 0 ) {
                Vector3Dd startPosition;
                Vector3Dd endPosition;

                startPosition = eRef.getLeftHalf().getStartingVertex().getPosition();
                endPosition = eRef.getRightHalf().getStartingVertex().getPosition();
                if ( startPosition != null && endPosition != null ) {
                    //--------------------------------------------------------
                    face1Ref = eRef.getLeftHalf().getParentLoop().getParentFace();
                    face2Ref = eRef.getRightHalf().getParentLoop().getParentFace();
                    f1 = isFaceVisibleFromCameraTransformed(face1Ref, bodyRef, cameraRef) >= 0;
                    f2 = isFaceVisibleFromCameraTransformed(face2Ref, bodyRef, cameraRef) >= 0;

                    //--------------------------------------------------------
                    materialLine = new _AppelEdgeCache();
                    materialLine.setStart(transformToWorld(bodyRef, startPosition));
                    materialLine.setEnd(transformToWorld(bodyRef, endPosition));
                    materialLine.setDirection(materialLine.getEnd().subtract(materialLine.getStart()));
                    materialLine.setOwnerBody(bodyRef);
                    materialLine.setLeftFace(face1Ref);
                    materialLine.setRightFace(face2Ref);
                    materialLine.setEdgeIndex(i);
                    materialLine.setOrdinal(cache.size());
                    if ( l > 0 &&
                         Vector3Dd.distance(prevEnd, materialLine.getStart()) <
                             VSDK.EPSILON ) {
                        materialLine.setOnSequence(true);
                    }
                    else {
                        materialLine.setOnSequence(false);
                    }
                    if ( !f1 && !f2 ) {
                        // Totally hidden lines
                        materialLine.setEdgeType(_AppelEdgeCache.HIDDEN_LINE);
                    }
                    else if ( f1 && !f2 || !f1 && f2 ) {
                        // Contour lines
                        materialLine.setEdgeType(_AppelEdgeCache.CONTOUR_LINE);
                        if ( f1 ) {
                            materialLine.setVisibleEdgeForContourLine(face1Ref);
                        }
                        else {
                            materialLine.setVisibleEdgeForContourLine(face2Ref);
                        }
                        materialLine.setVisibleEdgeBody(bodyRef);
                        contourCache.add(materialLine);
                    }
                    else {
                        // Visible non contour lines
                        materialLine.setEdgeType(_AppelEdgeCache.VISIBLE_LINE);
                    }
                    cache.add(materialLine);
                    //--------------------------------------------------------
                    prevEnd = Vector3Dd.copyOf(materialLine.getEnd());
                    l++;
                }
            }
        }
    }

    /// BORROW: `cameraRef`: valid during the call.
    private static int computeMidpointQuantitativeInvisibility(
        List<SimpleBody> solids,
        Camera cameraRef,
        Vector3Dd midpoint)
    {
        // Single source of truth: delegate to the per-body kernel QI
        // (SimpleBody -> PolyhedralBoundedSolid.computeQuantitativeInvisibility),
        // which already resolves grazing lines of sight robustly. The previous
        // world-space reimplementation that lived here diverged from the kernel
        // (different LIMIT handling and normal source) and was removed so both
        // the visibility decision and the diagnostics share one computation.
        int qi = 0;
        for ( int i = 0; i < solids.size(); i++ ) {
            qi += solids.get(i).computeQuantitativeInvisibility(
                cameraRef.getPosition(), midpoint);
        }
        return qi;
    }

    private static boolean isUnitInterval(double t)
    {
        return t >= VSDK.EPSILON && t <= 1.0 - VSDK.EPSILON;
    }

    public static String edgeTypeName(int edgeType)
    {
        return switch ( edgeType ) {
          case _AppelEdgeCache.HIDDEN_LINE -> "hidden";
          case _AppelEdgeCache.CONTOUR_LINE -> "contour";
          case _AppelEdgeCache.VISIBLE_LINE -> "visible";
          default -> "unknown";
        };
    }

    /// OWN (return): new object; the caller holds it.
    private static AppelEdgeDump createEdgeDump(_AppelEdgeCache edge)
    {
        /// OWN: returned to the caller.
        AppelEdgeDump dump = new AppelEdgeDump();
        dump.setEdgeIndex(edge.getEdgeIndex());
        dump.setEdgeType(edge.getEdgeType());
        dump.setEdgeTypeName(edgeTypeName(edge.getEdgeType()));
        dump.setFace1Id(edge.getLeftFace() != null ? edge.getLeftFace().getId() : -1);
        dump.setFace2Id(edge.getRightFace() != null ? edge.getRightFace().getId() : -1);
        dump.setStart(new Vector3Dd(edge.getStart()));
        dump.setEnd(new Vector3Dd(edge.getEnd()));
        return dump;
    }

    /**
    Projects a segment to the normalized device coordinates of the camera
    and adds the part of it inside the view volume to a line set.
    @param projectorRef projection of the camera, computed once per rendering
    */
    /// BORROW: `lineSetRef`, `projectorRef`: valid during the call.
    private static void addProjectedLine(Calligraphic2DBuffer lineSetRef,
                                         Vector3Dd point0,
                                         Vector3Dd point1,
                                         ClipSpaceLineProjector projectorRef)
    {
        projectorRef.addSegment(lineSetRef, point0, point1);
    }

    /**
    Adds to `segments` the line parameters where an edge (or a free line) is
    crossed in the image by a contour line: the piercing points of the
    sweeping planes "SP2" of the contours (from the eye along each contour
    line, figure [APPE1967].5) with the edge, for the contours that pierce
    the sweeping plane "SP1" of the edge (the triangle `sp1a`, `sp1b`,
    `sp1c`). The quantitative invisibility of a line of a solid can only
    change at those points.
    */
    /// BORROW: `inCameraRef`, `outputRef`: valid during the call.
    private static void addContourCrossings(
        _AppelEdgeCache inEdge,
        Vector3Dd sp1a,
        Vector3Dd sp1b,
        Vector3Dd sp1c,
        Camera inCameraRef,
        List <_AppelEdgeCache> contourCache,
        ArrayList<_AppelEdgeSegment> segments,
        int debugEdge,
        _AppelEdgeOutput outputRef)
    {
        // Defines plane "SP2" on figure [APPE1967].5.
        Vector3Dd sp2a, sp2b, sp2c;
        Vector3Dd K; // Preceding point "K" on figure [APPE1967].5.
        Vector3Dd J; // "K" projected on "SP2"
        Ray ray = new Ray(new Vector3Dd(), new Vector3Dd());
        double t0;
        int i;
        /// BORROW: element of `contourCache`; valid in this method.
        _AppelEdgeCache clRef;          // Line "CL" on figure 5 of [APPE1967]
        _AppelEdgeSegment segment;
        InfinitePlane plane;

        sp2c = inCameraRef.getPosition();

        for ( i = 0; i < contourCache.size(); i++ ) {
            clRef = contourCache.get(i);
            if ( clRef == inEdge ) {
                // Do not break an edge with itself.
                continue;
            }
            // The contour is extended by a tolerance at both ends: a contour
            // that crosses the edge in the image at one of its vertices
            // (where it meets the next contour) must still split the edge,
            // and neither of the two contours would if they were shortened.
            // A split at an end of the edge, as from a contour that shares a
            // vertex with it, is dropped by isUnitInterval.
            ray = ray.withOrigin(clRef.getStart().subtract(clRef.getDirection().multiply(3*VSDK.EPSILON)));
            ray = ray.withDirection(clRef.getDirection());
            t0 = ray.getDirection().length() + 6*VSDK.EPSILON;
            ray = ray.withDirection(ray.getDirection().normalized());
            /// OWN: used only in this method; released at its end.
            Intersection hit =
                Triangle.doIntersectionWithTriangle(ray, sp1a, sp1b, sp1c);
            if ( inEdge.getEdgeIndex() == debugEdge && hit != null ) {
                debugSplit(outputRef, debugEdge, inEdge.getEdgeIndex(),
                    "contour cl.edgeIndex=" +
                    clRef.getEdgeIndex() + " sweepHit t=" +
                    String.format("%.5f", hit.getT()) + " t0=" +
                    String.format("%.5f", t0) + " accepted=" + (hit.getT() < t0));
            }
            if (
             hit != null &&
             hit.getT() < t0
            ) {
                // The breaking point in the current testing edge corresponding
                // to the passing contour is the piercing point where the
                // edge intersects with the contour's sweeping plane.
                sp2a = clRef.getStart();
                sp2b = clRef.getEnd();
                plane = new InfinitePlane(sp2a, sp2b, sp2c);
                ray = ray.withOrigin(inEdge.getStart());
                ray = ray.withDirection(inEdge.getDirection().normalized());
                /// OWN: used only in this method; released at its end.
                Ray planeHit = plane.doIntersectionFirstHit(ray);
                if ( planeHit == null ) {
                    debugSplit(outputRef, debugEdge, inEdge.getEdgeIndex(),
                        "  cl=" + clRef.getEdgeIndex() +
                        " DISCARDED: edge/SP2 plane intersection null");
                    continue;
                }
                segment = new _AppelEdgeSegment();
                // Point PP2 lies on the current edge, so its parameter must
                // come from the edge/plane intersection rather than from the
                // contour line piercing the sweep triangle.
                segment.setLineParameter(planeHit.getT() / inEdge.getDirection().length());
                if ( !isUnitInterval(segment.getLineParameter()) ) {
                    debugSplit(outputRef, debugEdge, inEdge.getEdgeIndex(),
                        "  cl=" + clRef.getEdgeIndex() +
                        " DISCARDED: split t=" + String.format("%.5f",
                        segment.getLineParameter()) + " outside unit interval");
                    continue;
                }

                // A contour line crosses this edge in the image at parameter
                // segment.t, so the edge is split there: the quantitative
                // invisibility can only change where the edge crosses a contour.
                // Each resulting sub-segment is classified independently in
                // step 4 by its midpoint Q.I.
                debugSplit(outputRef, debugEdge, inEdge.getEdgeIndex(),
                    "  cl=" + clRef.getEdgeIndex() +
                    " ADDED split t=" + String.format("%.5f", segment.getLineParameter()));
                segments.add(segment);
            }
        }
    }

    /**
    Sorts the breaking points of a line by their line parameter.
    */
    private static void sortAndMergeSegments(ArrayList<_AppelEdgeSegment> segments)
    {
        int i;

        Collections.sort(segments);

        // Merge coincident boundaries: when two crossings fall within tolerance
        // they delimit a zero-length (undrawable) sub-segment, but each still
        // carries a real change in quantitative invisibility. Rather than drop
        // one (which would lose its increment), SUM their deltaQI into the kept
        // boundary so step 4 accounts for every crossing.
        for ( i = 0; i < segments.size()-1; i++ ) {
            if ( segments.get(i).compareTo(segments.get(i+1)) == 0 ) {
                segments.get(i+1).setDeltaQI(
                    segments.get(i+1).getDeltaQI() + segments.get(i).getDeltaQI());
                segments.remove(i);
                i--;
            }
        }
    }

    /**
    Adds to `segments` the line parameters where a free line pierces the
    boundary of a solid: unlike the edges of the solids, which never cross
    other faces (see `buildCache`), a free line can pass through a solid (i.e.
    a reference grid through the solids standing on it), and its quantitative
    invisibility also changes there, where its visible part enters into the
    solid.
    The test is made in the coordinates of each solid, where the line
    parameter is the same (it is preserved by affine transformations): the
    crossing with the containing plane of each face is a piercing point if it
    lies on the boundary of the solid.
    */
    private static void addSolidPiercings(
        List <SimpleBody> solids,
        List <PolyhedralBoundedSolid> breps,
        _AppelEdgeCache inLine,
        ArrayList<_AppelEdgeSegment> segments)
    {
        int i;
        int j;

        for ( i = 0; i < solids.size(); i++ ) {
            /// BORROW: element of `solids`; valid in this method.
            SimpleBody bodyRef = solids.get(i);
            /// BORROW: element of `breps`; valid in this method.
            PolyhedralBoundedSolid brepRef = breps.get(i);
            Vector3Dd a = transformToLocal(bodyRef, inLine.getStart());
            Vector3Dd b = transformToLocal(bodyRef, inLine.getEnd());

            if ( !segmentOverlapsMinMax(a, b, brepRef.getMinMax()) ) {
                continue;
            }
            for ( j = 0; j < brepRef.getPolygonsList().size(); j++ ) {
                /// OWN: used only in this method; released at its end.
                InfinitePlane plane =
                    brepRef.getPolygonsList().get(j).getContainingPlane();
                if ( plane == null ) {
                    continue;
                }
                double da = plane.pointDistance(a);
                double db = plane.pointDistance(b);
                if ( da * db >= 0.0 ) {
                    // Both ends at the same side, or one of them on the plane
                    // (then it is a breaking point of the line already)
                    continue;
                }
                double t = da / (da - db);
                if ( !isUnitInterval(t) ) {
                    continue;
                }
                Vector3Dd p = a.add(b.subtract(a).multiply(t));
                if ( brepRef.doContainmentTest(p, 10*VSDK.EPSILON) != Geometry.LIMIT ) {
                    continue;
                }
                _AppelEdgeSegment segment = new _AppelEdgeSegment();
                segment.setLineParameter(t);
                segments.add(segment);
            }
        }
    }

    /// BORROW: `minmaxRef`: valid during the call.
    private static boolean segmentOverlapsMinMax(Vector3Dd a, Vector3Dd b,
                                                 double[] minmaxRef)
    {
        double tolerance = 10*VSDK.EPSILON;

        if ( minmaxRef == null || minmaxRef.length < 6 ) {
            return true;
        }
        return Math.max(a.x(), b.x()) >= minmaxRef[0] - tolerance &&
               Math.min(a.x(), b.x()) <= minmaxRef[3] + tolerance &&
               Math.max(a.y(), b.y()) >= minmaxRef[1] - tolerance &&
               Math.min(a.y(), b.y()) <= minmaxRef[4] + tolerance &&
               Math.max(a.z(), b.z()) >= minmaxRef[2] - tolerance &&
               Math.min(a.z(), b.z()) <= minmaxRef[5] + tolerance;
    }

    /**
    Draws a free line: a line that is not an edge of any of the solids (i.e.
    a curve or a reference grid), so it is hidden by the solids but does not
    hide anything, nor is a contour. As the lines of the solids, it is broken
    where its quantitative invisibility can change (where contour lines cross
    it in the image, and where it pierces a solid), and each sub-segment is
    classified by the quantitative invisibility of its midpoint.
    */
    /// BORROW: `inCameraRef`, `projectorRef`, `outVisibleLineSetRef`, `outHiddenLineSetRef`: valid
    /// during the call.
    private static void processFreeLineToBeDrawn(
        List <SimpleBody> solids,
        List <PolyhedralBoundedSolid> breps,
        _AppelEdgeCache inLine,
        Camera inCameraRef,
        ClipSpaceLineProjector projectorRef,
        Calligraphic2DBuffer outVisibleLineSetRef,
        Calligraphic2DBuffer outHiddenLineSetRef,
        List <_AppelEdgeCache> contourCache,
        int debugEdge)
    {
        ArrayList<_AppelEdgeSegment> segments;
        _AppelEdgeSegment segment;
        int i;

        if ( inLine.getDirection().length() < VSDK.EPSILON ) {
            return;
        }

        segments = new ArrayList<_AppelEdgeSegment>();
        segment = new _AppelEdgeSegment();
        segment.setLineParameter(0);
        segments.add(segment);
        addContourCrossings(inLine, inLine.getStart(), inLine.getEnd(),
            inCameraRef.getPosition(), inCameraRef, contourCache, segments,
            debugEdge, null);
        addSolidPiercings(solids, breps, inLine, segments);
        segment = new _AppelEdgeSegment();
        segment.setLineParameter(1);
        segments.add(segment);
        sortAndMergeSegments(segments);

        for ( i = 0; i < segments.size()-1; i++ ) {
            double val1 = segments.get(i).getLineParameter();
            double val2 = segments.get(i+1).getLineParameter();
            Vector3Dd pos1 = inLine.getStart().add(inLine.getDirection().multiply(val1));
            Vector3Dd pos2 = inLine.getStart().add(inLine.getDirection().multiply(val2));
            Vector3Dd posx = inLine.getStart().add(inLine.getDirection().multiply((val1+val2)/2));

            if ( computeMidpointQuantitativeInvisibility(solids, inCameraRef,
                     posx) == 0 ) {
                addProjectedLine(outVisibleLineSetRef, pos1, pos2, projectorRef);
            }
            else {
                addProjectedLine(outHiddenLineSetRef, pos1, pos2, projectorRef);
            }
        }
    }

    /**
    This method takes an edge that is candidate to be visible, breaks it into
    segments and for each segment determines visibility. Visible segments
    are reported in `outVisibleContourLineSetRef` and
    `outVisibleNonContourLineSetRef`, and hidden segments are reported on
    `outHiddenLineSetRef`.
    PRE:
      - Current edge is known to correspond to a material line (normal or
        contour)
      - `contourCache` contains the list of contour lines
    */
    /// BORROW: `inCameraRef`, `projectorRef`, `outVisibleContourLineSetRef`,
    /// `outVisibleNonContourLineSetRef`, `outHiddenLineSetRef`, `edgeDumpRef`, `outputRef`: valid
    /// during the call.
    private static void
    processLineToBeDrawn(
        List <SimpleBody> solids,
        _AppelEdgeCache inEdge,
        Camera inCameraRef,
        ClipSpaceLineProjector projectorRef,
        Calligraphic2DBuffer outVisibleContourLineSetRef,
        Calligraphic2DBuffer outVisibleNonContourLineSetRef,
        Calligraphic2DBuffer outHiddenLineSetRef,
        List <_AppelEdgeCache> contourCache,
        AppelEdgeDump edgeDumpRef,
        int debugEdge,
        _AppelEdgeOutput outputRef)
    {
        //- 1. Compute the sweep plane triangle ---------------------------
        // Defines plane "SP1" on figure [APPE1967].5.
        Vector3Dd sp1a, sp1b, sp1c;

        sp1a = inEdge.getStart();
        sp1b = inEdge.getEnd();
        sp1c = inCameraRef.getPosition();

        //- 2. Break current edge into segments ---------------------------
        ArrayList<_AppelEdgeSegment> segments;
        _AppelEdgeSegment segment;
        int i;

        segments = new ArrayList<_AppelEdgeSegment>();
        segment = new _AppelEdgeSegment();
        segment.setLineParameter(0);
        segment.setDeltaQI(0);
        segments.add(segment);
        addContourCrossings(inEdge, sp1a, sp1b, sp1c, inCameraRef, contourCache,
            segments, debugEdge, outputRef);
        segment = new _AppelEdgeSegment();
        segment.setLineParameter(1);
        segments.add(segment);

        //- 3. Sort segment set -------------------------------------------
        sortAndMergeSegments(segments);

        //- 4. Determine visibility of each sub-segment by its midpoint Q.I. -
        // The contour crossings (step 2) partition the edge into sub-segments of
        // UNIFORM visibility (the quantitative invisibility can change only where
        // the edge crosses a contour). Each sub-segment is classified by the
        // robust kernel Q.I. sampled at its midpoint
        // (PolyhedralBoundedSolid.computeQuantitativeInvisibility, delegated to
        // PolyhedralBoundedSolidPredicates). Incremental +/-1 deltaQI propagation
        // (Appel's original scheme) was investigated and dropped: the cheap
        // per-crossing deltaQI sign could not be made to reproduce the robust Q.I.
        // even at non-grazing orientations, so per-sub-segment sampling is the
        // correct classifier. See doc plan-stage09-appel-hidden-line-plan.md (P4).
        Vector3Dd pos1, pos2;

        for ( i = 0; i < segments.size()-1; i++ ) {
            double val1 = segments.get(i).getLineParameter();
            double val2 = segments.get(i+1).getLineParameter();
            pos1 = inEdge.getStart().add(inEdge.getDirection().multiply(val1));
            pos2 = inEdge.getStart().add(inEdge.getDirection().multiply(val2));
            Vector3Dd posx = inEdge.getStart().add(inEdge.getDirection().multiply((val1+val2)/2));

            int midpointQi = computeMidpointQuantitativeInvisibility(
                solids, inCameraRef, posx);

            if ( midpointQi == 0 ) {
                if ( inEdge.getEdgeType() == _AppelEdgeCache.CONTOUR_LINE ) {
                    addProjectedLine(outVisibleContourLineSetRef, pos1, pos2,
                        projectorRef);
                }
                else {
                    addProjectedLine(outVisibleNonContourLineSetRef, pos1, pos2,
                        projectorRef);
                }
            }
            else {
                addProjectedLine(outHiddenLineSetRef, pos1, pos2, projectorRef);
            }

            if ( edgeDumpRef != null ) {
                AppelSegmentDump segmentDump = new AppelSegmentDump();
                segmentDump.setTStart(val1);
                segmentDump.setTEnd(val2);
                segmentDump.setStart(new Vector3Dd(pos1));
                segmentDump.setEnd(new Vector3Dd(pos2));
                segmentDump.setMidpoint(new Vector3Dd(posx));
                segmentDump.setMidpointQuantitativeInvisibility(midpointQi);
                segmentDump.setClassification(midpointQi == 0 ? "visible" : "hidden");
                edgeDumpRef.getSegments().add(segmentDump);
            }
        }

        //segments = null;
    }

    /**
    Given a viewing camera and a set of bodies, this method generates three
    sets of lines for visible/hidden line rendering, as described in
    paper [APPE1967] and section [FOLE1992].15.3.2. The resulting line sets
    are projected to 2D calligraphic buffers and separated into visible
    contour, visible non-contour and hidden segments.
    */
    /// BORROW: `inCameraRef`: kept in attribute `cameraRef` (see its owner).
    /// BORROW: `outVisibleContourLineSetRef`: kept in attribute `visibleContourLinesRef` (see its
    /// owner).
    /// BORROW: `outVisibleNonContourLineSetRef`: kept in attribute `visibleNonContourLinesRef` (see
    /// its owner).
    /// BORROW: `outHiddenLineSetRef`: kept in attribute `hiddenLinesRef` (see its owner).
    public static void executeAppelAlgorithm(
        List<SimpleBody> inSimpleBodyArray,
        Camera inCameraRef,
        Calligraphic2DBuffer outVisibleContourLineSetRef,
        Calligraphic2DBuffer outVisibleNonContourLineSetRef,
        Calligraphic2DBuffer outHiddenLineSetRef)
    {
        // Rendering path: do not collect the per-edge diagnostic dump, which
        // also lets each edge skip the diagnostic-only seed Q.I. sample and the
        // image-space deltaQI projection.
        runAppelAlgorithm(inSimpleBodyArray, inCameraRef, outVisibleContourLineSetRef,
            outVisibleNonContourLineSetRef, outHiddenLineSetRef, false,
            null, null, null);
    }

    /**
    As `executeAppelAlgorithm`, also presenting sets of free lines: lines
    that are not edges of the solids (i.e. curves, or a reference grid), given
    in world coordinates, which are hidden by the solids but do not hide
    anything. The visible and hidden parts of the lines of
    `inFreeLineSets.get(i)` are reported in `outVisibleFreeLineSets.get(i)` and
    `outHiddenFreeLineSets.get(i)`, so each set can be drawn with its own
    style.
    */
    /// BORROW: `inCameraRef`: kept in attribute `cameraRef` (see its owner).
    /// BORROW: `outVisibleContourLineSetRef`: kept in attribute `visibleContourLinesRef` (see its
    /// owner).
    /// BORROW: `outVisibleNonContourLineSetRef`: kept in attribute `visibleNonContourLinesRef` (see
    /// its owner).
    /// BORROW: `outHiddenLineSetRef`: kept in attribute `hiddenLinesRef` (see its owner).
    public static void executeAppelAlgorithm(
        List<SimpleBody> inSimpleBodyArray,
        Camera inCameraRef,
        Calligraphic2DBuffer outVisibleContourLineSetRef,
        Calligraphic2DBuffer outVisibleNonContourLineSetRef,
        Calligraphic2DBuffer outHiddenLineSetRef,
        List<Calligraphic3DBuffer> inFreeLineSets,
        List<Calligraphic2DBuffer> outVisibleFreeLineSets,
        List<Calligraphic2DBuffer> outHiddenFreeLineSets)
    {
        runAppelAlgorithm(inSimpleBodyArray, inCameraRef, outVisibleContourLineSetRef,
            outVisibleNonContourLineSetRef, outHiddenLineSetRef, false,
            inFreeLineSets, outVisibleFreeLineSets, outHiddenFreeLineSets);
    }

    /// BORROW: `inCameraRef`: kept in attribute `cameraRef` (see its owner).
    /// BORROW: `outVisibleContourLineSetRef`: kept in attribute `visibleContourLinesRef` (see its
    /// owner).
    /// BORROW: `outVisibleNonContourLineSetRef`: kept in attribute `visibleNonContourLinesRef` (see
    /// its owner).
    /// BORROW: `outHiddenLineSetRef`: kept in attribute `hiddenLinesRef` (see its owner).
    public static AppelAlgorithmDump executeAppelAlgorithmWithDiagnostics(
        List<SimpleBody> inSimpleBodyArray,
        Camera inCameraRef,
        Calligraphic2DBuffer outVisibleContourLineSetRef,
        Calligraphic2DBuffer outVisibleNonContourLineSetRef,
        Calligraphic2DBuffer outHiddenLineSetRef)
    {
        return runAppelAlgorithm(inSimpleBodyArray, inCameraRef,
            outVisibleContourLineSetRef, outVisibleNonContourLineSetRef,
            outHiddenLineSetRef, true, null, null, null);
    }

    static void processFreeLineSets(
        _AppelRenderGeneration generation,
        List<Calligraphic3DBuffer> inFreeLineSets,
        List<Calligraphic2DBuffer> outVisibleFreeLineSets,
        List<Calligraphic2DBuffer> outHiddenFreeLineSets)
    {
        int i;
        int j;

        for ( i = 0; i < inFreeLineSets.size(); i++ ) {
            /// BORROW: element of `inFreeLineSets`; valid in this method.
            Calligraphic3DBuffer linesRef = inFreeLineSets.get(i);
            for ( j = 0; j < linesRef.getNumLines(); j++ ) {
                Vector3Dd[] ends = linesRef.get3DLine(j);
                _AppelEdgeCache freeLine = new _AppelEdgeCache();
                freeLine.setStart(ends[0]);
                freeLine.setEnd(ends[1]);
                freeLine.setDirection(freeLine.getEnd().subtract(freeLine.getStart()));
                freeLine.setEdgeType(_AppelEdgeCache.VISIBLE_LINE);
                // Not an edge of a solid (nor selectable by debugEdgeIndex)
                freeLine.setEdgeIndex(FREE_LINE_EDGE_INDEX);
                processFreeLineToBeDrawn(generation.getSolids(), generation.getBreps(),
                    freeLine, generation.getCamera(), generation.getProjector(),
                    outVisibleFreeLineSets.get(i), outHiddenFreeLineSets.get(i),
                    generation.getContourCache(), generation.getDebugEdgeIndex());
            }
        }
    }

    /// BORROW: `inCameraRef`: kept in attribute `cameraRef` (see its owner).
    /// BORROW: `outVisibleContourLineSetRef`: kept in attribute `visibleContourLinesRef` (see its
    /// owner).
    /// BORROW: `outVisibleNonContourLineSetRef`: kept in attribute `visibleNonContourLinesRef` (see
    /// its owner).
    /// BORROW: `outHiddenLineSetRef`: kept in attribute `hiddenLinesRef` (see its owner).
    /// BORROW: `inFreeLineSetsRef`, `outVisibleFreeLineSetsRef`, `outHiddenFreeLineSetsRef`: valid
    /// during the call.
    private static AppelAlgorithmDump runAppelAlgorithm(
        List<SimpleBody> inSimpleBodyArray,
        Camera inCameraRef,
        Calligraphic2DBuffer outVisibleContourLineSetRef,
        Calligraphic2DBuffer outVisibleNonContourLineSetRef,
        Calligraphic2DBuffer outHiddenLineSetRef,
        boolean collectDiagnostics,
        List<Calligraphic3DBuffer> inFreeLineSetsRef,
        List<Calligraphic2DBuffer> outVisibleFreeLineSetsRef,
        List<Calligraphic2DBuffer> outHiddenFreeLineSetsRef)
    {
        //-----------------------------------------------------------------
        _AppelRenderGeneration generation = prepareGeneration(
            inSimpleBodyArray, inCameraRef, collectDiagnostics);
        AppelAlgorithmDump dump = new AppelAlgorithmDump();
        _AppelEdgeOutput output = new _AppelEdgeOutput(
            outVisibleContourLineSetRef, outVisibleNonContourLineSetRef,
            outHiddenLineSetRef);
        output.setEdgeDumps(collectDiagnostics ? dump.getEdges() : null);

        //-----------------------------------------------------------------
        List<PolyhedralBoundedSolid> querySolids =
            beginVisibilityQueries(generation, generation);
        try {
            processEdgeRange(generation, 0, generation.getCache().size(), output);
            if ( inFreeLineSetsRef != null ) {
                processFreeLineSets(generation, inFreeLineSetsRef,
                    outVisibleFreeLineSetsRef, outHiddenFreeLineSetsRef);
            }
        }
        finally {
            endVisibilityQueries(querySolids, generation);
        }
        //-----------------------------------------------------------------
        return dump;
    }

    /**
    Prepares a rendering: builds the edge cache and the contour cache of the
    given bodies as seen by the given camera (see `buildCache`), and the
    projection of the camera.
    @param inSimpleBodyArray bodies to draw; those whose geometry is not a
    volume exported to a boundary representation are left out
    @param inCameraRef camera of the view; the generation keeps it (callers
    that need it frozen give a copy)
    @param collectDiagnostics true to collect the dump of each edge
    @return the prepared generation
    */
    /// BORROW: `inCameraRef`: kept in attribute `cameraRef` (see its owner).
    static _AppelRenderGeneration prepareGeneration(
        List<SimpleBody> inSimpleBodyArray,
        Camera inCameraRef,
        boolean collectDiagnostics)
    {
        _AppelRenderGeneration generation = new _AppelRenderGeneration();
        int i;

        generation.setCamera(inCameraRef);
        generation.setCollectDiagnostics(collectDiagnostics);
        generation.setDebugEdgeIndex(debugEdgeIndex);
        generation.setOnlyPolyhedralBoundedSolids(true);
        for ( i = 0; i < inSimpleBodyArray.size(); i++ ) {
            buildCache(generation.getSolids(), generation.getBreps(),
                inSimpleBodyArray.get(i), generation.getCache(),
                generation.getContourCache(), inCameraRef);
        }
        for ( i = 0; i < generation.getSolids().size(); i++ ) {
            if ( !(generation.getSolids().get(i).getGeometry() instanceof
                   PolyhedralBoundedSolid) ) {
                generation.setOnlyPolyhedralBoundedSolids(false);
            }
        }
        generation.setProjector(new ClipSpaceLineProjector(inCameraRef));
        return generation;
    }

    /**
    Snapshots each solid's face planes and tolerance once: every edge issues
    many quantitative-invisibility samples against these unchanged solids,
    so caching avoids recomputing each face plane per ray per sample (the
    dominant cost on dense models such as the kurlanderBowl). A solid shared
    by several bodies is prepared once. Waits while another rendering
    queries any of the solids (see `_AppelQueryCacheOwners`).
    @param generation prepared rendering
    @param ownerRef the rendering that takes the caches
    @return the solids whose caches were begun, for `endVisibilityQueries`
    */
    /// BORROW: `ownerRef`: kept in attribute `ownerRef` (see its owner).
    static List<PolyhedralBoundedSolid> beginVisibilityQueries(
        _AppelRenderGeneration generation, Object ownerRef)
    {
        ArrayList<PolyhedralBoundedSolid> querySolids =
            new ArrayList<PolyhedralBoundedSolid>();
        IdentityHashMap<PolyhedralBoundedSolid, Boolean> seen =
            new IdentityHashMap<PolyhedralBoundedSolid, Boolean>();
        int i;

        for ( i = 0; i < generation.getSolids().size(); i++ ) {
            /// BORROW: result of `SceneSolid.getGeometry`; valid in this method.
            Geometry geometryRef = generation.getSolids().get(i).getGeometry();
            /// BORROW: `solidRef`: `geometryRef` with its type; valid in this method.
            if ( geometryRef instanceof PolyhedralBoundedSolid solidRef &&
                 seen.put(solidRef, Boolean.TRUE) == null ) {
                querySolids.add(solidRef);
            }
        }
        _AppelQueryCacheOwners.acquire(querySolids, ownerRef);
        try {
            for ( i = 0; i < querySolids.size(); i++ ) {
                querySolids.get(i).beginVisibilityQueries();
            }
        }
        catch ( RuntimeException e ) {
            endVisibilityQueries(querySolids, ownerRef);
            throw e;
        }
        return querySolids;
    }

    /**
    Releases the caches taken by `beginVisibilityQueries`; nobody may be
    querying the solids any more.
    */
    /// BORROW: `ownerRef`: valid during the call.
    static void endVisibilityQueries(List<PolyhedralBoundedSolid> querySolids,
                                     Object ownerRef)
    {
        try {
            for ( int i = 0; i < querySolids.size(); i++ ) {
                querySolids.get(i).endVisibilityQueries();
            }
        }
        finally {
            _AppelQueryCacheOwners.release(querySolids, ownerRef);
        }
    }

    /**
    @param solidRef a boundary representation
    @return true while a rendering (serial or parallel) is querying the
    solid, whose visibility-query caches are then in use: the solid must not
    be edited until it ends
    */
    /// BORROW: `solidRef`: valid during the call.
    public static boolean isQueryingSolid(PolyhedralBoundedSolid solidRef)
    {
        return _AppelQueryCacheOwners.isTaken(solidRef);
    }

    /**
    Processes the edges of a prepared rendering whose ordinals are in
    [`firstEdge`, `endEdge`), in order, reporting their segments (and
    diagnostics) in `output`. It only reads the generation and the solids,
    so disjoint ranges can be processed at the same time by several threads,
    each one with its own output.
    */
    static void processEdgeRange(_AppelRenderGeneration generation,
                                 int firstEdge, int endEdge,
                                 _AppelEdgeOutput output)
    {
        _AppelEdgeCache edge;
        int i;

        for ( i = firstEdge; i < endEdge; i++ ) {
            edge = generation.getCache().get(i);
            /// OWN: used only in this method; released at its end.
            AppelEdgeDump edgeDump =
                generation.isCollectDiagnostics() ? createEdgeDump(edge) : null;
            // Every cached edge is resolved through the quantitative
            // invisibility test, including those whose two adjacent faces are
            // both back-facing (edgeType HIDDEN_LINE). Such an edge must NOT be
            // assumed hidden: the "both faces back-facing => invisible"
            // shortcut is only sound for convex bodies. On a concave solid
            // (e.g. the kurlanderBowl) a both-back-facing edge can be genuinely
            // visible, so its visibility is determined by QI like any other
            // line, consistent with [APPE1967] which makes no convexity
            // assumption.
            switch ( edge.getEdgeType() ) {
              case _AppelEdgeCache.HIDDEN_LINE:
              case _AppelEdgeCache.CONTOUR_LINE:
              case _AppelEdgeCache.VISIBLE_LINE:
                processLineToBeDrawn(
                    generation.getSolids(),
                    edge, generation.getCamera(), generation.getProjector(),
                    output.getVisibleContourLines(),
                    output.getVisibleNonContourLines(), output.getHiddenLines(),
                    generation.getContourCache(), edgeDump,
                    generation.getDebugEdgeIndex(), output);
                break;
              default: break;
            }
            if ( edgeDump != null && output.getEdgeDumps() != null ) {
                output.getEdgeDumps().add(edgeDump);
            }
        }
    }


    public static void setDebugEdgeIndex(int debugEdgeIndex)
    {
        HiddenLineRenderer.debugEdgeIndex = debugEdgeIndex;
    }
}
