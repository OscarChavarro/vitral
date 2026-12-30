//= References:                                                             =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =

package vsdk.toolkit.render;

// Java basic classes
import java.util.ArrayList;

// VSDK classes
import vsdk.toolkit.common.VSDK;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.geometry.geometricProcessing.polyhedralBoundedSolidOperators._PolyhedralBoundedSolidFaceValidator;
import vsdk.toolkit.environment.geometry.surface.InfinitePlane;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolid;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidEdge;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidFace;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidHalfEdge;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidLoop;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidVertex;
import vsdk.toolkit.environment.material.RendererConfiguration;
import vsdk.toolkit.render.gizmo.Gizmo3DDrawList;
import vsdk.toolkit.render.hiddenLine.HiddenLineRenderer;

/**
Line and point presentations of a `PolyhedralBoundedSolid` used to inspect
and debug it, shared by every adapter that draws them (they only walk the
`Gizmo3DDrawList` built here), in the space of the solid:

- `paintEdges`: its edges, in their debug color, `EDGE_LINE_WIDTH` pixels
  wide (`MARKED_EDGE_LINE_WIDTH` when the debug color is not white).
- `paintVertices`: its vertices, in their debug color, of
  `VERTEX_POINT_SIZE` pixels (`MARKED_VERTEX_POINT_SIZE` when the debug
  color is not red).
- `paintVertexNormals`: at each vertex of each face, a segment along the
  normal of the face, from `NORMAL_LINE_LENGTH / 100` to
  `NORMAL_LINE_LENGTH`, in `NORMAL_COLOR`.
- `paintDegenerateFaces`: the boundary of the faces that are not a valid
  planar surface (see `_PolyhedralBoundedSolidFaceValidator`), drawn
  instead of their surface, `DEGENERATE_FACE_LINE_WIDTH` pixels wide in
  `DEGENERATE_FACE_COLOR`.
- `paintFaceBoundaries`: the half edges of the loops of a face (or of all
  of them) as arrows curved over the plane of the face (see
  `CurvedArrowOverPlaneBuilder`), counterclockwise for the outer loop and
  clockwise for the holes, in the color of the face (`colorForFaceIndex`).
- `paintEdgeVisibility`: the edges classified as seen from a camera
  (hidden, contour or visible) and, for one edge, the normals of its faces
  and samples of its quantitative invisibility.
- `paint`: the overlays a `RendererConfiguration` asks for over the
  surfaces (edges, vertices, normals, bounding volume and selection
  corners) and the degenerate faces, always.

Wires are pushed towards the viewer by `WIREFRAME_DEPTH_BIAS`, the points by
`POINTS_DEPTH_BIAS`, and the other marks by `HIGHLIGHT_DEPTH_BIAS`.
*/
public final class PolyhedralBoundedSolidDebugPainter
{
    public static final double WIREFRAME_DEPTH_BIAS = -1.0e-4;
    public static final double POINTS_DEPTH_BIAS = -2.0e-4;
    public static final double HIGHLIGHT_DEPTH_BIAS = -3.0e-4;
    public static final double EDGE_LINE_WIDTH = 1.0;
    public static final double MARKED_EDGE_LINE_WIDTH = 6.0;
    public static final double VERTEX_POINT_SIZE = 5.0;
    public static final double MARKED_VERTEX_POINT_SIZE = 15.0;
    public static final double NORMAL_LINE_LENGTH = 0.2;
    public static final ColorRgb NORMAL_COLOR = new ColorRgb(1, 1, 0);
    public static final double DEGENERATE_FACE_LINE_WIDTH = 5.0;
    public static final ColorRgb DEGENERATE_FACE_COLOR = new ColorRgb(1, 1, 0);
    public static final double SELECTED_FACE_LINE_WIDTH = 2.0;
    public static final double FACE_LINE_WIDTH = 1.0;
    public static final double EDGE_ARROW_SIZE = 0.5;
    public static final double EDGE_ARROW_CURVE_OFFSET = 0.1;
    public static final ColorRgb HIDDEN_EDGE_COLOR = new ColorRgb(0, 0, 0);
    public static final double HIDDEN_EDGE_LINE_WIDTH = 1.0;
    public static final ColorRgb CONTOUR_EDGE_COLOR = new ColorRgb(1, 0, 0);
    public static final double CONTOUR_EDGE_LINE_WIDTH = 4.0;
    public static final ColorRgb VISIBLE_EDGE_COLOR = new ColorRgb(0.8, 0, 0);
    public static final double VISIBLE_EDGE_LINE_WIDTH = 2.0;
    /// Length of the normals of the two faces of an edge, at its middle
    public static final double EDGE_FACE_NORMAL_LENGTH = 0.1;
    public static final ColorRgb EDGE_FACE1_NORMAL_COLOR = new ColorRgb(1, 1, 0);
    public static final ColorRgb EDGE_FACE2_NORMAL_COLOR = new ColorRgb(0, 1, 1);
    /// Samples of the quantitative invisibility along an edge
    public static final int EDGE_SAMPLES = 20;
    public static final ColorRgb VISIBLE_SAMPLE_COLOR = new ColorRgb(0, 1, 0);
    public static final double VISIBLE_SAMPLE_SIZE = 4.0;
    public static final ColorRgb HIDDEN_SAMPLE_COLOR = new ColorRgb(0, 0, 1);
    public static final double HIDDEN_SAMPLE_SIZE = 2.0;

    private PolyhedralBoundedSolidDebugPainter()
    {
    }

    /**
    Adds the overlays asked for by a configuration, in this order: edges
    (wires), vertices (points), normals, bounding volume (in its configured
    color), selection corners, and the degenerate faces (always).
    @param outRef list receiving the primitives
    @param solidRef the solid
    @param qualityRef the configuration
    */
    /// BORROW: `outRef`, `solidRef`, `qualityRef`: valid during the call.
    public static void paint(Gizmo3DDrawList outRef, PolyhedralBoundedSolid solidRef,
                             RendererConfiguration qualityRef)
    {
        if ( outRef == null || solidRef == null || qualityRef == null ) {
            return;
        }
        if ( qualityRef.isWiresSet() ) {
            paintEdges(outRef, solidRef);
        }
        if ( qualityRef.isPointsSet() ) {
            paintVertices(outRef, solidRef);
        }
        if ( qualityRef.isNormalsSet() ) {
            paintVertexNormals(outRef, solidRef);
        }
        if ( qualityRef.isBoundingVolumeSet() ) {
            BoundingBoxPainter.paintEdges(outRef, solidRef.getMinMax(),
                qualityRef.getBoundingVolumeColor(), HIGHLIGHT_DEPTH_BIAS);
        }
        if ( qualityRef.isSelectionCornersSet() ) {
            BoundingBoxPainter.paintSelectionCorners(outRef, solidRef.getMinMax(),
                HIGHLIGHT_DEPTH_BIAS);
        }
        paintDegenerateFaces(outRef, solidRef);
    }

    /**
    Adds the edges of the solid with both half edges, in their debug color.
    */
    /// BORROW: `outRef`, `solidRef`: valid during the call.
    public static void paintEdges(Gizmo3DDrawList outRef,
                                  PolyhedralBoundedSolid solidRef)
    {
        for ( int i = 0; i < solidRef.getEdgesList().size(); i++ ) {
            /// BORROW: result of `CircularArrayList.get`; valid in this method.
            _PolyhedralBoundedSolidEdge edgeRef = solidRef.getEdgesList().get(i);
            if ( edgeRef.getRightHalf() == null || edgeRef.getLeftHalf() == null ) {
                continue;
            }
            Vector3Dd start = edgeRef.getRightHalf().getStartingVertex().getPosition();
            Vector3Dd end = edgeRef.getLeftHalf().getStartingVertex().getPosition();
            if ( start == null || end == null ) {
                continue;
            }
            ColorRgb c = edgeRef.getDebugColor();
            boolean white = c.r() >= 1 - VSDK.EPSILON &&
                c.g() >= 1 - VSDK.EPSILON && c.b() >= 1 - VSDK.EPSILON;
            outRef.addSegment(start, end, c,
                white ? EDGE_LINE_WIDTH : MARKED_EDGE_LINE_WIDTH,
                WIREFRAME_DEPTH_BIAS);
        }
    }

    /**
    Adds the vertices of the solid, in their debug color.
    */
    /// BORROW: `outRef`, `solidRef`: valid during the call.
    public static void paintVertices(Gizmo3DDrawList outRef,
                                     PolyhedralBoundedSolid solidRef)
    {
        for ( int i = 0; i < solidRef.getVerticesList().size(); i++ ) {
            /// BORROW: result of `CircularArrayList.get`; valid in this method.
            _PolyhedralBoundedSolidVertex vertexRef = solidRef.getVerticesList().get(i);
            ColorRgb c = vertexRef.getDebugColor();
            boolean red = c.r() >= 1 - VSDK.EPSILON && c.g() <= VSDK.EPSILON &&
                c.b() <= VSDK.EPSILON;
            outRef.addPoint(vertexRef.getPosition(), c,
                red ? VERTEX_POINT_SIZE : MARKED_VERTEX_POINT_SIZE,
                POINTS_DEPTH_BIAS);
        }
    }

    /**
    Adds, for each vertex of each face with a containing plane, the normal
    of the face.
    */
    /// BORROW: `outRef`, `solidRef`: valid during the call.
    public static void paintVertexNormals(Gizmo3DDrawList outRef,
                                          PolyhedralBoundedSolid solidRef)
    {
        for ( int i = 0; i < solidRef.getPolygonsList().size(); i++ ) {
            /// BORROW: result of `CircularArrayList.get`; valid in this method.
            _PolyhedralBoundedSolidFace faceRef = solidRef.getPolygonsList().get(i);
            /// OWN: used only in this method; released at its end.
            InfinitePlane plane = faceRef.getContainingPlane();
            if ( plane == null ) {
                continue;
            }
            Vector3Dd normal = plane.getNormal().normalized();

            for ( int j = 0; j < faceRef.getBoundariesList().size(); j++ ) {
                /// BORROW: result of `CircularArrayList.get`; valid in this method.
                _PolyhedralBoundedSolidLoop loopRef = faceRef.getBoundariesList().get(j);
                if ( loopRef == null || loopRef.getBoundaryStartHalfEdge() == null ) {
                    continue;
                }
                /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.next`, result of
                /// `_PolyhedralBoundedSolidLoop.getBoundaryStartHalfEdge`; valid in this method.
                _PolyhedralBoundedSolidHalfEdge heRef = loopRef.getBoundaryStartHalfEdge();
                /// BORROW: `heRef`; valid in this method.
                _PolyhedralBoundedSolidHalfEdge startRef = heRef;
                do {
                    heRef = heRef.next();
                    if ( heRef == null ) {
                        break;
                    }
                    Vector3Dd p = heRef.getStartingVertex().getPosition();
                    outRef.addSegment(
                        p.add(normal.multiply(NORMAL_LINE_LENGTH / 100.0)),
                        p.add(normal.multiply(NORMAL_LINE_LENGTH)),
                        NORMAL_COLOR, 1.0, HIGHLIGHT_DEPTH_BIAS);
                } while ( heRef != startRef );
            }
        }
    }

    /**
    @param faceRef a face
    @return true if the face is drawn as its boundary instead of its surface
    (see `_PolyhedralBoundedSolidFaceValidator.isSurfaceDegenerate`)
    */
    /// BORROW: `faceRef`: valid during the call.
    public static boolean isDrawnAsBoundaryOnly(_PolyhedralBoundedSolidFace faceRef)
    {
        return _PolyhedralBoundedSolidFaceValidator.isSurfaceDegenerate(faceRef);
    }

    /**
    Adds the boundary of the faces drawn as boundary only (see
    `isDrawnAsBoundaryOnly`).
    */
    /// BORROW: `outRef`, `solidRef`: valid during the call.
    public static void paintDegenerateFaces(Gizmo3DDrawList outRef,
                                            PolyhedralBoundedSolid solidRef)
    {
        for ( int i = 0; i < solidRef.getPolygonsList().size(); i++ ) {
            /// BORROW: result of `CircularArrayList.get`; valid in this method.
            _PolyhedralBoundedSolidFace faceRef = solidRef.getPolygonsList().get(i);
            if ( isDrawnAsBoundaryOnly(faceRef) ) {
                paintFaceBoundary(outRef, faceRef);
            }
        }
    }

    /**
    Adds the segments of the loops of a face, as the boundary of a face
    drawn as boundary only.
    */
    /// BORROW: `outRef`, `faceRef`: valid during the call.
    public static void paintFaceBoundary(Gizmo3DDrawList outRef,
                                         _PolyhedralBoundedSolidFace faceRef)
    {
        if ( faceRef == null ) {
            return;
        }
        for ( int j = 0; j < faceRef.getBoundariesList().size(); j++ ) {
            /// BORROW: result of `CircularArrayList.get`; valid in this method.
            _PolyhedralBoundedSolidLoop loopRef = faceRef.getBoundariesList().get(j);
            if ( loopRef == null || loopRef.getBoundaryStartHalfEdge() == null ) {
                continue;
            }
            /// BORROW: `nextRef`, result of `_PolyhedralBoundedSolidLoop.getBoundaryStartHalfEdge`;
            /// valid in this method.
            _PolyhedralBoundedSolidHalfEdge heRef = loopRef.getBoundaryStartHalfEdge();
            /// BORROW: `heRef`; valid in this method.
            _PolyhedralBoundedSolidHalfEdge startRef = heRef;
            do {
                /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.next`; valid in this method.
                _PolyhedralBoundedSolidHalfEdge nextRef = heRef.next();
                if ( nextRef == null ) {
                    break;
                }
                outRef.addSegment(heRef.getStartingVertex().getPosition(),
                    nextRef.getStartingVertex().getPosition(), DEGENERATE_FACE_COLOR,
                    DEGENERATE_FACE_LINE_WIDTH, HIGHLIGHT_DEPTH_BIAS);
                heRef = nextRef;
            } while ( heRef != startRef );
        }
    }

    /**
    @param index index of a face in the solid
    @return the color of its boundary in `paintFaceBoundaries`, one of 8
    */
    public static ColorRgb colorForFaceIndex(int index)
    {
        switch ( index % 8 ) {
          case 0: return new ColorRgb(1, 0, 0);
          case 1: return new ColorRgb(0, 1, 0);
          case 2: return new ColorRgb(0, 0, 1);
          case 3: return new ColorRgb(0, 1, 1);
          case 4: return new ColorRgb(1, 0, 1);
          case 5: return new ColorRgb(0.5, 0, 0);
          case 6: return new ColorRgb(0, 0.5, 0);
          default: return new ColorRgb(0.6, 0.5, 0.4);
        }
    }

    /**
    Adds the half edges of the faces as curved arrows.
    @param outRef list receiving the segments
    @param solidRef the solid
    @param faceIndex index of the only face to add (`SELECTED_FACE_LINE_WIDTH`
    pixels wide), or -1 for all of them (`FACE_LINE_WIDTH` pixels wide);
    nothing is added for less than -1
    */
    /// BORROW: `outRef`, `solidRef`: valid during the call.
    public static void paintFaceBoundaries(Gizmo3DDrawList outRef,
                                           PolyhedralBoundedSolid solidRef,
                                           int faceIndex)
    {
        if ( solidRef == null || solidRef.getPolygonsList() == null ||
             faceIndex < -1 ) {
            return;
        }
        for ( int i = 0; i < solidRef.getPolygonsList().size(); i++ ) {
            if ( faceIndex > -1 && i != faceIndex ) {
                continue;
            }
            /// BORROW: result of `CircularArrayList.get`; valid in this method.
            _PolyhedralBoundedSolidFace faceRef = solidRef.getPolygonsList().get(i);
            double width = (i == faceIndex) ? SELECTED_FACE_LINE_WIDTH :
                FACE_LINE_WIDTH;
            ColorRgb color = colorForFaceIndex(i);

            for ( int j = 0; j < faceRef.getBoundariesList().size(); j++ ) {
                /// BORROW: result of `CircularArrayList.get`; valid in this method.
                _PolyhedralBoundedSolidLoop loopRef = faceRef.getBoundariesList().get(j);
                if ( loopRef == null || loopRef.getBoundaryStartHalfEdge() == null ) {
                    continue;
                }
                /// BORROW: `nextRef`, result of
                /// `_PolyhedralBoundedSolidLoop.getBoundaryStartHalfEdge`; valid in this method.
                _PolyhedralBoundedSolidHalfEdge heRef = loopRef.getBoundaryStartHalfEdge();
                /// BORROW: `heRef`; valid in this method.
                _PolyhedralBoundedSolidHalfEdge startRef = heRef;
                do {
                    /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.next`; valid in this
                    /// method.
                    _PolyhedralBoundedSolidHalfEdge nextRef = heRef.next();
                    if ( nextRef == null ) {
                        break;
                    }
                    addHalfEdgeArrow(outRef, heRef, nextRef, j == 0 ? 1.0 : -1.0,
                        color, width);
                    heRef = nextRef;
                } while ( heRef != startRef );
            }
        }
    }

    /**
    Adds the arrow from the start of a half edge to the start of the next
    one, curved over the plane of the half edge and the next two vertices
    (or of the face, when those are aligned); a straight segment when there
    is no such plane.
    */
    /// BORROW: `outRef`, `heRef`, `nextRef`: valid during the call.
    private static void addHalfEdgeArrow(Gizmo3DDrawList outRef,
                                         _PolyhedralBoundedSolidHalfEdge heRef,
                                         _PolyhedralBoundedSolidHalfEdge nextRef,
                                         double invert, ColorRgb color,
                                         double width)
    {
        if ( heRef.getStartingVertex() == null || nextRef.getStartingVertex() == null ) {
            return;
        }
        Vector3Dd startPoint = heRef.getStartingVertex().getPosition();
        Vector3Dd endPoint = nextRef.getStartingVertex().getPosition();
        /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.next`; valid in this method.
        _PolyhedralBoundedSolidHalfEdge nextNextRef = nextRef.next();

        if ( nextNextRef == null || nextNextRef.getStartingVertex() == null ) {
            outRef.addSegment(startPoint, endPoint, color, width,
                HIGHLIGHT_DEPTH_BIAS);
            return;
        }
        Vector3Dd thirdPoint = nextNextRef.getStartingVertex().getPosition();
        Vector3Dd a = endPoint.subtract(startPoint);
        Vector3Dd b = thirdPoint.subtract(startPoint);
        if ( a.length() <= VSDK.EPSILON || b.length() <= VSDK.EPSILON ) {
            outRef.addSegment(startPoint, endPoint, color, width,
                HIGHLIGHT_DEPTH_BIAS);
            return;
        }

        Vector3Dd planeNormal = a.normalized().crossProduct(b.normalized());
        if ( planeNormal.length() <= VSDK.EPSILON ) {
            /// OWN: used only in this method; released at its end.
            InfinitePlane containingPlane = heRef.getParentLoop() != null &&
                heRef.getParentLoop().getParentFace() != null
                ? heRef.getParentLoop().getParentFace().getContainingPlane()
                : null;
            if ( containingPlane == null ||
                 containingPlane.getNormal().length() <= VSDK.EPSILON ) {
                outRef.addSegment(startPoint, endPoint, color, width,
                    HIGHLIGHT_DEPTH_BIAS);
                return;
            }
            planeNormal = containingPlane.getNormal();
        }

        ArrayList<Vector3Dd> segments = CurvedArrowOverPlaneBuilder.buildSegments(
            startPoint, endPoint, planeNormal.normalized(), invert,
            EDGE_ARROW_SIZE, EDGE_ARROW_CURVE_OFFSET);

        for ( int i = 0; i + 1 < segments.size(); i += 2 ) {
            outRef.addSegment(segments.get(i), segments.get(i + 1), color, width,
                HIGHLIGHT_DEPTH_BIAS);
        }
    }

    /**
    Adds the edges classified as seen from a camera: hidden (both faces
    away from the camera) in `HIDDEN_EDGE_COLOR`, contour (one face away) in
    `CONTOUR_EDGE_COLOR` and visible in `VISIBLE_EDGE_COLOR` (also when
    there is no camera). For one edge seen from a camera, also the normals of
    its two faces at its middle and, if it is not hidden, `EDGE_SAMPLES`
    samples along it, `VISIBLE_SAMPLE_COLOR` where its quantitative
    invisibility is 0 and `HIDDEN_SAMPLE_COLOR` elsewhere.
    @param outRef list receiving the primitives
    @param solidRef the solid
    @param cameraRef the camera, or null
    @param edgeIndex index of the only edge to add, or -1 for all of them;
    nothing is added for less than -1
    */
    /// BORROW: `outRef`, `solidRef`, `cameraRef`: valid during the call.
    public static void paintEdgeVisibility(Gizmo3DDrawList outRef,
                                           PolyhedralBoundedSolid solidRef,
                                           Camera cameraRef, int edgeIndex)
    {
        for ( int i = 0; edgeIndex >= -1 && i < solidRef.getEdgesList().size();
              i++ ) {
            if ( i != edgeIndex && edgeIndex > -1 ) {
                continue;
            }

            /// BORROW: result of `CircularArrayList.get`; valid in this method.
            _PolyhedralBoundedSolidEdge edgeRef = solidRef.getEdgesList().get(i);
            if ( edgeRef.getLeftHalf() == null || edgeRef.getRightHalf() == null ) {
                continue;
            }
            Vector3Dd start = edgeRef.getRightHalf().getStartingVertex().getPosition();
            Vector3Dd end = edgeRef.getLeftHalf().getStartingVertex().getPosition();
            if ( start == null || end == null ) {
                continue;
            }
            /// BORROW: result of `_PolyhedralBoundedSolidLoop.getParentFace`; valid in this method.
            _PolyhedralBoundedSolidFace face1Ref = edgeRef.getLeftHalf().getParentLoop().getParentFace();
            /// BORROW: result of `_PolyhedralBoundedSolidLoop.getParentFace`; valid in this method.
            _PolyhedralBoundedSolidFace face2Ref = edgeRef.getRightHalf().getParentLoop().getParentFace();

            ColorRgb color = VISIBLE_EDGE_COLOR;
            double width = VISIBLE_EDGE_LINE_WIDTH;
            boolean visible = true;
            if ( cameraRef != null ) {
                boolean f1 = HiddenLineRenderer.isFaceVisibleFromCamera(face1Ref,
                    cameraRef) >= 0;
                boolean f2 = HiddenLineRenderer.isFaceVisibleFromCamera(face2Ref,
                    cameraRef) >= 0;
                if ( !f1 && !f2 ) {
                    color = HIDDEN_EDGE_COLOR;
                    width = HIDDEN_EDGE_LINE_WIDTH;
                    visible = false;
                }
                else if ( f1 != f2 ) {
                    color = CONTOUR_EDGE_COLOR;
                    width = CONTOUR_EDGE_LINE_WIDTH;
                }
            }
            outRef.addSegment(start, end, color, width, HIGHLIGHT_DEPTH_BIAS);

            if ( edgeIndex > -1 && cameraRef != null ) {
                Vector3Dd middle = start.add(end).multiply(0.5);
                Vector3Dd n1 = face1Ref.getContainingPlane().getNormal();
                Vector3Dd n2 = face2Ref.getContainingPlane().getNormal();
                outRef.addSegment(middle,
                    middle.add(n1.multiply(EDGE_FACE_NORMAL_LENGTH)),
                    EDGE_FACE1_NORMAL_COLOR, 1.0, HIGHLIGHT_DEPTH_BIAS);
                outRef.addSegment(middle,
                    middle.add(n2.multiply(EDGE_FACE_NORMAL_LENGTH)),
                    EDGE_FACE2_NORMAL_COLOR, 1.0, HIGHLIGHT_DEPTH_BIAS);

                Vector3Dd d = end.subtract(start);
                double length = d.length();
                if ( visible && length > VSDK.EPSILON ) {
                    d = d.normalized();
                    for ( double t = VSDK.EPSILON; t < length;
                          t += (length / EDGE_SAMPLES) ) {
                        Vector3Dd p = start.add(d.multiply(t));
                        int qi = solidRef.computeQuantitativeInvisibility(
                            cameraRef.getPosition(), p);
                        if ( qi == 0 ) {
                            outRef.addPoint(p, VISIBLE_SAMPLE_COLOR,
                                VISIBLE_SAMPLE_SIZE, HIGHLIGHT_DEPTH_BIAS);
                        }
                        else {
                            outRef.addPoint(p, HIDDEN_SAMPLE_COLOR,
                                HIDDEN_SAMPLE_SIZE, HIGHLIGHT_DEPTH_BIAS);
                        }
                    }
                }
            }
        }
    }
}
