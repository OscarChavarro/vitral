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
import java.util.List;

// VitralSDK classes
import vsdk.toolkit.common.VSDK;
import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
import vsdk.toolkit.common.linealAlgebra.Vector4Dd;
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
import vsdk.toolkit.media.Calligraphic2DBuffer;
import vsdk.toolkit.media.Calligraphic3DBuffer;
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

    public int edgeType;
    /// True if current line starts on the end of a previous one in the same
    /// solid and with the same quantitative invisibility. When this happens,
    /// quantitative invisibility can be acumulated in the edge sequence,
    /// otherwise must be calculated.
    boolean onSequence;
    public Vector3Dd start;
    public Vector3Dd end;
    /// direction = end - start
    public Vector3Dd direction;
    public SimpleBody ownerBody;
    /// `visibleEdgeForContourLine` contains an explicit reference to the
    /// planar surface marked as "S" on figure [APPE1967].5.
    public _PolyhedralBoundedSolidFace visibleEdgeForContourLine;
    public SimpleBody visibleEdgeBody;
    public _PolyhedralBoundedSolidFace leftFace;
    public _PolyhedralBoundedSolidFace rightFace;
    public int edgeIndex;

    public void setStart(Vector3Dd s)
    {
        start = new Vector3Dd(s);
    }

    public void setEnd(Vector3Dd e)
    {
        end = new Vector3Dd(e);
    }
}

/**
This class implements the Appel's algorithm for hidden line rendering. :)
*/
public class HiddenLineRenderer extends RenderingElement
{
    /// Diagnostic: when >= 0, processLineToBeDrawn logs the contour-crossing /
    /// segment-splitting decisions for the cached edge with this edgeIndex.
    public static int debugEdgeIndex = -1;
    /// `edgeIndex` of the free lines, which are not edges of any solid
    private static final int FREE_LINE_EDGE_INDEX = -2;

    private static void debugSplit(int edgeIndex, String message)
    {
        if ( edgeIndex == debugEdgeIndex ) {
            System.out.println("[AppelSplit e" + edgeIndex + "] " + message);
        }
    }

    public static final class AppelAlgorithmDump extends RenderingElement
    {
        public final ArrayList<AppelEdgeDump> edges = new ArrayList<AppelEdgeDump>();
    }

    public static final class AppelEdgeDump extends RenderingElement
    {
        public int edgeIndex;
        public int edgeType;
        public String edgeTypeName;
        public int face1Id;
        public int face2Id;
        public Vector3Dd start;
        public Vector3Dd end;
        public int initialQuantitativeInvisibility;
        public final ArrayList<AppelSegmentDump> segments =
            new ArrayList<AppelSegmentDump>();
        public final ArrayList<AppelEventDump> events =
            new ArrayList<AppelEventDump>();
    }

    public static final class AppelSegmentDump extends RenderingElement
    {
        public double tStart;
        public double tEnd;
        public Vector3Dd start;
        public Vector3Dd end;
        public Vector3Dd midpoint;
        public int midpointQuantitativeInvisibility;
        public final ArrayList<Integer> midpointContributorFaceIds =
            new ArrayList<Integer>();
        public String classification;
    }

    public static final class AppelEventDump extends RenderingElement
    {
        public double lineParameter;
        public int deltaQI;
        public int contourEdgeIndex;
        public int visibleFaceId;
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
        for ( int i = 0; i < face.boundariesList.size(); i++ ) {
            _PolyhedralBoundedSolidLoop loop = face.boundariesList.get(i);
            _PolyhedralBoundedSolidHalfEdge he = loop.boundaryStartHalfEdge;
            _PolyhedralBoundedSolidHalfEdge heStart = he;

            do {
                he = he.next();
                if ( he == null ) {
                    // Loop is not closed.
                    break;
                }
                Vector3Dd p = he.startingVertex.position;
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
        for ( int i = 0; i < face.boundariesList.size() && pointOnFace == null;
              i++ ) {
            _PolyhedralBoundedSolidLoop loop = face.boundariesList.get(i);
            _PolyhedralBoundedSolidHalfEdge he =
                loop != null ? loop.boundaryStartHalfEdge : null;
            if ( he != null && he.startingVertex != null ) {
                pointOnFace = he.startingVertex.position;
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
        for ( int i = 0; i < face.boundariesList.size(); i++ ) {
            _PolyhedralBoundedSolidLoop loop = face.boundariesList.get(i);
            if ( loop == null || loop.boundaryStartHalfEdge == null ) {
                continue;
            }
            _PolyhedralBoundedSolidHalfEdge he = loop.boundaryStartHalfEdge;
            _PolyhedralBoundedSolidHalfEdge heStart = he;
            do {
                he = he.next();
                if ( he == null || he.startingVertex == null ) {
                    break;
                }
                Vector3Dd p = transformToWorld(body, he.startingVertex.position);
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

                startPosition = e.leftHalf.startingVertex.position;
                endPosition = e.rightHalf.startingVertex.position;
                if ( startPosition != null && endPosition != null ) {
                    //--------------------------------------------------------
                    face1 = e.leftHalf.parentLoop.parentFace;
                    face2 = e.rightHalf.parentLoop.parentFace;
                    f1 = isFaceVisibleFromCameraTransformed(face1, body, camera) >= 0;
                    f2 = isFaceVisibleFromCameraTransformed(face2, body, camera) >= 0;

                    //--------------------------------------------------------
                    materialLine = new _AppelEdgeCache();
                    materialLine.setStart(transformToWorld(body, startPosition));
                    materialLine.setEnd(transformToWorld(body, endPosition));
                    materialLine.direction = materialLine.end.subtract(materialLine.start);
                    materialLine.ownerBody = body;
                    materialLine.leftFace = face1;
                    materialLine.rightFace = face2;
                    materialLine.edgeIndex = i;
                    if ( l > 0 &&
                         Vector3Dd.distance(prevEnd, materialLine.start) <
                             VSDK.EPSILON ) {
                        materialLine.onSequence = true;
                    }
                    else {
                        materialLine.onSequence = false;
                    }
                    if ( !f1 && !f2 ) {
                        // Totally hidden lines
                        materialLine.edgeType = _AppelEdgeCache.HIDDEN_LINE;
                    }
                    else if ( f1 && !f2 || !f1 && f2 ) {
                        // Contour lines
                        materialLine.edgeType = _AppelEdgeCache.CONTOUR_LINE;
                        if ( f1 ) {
                            materialLine.visibleEdgeForContourLine = face1;
                        }
                        else {
                            materialLine.visibleEdgeForContourLine = face2;
                        }
                        materialLine.visibleEdgeBody = body;
                        contourCache.add(materialLine);
                    }
                    else {
                        // Visible non contour lines
                        materialLine.edgeType = _AppelEdgeCache.VISIBLE_LINE;
                    }
                    cache.add(materialLine);
                    //--------------------------------------------------------
                    prevEnd = Vector3Dd.copyOf(materialLine.end);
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
        dump.edgeIndex = edge.edgeIndex;
        dump.edgeType = edge.edgeType;
        dump.edgeTypeName = edgeTypeName(edge.edgeType);
        dump.face1Id = edge.leftFace != null ? edge.leftFace.id : -1;
        dump.face2Id = edge.rightFace != null ? edge.rightFace.id : -1;
        dump.start = new Vector3Dd(edge.start);
        dump.end = new Vector3Dd(edge.end);
        return dump;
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
    private static final double[][] CLIP_PLANES = new double[][] {
        { 1.0, 0.0, 0.0, 1.0 },
        { -1.0, 0.0, 0.0, 1.0 },
        { 0.0, 1.0, 0.0, 1.0 },
        { 0.0, -1.0, 0.0, 1.0 },
        { 0.0, 0.0, 1.0, 1.0 },
        { 0.0, 0.0, -1.0, 1.0 }
    };

    private static double evaluateClipPlane(double[] plane, Vector4Dd point)
    {
        return plane[0] * point.x() + plane[1] * point.y() +
            plane[2] * point.z() + plane[3] * point.w();
    }

    private static Vector4Dd interpolate(Vector4Dd start,
                                         Vector4Dd end,
                                         double t)
    {
        return start.multiply(1.0 - t).add(end.multiply(t));
    }

    private static Vector4Dd[] clipLineToClipVolume(Vector4Dd start,
                                                    Vector4Dd end)
    {
        Vector4Dd clippedStart = start;
        Vector4Dd clippedEnd = end;

        for ( int i = 0; i < CLIP_PLANES.length; i++ ) {
            double[] plane = CLIP_PLANES[i];
            double d0 = evaluateClipPlane(plane, clippedStart);
            double d1 = evaluateClipPlane(plane, clippedEnd);

            if ( d0 < 0.0 && d1 < 0.0 ) {
                return null;
            }
            if ( d0 < 0.0 || d1 < 0.0 ) {
                double denominator = d0 - d1;
                if ( Math.abs(denominator) < VSDK.EPSILON ) {
                    return null;
                }
                double t = d0 / denominator;
                Vector4Dd intersection = interpolate(clippedStart, clippedEnd,
                    t);
                if ( d0 < 0.0 ) {
                    clippedStart = intersection;
                }
                else {
                    clippedEnd = intersection;
                }
            }
        }
        return new Vector4Dd[] { clippedStart, clippedEnd };
    }

    private static void addProjectedLine(Calligraphic2DBuffer lineSet,
                                         Vector3Dd point0,
                                         Vector3Dd point1,
                                         Camera camera)
    {
        Vector4Dd clip0 = camera.calculateProjectionMatrix().multiply(
            new Vector4Dd(point0));
        Vector4Dd clip1 = camera.calculateProjectionMatrix().multiply(
            new Vector4Dd(point1));
        Vector4Dd[] clipped = clipLineToClipVolume(clip0, clip1);
        if ( clipped == null ) {
            return;
        }

        Vector4Dd ndc0 = clipped[0].dividedByW();
        Vector4Dd ndc1 = clipped[1].dividedByW();
        lineSet.add2DLine(ndc0.x(), ndc0.y(), ndc1.x(), ndc1.y());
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
        ArrayList<_AppelEdgeSegment> segments)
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
            ray = ray.withOrigin(cl.start.subtract(cl.direction.multiply(3*VSDK.EPSILON)));
            ray = ray.withDirection(cl.direction);
            t0 = ray.getDirection().length() + 6*VSDK.EPSILON;
            ray = ray.withDirection(ray.getDirection().normalized());
            Intersection hit =
                Triangle.doIntersectionWithTriangle(ray, sp1a, sp1b, sp1c);
            if ( inEdge.edgeIndex == debugEdgeIndex && hit != null ) {
                debugSplit(inEdge.edgeIndex, "contour cl.edgeIndex=" +
                    cl.edgeIndex + " sweepHit t=" +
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
                sp2a = cl.start;
                sp2b = cl.end;
                plane = new InfinitePlane(sp2a, sp2b, sp2c);
                ray = ray.withOrigin(inEdge.start);
                ray = ray.withDirection(inEdge.direction.normalized());
                Ray planeHit = plane.doIntersectionFirstHit(ray);
                if ( planeHit == null ) {
                    debugSplit(inEdge.edgeIndex, "  cl=" + cl.edgeIndex +
                        " DISCARDED: edge/SP2 plane intersection null");
                    continue;
                }
                segment = new _AppelEdgeSegment();
                // Point PP2 lies on the current edge, so its parameter must
                // come from the edge/plane intersection rather than from the
                // contour line piercing the sweep triangle.
                segment.lineParameter = planeHit.getT() / inEdge.direction.length();
                if ( !isUnitInterval(segment.lineParameter) ) {
                    debugSplit(inEdge.edgeIndex, "  cl=" + cl.edgeIndex +
                        " DISCARDED: split t=" + String.format("%.5f",
                        segment.lineParameter) + " outside unit interval");
                    continue;
                }

                // A contour line crosses this edge in the image at parameter
                // segment.t, so the edge is split there: the quantitative
                // invisibility can only change where the edge crosses a contour.
                // Each resulting sub-segment is classified independently in
                // step 4 by its midpoint Q.I.
                debugSplit(inEdge.edgeIndex, "  cl=" + cl.edgeIndex +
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
            Vector3Dd a = transformToLocal(body, inLine.start);
            Vector3Dd b = transformToLocal(body, inLine.end);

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
        Calligraphic2DBuffer outVisibleLineSet,
        Calligraphic2DBuffer outHiddenLineSet,
        List <_AppelEdgeCache> contourCache)
    {
        ArrayList<_AppelEdgeSegment> segments;
        _AppelEdgeSegment segment;
        int i;

        if ( inLine.direction.length() < VSDK.EPSILON ) {
            return;
        }

        segments = new ArrayList<_AppelEdgeSegment>();
        segment = new _AppelEdgeSegment();
        segment.lineParameter = 0;
        segments.add(segment);
        addContourCrossings(inLine, inLine.start, inLine.end,
            inCamera.getPosition(), inCamera, contourCache, segments);
        addSolidPiercings(solids, breps, inLine, segments);
        segment = new _AppelEdgeSegment();
        segment.lineParameter = 1;
        segments.add(segment);
        sortAndMergeSegments(segments);

        for ( i = 0; i < segments.size()-1; i++ ) {
            double val1 = segments.get(i).lineParameter;
            double val2 = segments.get(i+1).lineParameter;
            Vector3Dd pos1 = inLine.start.add(inLine.direction.multiply(val1));
            Vector3Dd pos2 = inLine.start.add(inLine.direction.multiply(val2));
            Vector3Dd posx = inLine.start.add(inLine.direction.multiply((val1+val2)/2));

            if ( computeMidpointQuantitativeInvisibility(solids, inCamera,
                     posx) == 0 ) {
                addProjectedLine(outVisibleLineSet, pos1, pos2, inCamera);
            }
            else {
                addProjectedLine(outHiddenLineSet, pos1, pos2, inCamera);
            }
        }
    }

    private static void
    processLineToBeDrawn(
        List <SimpleBody> solids,
        _AppelEdgeCache inEdge,
        Camera inCamera,
        Calligraphic2DBuffer outVisibleContourLineSet,
        Calligraphic2DBuffer outVisibleNonContourLineSet,
        Calligraphic2DBuffer outHiddenLineSet,
        List <_AppelEdgeCache> contourCache,
        AppelEdgeDump edgeDump)
    {
        //- 1. Compute the sweep plane triangle ---------------------------
        // Defines plane "SP1" on figure [APPE1967].5.
        Vector3Dd sp1a, sp1b, sp1c;

        sp1a = inEdge.start;
        sp1b = inEdge.end;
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
            segments);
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
            pos1 = inEdge.start.add(inEdge.direction.multiply(val1));
            pos2 = inEdge.start.add(inEdge.direction.multiply(val2));
            Vector3Dd posx = inEdge.start.add(inEdge.direction.multiply((val1+val2)/2));

            int midpointQi = computeMidpointQuantitativeInvisibility(
                solids, inCamera, posx);

            if ( midpointQi == 0 ) {
                if ( inEdge.edgeType == _AppelEdgeCache.CONTOUR_LINE ) {
                    addProjectedLine(outVisibleContourLineSet, pos1, pos2,
                        inCamera);
                }
                else {
                    addProjectedLine(outVisibleNonContourLineSet, pos1, pos2,
                        inCamera);
                }
            }
            else {
                addProjectedLine(outHiddenLineSet, pos1, pos2, inCamera);
            }

            if ( edgeDump != null ) {
                AppelSegmentDump segmentDump = new AppelSegmentDump();
                segmentDump.tStart = val1;
                segmentDump.tEnd = val2;
                segmentDump.start = new Vector3Dd(pos1);
                segmentDump.end = new Vector3Dd(pos2);
                segmentDump.midpoint = new Vector3Dd(posx);
                segmentDump.midpointQuantitativeInvisibility = midpointQi;
                segmentDump.classification = midpointQi == 0 ? "visible" : "hidden";
                edgeDump.segments.add(segmentDump);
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

    private static void processFreeLineSets(
        List<SimpleBody> solids,
        List<PolyhedralBoundedSolid> breps,
        Camera inCamera,
        List<_AppelEdgeCache> contourCache,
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
                freeLine.direction = freeLine.end.subtract(freeLine.start);
                freeLine.edgeType = _AppelEdgeCache.VISIBLE_LINE;
                // Not an edge of a solid (nor selectable by debugEdgeIndex)
                freeLine.edgeIndex = FREE_LINE_EDGE_INDEX;
                processFreeLineToBeDrawn(solids, breps, freeLine, inCamera,
                    outVisibleFreeLineSets.get(i), outHiddenFreeLineSets.get(i),
                    contourCache);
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
        ArrayList <_AppelEdgeCache> cache;
        ArrayList <_AppelEdgeCache> contourCache;

        cache = new ArrayList <_AppelEdgeCache>();
        contourCache = new ArrayList <_AppelEdgeCache>();

        //-----------------------------------------------------------------
        ArrayList <SimpleBody> solids;
        ArrayList <PolyhedralBoundedSolid> breps;
        int i;

        solids = new ArrayList <SimpleBody>();
        breps = new ArrayList <PolyhedralBoundedSolid>();

        for ( i = 0; i < inSimpleBodyArray.size(); i++ ) {
            buildCache(solids, breps, inSimpleBodyArray.get(i), cache,
                contourCache, inCamera);
        }

        // Snapshot each solid's face planes and tolerance once: every edge below
        // issues many quantitative-invisibility samples against these unchanged
        // solids, so caching avoids recomputing each face plane per ray per
        // sample (the dominant cost on dense models such as the kurlanderBowl).
        for ( i = 0; i < solids.size(); i++ ) {
            Geometry geometry = solids.get(i).getGeometry();
            if ( geometry instanceof PolyhedralBoundedSolid ) {
                ((PolyhedralBoundedSolid) geometry).beginVisibilityQueries();
            }
        }

        //-----------------------------------------------------------------
        _AppelEdgeCache edge;
        AppelAlgorithmDump dump = new AppelAlgorithmDump();

        try {
        for ( i = 0; i < cache.size(); i++ ) {
            edge = cache.get(i);
            AppelEdgeDump edgeDump =
                collectDiagnostics ? createEdgeDump(edge) : null;
            // Every cached edge is resolved through the quantitative
            // invisibility test, including those whose two adjacent faces are
            // both back-facing (edgeType HIDDEN_LINE). Such an edge must NOT be
            // assumed hidden: the "both faces back-facing => invisible"
            // shortcut is only sound for convex bodies. On a concave solid
            // (e.g. the kurlanderBowl) a both-back-facing edge can be genuinely
            // visible, so its visibility is determined by QI like any other
            // line, consistent with [APPE1967] which makes no convexity
            // assumption.
            switch ( edge.edgeType ) {
              case _AppelEdgeCache.HIDDEN_LINE:
              case _AppelEdgeCache.CONTOUR_LINE:
              case _AppelEdgeCache.VISIBLE_LINE:
                processLineToBeDrawn(
                    solids,
                    edge, inCamera, outVisibleContourLineSet,
                    outVisibleNonContourLineSet, outHiddenLineSet,
                    contourCache, edgeDump);
                break;
              default: break;
            }
            if ( edgeDump != null ) {
                dump.edges.add(edgeDump);
            }
        }
        if ( inFreeLineSets != null ) {
            processFreeLineSets(solids, breps, inCamera, contourCache,
                inFreeLineSets, outVisibleFreeLineSets, outHiddenFreeLineSets);
        }
        }
        finally {
            for ( i = 0; i < solids.size(); i++ ) {
                Geometry geometry = solids.get(i).getGeometry();
                if ( geometry instanceof PolyhedralBoundedSolid ) {
                    ((PolyhedralBoundedSolid) geometry).endVisibilityQueries();
                }
            }
        }
        //-----------------------------------------------------------------
        //cache = null;
        //contourCache = null;
        return dump;
    }

}
