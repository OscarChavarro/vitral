//= References:                                                             =
//= [APPE1967] Appel, Arthur. "The notion of quantitative invisibility and  =
//=          the machine rendering of solids". Proceedings, ACM National    =
//=          meeting 1967.                                                  =
//= [FOLE1992] Foley, vanDam, Feiner, Hughes. "Computer Graphics,          =
//=          principles and practice" - second edition, Addison Wesley,     =
//=          1992.                                                          =

package vsdk.toolkit.render.gizmo;

import java.util.ArrayList;
import java.util.List;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.mathCore.linealAlgebra.Vector4Dd;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.geometry.volume.Tube;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolid;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidFace;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidHalfEdge;
import vsdk.toolkit.environment.scene.SimpleBody;
import vsdk.toolkit.gui.gizmo.CameraControlGizmo;
import vsdk.toolkit.gui.viewport.ViewportElementScaler;
import vsdk.toolkit.media.calligraphic.Calligraphic2DBuffer;
import vsdk.toolkit.render.hiddenLine.HiddenLineRenderer;

/**
Presents a `CameraControlGizmo` (a ViewCube) as 2D primitives of a
`Gizmo2DDrawList`, for drawing surfaces without a 3D API, in the HUD area of
the gizmo:
  - The edges of its 27 parts (26 boxes and the compass tube), as boundary
    representations, with the hidden lines removed by the algorithm of Appel
    [APPE1967] (`HiddenLineRenderer.executeAppelAlgorithm`), seen from the
    HUD camera of the gizmo. Only the visible lines are presented (contours
    thicker), as overlay lines, so they are exact.
  - Under them, the faces of the parts that face the viewer, filled with the
    color of each part (the highlight of the region under the cursor, and
    the translucency of an inactive gizmo), sorted with the painter's
    algorithm [FOLE1992].15.5.
  - Over everything, the labels of the faces of the cube that face the
    viewer.

The boundary representations are exported once, and the lines are kept
while the orientation and size of the gizmo do not change, as the hidden
line removal is the expensive part.

Use one painter (and one draw list) for each gizmo, and draw that list after
the one of the other gizmos, as the HUD is over everything.
*/
public class CameraControlGizmo2DPainter
{
    private static final int COMPASS_SLICES = CameraControlGizmo.COMPASS_SLICES;
    private static final int BASE_LABEL_FONT_SIZE = 9;
    private static final double MIN_LABEL_VISIBILITY = 0.3;

    /// BORROW: gizmo of the last `paint`, kept only to compare the reference.
    private CameraControlGizmo cachedGizmoRef;
    /// Bodies with the boundary representations of the parts of the gizmo
    /// OWN: the elements belong to this object; released with it.
    private final List<SimpleBody> brepParts;
    private Matrix4x4d cachedRotation;
    private int cachedSize;
    /// OWN: part of this object; released with it, or in
    /// `CameraControlGizmo2DPainter.updateHiddenLines`.
    private Calligraphic2DBuffer contourLines;
    /// OWN: part of this object; released with it, or in
    /// `CameraControlGizmo2DPainter.updateHiddenLines`.
    private Calligraphic2DBuffer visibleLines;

    public CameraControlGizmo2DPainter()
    {
        cachedGizmoRef = null;
        brepParts = new ArrayList<SimpleBody>();
        cachedRotation = null;
        cachedSize = -1;
        contourLines = new Calligraphic2DBuffer();
        visibleLines = new Calligraphic2DBuffer();
    }

    /**
    Adds the primitives that present the gizmo, in pixels of its viewport.
    @param listRef list receiving the primitives
    @param gizmoRef gizmo to present, already placed (see
    `CameraControlGizmo.placeInViewport`) and with its HUD camera updated
    @param scalerRef scaler of the viewport set (sizes of lines and labels), or
    null for base sizes
    */
    /// BORROW: `listRef`, `scalerRef`: valid during the call.
    /// BORROW: `gizmoRef`: kept in attribute `cachedGizmoRef` (see its owner).
    public void paint(Gizmo2DDrawList listRef, CameraControlGizmo gizmoRef,
                      ViewportElementScaler scalerRef)
    {
        if ( !gizmoRef.isVisible() ) {
            return;
        }
        prepareBreps(gizmoRef);
        updateHiddenLines(gizmoRef);

        /// BORROW: result of `CameraControlGizmo.getHudCamera`; valid in this method.
        Camera hudRef = gizmoRef.getHudCamera();
        Matrix4x4d projection = hudRef.calculateProjectionMatrix();
        Vector3Dd viewDirection = hudRef.getFront();
        double opacity = gizmoRef.getOpacity();

        //- Faces, depth sorted ------------------------------------------
        for ( int r = 0; r < CameraControlGizmo.NUMBER_OF_PARTS; r++ ) {
            ColorRgb color = gizmoRef.getPartColor(r);
            if ( r == CameraControlGizmo.COMPASS_REGION ) {
                addCompassFaces(listRef, gizmoRef, projection, viewDirection, color,
                    opacity);
            }
            else {
                addBrepFaces(listRef, gizmoRef, brepParts.get(r), projection,
                    viewDirection, color, opacity);
            }
        }

        //- Visible lines from the hidden line removal --------------------
        double lineWidth = scalerRef != null ? scalerRef.scaleLength(1.0) : 1.0;
        ColorRgb lineColor = gizmoRef.getLineColor();
        addLines(listRef, gizmoRef, visibleLines, lineColor, lineWidth);
        addLines(listRef, gizmoRef, contourLines, lineColor, 1.5 * lineWidth);

        paintLabels(listRef, gizmoRef, scalerRef);
    }

    /**
    Adds only the labels of the faces that are seen enough (see
    `CameraControlGizmo.faceVisibility`), centered at their faces, for the
    presentations that draw the gizmo in 3D.
    @param listRef list receiving the labels
    @param gizmoRef gizmo to present, already placed (see
    `CameraControlGizmo.placeInViewport`) and with its HUD camera updated
    @param scalerRef scaler of the viewport set (size of the labels), or null
    for the base size
    */
    /// BORROW: `listRef`, `gizmoRef`, `scalerRef`: valid during the call.
    public static void paintLabels(Gizmo2DDrawList listRef, CameraControlGizmo gizmoRef,
                                   ViewportElementScaler scalerRef)
    {
        if ( listRef == null || gizmoRef == null || !gizmoRef.isVisible() ) {
            return;
        }
        int fontSize = scalerRef != null ? scalerRef.scaleSize(BASE_LABEL_FONT_SIZE) :
            BASE_LABEL_FONT_SIZE;
        for ( int face : gizmoRef.getFaceRegions() ) {
            if ( gizmoRef.faceVisibility(face) < MIN_LABEL_VISIBILITY ) {
                continue;
            }
            double[] p = gizmoRef.projectToViewport(gizmoRef.getFaceLabelPosition(face));
            listRef.addOverlayLabel(p[0], p[1], gizmoRef.getFaceLabel(face),
                gizmoRef.getLabelColor(), fontSize, Gizmo2DDrawList.Alignment.CENTER);
        }
    }

    //= Caches ============================================================

    /// BORROW: `gizmoRef`: kept in attribute `cachedGizmoRef` (see its owner).
    private void prepareBreps(CameraControlGizmo gizmoRef)
    {
        if ( cachedGizmoRef == gizmoRef ) {
            return;
        }
        cachedGizmoRef = gizmoRef;
        cachedRotation = null;
        brepParts.clear();
        for ( int p = 0; p < CameraControlGizmo.NUMBER_OF_PARTS; p++ ) {
            /// BORROW: element of a list; valid in this method.
            SimpleBody partRef = gizmoRef.getParts().get(p);
            /// OWN: new solid; ownership passes to the new body, which holds it.
            PolyhedralBoundedSolid brep = gizmoRef.exportPartToPolyhedralBoundedSolid(p);
            /// OWN: handed to list `brepParts`.
            SimpleBody body = new SimpleBody();
            body.setGeometry(brep);
            body.setPosition(partRef.getPosition());
            body.setRotation(new Matrix4x4d());
            body.setRotationInverse(new Matrix4x4d());
            body.setScale(new Vector3Dd(1, 1, 1));
            body.setMaterial(partRef.getMaterial());
            brepParts.add(body);
        }
    }

    /**
    [APPE1967] over the parts, only when the orientation or size changed.
    */
    /// BORROW: `gizmoRef`: valid during the call.
    private void updateHiddenLines(CameraControlGizmo gizmoRef)
    {
        /// BORROW: result of `CameraControlGizmo.getHudCamera`; valid in this method.
        Camera hudRef = gizmoRef.getHudCamera();
        Matrix4x4d rotation = hudRef.getRotation();

        if ( cachedRotation != null && cachedSize == gizmoRef.getSizeInPixels() &&
             cachedRotation.epsilonEquals(rotation, 1e-9) ) {
            return;
        }
        cachedRotation = rotation;
        cachedSize = gizmoRef.getSizeInPixels();
        contourLines = new Calligraphic2DBuffer();
        visibleLines = new Calligraphic2DBuffer();
        Calligraphic2DBuffer hiddenLines = new Calligraphic2DBuffer();

        HiddenLineRenderer.executeAppelAlgorithm(brepParts, hudRef, contourLines,
            visibleLines, hiddenLines);
    }

    //= Primitives ========================================================

    /// BORROW: `listRef`, `gizmoRef`, `linesRef`: valid during the call.
    private static void addLines(Gizmo2DDrawList listRef, CameraControlGizmo gizmoRef,
        Calligraphic2DBuffer linesRef, ColorRgb color, double width)
    {
        double size = gizmoRef.getSizeInPixels();

        for ( int i = 0; i < linesRef.getNumLines(); i++ ) {
            Vector3Dd[] line = linesRef.get2DLine(i);
            listRef.addOverlayLine(
                gizmoRef.getHudX() + (line[0].x() + 1.0) / 2.0 * size,
                gizmoRef.getHudY() + (1.0 - line[0].y()) / 2.0 * size,
                gizmoRef.getHudX() + (line[1].x() + 1.0) / 2.0 * size,
                gizmoRef.getHudY() + (1.0 - line[1].y()) / 2.0 * size,
                color, width);
        }
    }

    /**
    A little of shading, so the sides of the cube seen at once differ: the
    color is dimmed by how much the face turns away from the viewer.
    */
    private static double lambert(Vector3Dd normal, Vector3Dd viewDirection)
    {
        double c = -normal.normalized().dotProduct(viewDirection.normalized());
        return 0.65 + 0.35 * Math.max(0.0, c);
    }

    /**
    Adds the polygon of a face if it faces the viewer.
    */
    /// BORROW: `listRef`, `gizmoRef`: valid during the call.
    private static void addPolygon(Gizmo2DDrawList listRef, CameraControlGizmo gizmoRef,
        Matrix4x4d projection, Vector3Dd viewDirection, Vector3Dd[] vertices,
        Vector3Dd normal, ColorRgb color, double opacity)
    {
        if ( normal.dotProduct(viewDirection) >= 0.0 ) {
            return;
        }
        int n = vertices.length;
        double[] x = new double[n];
        double[] y = new double[n];
        double depth = 0;
        double size = gizmoRef.getSizeInPixels();

        for ( int i = 0; i < n; i++ ) {
            Vector4Dd ndc = projection.multiply(new Vector4Dd(vertices[i])).dividedByW();
            x[i] = gizmoRef.getHudX() + (ndc.x() + 1.0) / 2.0 * size;
            y[i] = gizmoRef.getHudY() + (1.0 - ndc.y()) / 2.0 * size;
            depth += ndc.z();
        }
        listRef.addPolygon(x, y, depth / n, color.multiply(lambert(normal, viewDirection)),
            opacity);
    }

    /// BORROW: `listRef`, `gizmoRef`, `bodyRef`: valid during the call.
    private static void addBrepFaces(Gizmo2DDrawList listRef, CameraControlGizmo gizmoRef,
        SimpleBody bodyRef, Matrix4x4d projection, Vector3Dd viewDirection,
        ColorRgb color, double opacity)
    {
        /// BORROW: result of `SceneSolid.getGeometry`; valid in this method.
        PolyhedralBoundedSolid solidRef = (PolyhedralBoundedSolid)bodyRef.getGeometry();
        Vector3Dd offset = bodyRef.getPosition();

        for ( int i = 0; i < solidRef.getPolygonsList().size(); i++ ) {
            /// BORROW: result of `CircularArrayList.get`; valid in this method.
            _PolyhedralBoundedSolidFace faceRef = solidRef.getPolygonsList().get(i);
            if ( faceRef.getBoundariesList().size() != 1 ) {
                continue;
            }
            ArrayList<Vector3Dd> points = new ArrayList<Vector3Dd>();
            /// BORROW: result of `_PolyhedralBoundedSolidLoop.getBoundaryStartHalfEdge`; valid in
            /// this method.
            _PolyhedralBoundedSolidHalfEdge startRef =
                faceRef.getBoundariesList().get(0).getBoundaryStartHalfEdge();
            /// BORROW: `startRef`, result of `_PolyhedralBoundedSolidHalfEdge.next`; valid in this
            /// method.
            _PolyhedralBoundedSolidHalfEdge heRef = startRef;
            do {
                points.add(heRef.getStartingVertex().getPosition().add(offset));
                heRef = heRef.next();
            } while ( heRef != startRef );
            addPolygon(listRef, gizmoRef, projection, viewDirection,
                points.toArray(new Vector3Dd[0]),
                faceRef.getContainingPlane().getNormal(), color, opacity);
        }
    }

    /**
    The compass is filled with quads computed from its parameters, as its
    caps (annuli) are not simple polygons.
    */
    /// BORROW: `listRef`, `gizmoRef`: valid during the call.
    private static void addCompassFaces(Gizmo2DDrawList listRef,
        CameraControlGizmo gizmoRef, Matrix4x4d projection, Vector3Dd viewDirection,
        ColorRgb color, double opacity)
    {
        /// BORROW: element of a list; valid in this method.
        SimpleBody partRef = gizmoRef.getParts().get(CameraControlGizmo.COMPASS_REGION);
        /// BORROW: result of `SceneSolid.getGeometry`; valid in this method.
        Tube tubeRef = (Tube)partRef.getGeometry();
        double ri = tubeRef.getInternalRadius();
        double re = tubeRef.getExternalRadius();
        double z0 = partRef.getPosition().z();
        double z1 = z0 + tubeRef.getHeight();

        for ( int i = 0; i < COMPASS_SLICES; i++ ) {
            double a0 = 2 * Math.PI * i / COMPASS_SLICES;
            double a1 = 2 * Math.PI * (i + 1) / COMPASS_SLICES;
            double c0 = Math.cos(a0), s0 = Math.sin(a0);
            double c1 = Math.cos(a1), s1 = Math.sin(a1);
            double cm = Math.cos((a0 + a1) / 2), sm = Math.sin((a0 + a1) / 2);

            // Caps
            addPolygon(listRef, gizmoRef, projection, viewDirection, new Vector3Dd[] {
                new Vector3Dd(ri * c0, ri * s0, z1), new Vector3Dd(re * c0, re * s0, z1),
                new Vector3Dd(re * c1, re * s1, z1), new Vector3Dd(ri * c1, ri * s1, z1)},
                new Vector3Dd(0, 0, 1), color, opacity);
            addPolygon(listRef, gizmoRef, projection, viewDirection, new Vector3Dd[] {
                new Vector3Dd(ri * c0, ri * s0, z0), new Vector3Dd(ri * c1, ri * s1, z0),
                new Vector3Dd(re * c1, re * s1, z0), new Vector3Dd(re * c0, re * s0, z0)},
                new Vector3Dd(0, 0, -1), color, opacity);
            // Walls
            addPolygon(listRef, gizmoRef, projection, viewDirection, new Vector3Dd[] {
                new Vector3Dd(re * c0, re * s0, z0), new Vector3Dd(re * c1, re * s1, z0),
                new Vector3Dd(re * c1, re * s1, z1), new Vector3Dd(re * c0, re * s0, z1)},
                new Vector3Dd(cm, sm, 0), color, opacity);
            addPolygon(listRef, gizmoRef, projection, viewDirection, new Vector3Dd[] {
                new Vector3Dd(ri * c1, ri * s1, z0), new Vector3Dd(ri * c0, ri * s0, z0),
                new Vector3Dd(ri * c0, ri * s0, z1), new Vector3Dd(ri * c1, ri * s1, z1)},
                new Vector3Dd(-cm, -sm, 0), color, opacity);
        }
    }
}
