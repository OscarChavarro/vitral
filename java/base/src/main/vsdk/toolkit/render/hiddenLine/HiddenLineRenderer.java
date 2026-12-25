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
import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
import vsdk.toolkit.common.linealAlgebra.Matrix4x4d;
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
    public double lineParameter;
    /// Change in quantitative invisibility when the edge crosses this boundary,
    /// computed at detection from Appel's image-space side rule. Coincident
    /// crossings are merged by SUMMING their deltaQI so none is lost. 0 for the
    /// synthetic t=0 / t=1 bounds.
    public int deltaQI;

    @Override
    public int compareTo(_AppelEdgeSegment other)
    {
        if ( this.lineParameter < other.lineParameter - VSDK.EPSILON ) return -1;
        else if ( this.lineParameter > other.lineParameter + VSDK.EPSILON ) return 1;
        return 0;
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
    private SimpleBody ownerBody;
    /// `visibleEdgeForContourLine` contains an explicit reference to the
    /// planar surface marked as "S" on figure [APPE1967].5.
    private _PolyhedralBoundedSolidFace visibleEdgeForContourLine;
    private SimpleBody visibleEdgeBody;
    private _PolyhedralBoundedSolidFace leftFace;
    private _PolyhedralBoundedSolidFace rightFace;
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

    public SimpleBody getOwnerBody()
    {
        return ownerBody;
    }

    public void setOwnerBody(SimpleBody value)
    {
        ownerBody = value;
    }

    public _PolyhedralBoundedSolidFace getVisibleEdgeForContourLine()
    {
        return visibleEdgeForContourLine;
    }

    public void setVisibleEdgeForContourLine(_PolyhedralBoundedSolidFace value)
    {
        visibleEdgeForContourLine = value;
    }

    public SimpleBody getVisibleEdgeBody()
    {
        return visibleEdgeBody;
    }

    public void setVisibleEdgeBody(SimpleBody value)
    {
        visibleEdgeBody = value;
    }

    public _PolyhedralBoundedSolidFace getLeftFace()
    {
        return leftFace;
    }

    public void setLeftFace(_PolyhedralBoundedSolidFace value)
    {
        leftFace = value;
    }

    public _PolyhedralBoundedSolidFace getRightFace()
    {
        return rightFace;
    }

    public void setRightFace(_PolyhedralBoundedSolidFace value)
    {
        rightFace = value;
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
    private final ArrayList<PolyhedralBoundedSolid> breps =
        new ArrayList<PolyhedralBoundedSolid>();
    /// The edges, in the order of their `ordinal`
    private final ArrayList<_AppelEdgeCache> cache = new ArrayList<_AppelEdgeCache>();
    private final ArrayList<_AppelEdgeCache> contourCache =
        new ArrayList<_AppelEdgeCache>();
    private Camera camera;
    /// Projection of `camera`, computed once for every segment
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

    public Camera getCamera()
    {
        return camera;
    }

    public void setCamera(Camera value)
    {
        camera = value;
    }

    public ClipSpaceLineProjector getProjector()
    {
        return projector;
    }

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
    private Calligraphic2DBuffer visibleContourLines;
    private Calligraphic2DBuffer visibleNonContourLines;
    private Calligraphic2DBuffer hiddenLines;
    /// Diagnostics of each processed edge, in order, or null to not collect
    /// them
    private ArrayList<HiddenLineRenderer.AppelEdgeDump> edgeDumps;
    /// Messages of the edge `debugEdgeIndex`, in order, or null to print
    /// them right away
    private ArrayList<String> debugMessages;

    _AppelEdgeOutput(Calligraphic2DBuffer visibleContourLines,
                     Calligraphic2DBuffer visibleNonContourLines,
                     Calligraphic2DBuffer hiddenLines)
    {
        this.visibleContourLines = visibleContourLines;
        this.visibleNonContourLines = visibleNonContourLines;
        this.hiddenLines = hiddenLines;
        this.edgeDumps = null;
        this.debugMessages = null;
    }

    public Calligraphic2DBuffer getVisibleContourLines()
    {
        return visibleContourLines;
    }

    public Calligraphic2DBuffer getVisibleNonContourLines()
    {
        return visibleNonContourLines;
    }

    public Calligraphic2DBuffer getHiddenLines()
    {
        return hiddenLines;
    }

    public ArrayList<HiddenLineRenderer.AppelEdgeDump> getEdgeDumps()
    {
        return edgeDumps;
    }

    public void setEdgeDumps(ArrayList<HiddenLineRenderer.AppelEdgeDump> value)
    {
        edgeDumps = value;
    }

    public ArrayList<String> getDebugMessages()
    {
        return debugMessages;
    }

    public void setDebugMessages(ArrayList<String> value)
    {
        debugMessages = value;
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
    private static final IdentityHashMap<PolyhedralBoundedSolid, Object>
        OWNERS = new IdentityHashMap<PolyhedralBoundedSolid, Object>();

    private _AppelQueryCacheOwners()
    {
    }

    /**
    Takes the given solids for `owner`, waiting while any of them belongs to
    another rendering. The wait is not interrupted: an interruption is kept
    in the interrupted status of the thread.
    */
    static void acquire(List<PolyhedralBoundedSolid> solids, Object owner)
    {
        boolean interrupted = false;

        synchronized ( OWNERS ) {
            while ( isAnyTaken(solids, owner) ) {
                try {
                    OWNERS.wait();
                }
                catch ( InterruptedException e ) {
                    interrupted = true;
                }
            }
            for ( int i = 0; i < solids.size(); i++ ) {
                OWNERS.put(solids.get(i), owner);
            }
        }
        if ( interrupted ) {
            Thread.currentThread().interrupt();
        }
    }

    static void release(List<PolyhedralBoundedSolid> solids, Object owner)
    {
        synchronized ( OWNERS ) {
            for ( int i = 0; i < solids.size(); i++ ) {
                if ( OWNERS.get(solids.get(i)) == owner ) {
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
    static boolean isTaken(PolyhedralBoundedSolid solid)
    {
        synchronized ( OWNERS ) {
            return OWNERS.containsKey(solid);
        }
    }

    private static boolean isAnyTaken(List<PolyhedralBoundedSolid> solids,
                                      Object owner)
    {
        for ( int i = 0; i < solids.size(); i++ ) {
            Object current = OWNERS.get(solids.get(i));
            if ( current != null && current != owner ) {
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
    public static int debugEdgeIndex = -1;
    /// `edgeIndex` of the free lines, which are not edges of any solid
    private static final int FREE_LINE_EDGE_INDEX = -2;

    private static void debugSplit(_AppelEdgeOutput output,
                                   int debugEdge, int edgeIndex,
                                   String message)
    {
        if ( edgeIndex == debugEdge ) {
            String line = "[AppelSplit e" + edgeIndex + "] " + message;
            if ( output != null && output.getDebugMessages() != null ) {
                output.getDebugMessages().add(line);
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

    public static int isFaceVisibleFromCamera(
        _PolyhedralBoundedSolidFace face,
        Camera camera)
    {
        Vector3Dd iv = new Vector3Dd(1, 0, 0);
        Vector3Dd viewingVector = camera.getRotation().multiply(iv);
        Vector3Dd n = face.getContainingPlane().getNormal().normalized();
        double dot;

        if ( camera.getProjectionMode() == Camera.PROJECTION_MODE_ORTHOGONAL ) {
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

        Vector3Dd cameraPosition = camera.getPosition();
        for ( int i = 0; i < face.getBoundariesList().size(); i++ ) {
            _PolyhedralBoundedSolidLoop loop = face.getBoundariesList().get(i);
            _PolyhedralBoundedSolidHalfEdge he = loop.getBoundaryStartHalfEdge();
            _PolyhedralBoundedSolidHalfEdge heStart = he;

            do {
                he = he.next();
                if ( he == null ) {
                    // Loop is not closed.
                    break;
                }
                Vector3Dd p = he.getStartingVertex().getPosition();
                Vector3Dd t = p.subtract(cameraPosition).multiply(-1).normalized();
                if ( t.dotProduct(n) > 0.0 ) {
                    return 1;
                }
            } while ( he != heStart );
        }
        return -1;
    }

    private static Vector3Dd transformToWorld(SimpleBody body, Vector3Dd localPoint)
    {
        if ( body == null ) {
            return localPoint;
        }
        return body.getTransformationMatrix().multiply(localPoint);
    }

    private static Vector3Dd transformToLocal(SimpleBody body, Vector3Dd worldPoint)
    {
        if ( body == null ) {
            return worldPoint;
        }
        if ( !body.supportsDecomposedPlacement() ) {
            // An affine placement with a shear: it has no rotation nor scale
            Matrix4x4d[] forward = new Matrix4x4d[1];
            Matrix4x4d[] inverse = new Matrix4x4d[1];
            body.queryAffinePlacement(forward, inverse);
            return inverse[0].multiply(worldPoint);
        }

        Vector3Dd translatedPoint = worldPoint.subtract(body.getPosition());
        Vector3Dd rotatedPoint = body.getRotationInverse().multiply(translatedPoint);
        Vector3Dd scale = body.getScale();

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

    @param face face whose world plane is requested
    @param body body the face belongs to (null = identity transform)
    @return the world-space plane with an outward normal, or null if undefined
    */
    private static InfinitePlane getWorldContainingPlane(
        _PolyhedralBoundedSolidFace face,
        SimpleBody body)
    {
        if ( face == null ) {
            return null;
        }

        InfinitePlane localPlane = face.getContainingPlane();
        if ( localPlane == null ) {
            return null;
        }

        Vector3Dd pointOnFace = null;
        for ( int i = 0; i < face.getBoundariesList().size() && pointOnFace == null;
              i++ ) {
            _PolyhedralBoundedSolidLoop loop = face.getBoundariesList().get(i);
            _PolyhedralBoundedSolidHalfEdge he =
                loop != null ? loop.getBoundaryStartHalfEdge() : null;
            if ( he != null && he.getStartingVertex() != null ) {
                pointOnFace = he.getStartingVertex().getPosition();
            }
        }
        if ( pointOnFace == null ) {
            return null;
        }

        Vector3Dd worldPoint = transformToWorld(body, pointOnFace);
        Vector3Dd worldNormal = body == null ?
            localPlane.getNormal() :
            body.transformNormalToWorld(localPlane.getNormal());
        if ( worldNormal.length() <= VSDK.EPSILON ) {
            return null;
        }
        return new InfinitePlane(worldNormal.normalized(), worldPoint);
    }

    private static int isFaceVisibleFromCameraTransformed(
        _PolyhedralBoundedSolidFace face,
        SimpleBody body,
        Camera camera)
    {
        if ( face == null || camera == null ) {
            return 0;
        }

        Vector3Dd iv = new Vector3Dd(1, 0, 0);
        Vector3Dd viewingVector = camera.getRotation().multiply(iv);
        InfinitePlane plane = getWorldContainingPlane(face, body);
        if ( plane == null ) {
            return 0;
        }
        Vector3Dd n = plane.getNormal().normalized();

        if ( camera.getProjectionMode() == Camera.PROJECTION_MODE_ORTHOGONAL ) {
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

        Vector3Dd cameraPosition = camera.getPosition();
        for ( int i = 0; i < face.getBoundariesList().size(); i++ ) {
            _PolyhedralBoundedSolidLoop loop = face.getBoundariesList().get(i);
            if ( loop == null || loop.getBoundaryStartHalfEdge() == null ) {
                continue;
            }
            _PolyhedralBoundedSolidHalfEdge he = loop.getBoundaryStartHalfEdge();
            _PolyhedralBoundedSolidHalfEdge heStart = he;
            do {
                he = he.next();
                if ( he == null || he.getStartingVertex() == null ) {
                    break;
                }
                Vector3Dd p = transformToWorld(body, he.getStartingVertex().getPosition());
                Vector3Dd t = p.subtract(cameraPosition).multiply(-1).normalized();
                if ( t.dotProduct(n) > 0.0 ) {
                    return 1;
                }
            } while ( he != heStart );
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
    private static void buildCache(ArrayList <SimpleBody> solids,
                                   ArrayList <PolyhedralBoundedSolid> breps,
                                   SimpleBody body, 
                                   ArrayList <_AppelEdgeCache> cache,
                                   ArrayList <_AppelEdgeCache> contourCache,
                                   Camera camera)
    {
        Geometry g = body.getGeometry();

        if ( g == null ) {
            return;
        }

        if ( !(g instanceof Volume) ) {
            return;
        }
        g = ((Volume)g).exportToPolyhedralBoundedSolid();
        if ( g == null ) {
            return;
        }

        solids.add(body);
        PolyhedralBoundedSolid solid = (PolyhedralBoundedSolid)g;
        breps.add(solid);

        int i;
        long l = 0;

        _PolyhedralBoundedSolidFace face1;
        _PolyhedralBoundedSolidFace face2;
        boolean f1, f2;
        _AppelEdgeCache materialLine;
        Vector3Dd prevEnd = new Vector3Dd();

        for ( i = 0; i < solid.getEdgesList().size(); i++ ) {
            _PolyhedralBoundedSolidEdge e = solid.getEdgesList().get(i);

            int start, end;
            start = e.getStartingVertexId();
            end = e.getEndingVertexId();
            if ( start >= 0 && end >= 0 ) {
                Vector3Dd startPosition;
                Vector3Dd endPosition;

                startPosition = e.getLeftHalf().getStartingVertex().getPosition();
                endPosition = e.getRightHalf().getStartingVertex().getPosition();
                if ( startPosition != null && endPosition != null ) {
                    //--------------------------------------------------------
                    face1 = e.getLeftHalf().getParentLoop().getParentFace();
                    face2 = e.getRightHalf().getParentLoop().getParentFace();
                    f1 = isFaceVisibleFromCameraTransformed(face1, body, camera) >= 0;
                    f2 = isFaceVisibleFromCameraTransformed(face2, body, camera) >= 0;

                    //--------------------------------------------------------
                    materialLine = new _AppelEdgeCache();
                    materialLine.setStart(transformToWorld(body, startPosition));
                    materialLine.setEnd(transformToWorld(body, endPosition));
                    materialLine.setDirection(materialLine.getEnd().subtract(materialLine.getStart()));
                    materialLine.setOwnerBody(body);
                    materialLine.setLeftFace(face1);
                    materialLine.setRightFace(face2);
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
                            materialLine.setVisibleEdgeForContourLine(face1);
                        }
                        else {
                            materialLine.setVisibleEdgeForContourLine(face2);
                        }
                        materialLine.setVisibleEdgeBody(body);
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

    private static int computeMidpointQuantitativeInvisibility(
        List<SimpleBody> solids,
        Camera camera,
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
                camera.getPosition(), midpoint);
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

    private static AppelEdgeDump createEdgeDump(_AppelEdgeCache edge)
    {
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
    @param projector projection of the camera, computed once per rendering
    */
    private static void addProjectedLine(Calligraphic2DBuffer lineSet,
                                         Vector3Dd point0,
                                         Vector3Dd point1,
                                         ClipSpaceLineProjector projector)
    {
        projector.addSegment(lineSet, point0, point1);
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
    private static void addContourCrossings(
        _AppelEdgeCache inEdge,
        Vector3Dd sp1a,
        Vector3Dd sp1b,
        Vector3Dd sp1c,
        Camera inCamera,
        List <_AppelEdgeCache> contourCache,
        ArrayList<_AppelEdgeSegment> segments,
        int debugEdge,
        _AppelEdgeOutput output)
    {
        // Defines plane "SP2" on figure [APPE1967].5.
        Vector3Dd sp2a, sp2b, sp2c;
        Vector3Dd K; // Preceding point "K" on figure [APPE1967].5.
        Vector3Dd J; // "K" projected on "SP2"
        Ray ray = new Ray(new Vector3Dd(), new Vector3Dd());
        double t0;
        int i;
        _AppelEdgeCache cl;          // Line "CL" on figure 5 of [APPE1967]
        _AppelEdgeSegment segment;
        InfinitePlane plane;

        sp2c = inCamera.getPosition();

        for ( i = 0; i < contourCache.size(); i++ ) {
            cl = contourCache.get(i);
            if ( cl == inEdge ) {
                // Do not break an edge with itself.
                continue;
            }
            // The contour is extended by a tolerance at both ends: a contour
            // that crosses the edge in the image at one of its vertices
            // (where it meets the next contour) must still split the edge,
            // and neither of the two contours would if they were shortened.
            // A split at an end of the edge, as from a contour that shares a
            // vertex with it, is dropped by isUnitInterval.
            ray = ray.withOrigin(cl.getStart().subtract(cl.getDirection().multiply(3*VSDK.EPSILON)));
            ray = ray.withDirection(cl.getDirection());
            t0 = ray.getDirection().length() + 6*VSDK.EPSILON;
            ray = ray.withDirection(ray.getDirection().normalized());
            Intersection hit =
                Triangle.doIntersectionWithTriangle(ray, sp1a, sp1b, sp1c);
            if ( inEdge.getEdgeIndex() == debugEdge && hit != null ) {
                debugSplit(output, debugEdge, inEdge.getEdgeIndex(),
                    "contour cl.edgeIndex=" +
                    cl.getEdgeIndex() + " sweepHit t=" +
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
                sp2a = cl.getStart();
                sp2b = cl.getEnd();
                plane = new InfinitePlane(sp2a, sp2b, sp2c);
                ray = ray.withOrigin(inEdge.getStart());
                ray = ray.withDirection(inEdge.getDirection().normalized());
                Ray planeHit = plane.doIntersectionFirstHit(ray);
                if ( planeHit == null ) {
                    debugSplit(output, debugEdge, inEdge.getEdgeIndex(),
                        "  cl=" + cl.getEdgeIndex() +
                        " DISCARDED: edge/SP2 plane intersection null");
                    continue;
                }
                segment = new _AppelEdgeSegment();
                // Point PP2 lies on the current edge, so its parameter must
                // come from the edge/plane intersection rather than from the
                // contour line piercing the sweep triangle.
                segment.lineParameter = planeHit.getT() / inEdge.getDirection().length();
                if ( !isUnitInterval(segment.lineParameter) ) {
                    debugSplit(output, debugEdge, inEdge.getEdgeIndex(),
                        "  cl=" + cl.getEdgeIndex() +
                        " DISCARDED: split t=" + String.format("%.5f",
                        segment.lineParameter) + " outside unit interval");
                    continue;
                }

                // A contour line crosses this edge in the image at parameter
                // segment.t, so the edge is split there: the quantitative
                // invisibility can only change where the edge crosses a contour.
                // Each resulting sub-segment is classified independently in
                // step 4 by its midpoint Q.I.
                debugSplit(output, debugEdge, inEdge.getEdgeIndex(),
                    "  cl=" + cl.getEdgeIndex() +
                    " ADDED split t=" + String.format("%.5f", segment.lineParameter));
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
                segments.get(i+1).deltaQI += segments.get(i).deltaQI;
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
            SimpleBody body = solids.get(i);
            PolyhedralBoundedSolid brep = breps.get(i);
            Vector3Dd a = transformToLocal(body, inLine.getStart());
            Vector3Dd b = transformToLocal(body, inLine.getEnd());

            if ( !segmentOverlapsMinMax(a, b, brep.getMinMax()) ) {
                continue;
            }
            for ( j = 0; j < brep.getPolygonsList().size(); j++ ) {
                InfinitePlane plane =
                    brep.getPolygonsList().get(j).getContainingPlane();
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
                if ( brep.doContainmentTest(p, 10*VSDK.EPSILON) != Geometry.LIMIT ) {
                    continue;
                }
                _AppelEdgeSegment segment = new _AppelEdgeSegment();
                segment.lineParameter = t;
                segments.add(segment);
            }
        }
    }

    private static boolean segmentOverlapsMinMax(Vector3Dd a, Vector3Dd b,
                                                 double[] minmax)
    {
        double tolerance = 10*VSDK.EPSILON;

        if ( minmax == null || minmax.length < 6 ) {
            return true;
        }
        return Math.max(a.x(), b.x()) >= minmax[0] - tolerance &&
               Math.min(a.x(), b.x()) <= minmax[3] + tolerance &&
               Math.max(a.y(), b.y()) >= minmax[1] - tolerance &&
               Math.min(a.y(), b.y()) <= minmax[4] + tolerance &&
               Math.max(a.z(), b.z()) >= minmax[2] - tolerance &&
               Math.min(a.z(), b.z()) <= minmax[5] + tolerance;
    }

    /**
    Draws a free line: a line that is not an edge of any of the solids (i.e.
    a curve or a reference grid), so it is hidden by the solids but does not
    hide anything, nor is a contour. As the lines of the solids, it is broken
    where its quantitative invisibility can change (where contour lines cross
    it in the image, and where it pierces a solid), and each sub-segment is
    classified by the quantitative invisibility of its midpoint.
    */
    private static void processFreeLineToBeDrawn(
        List <SimpleBody> solids,
        List <PolyhedralBoundedSolid> breps,
        _AppelEdgeCache inLine,
        Camera inCamera,
        ClipSpaceLineProjector projector,
        Calligraphic2DBuffer outVisibleLineSet,
        Calligraphic2DBuffer outHiddenLineSet,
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
        segment.lineParameter = 0;
        segments.add(segment);
        addContourCrossings(inLine, inLine.getStart(), inLine.getEnd(),
            inCamera.getPosition(), inCamera, contourCache, segments,
            debugEdge, null);
        addSolidPiercings(solids, breps, inLine, segments);
        segment = new _AppelEdgeSegment();
        segment.lineParameter = 1;
        segments.add(segment);
        sortAndMergeSegments(segments);

        for ( i = 0; i < segments.size()-1; i++ ) {
            double val1 = segments.get(i).lineParameter;
            double val2 = segments.get(i+1).lineParameter;
            Vector3Dd pos1 = inLine.getStart().add(inLine.getDirection().multiply(val1));
            Vector3Dd pos2 = inLine.getStart().add(inLine.getDirection().multiply(val2));
            Vector3Dd posx = inLine.getStart().add(inLine.getDirection().multiply((val1+val2)/2));

            if ( computeMidpointQuantitativeInvisibility(solids, inCamera,
                     posx) == 0 ) {
                addProjectedLine(outVisibleLineSet, pos1, pos2, projector);
            }
            else {
                addProjectedLine(outHiddenLineSet, pos1, pos2, projector);
            }
        }
    }

    /**
    This method takes an edge that is candidate to be visible, breaks it into
    segments and for each segment determines visibility. Visible segments
    are reported in `outVisibleContourLineSet` and
    `outVisibleNonContourLineSet`, and hidden segments are reported on
    `outHiddenLineSet`.
    PRE:
      - Current edge is known to correspond to a material line (normal or
        contour)
      - `contourCache` contains the list of contour lines
    */
    private static void
    processLineToBeDrawn(
        List <SimpleBody> solids,
        _AppelEdgeCache inEdge,
        Camera inCamera,
        ClipSpaceLineProjector projector,
        Calligraphic2DBuffer outVisibleContourLineSet,
        Calligraphic2DBuffer outVisibleNonContourLineSet,
        Calligraphic2DBuffer outHiddenLineSet,
        List <_AppelEdgeCache> contourCache,
        AppelEdgeDump edgeDump,
        int debugEdge,
        _AppelEdgeOutput output)
    {
        //- 1. Compute the sweep plane triangle ---------------------------
        // Defines plane "SP1" on figure [APPE1967].5.
        Vector3Dd sp1a, sp1b, sp1c;

        sp1a = inEdge.getStart();
        sp1b = inEdge.getEnd();
        sp1c = inCamera.getPosition();

        //- 2. Break current edge into segments ---------------------------
        ArrayList<_AppelEdgeSegment> segments;
        _AppelEdgeSegment segment;
        int i;

        segments = new ArrayList<_AppelEdgeSegment>();
        segment = new _AppelEdgeSegment();
        segment.lineParameter = 0;
        segment.deltaQI = 0;
        segments.add(segment);
        addContourCrossings(inEdge, sp1a, sp1b, sp1c, inCamera, contourCache,
            segments, debugEdge, output);
        segment = new _AppelEdgeSegment();
        segment.lineParameter = 1;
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
            double val1 = segments.get(i).lineParameter;
            double val2 = segments.get(i+1).lineParameter;
            pos1 = inEdge.getStart().add(inEdge.getDirection().multiply(val1));
            pos2 = inEdge.getStart().add(inEdge.getDirection().multiply(val2));
            Vector3Dd posx = inEdge.getStart().add(inEdge.getDirection().multiply((val1+val2)/2));

            int midpointQi = computeMidpointQuantitativeInvisibility(
                solids, inCamera, posx);

            if ( midpointQi == 0 ) {
                if ( inEdge.getEdgeType() == _AppelEdgeCache.CONTOUR_LINE ) {
                    addProjectedLine(outVisibleContourLineSet, pos1, pos2,
                        projector);
                }
                else {
                    addProjectedLine(outVisibleNonContourLineSet, pos1, pos2,
                        projector);
                }
            }
            else {
                addProjectedLine(outHiddenLineSet, pos1, pos2, projector);
            }

            if ( edgeDump != null ) {
                AppelSegmentDump segmentDump = new AppelSegmentDump();
                segmentDump.setTStart(val1);
                segmentDump.setTEnd(val2);
                segmentDump.setStart(new Vector3Dd(pos1));
                segmentDump.setEnd(new Vector3Dd(pos2));
                segmentDump.setMidpoint(new Vector3Dd(posx));
                segmentDump.setMidpointQuantitativeInvisibility(midpointQi);
                segmentDump.setClassification(midpointQi == 0 ? "visible" : "hidden");
                edgeDump.getSegments().add(segmentDump);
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
    public static void executeAppelAlgorithm(
        List<SimpleBody> inSimpleBodyArray,
        Camera inCamera,
        Calligraphic2DBuffer outVisibleContourLineSet,
        Calligraphic2DBuffer outVisibleNonContourLineSet,
        Calligraphic2DBuffer outHiddenLineSet)
    {
        // Rendering path: do not collect the per-edge diagnostic dump, which
        // also lets each edge skip the diagnostic-only seed Q.I. sample and the
        // image-space deltaQI projection.
        runAppelAlgorithm(inSimpleBodyArray, inCamera, outVisibleContourLineSet,
            outVisibleNonContourLineSet, outHiddenLineSet, false,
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
    public static void executeAppelAlgorithm(
        List<SimpleBody> inSimpleBodyArray,
        Camera inCamera,
        Calligraphic2DBuffer outVisibleContourLineSet,
        Calligraphic2DBuffer outVisibleNonContourLineSet,
        Calligraphic2DBuffer outHiddenLineSet,
        List<Calligraphic3DBuffer> inFreeLineSets,
        List<Calligraphic2DBuffer> outVisibleFreeLineSets,
        List<Calligraphic2DBuffer> outHiddenFreeLineSets)
    {
        runAppelAlgorithm(inSimpleBodyArray, inCamera, outVisibleContourLineSet,
            outVisibleNonContourLineSet, outHiddenLineSet, false,
            inFreeLineSets, outVisibleFreeLineSets, outHiddenFreeLineSets);
    }

    public static AppelAlgorithmDump executeAppelAlgorithmWithDiagnostics(
        List<SimpleBody> inSimpleBodyArray,
        Camera inCamera,
        Calligraphic2DBuffer outVisibleContourLineSet,
        Calligraphic2DBuffer outVisibleNonContourLineSet,
        Calligraphic2DBuffer outHiddenLineSet)
    {
        return runAppelAlgorithm(inSimpleBodyArray, inCamera,
            outVisibleContourLineSet, outVisibleNonContourLineSet,
            outHiddenLineSet, true, null, null, null);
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
            Calligraphic3DBuffer lines = inFreeLineSets.get(i);
            for ( j = 0; j < lines.getNumLines(); j++ ) {
                Vector3Dd[] ends = lines.get3DLine(j);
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

    private static AppelAlgorithmDump runAppelAlgorithm(
        List<SimpleBody> inSimpleBodyArray,
        Camera inCamera,
        Calligraphic2DBuffer outVisibleContourLineSet,
        Calligraphic2DBuffer outVisibleNonContourLineSet,
        Calligraphic2DBuffer outHiddenLineSet,
        boolean collectDiagnostics,
        List<Calligraphic3DBuffer> inFreeLineSets,
        List<Calligraphic2DBuffer> outVisibleFreeLineSets,
        List<Calligraphic2DBuffer> outHiddenFreeLineSets)
    {
        //-----------------------------------------------------------------
        _AppelRenderGeneration generation = prepareGeneration(
            inSimpleBodyArray, inCamera, collectDiagnostics);
        AppelAlgorithmDump dump = new AppelAlgorithmDump();
        _AppelEdgeOutput output = new _AppelEdgeOutput(
            outVisibleContourLineSet, outVisibleNonContourLineSet,
            outHiddenLineSet);
        output.setEdgeDumps(collectDiagnostics ? dump.getEdges() : null);

        //-----------------------------------------------------------------
        List<PolyhedralBoundedSolid> querySolids =
            beginVisibilityQueries(generation, generation);
        try {
            processEdgeRange(generation, 0, generation.getCache().size(), output);
            if ( inFreeLineSets != null ) {
                processFreeLineSets(generation, inFreeLineSets,
                    outVisibleFreeLineSets, outHiddenFreeLineSets);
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
    @param inCamera camera of the view; the generation keeps it (callers
    that need it frozen give a copy)
    @param collectDiagnostics true to collect the dump of each edge
    @return the prepared generation
    */
    static _AppelRenderGeneration prepareGeneration(
        List<SimpleBody> inSimpleBodyArray,
        Camera inCamera,
        boolean collectDiagnostics)
    {
        _AppelRenderGeneration generation = new _AppelRenderGeneration();
        int i;

        generation.setCamera(inCamera);
        generation.setCollectDiagnostics(collectDiagnostics);
        generation.setDebugEdgeIndex(debugEdgeIndex);
        generation.setOnlyPolyhedralBoundedSolids(true);
        for ( i = 0; i < inSimpleBodyArray.size(); i++ ) {
            buildCache(generation.getSolids(), generation.getBreps(),
                inSimpleBodyArray.get(i), generation.getCache(),
                generation.getContourCache(), inCamera);
        }
        for ( i = 0; i < generation.getSolids().size(); i++ ) {
            if ( !(generation.getSolids().get(i).getGeometry() instanceof
                   PolyhedralBoundedSolid) ) {
                generation.setOnlyPolyhedralBoundedSolids(false);
            }
        }
        generation.setProjector(new ClipSpaceLineProjector(inCamera));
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
    @param owner the rendering that takes the caches
    @return the solids whose caches were begun, for `endVisibilityQueries`
    */
    static List<PolyhedralBoundedSolid> beginVisibilityQueries(
        _AppelRenderGeneration generation, Object owner)
    {
        ArrayList<PolyhedralBoundedSolid> querySolids =
            new ArrayList<PolyhedralBoundedSolid>();
        IdentityHashMap<PolyhedralBoundedSolid, Boolean> seen =
            new IdentityHashMap<PolyhedralBoundedSolid, Boolean>();
        int i;

        for ( i = 0; i < generation.getSolids().size(); i++ ) {
            Geometry geometry = generation.getSolids().get(i).getGeometry();
            if ( geometry instanceof PolyhedralBoundedSolid solid &&
                 seen.put(solid, Boolean.TRUE) == null ) {
                querySolids.add(solid);
            }
        }
        _AppelQueryCacheOwners.acquire(querySolids, owner);
        try {
            for ( i = 0; i < querySolids.size(); i++ ) {
                querySolids.get(i).beginVisibilityQueries();
            }
        }
        catch ( RuntimeException e ) {
            endVisibilityQueries(querySolids, owner);
            throw e;
        }
        return querySolids;
    }

    /**
    Releases the caches taken by `beginVisibilityQueries`; nobody may be
    querying the solids any more.
    */
    static void endVisibilityQueries(List<PolyhedralBoundedSolid> querySolids,
                                     Object owner)
    {
        try {
            for ( int i = 0; i < querySolids.size(); i++ ) {
                querySolids.get(i).endVisibilityQueries();
            }
        }
        finally {
            _AppelQueryCacheOwners.release(querySolids, owner);
        }
    }

    /**
    @param solid a boundary representation
    @return true while a rendering (serial or parallel) is querying the
    solid, whose visibility-query caches are then in use: the solid must not
    be edited until it ends
    */
    public static boolean isQueryingSolid(PolyhedralBoundedSolid solid)
    {
        return _AppelQueryCacheOwners.isTaken(solid);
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

}
