//= References:                                                             =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =

package vsdk.toolkit.render;

// Java basic classes
import java.util.ArrayList;

// VSDK classes
import vsdk.toolkit.common.VSDK;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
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
    @param out list receiving the primitives
    @param solid the solid
    @param quality the configuration
    */
    public static void paint(Gizmo3DDrawList out, PolyhedralBoundedSolid solid,
                             RendererConfiguration quality)
    {
        if ( out == null || solid == null || quality == null ) {
            return;
        }
        if ( quality.isWiresSet() ) {
            paintEdges(out, solid);
        }
        if ( quality.isPointsSet() ) {
            paintVertices(out, solid);
        }
        if ( quality.isNormalsSet() ) {
            paintVertexNormals(out, solid);
        }
        if ( quality.isBoundingVolumeSet() ) {
            BoundingBoxPainter.paintEdges(out, solid.getMinMax(),
                quality.getBoundingVolumeColor(), HIGHLIGHT_DEPTH_BIAS);
        }
        if ( quality.isSelectionCornersSet() ) {
            BoundingBoxPainter.paintSelectionCorners(out, solid.getMinMax(),
                HIGHLIGHT_DEPTH_BIAS);
        }
        paintDegenerateFaces(out, solid);
    }

    /**
    Adds the edges of the solid with both half edges, in their debug color.
    */
    public static void paintEdges(Gizmo3DDrawList out,
                                  PolyhedralBoundedSolid solid)
    {
        for ( int i = 0; i < solid.getEdgesList().size(); i++ ) {
            _PolyhedralBoundedSolidEdge edge = solid.getEdgesList().get(i);
            if ( edge.getRightHalf() == null || edge.getLeftHalf() == null ) {
                continue;
            }
            Vector3Dd start = edge.getRightHalf().getStartingVertex().getPosition();
            Vector3Dd end = edge.getLeftHalf().getStartingVertex().getPosition();
            if ( start == null || end == null ) {
                continue;
            }
            ColorRgb c = edge.getDebugColor();
            boolean white = c.r() >= 1 - VSDK.EPSILON &&
                c.g() >= 1 - VSDK.EPSILON && c.b() >= 1 - VSDK.EPSILON;
            out.addSegment(start, end, c,
                white ? EDGE_LINE_WIDTH : MARKED_EDGE_LINE_WIDTH,
                WIREFRAME_DEPTH_BIAS);
        }
    }

    /**
    Adds the vertices of the solid, in their debug color.
    */
    public static void paintVertices(Gizmo3DDrawList out,
                                     PolyhedralBoundedSolid solid)
    {
        for ( int i = 0; i < solid.getVerticesList().size(); i++ ) {
            _PolyhedralBoundedSolidVertex vertex = solid.getVerticesList().get(i);
            ColorRgb c = vertex.getDebugColor();
            boolean red = c.r() >= 1 - VSDK.EPSILON && c.g() <= VSDK.EPSILON &&
                c.b() <= VSDK.EPSILON;
            out.addPoint(vertex.getPosition(), c,
                red ? VERTEX_POINT_SIZE : MARKED_VERTEX_POINT_SIZE,
                POINTS_DEPTH_BIAS);
        }
    }

    /**
    Adds, for each vertex of each face with a containing plane, the normal
    of the face.
    */
    public static void paintVertexNormals(Gizmo3DDrawList out,
                                          PolyhedralBoundedSolid solid)
    {
        for ( int i = 0; i < solid.getPolygonsList().size(); i++ ) {
            _PolyhedralBoundedSolidFace face = solid.getPolygonsList().get(i);
            InfinitePlane plane = face.getContainingPlane();
            if ( plane == null ) {
                continue;
            }
            Vector3Dd normal = plane.getNormal().normalized();

            for ( int j = 0; j < face.getBoundariesList().size(); j++ ) {
                _PolyhedralBoundedSolidLoop loop = face.getBoundariesList().get(j);
                if ( loop == null || loop.getBoundaryStartHalfEdge() == null ) {
                    continue;
                }
                _PolyhedralBoundedSolidHalfEdge he = loop.getBoundaryStartHalfEdge();
                _PolyhedralBoundedSolidHalfEdge start = he;
                do {
                    he = he.next();
                    if ( he == null ) {
                        break;
                    }
                    Vector3Dd p = he.getStartingVertex().getPosition();
                    out.addSegment(
                        p.add(normal.multiply(NORMAL_LINE_LENGTH / 100.0)),
                        p.add(normal.multiply(NORMAL_LINE_LENGTH)),
                        NORMAL_COLOR, 1.0, HIGHLIGHT_DEPTH_BIAS);
                } while ( he != start );
            }
        }
    }

    /**
    @param face a face
    @return true if the face is drawn as its boundary instead of its surface
    (see `_PolyhedralBoundedSolidFaceValidator.isSurfaceDegenerate`)
    */
    public static boolean isDrawnAsBoundaryOnly(_PolyhedralBoundedSolidFace face)
    {
        return _PolyhedralBoundedSolidFaceValidator.isSurfaceDegenerate(face);
    }

    /**
    Adds the boundary of the faces drawn as boundary only (see
    `isDrawnAsBoundaryOnly`).
    */
    public static void paintDegenerateFaces(Gizmo3DDrawList out,
                                            PolyhedralBoundedSolid solid)
    {
        for ( int i = 0; i < solid.getPolygonsList().size(); i++ ) {
            _PolyhedralBoundedSolidFace face = solid.getPolygonsList().get(i);
            if ( isDrawnAsBoundaryOnly(face) ) {
                paintFaceBoundary(out, face);
            }
        }
    }

    /**
    Adds the segments of the loops of a face, as the boundary of a face
    drawn as boundary only.
    */
    public static void paintFaceBoundary(Gizmo3DDrawList out,
                                         _PolyhedralBoundedSolidFace face)
    {
        if ( face == null ) {
            return;
        }
        for ( int j = 0; j < face.getBoundariesList().size(); j++ ) {
            _PolyhedralBoundedSolidLoop loop = face.getBoundariesList().get(j);
            if ( loop == null || loop.getBoundaryStartHalfEdge() == null ) {
                continue;
            }
            _PolyhedralBoundedSolidHalfEdge he = loop.getBoundaryStartHalfEdge();
            _PolyhedralBoundedSolidHalfEdge start = he;
            do {
                _PolyhedralBoundedSolidHalfEdge next = he.next();
                if ( next == null ) {
                    break;
                }
                out.addSegment(he.getStartingVertex().getPosition(),
                    next.getStartingVertex().getPosition(), DEGENERATE_FACE_COLOR,
                    DEGENERATE_FACE_LINE_WIDTH, HIGHLIGHT_DEPTH_BIAS);
                he = next;
            } while ( he != start );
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
    @param out list receiving the segments
    @param solid the solid
    @param faceIndex index of the only face to add (`SELECTED_FACE_LINE_WIDTH`
    pixels wide), or -1 for all of them (`FACE_LINE_WIDTH` pixels wide);
    nothing is added for less than -1
    */
    public static void paintFaceBoundaries(Gizmo3DDrawList out,
                                           PolyhedralBoundedSolid solid,
                                           int faceIndex)
    {
        if ( solid == null || solid.getPolygonsList() == null ||
             faceIndex < -1 ) {
            return;
        }
        for ( int i = 0; i < solid.getPolygonsList().size(); i++ ) {
            if ( faceIndex > -1 && i != faceIndex ) {
                continue;
            }
            _PolyhedralBoundedSolidFace face = solid.getPolygonsList().get(i);
            double width = (i == faceIndex) ? SELECTED_FACE_LINE_WIDTH :
                FACE_LINE_WIDTH;
            ColorRgb color = colorForFaceIndex(i);

            for ( int j = 0; j < face.getBoundariesList().size(); j++ ) {
                _PolyhedralBoundedSolidLoop loop = face.getBoundariesList().get(j);
                if ( loop == null || loop.getBoundaryStartHalfEdge() == null ) {
                    continue;
                }
                _PolyhedralBoundedSolidHalfEdge he = loop.getBoundaryStartHalfEdge();
                _PolyhedralBoundedSolidHalfEdge start = he;
                do {
                    _PolyhedralBoundedSolidHalfEdge next = he.next();
                    if ( next == null ) {
                        break;
                    }
                    addHalfEdgeArrow(out, he, next, j == 0 ? 1.0 : -1.0,
                        color, width);
                    he = next;
                } while ( he != start );
            }
        }
    }

    /**
    Adds the arrow from the start of a half edge to the start of the next
    one, curved over the plane of the half edge and the next two vertices
    (or of the face, when those are aligned); a straight segment when there
    is no such plane.
    */
    private static void addHalfEdgeArrow(Gizmo3DDrawList out,
                                         _PolyhedralBoundedSolidHalfEdge he,
                                         _PolyhedralBoundedSolidHalfEdge next,
                                         double invert, ColorRgb color,
                                         double width)
    {
        if ( he.getStartingVertex() == null || next.getStartingVertex() == null ) {
            return;
        }
        Vector3Dd startPoint = he.getStartingVertex().getPosition();
        Vector3Dd endPoint = next.getStartingVertex().getPosition();
        _PolyhedralBoundedSolidHalfEdge nextNext = next.next();

        if ( nextNext == null || nextNext.getStartingVertex() == null ) {
            out.addSegment(startPoint, endPoint, color, width,
                HIGHLIGHT_DEPTH_BIAS);
            return;
        }
        Vector3Dd thirdPoint = nextNext.getStartingVertex().getPosition();
        Vector3Dd a = endPoint.subtract(startPoint);
        Vector3Dd b = thirdPoint.subtract(startPoint);
        if ( a.length() <= VSDK.EPSILON || b.length() <= VSDK.EPSILON ) {
            out.addSegment(startPoint, endPoint, color, width,
                HIGHLIGHT_DEPTH_BIAS);
            return;
        }

        Vector3Dd planeNormal = a.normalized().crossProduct(b.normalized());
        if ( planeNormal.length() <= VSDK.EPSILON ) {
            InfinitePlane containingPlane = he.getParentLoop() != null &&
                he.getParentLoop().getParentFace() != null
                ? he.getParentLoop().getParentFace().getContainingPlane()
                : null;
            if ( containingPlane == null ||
                 containingPlane.getNormal().length() <= VSDK.EPSILON ) {
                out.addSegment(startPoint, endPoint, color, width,
                    HIGHLIGHT_DEPTH_BIAS);
                return;
            }
            planeNormal = containingPlane.getNormal();
        }

        ArrayList<Vector3Dd> segments = CurvedArrowOverPlaneBuilder.buildSegments(
            startPoint, endPoint, planeNormal.normalized(), invert,
            EDGE_ARROW_SIZE, EDGE_ARROW_CURVE_OFFSET);

        for ( int i = 0; i + 1 < segments.size(); i += 2 ) {
            out.addSegment(segments.get(i), segments.get(i + 1), color, width,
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
    @param out list receiving the primitives
    @param solid the solid
    @param camera the camera, or null
    @param edgeIndex index of the only edge to add, or -1 for all of them;
    nothing is added for less than -1
    */
    public static void paintEdgeVisibility(Gizmo3DDrawList out,
                                           PolyhedralBoundedSolid solid,
                                           Camera camera, int edgeIndex)
    {
        for ( int i = 0; edgeIndex >= -1 && i < solid.getEdgesList().size();
              i++ ) {
            if ( i != edgeIndex && edgeIndex > -1 ) {
                continue;
            }

            _PolyhedralBoundedSolidEdge edge = solid.getEdgesList().get(i);
            if ( edge.getLeftHalf() == null || edge.getRightHalf() == null ) {
                continue;
            }
            Vector3Dd start = edge.getRightHalf().getStartingVertex().getPosition();
            Vector3Dd end = edge.getLeftHalf().getStartingVertex().getPosition();
            if ( start == null || end == null ) {
                continue;
            }
            _PolyhedralBoundedSolidFace face1 = edge.getLeftHalf().getParentLoop().getParentFace();
            _PolyhedralBoundedSolidFace face2 = edge.getRightHalf().getParentLoop().getParentFace();

            ColorRgb color = VISIBLE_EDGE_COLOR;
            double width = VISIBLE_EDGE_LINE_WIDTH;
            boolean visible = true;
            if ( camera != null ) {
                boolean f1 = HiddenLineRenderer.isFaceVisibleFromCamera(face1,
                    camera) >= 0;
                boolean f2 = HiddenLineRenderer.isFaceVisibleFromCamera(face2,
                    camera) >= 0;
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
            out.addSegment(start, end, color, width, HIGHLIGHT_DEPTH_BIAS);

            if ( edgeIndex > -1 && camera != null ) {
                Vector3Dd middle = start.add(end).multiply(0.5);
                Vector3Dd n1 = face1.getContainingPlane().getNormal();
                Vector3Dd n2 = face2.getContainingPlane().getNormal();
                out.addSegment(middle,
                    middle.add(n1.multiply(EDGE_FACE_NORMAL_LENGTH)),
                    EDGE_FACE1_NORMAL_COLOR, 1.0, HIGHLIGHT_DEPTH_BIAS);
                out.addSegment(middle,
                    middle.add(n2.multiply(EDGE_FACE_NORMAL_LENGTH)),
                    EDGE_FACE2_NORMAL_COLOR, 1.0, HIGHLIGHT_DEPTH_BIAS);

                Vector3Dd d = end.subtract(start);
                double length = d.length();
                if ( visible && length > VSDK.EPSILON ) {
                    d = d.normalized();
                    for ( double t = VSDK.EPSILON; t < length;
                          t += (length / EDGE_SAMPLES) ) {
                        Vector3Dd p = start.add(d.multiply(t));
                        int qi = solid.computeQuantitativeInvisibility(
                            camera.getPosition(), p);
                        if ( qi == 0 ) {
                            out.addPoint(p, VISIBLE_SAMPLE_COLOR,
                                VISIBLE_SAMPLE_SIZE, HIGHLIGHT_DEPTH_BIAS);
                        }
                        else {
                            out.addPoint(p, HIDDEN_SAMPLE_COLOR,
                                HIDDEN_SAMPLE_SIZE, HIGHLIGHT_DEPTH_BIAS);
                        }
                    }
                }
            }
        }
    }
}
