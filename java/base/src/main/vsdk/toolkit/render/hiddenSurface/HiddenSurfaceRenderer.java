//= References:                                                             =
//= [WEIL1977] Weiler, Kevin. Atherton, Peter. "Hidden surface removal      =
//=          using polygon area sorting". SIGGRAPH proceedings, 1977.       =
//= [FOLE1992] Foley, vanDam, Feiner, Hughes. "Computer Graphics,           =
//=          principles and practice" - second edition, Addison Wesley,     =
//=          1992.                                                          =

package vsdk.toolkit.render.hiddenSurface;

// Java classes
import java.util.ArrayList;
import java.util.Collections;
import java.util.IdentityHashMap;
import java.util.List;
import java.util.Map;

// VitralSDK classes
import vsdk.toolkit.common.VSDK;
import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.mathCore.linealAlgebra.Vector4Dd;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.geometry.Geometry;
import vsdk.toolkit.environment.geometry.element.Vertex2D;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonClipper.WeilerAthertonPolygonClipper;
import vsdk.toolkit.environment.geometry.surface.InfinitePlane;
import vsdk.toolkit.environment.geometry.surface.polygon.Polygon2D;
import vsdk.toolkit.environment.geometry.surface.polygon._Polygon2DContour;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolid;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidFace;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidHalfEdge;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidLoop;
import vsdk.toolkit.environment.light.DirectionalLight;
import vsdk.toolkit.environment.light.Light;
import vsdk.toolkit.environment.scene.SimpleBody;
import vsdk.toolkit.render.RenderingElement;

/**
An area of the x-y plane of the viewing space (a polygon with holes, maybe
with several main contours), with the measures used to sort and to clip it.
*/
class _WeilerAthertonArea extends RenderingElement
{
    /// OWN: part of this object; released with it.
    private final Polygon2D polygon;
    private final double minX;
    private final double minY;
    private final double maxX;
    private final double maxY;
    /// Area enclosed (holes discounted)
    private final double area;
    /// Length of all the contours
    private final double perimeter;

    /// OWN: `polygon`: ownership passes to this area; released with it.
    _WeilerAthertonArea(Polygon2D polygon)
    {
        double[] box = HiddenSurfaceRenderer.boundingBox(polygon);
        this.polygon = polygon;
        this.minX = box[0];
        this.minY = box[1];
        this.maxX = box[2];
        this.maxY = box[3];
        this.area = HiddenSurfaceRenderer.enclosedArea(polygon);
        this.perimeter = HiddenSurfaceRenderer.perimeter(polygon);
    }

    /// BORROW: `otherRef`: valid during the call.
    boolean overlapsBox(_WeilerAthertonArea otherRef)
    {
        return maxX >= otherRef.minX && minX <= otherRef.maxX &&
            maxY >= otherRef.minY && minY <= otherRef.maxY;
    }

    /// BORROW (return): attribute `polygon`.
    public Polygon2D getPolygon()
    {
        return polygon;
    }

    public double getMinX()
    {
        return minX;
    }

    public double getMinY()
    {
        return minY;
    }

    public double getMaxX()
    {
        return maxX;
    }

    public double getMaxY()
    {
        return maxY;
    }

    public double getArea()
    {
        return area;
    }

    public double getPerimeter()
    {
        return perimeter;
    }
}

/**
Original copy of an input polygon of [WEIL1977]: a front face of a solid,
transformed and clipped to the viewing space, with its plane in that space.
As noted in [WEIL1977].216, the clip template is always this copy of the
original polygon, not the pieces left of it after previous clips.
*/
class _WeilerAthertonSourcePolygon extends RenderingElement
{
    /// Area of the polygon on the x-y plane of the viewing space
    /// ARENA: area of the current rendering; it lives while the rendering uses it.
    private _WeilerAthertonArea templateRef;
    /// Plane of the polygon in the viewing space, as depth =
    /// depthSlopeX * x + depthSlopeY * y + depthOffset,
    /// where a smaller depth is closer to the observer
    private double depthSlopeX;
    private double depthSlopeY;
    private double depthOffset;
    /// Key of the preliminary depth sort: the nearest depth of the polygon
    private double nearestDepth;
    /// BORROW: body of the scene of the caller; must outlive this object.
    private SimpleBody bodyRef;
    /// ARENA: face of the B-rep solid of its body; released with the solid.
    private _PolyhedralBoundedSolidFace faceRef;
    /// ARENA: plane of the current rendering; it lives while the rendering uses it.
    private InfinitePlane worldPlaneRef;
    /// False if the near, far or window clips of the view removed part of
    /// the face
    private boolean complete;
    /// Polygon of the whole view this one was clipped from by the screen
    /// subdivision (itself if it was not clipped)
    /// ARENA: source of the current rendering; it lives while the rendering uses it.
    private _WeilerAthertonSourcePolygon originalRef = this;

    double depthAt(double x, double y)
    {
        return depthSlopeX * x + depthSlopeY * y + depthOffset;
    }

    /// BORROW (return): attribute `templateRef`.
    public _WeilerAthertonArea getTemplate()
    {
        return templateRef;
    }

    /// BORROW: `valueRef`: kept in attribute `templateRef` (see its owner).
    public void setTemplate(_WeilerAthertonArea valueRef)
    {
        templateRef = valueRef;
    }

    public double getDepthSlopeX()
    {
        return depthSlopeX;
    }

    public void setDepthSlopeX(double value)
    {
        depthSlopeX = value;
    }

    public double getDepthSlopeY()
    {
        return depthSlopeY;
    }

    public void setDepthSlopeY(double value)
    {
        depthSlopeY = value;
    }

    public double getDepthOffset()
    {
        return depthOffset;
    }

    public void setDepthOffset(double value)
    {
        depthOffset = value;
    }

    public double getNearestDepth()
    {
        return nearestDepth;
    }

    public void setNearestDepth(double value)
    {
        nearestDepth = value;
    }

    /// BORROW (return): attribute `bodyRef`.
    public SimpleBody getBody()
    {
        return bodyRef;
    }

    /// BORROW: `valueRef`: kept in attribute `bodyRef` (see its owner).
    public void setBody(SimpleBody valueRef)
    {
        bodyRef = valueRef;
    }

    /// ARENA (return): face of the B-rep solid of its body; released with the solid.
    public _PolyhedralBoundedSolidFace getFace()
    {
        return faceRef;
    }

    /// ARENA: `valueRef`: face of the B-rep solid of its body; released with the solid.
    public void setFace(_PolyhedralBoundedSolidFace valueRef)
    {
        faceRef = valueRef;
    }

    /// ARENA (return): plane of the current rendering; it lives while the rendering uses it.
    public InfinitePlane getWorldPlane()
    {
        return worldPlaneRef;
    }

    /// ARENA: `valueRef`: plane of the current rendering; it lives while the rendering uses it.
    public void setWorldPlane(InfinitePlane valueRef)
    {
        worldPlaneRef = valueRef;
    }

    public boolean isComplete()
    {
        return complete;
    }

    public void setComplete(boolean value)
    {
        complete = value;
    }

    /// ARENA (return): source of the current rendering; it lives while the rendering uses it.
    public _WeilerAthertonSourcePolygon getOriginal()
    {
        return originalRef;
    }

    /// ARENA: `valueRef`: source of the current rendering; it lives while the rendering uses it.
    public void setOriginal(_WeilerAthertonSourcePolygon valueRef)
    {
        originalRef = valueRef;
    }
}

/**
Part of a `_WeilerAthertonSourcePolygon` left by the x-y clips: the
elements of the inside and outside lists of [WEIL1977].216, figure 2.
*/
class _WeilerAthertonPiece extends RenderingElement
{
    /// ARENA: area of the current rendering; it lives while the rendering uses it.
    private final _WeilerAthertonArea areaRef;
    /// ARENA: source of the current rendering; it lives while the rendering uses it.
    private final _WeilerAthertonSourcePolygon sourceRef;

    /// ARENA: `inAreaRef`: area of the current rendering; it lives while the rendering uses it.
    /// ARENA: `inSourceRef`: source of the current rendering; it lives while the rendering uses it.
    _WeilerAthertonPiece(_WeilerAthertonArea inAreaRef,
                         _WeilerAthertonSourcePolygon inSourceRef)
    {
        areaRef = inAreaRef;
        sourceRef = inSourceRef;
    }

    /// ARENA (return): area of the current rendering; it lives while the rendering uses it.
    public _WeilerAthertonArea getArea()
    {
        return areaRef;
    }

    /// ARENA (return): source of the current rendering; it lives while the rendering uses it.
    public _WeilerAthertonSourcePolygon getSource()
    {
        return sourceRef;
    }
}

/**
Areas of a face of a solid reached by a light (the "surface detail of a
lighter shade" of [WEIL1977].218), in world coordinates: the visible
polygons of a view from the light, transformed back to the plane of their
source face.
*/
class _WeilerAthertonLitFace extends RenderingElement
{
    /// The whole face is visible from the light
    private boolean whole;
    /// Otherwise, the lit regions: each one a list of contours (main
    /// contours and holes), each contour a list of points
    private final List<List<List<Vector3Dd>>> regions =
        new ArrayList<List<List<Vector3Dd>>>();

    public boolean isWhole()
    {
        return whole;
    }

    public void setWhole(boolean value)
    {
        whole = value;
    }

    public List<List<List<Vector3Dd>>> getRegions()
    {
        return regions;
    }
}

/**
Uniform grid over the edges of a polygon, telling quickly whether a point is
near its border: the verification of the clips tests it at a number of
points that grows with the number of vertices.
*/
class _WeilerAthertonEdgeGrid extends RenderingElement
{
    private final double tolerance;
    private final double minX;
    private final double minY;
    private final double cellWidth;
    private final double cellHeight;
    private final int columns;
    private final int rows;
    /// For each cell, the edges {ax, ay, bx, by} near it
    private final List<List<double[]>> cells;

    /// BORROW: `polygonRef`: valid during the call.
    _WeilerAthertonEdgeGrid(Polygon2D polygonRef, double tolerance)
    {
        double[] box = HiddenSurfaceRenderer.boundingBox(polygonRef);
        int edges = 0;

        /// BORROW: element of a list; valid in this method.
        for ( _Polygon2DContour loopRef : polygonRef.getLoops() ) {
            edges += loopRef.getVertices().size();
        }
        this.tolerance = tolerance;
        this.minX = box[0] - tolerance;
        this.minY = box[1] - tolerance;
        int side = Math.max(1, (int)Math.sqrt(edges));
        this.columns = side;
        this.rows = side;
        this.cellWidth = Math.max((box[2] + tolerance - minX) / columns,
            Double.MIN_NORMAL);
        this.cellHeight = Math.max((box[3] + tolerance - minY) / rows,
            Double.MIN_NORMAL);
        this.cells = new ArrayList<List<double[]>>(columns * rows);
        for ( int i = 0; i < columns * rows; i++ ) {
            cells.add(null);
        }
        /// BORROW: element of a list; valid in this method.
        for ( _Polygon2DContour loopRef : polygonRef.getLoops() ) {
            int n = loopRef.getVertices().size();
            for ( int i = 0; i < n; i++ ) {
                Vertex2D a = loopRef.getVertices().get(i);
                Vertex2D b = loopRef.getVertices().get((i + 1) % n);
                double[] edge = {a.getX(), a.getY(), b.getX(), b.getY()};
                int c0 = column(Math.min(a.getX(), b.getX()) - tolerance);
                int c1 = column(Math.max(a.getX(), b.getX()) + tolerance);
                int r0 = row(Math.min(a.getY(), b.getY()) - tolerance);
                int r1 = row(Math.max(a.getY(), b.getY()) + tolerance);
                for ( int r = r0; r <= r1; r++ ) {
                    for ( int c = c0; c <= c1; c++ ) {
                        List<double[]> cell = cells.get(r * columns + c);
                        if ( cell == null ) {
                            cell = new ArrayList<double[]>();
                            cells.set(r * columns + c, cell);
                        }
                        cell.add(edge);
                    }
                }
            }
        }
    }

    private int column(double x)
    {
        return Math.max(0, Math.min(columns - 1, (int)((x - minX) / cellWidth)));
    }

    private int row(double y)
    {
        return Math.max(0, Math.min(rows - 1, (int)((y - minY) / cellHeight)));
    }

    /**
    @return true if the point is at a distance from the border of the
    polygon not greater than the tolerance
    */
    boolean isNearBorder(double x, double y)
    {
        if ( x < minX || y < minY || x > minX + columns * cellWidth ||
             y > minY + rows * cellHeight ) {
            return false;
        }
        List<double[]> cell = cells.get(row(y) * columns + column(x));
        if ( cell == null ) {
            return false;
        }
        double tolerance2 = tolerance * tolerance;
        for ( double[] e : cell ) {
            double dx = e[2] - e[0];
            double dy = e[3] - e[1];
            double length2 = dx * dx + dy * dy;
            double t = length2 > 0.0 ? Math.max(0.0, Math.min(1.0,
                ((x - e[0]) * dx + (y - e[1]) * dy) / length2)) : 0.0;
            double ex = e[0] + t * dx - x;
            double ey = e[1] + t * dy - y;
            if ( ex * ex + ey * ey <= tolerance2 ) {
                return true;
            }
        }
        return false;
    }
}

/**
Part of a visible area of a face, with the lights that reach it.
*/
class _WeilerAthertonShadedPart extends RenderingElement
{
    /// ARENA: area of the current rendering; it lives while the rendering uses it.
    private final _WeilerAthertonArea areaRef;
    /// BORROW: lights of the scene of the caller.
    private final List<Light> lights;

    /// ARENA: `areaRef`: area of the current rendering; it lives while the rendering uses it.
    _WeilerAthertonShadedPart(_WeilerAthertonArea areaRef, List<Light> lights)
    {
        this.areaRef = areaRef;
        this.lights = lights;
    }

    /// ARENA (return): area of the current rendering; it lives while the rendering uses it.
    public _WeilerAthertonArea getArea()
    {
        return areaRef;
    }

    public List<Light> getLights()
    {
        return lights;
    }
}

/**
This class implements the hidden surface removal algorithm by polygon area
sorting of Weiler and Atherton [WEIL1977]: the hidden surface problem is
solved in polygon shaped windows of the image, taken from the input
polygons themselves, using the general 2D polygon clipper of the same paper
(`WeilerAthertonPolygonClipper`), which clips a concave polygon with holes
to the area of another concave polygon with holes.

The input are the faces of a set of `PolyhedralBoundedSolid`s. As required
by [WEIL1977].214, they are first transformed to the viewing space, where
the X and Y axes are parallel to the display surface and Z is parallel to
the line of sight: here, the normalized device coordinates of the camera
(with x and y scaled by `SCALE`), after clipping in homogeneous coordinates
[FOLE1992].6 against the near and far planes. The projective
transformation keeps planes as planes, so each face keeps a planar depth
function over its x-y area, and the depth of any point given by the 2D
clipper (that only computes x and y) is recovered from the plane of its
source face ("depth information can be preserved in all output",
[WEIL1977].217). The faces facing away from the observer are removed
beforehand (the "backplane removal" of [WEIL1977].221), and the faces are
clipped to the window of the view (the "viewbox clipping") with the same 2D
clipper.

The four steps of [WEIL1977].215 follow:
  a) A preliminary rough depth sort, by the nearest depth of each polygon.
  b) An x-y polygon area sort to the area of the currently most forward
     polygon: the remaining polygons are clipped to it, giving an inside
     list and an outside list (figure 2).
  c) A depth sort by removal of the polygons of the inside list located
     behind the current clip polygon.
  d) A conclusive depth sort by recursive subdivision when a polygon of the
     inside list is in front of the clip polygon, using it (its original
     copy) as the clip polygon and the inside list as input (figure 3). A
     stack of the polygons used as clip polygons detects the cyclic overlap
     (figure 4a), where no additional recursion is needed. Then the inside
     list is output and the process repeats with the outside list.

The output never overlaps on the x-y plane, as each visible area had all
the polygons behind it removed, so it solves the hidden lines as well as the
hidden surfaces [WEIL1977].215.

As the number of sorting steps can grow exponentially with the number of
polygons, the view is first divided by the screen subdivision of
[WEIL1977].219 in windows with a bounded number of polygons, each one solved
separately (see `solveWindow`). Visible areas of a face crossing several
windows are output in several pieces.

Two additions to [WEIL1977] make it usable with the solids of a scene:
  - Polygons that penetrate each other are not considered by [WEIL1977]
    (between two polygons in a window, one is entirely in front of the
    other). As solids of a scene may intersect, a piece of the inside list
    that lies in front of the clip polygon in part, and behind it in the
    other part, is divided by the projection of the intersection line of
    both planes (where their depth functions are equal), and only its front
    part is kept, so the steps c) and d) work as in [WEIL1977] with it.
  - The pieces have most of their vertices on the borders of previous clip
    polygons, the degenerate case of the clipper where "care is taken in
    placement of intersections where the subject and clip polygon contours
    are identical" [WEIL1977].218. Each clip is verified (the inside and
    outside areas must add up to the area of the subject, and sample points
    of the polygons must fall in the right part) and, if it fails, it is
    repeated with the clip polygon moved a distance far under the size of a
    pixel, which turns the degenerate contacts into regular ones. The strips
    thinner than `SLIVER_WIDTH` that such moves can leave are discarded. If
    every attempt fails, a convex clip polygon (the faces of boxes and the
    facets of spheres, the half planes of the penetrations) is solved by the
    half planes of its edges, as the Sutherland-Hodgman clipper that
    [WEIL1977].217 cites, and a concave one by the half planes of the convex
    trapezoids it is decomposed in.

Shadows are cast as in [WEIL1977].218 ("Shadowing"), taking advantage of the
output having the same form as the input: a hidden surface removed view of
the scene is produced from the position of each light, and its visible
polygons, transformed back to the original space, are the lit areas of their
source faces (surface detail of a lighter shade, [WEIL1977].219). Then the
hidden surface removed view from the observer is produced, and each visible
area is clipped with the same polygon clipper to the lit areas of its face,
for each light, so its parts know which lights reach them. A point light is
seen with one perspective view enclosing the scene or, if it is among the
solids, with the six views of the faces of a cube around it (slightly
overlapped); a directional light with an orthogonal view along its
direction. Ambient lights cast no
shadows.
*/
public class HiddenSurfaceRenderer extends RenderingElement
{
    /// Units of the viewing space for each unit of the normalized device
    /// coordinates: the tolerances of the 2D clipper are absolute (1e-4), so
    /// with this scale they are around 1e-5 pixels of a usual view
    private static final double SCALE = 1.0e4;
    /// Tolerance to compare depths in the viewing space (normalized device
    /// coordinates, from -1 to 1)
    private static final double DEPTH_EPSILON = 1.0e-10;
    /// Areas (in square units of the viewing space) under this are degenerate
    private static final double AREA_EPSILON = 1.0e-6;
    /// Contours thinner than this (area over half perimeter, in units of the
    /// viewing space) are degenerate strips
    private static final double SLIVER_WIDTH = 1.0e-3;
    /// Distance the clip polygon is moved in the first retry of a failed
    /// clip, in units of the viewing space; it grows in each retry
    private static final double RETRY_SHIFT = 1.0e-2;
    private static final int MAXIMUM_RETRIES = 6;
    /// Most polygons solved together in a window of the screen subdivision
    private static final int MAXIMUM_POLYGONS_PER_WINDOW = 32;
    /// Deepest level of the screen subdivision (4^8 windows at most)
    private static final int MAXIMUM_SUBDIVISION_DEPTH = 8;
    /// Edges shorter than this (in units of the viewing space) are ignored by
    /// the clips by half planes
    private static final double MINIMUM_EDGE_LENGTH = 1.0e-6;

    private static final int BEHIND = 0;
    private static final int IN_FRONT = 1;
    private static final int PENETRATING = 2;

    /**
    A visible area of a face of a solid, output of the algorithm.
    */
    public static final class VisiblePolygon extends RenderingElement
    {
        /// Visible area, on the x-y plane of the normalized device coordinates
        /// of the camera (from <-1, -1> at the lower left corner of the view
        /// to <1, 1> at its upper right corner). Main contours are
        /// counterclockwise and holes clockwise.
        /// OWN: part of this object; released with it.
        private final Polygon2D area;
        /// Body the face belongs to
        /// BORROW: body of the scene of the caller; must outlive this object.
        private final SimpleBody body;
        /// Face whose visible area is given
        /// ARENA: face of the B-rep solid of its body; released with the solid.
        private final _PolyhedralBoundedSolidFace face;
        /// Plane of the face in world coordinates, with an outward normal
        private final InfinitePlane worldPlane;
        /// Lights reaching the area (ambient lights included), or null if
        /// shadows were not computed
        /// OWN: part of this object; released with it.
        private final List<Light> lights;

        /// OWN: `area`: ownership passes to this object; released with it.
        /// BORROW: `sourceRef`: valid during the call.
        /// OWN: `lights`: list; ownership passes to this object; released with it; its lights
        /// belong to the scene.
        VisiblePolygon(Polygon2D area, _WeilerAthertonSourcePolygon sourceRef,
                       List<Light> lights)
        {
            this.area = area;
            this.body = sourceRef.getBody();
            this.face = sourceRef.getFace();
            this.worldPlane = sourceRef.getWorldPlane();
            this.lights = lights;
        }

        /// BORROW (return): attribute `area`.
        public Polygon2D getArea()
        {
            return area;
        }

        /// BORROW (return): attribute `body`.
        public SimpleBody getBody()
        {
            return body;
        }

        /// ARENA (return): face of the B-rep solid of its body; released with the solid.
        public _PolyhedralBoundedSolidFace getFace()
        {
            return face;
        }

        public InfinitePlane getWorldPlane()
        {
            return worldPlane;
        }

        /// BORROW (return): attribute `lights`.
        public List<Light> getLights()
        {
            return lights;
        }
    }

    /// Relative margin of the views from the lights around the scene
    private static final double LIGHT_VIEW_MARGIN = 1.05;
    /// Largest half angle (radians) of the scene seen from a point light
    /// covered with one view; beyond it, six views of a cube are used
    private static final double MAXIMUM_LIGHT_HALF_ANGLE = Math.toRadians(55.0);
    /// Degrees added to the field of view of the six views of a cube
    private static final double CUBE_VIEW_OVERLAP = 2.0;
    /// Size (in pixels) of the views from the lights: only their aspect
    /// ratio matters
    private static final int LIGHT_VIEW_SIZE = 256;

    private final WeilerAthertonPolygonClipper clipper;
    /// ARENA: source of the current rendering; it lives while the rendering uses it.
    private final ArrayList<_WeilerAthertonSourcePolygon> clipStack;
    /// Visible polygons, in the viewing space
    /// ARENA: piece of the current rendering; it lives while the rendering uses it.
    private final ArrayList<_WeilerAthertonPiece> output;

    private HiddenSurfaceRenderer()
    {
        clipper = new WeilerAthertonPolygonClipper();
        clipStack = new ArrayList<_WeilerAthertonSourcePolygon>();
        output = new ArrayList<_WeilerAthertonPiece>();
    }

    /**
    Solves the visible surfaces of a set of solids seen from a camera.
    @param solids bodies whose geometry is a `PolyhedralBoundedSolid` (other
    bodies are ignored)
    @param camera camera of the view; its viewport size must be already
    updated (it gives the aspect ratio)
    @return the visible areas of the faces of the solids, which do not
    overlap each other on the view
    */
    public static List<VisiblePolygon> executeWeilerAthertonAlgorithm(
        List<SimpleBody> solids, Camera camera)
    {
        /// OWN: used only in this method; released at its end.
        HiddenSurfaceRenderer renderer = solve(solids, camera);
        List<VisiblePolygon> visible = new ArrayList<VisiblePolygon>();

        /// BORROW: element of `output`; valid in this method.
        for ( _WeilerAthertonPiece pieceRef : renderer.output ) {
            visible.add(new VisiblePolygon(toNormalizedDeviceCoordinates(
                pieceRef.getArea().getPolygon()), pieceRef.getSource(), null));
        }
        return visible;
    }

    /**
    Solves the visible surfaces of a set of solids seen from a camera, with
    the shadows cast by a set of lights, as in [WEIL1977].218 (see the class
    documentation).
    @param solids bodies whose geometry is a `PolyhedralBoundedSolid` (other
    bodies are ignored, and cast no shadows)
    @param camera camera of the view; its viewport size must be already
    updated (it gives the aspect ratio)
    @param lights lights of the scene
    @return the visible areas of the faces of the solids, which do not
    overlap each other on the view, each one with the lights that reach it
    */
    public static List<VisiblePolygon> executeWeilerAthertonAlgorithm(
        List<SimpleBody> solids, Camera camera, List<Light> lights)
    {
        /// OWN: used only in this method; released at its end.
        HiddenSurfaceRenderer renderer = solve(solids, camera);
        List<Light> ambientLights = new ArrayList<Light>();
        List<Light> castingLights = new ArrayList<Light>();
        List<Map<SimpleBody, Map<_PolyhedralBoundedSolidFace, _WeilerAthertonLitFace>>>
            litFaces = new ArrayList<Map<SimpleBody,
                Map<_PolyhedralBoundedSolidFace, _WeilerAthertonLitFace>>>();
        double[] bounds = boundingSphere(solids);
        Matrix4x4d projection = camera.calculateProjectionMatrix();
        List<VisiblePolygon> visible = new ArrayList<VisiblePolygon>();

        // First pass: hidden surface removed views from the lights
        /// BORROW: element of `lights`; valid in this method.
        for ( Light lightRef : lights ) {
            if ( lightRef.isAmbient() ) {
                ambientLights.add(lightRef);
            }
            else if ( bounds != null ) {
                castingLights.add(lightRef);
                litFaces.add(litFacesFromLight(solids, lightRef, bounds));
            }
        }

        // Second pass: the visible areas from the observer, divided by the
        // lit areas of their faces
        /// BORROW: element of `output`; valid in this method.
        for ( _WeilerAthertonPiece pieceRef : renderer.output ) {
            List<_WeilerAthertonShadedPart> parts =
                new ArrayList<_WeilerAthertonShadedPart>();
            parts.add(new _WeilerAthertonShadedPart(pieceRef.getArea(),
                new ArrayList<Light>(ambientLights)));
            for ( int k = 0; k < castingLights.size(); k++ ) {
                /// BORROW: element of `litFaces`; valid in this method.
                Map<_PolyhedralBoundedSolidFace, _WeilerAthertonLitFace> facesRef =
                    litFaces.get(k).get(pieceRef.getSource().getBody());
                /// BORROW: value of the map `facesRef`, or null; valid in this loop.
                _WeilerAthertonLitFace litRef = facesRef != null ?
                    facesRef.get(pieceRef.getSource().getFace()) : null;
                if ( litRef != null ) {
                    parts = renderer.divideByLitArea(parts, litRef,
                        castingLights.get(k), projection);
                }
            }
            for ( _WeilerAthertonShadedPart part : parts ) {
                visible.add(new VisiblePolygon(toNormalizedDeviceCoordinates(
                    part.getArea().getPolygon()), pieceRef.getSource(), part.getLights()));
            }
        }
        return visible;
    }

    /**
    Runs the hidden surface removal of [WEIL1977] for a view.
    @return the renderer, with the visible polygons in its output
    */
    /// OWN (return): new object; the caller holds it.
    private static HiddenSurfaceRenderer solve(List<SimpleBody> solids,
                                               Camera camera)
    {
        /// OWN: returned to the caller.
        HiddenSurfaceRenderer renderer = new HiddenSurfaceRenderer();

        renderer.solveWindow(-SCALE, -SCALE, SCALE, SCALE,
            renderer.buildInputPolygons(solids, camera), 0);
        return renderer;
    }

    //= Screen subdivision ================================================

    /**
    Screen subdivision of [WEIL1977].219: "by taking the approach of a
    Warnock style screen area subdivision, the image can be divided into
    areas each containing a specified maximum number of polygons", each one
    processed separately by the hidden surface removal. This bounds the
    exponential growth of the number of sorting steps with the number of
    polygons, so the whole process becomes almost linear (the subdivision
    itself grows as n log n).

    A window with more than `MAXIMUM_POLYGONS_PER_WINDOW` polygons is divided
    in four quadrants, and the polygons are clipped to each of them (to a
    convex window, by its half planes). The division stops at
    `MAXIMUM_SUBDIVISION_DEPTH` levels, and also in a quadrant where it did
    not reduce the number of polygons (all of them cover it, as a floor seen
    from above).
    @param sources the polygons of the window, clipped to it
    @param depth level of the window in the subdivision
    */
    private void solveWindow(double minX, double minY, double maxX,
                             double maxY,
                             List<_WeilerAthertonSourcePolygon> sources,
                             int depth)
    {
        if ( sources.size() <= MAXIMUM_POLYGONS_PER_WINDOW ||
             depth >= MAXIMUM_SUBDIVISION_DEPTH ) {
            solveArea(sources);
            return;
        }
        double middleX = (minX + maxX) / 2.0;
        double middleY = (minY + maxY) / 2.0;
        double[][] quadrants = {
            {minX, minY, middleX, middleY}, {middleX, minY, maxX, middleY},
            {minX, middleY, middleX, maxY}, {middleX, middleY, maxX, maxY}
        };
        /// BORROW: element of `quadrants`; valid in this method.
        for ( double[] qRef : quadrants ) {
            List<_WeilerAthertonSourcePolygon> inside =
                new ArrayList<_WeilerAthertonSourcePolygon>();
            /// ARENA: source of the current rendering; it lives while the rendering uses it.
            for ( _WeilerAthertonSourcePolygon sourceRef : sources ) {
                /// ARENA: source of the current rendering; it lives while the rendering uses it.
                _WeilerAthertonSourcePolygon clippedRef =
                    clippedToWindow(sourceRef, qRef[0], qRef[1], qRef[2], qRef[3]);
                if ( clippedRef != null ) {
                    inside.add(clippedRef);
                }
            }
            if ( inside.size() < sources.size() ) {
                solveWindow(qRef[0], qRef[1], qRef[2], qRef[3], inside, depth + 1);
            }
            else {
                solveArea(inside);
            }
        }
    }

    /**
    @return the part of a polygon inside a window (the same polygon if it is
    entirely inside), or null if no part is inside
    */
    /// ARENA: `sourceRef`: source of the current rendering; it lives while the rendering uses it.
    /// ARENA (return): source of the current rendering, or null; it lives while the rendering uses
    /// it.
    private static _WeilerAthertonSourcePolygon clippedToWindow(
        _WeilerAthertonSourcePolygon sourceRef, double minX, double minY,
        double maxX, double maxY)
    {
        /// BORROW: result of `_WeilerAthertonSourcePolygon.getTemplate`; valid in this method.
        _WeilerAthertonArea templateRef = sourceRef.getTemplate();

        if ( templateRef.getMaxX() <= minX || templateRef.getMinX() >= maxX ||
             templateRef.getMaxY() <= minY || templateRef.getMinY() >= maxY ) {
            return null;
        }
        if ( templateRef.getMinX() >= minX && templateRef.getMaxX() <= maxX &&
             templateRef.getMinY() >= minY && templateRef.getMaxY() <= maxY ) {
            return sourceRef;
        }
        /// OWN: used only in this method; released at its end.
        Polygon2D polygon = clipByHalfPlane(templateRef.getPolygon(), 1.0, 0.0, -minX);
        if ( polygon != null ) {
            polygon = clipByHalfPlane(polygon, -1.0, 0.0, maxX);
        }
        if ( polygon != null ) {
            polygon = clipByHalfPlane(polygon, 0.0, 1.0, -minY);
        }
        if ( polygon != null ) {
            polygon = clipByHalfPlane(polygon, 0.0, -1.0, maxY);
        }
        List<_WeilerAthertonArea> parts = new ArrayList<_WeilerAthertonArea>();
        addWithoutSlivers(parts, polygon);
        if ( parts.isEmpty() ) {
            return null;
        }

        /// ARENA: source of the current rendering; it lives while the rendering uses it.
        _WeilerAthertonSourcePolygon clippedRef = new _WeilerAthertonSourcePolygon();
        clippedRef.setTemplate(merged(parts));
        clippedRef.setDepthSlopeX(sourceRef.getDepthSlopeX());
        clippedRef.setDepthSlopeY(sourceRef.getDepthSlopeY());
        clippedRef.setDepthOffset(sourceRef.getDepthOffset());
        clippedRef.setBody(sourceRef.getBody());
        clippedRef.setFace(sourceRef.getFace());
        clippedRef.setWorldPlane(sourceRef.getWorldPlane());
        clippedRef.setComplete(false);
        clippedRef.setOriginal(sourceRef.getOriginal());
        clippedRef.setNearestDepth(Double.MAX_VALUE);
        /// BORROW: element of a list; valid in this method.
        for ( _Polygon2DContour loopRef : clippedRef.getTemplate().getPolygon().getLoops() ) {
            for ( Vertex2D v : loopRef.getVertices() ) {
                clippedRef.setNearestDepth(Math.min(clippedRef.getNearestDepth(),
                    clippedRef.depthAt(v.getX(), v.getY())));
            }
        }
        return clippedRef;
    }

    /**
    Hidden surface removal of the polygons of a window, as in
    [WEIL1977].215-216.
    */
    private void solveArea(List<_WeilerAthertonSourcePolygon> sources)
    {
        List<_WeilerAthertonPiece> polygonList;
        int i;

        sources = new ArrayList<_WeilerAthertonSourcePolygon>(sources);

        // Step a) of [WEIL1977].215: preliminary rough depth sort, from the
        // polygons closest to the observer to those furthest away
        Collections.sort(sources, (p, q) ->
            Double.compare(p.getNearestDepth(), q.getNearestDepth()));

        polygonList = new ArrayList<_WeilerAthertonPiece>();
        for ( i = 0; i < sources.size(); i++ ) {
            polygonList.add(new _WeilerAthertonPiece(sources.get(i).getTemplate(),
                sources.get(i)));
        }

        // [WEIL1977].216: the process is continued until the outside list
        // is exhausted
        while ( !polygonList.isEmpty() ) {
            polygonList = subdivide(polygonList.get(0).getSource(), polygonList);
        }
    }

    //= Shadows ===========================================================

    /**
    Shadowing pass of [WEIL1977].218 for one light: "a hidden surface removed
    view of a scene from the position of the light source", whose visible
    polygons are "transformed back to the original space" as the lit areas
    of their source faces.
    @param boundsRef bounding sphere of the solids, as {x, y, z, radius}
    @return the lit areas of the faces reached by the light, by body and face
    */
    /// BORROW: `lightRef`, `boundsRef`: valid during the call.
    private static Map<SimpleBody, Map<_PolyhedralBoundedSolidFace, _WeilerAthertonLitFace>>
    litFacesFromLight(List<SimpleBody> solids, Light lightRef, double[] boundsRef)
    {
        Map<SimpleBody, Map<_PolyhedralBoundedSolidFace, _WeilerAthertonLitFace>> lit =
            new IdentityHashMap<SimpleBody,
                Map<_PolyhedralBoundedSolidFace, _WeilerAthertonLitFace>>();

        // A light inside a solid sees only its inner side, the back of its
        // faces: it reaches nothing outside of it
        if ( !(lightRef instanceof DirectionalLight) &&
             isInsideASolid(solids, lightRef.getPosition()) ) {
            return lit;
        }
        for ( Camera camera : lightCameras(lightRef, boundsRef) ) {
            /// OWN: used only in this method; released at its end.
            HiddenSurfaceRenderer renderer = solve(solids, camera);
            Matrix4x4d inverse = camera.calculateProjectionMatrix().inverse();
            Map<_WeilerAthertonSourcePolygon, double[]> visibleAreas =
                new IdentityHashMap<_WeilerAthertonSourcePolygon, double[]>();

            // The visible areas of a face, added over the windows of the
            // screen subdivision
            /// BORROW: element of `output`; valid in this method.
            for ( _WeilerAthertonPiece pieceRef : renderer.output ) {
                /// BORROW: element of `visibleAreas`; valid in this method.
                double[] sumRef = visibleAreas.get(pieceRef.getSource().getOriginal());
                if ( sumRef == null ) {
                    sumRef = new double[1];
                    visibleAreas.put(pieceRef.getSource().getOriginal(), sumRef);
                }
                sumRef[0] += pieceRef.getArea().getArea();
            }
            /// BORROW: element of `output`; valid in this method.
            for ( _WeilerAthertonPiece pieceRef : renderer.output ) {
                /// BORROW: result of `_WeilerAthertonPiece.getSource`; valid in this method.
                _WeilerAthertonSourcePolygon sourceRef = pieceRef.getSource();
                /// BORROW: element of `lit`; valid in this method.
                Map<_PolyhedralBoundedSolidFace, _WeilerAthertonLitFace> facesRef =
                    lit.get(sourceRef.getBody());
                if ( facesRef == null ) {
                    facesRef = new IdentityHashMap<_PolyhedralBoundedSolidFace,
                        _WeilerAthertonLitFace>();
                    lit.put(sourceRef.getBody(), facesRef);
                }
                /// BORROW: element of `facesRef`; valid in this method.
                _WeilerAthertonLitFace litFaceRef = facesRef.get(sourceRef.getFace());
                if ( litFaceRef == null ) {
                    litFaceRef = new _WeilerAthertonLitFace();
                    facesRef.put(sourceRef.getFace(), litFaceRef);
                }
                if ( litFaceRef.isWhole() ) {
                    continue;
                }
                // A face entirely in the view and not hidden at all is lit
                // whole: its visible pieces add up to its area (but for the
                // slivers the screen subdivision may discard)
                /// BORROW: result of `_WeilerAthertonSourcePolygon.getOriginal`; valid in this
                /// method.
                _WeilerAthertonSourcePolygon originalRef = sourceRef.getOriginal();
                if ( originalRef.isComplete() && visibleAreas.get(originalRef)[0] >=
                     originalRef.getTemplate().getArea() * (1.0 - 1.0e-9) - AREA_EPSILON -
                     SLIVER_WIDTH * originalRef.getTemplate().getPerimeter() ) {
                    litFaceRef.setWhole(true);
                    litFaceRef.getRegions().clear();
                    continue;
                }
                List<List<Vector3Dd>> region = new ArrayList<List<Vector3Dd>>();
                /// BORROW: element of a list; valid in this method.
                for ( _Polygon2DContour loopRef : pieceRef.getArea().getPolygon().getLoops() ) {
                    List<Vector3Dd> contour = new ArrayList<Vector3Dd>();
                    for ( Vertex2D v : loopRef.getVertices() ) {
                        Vector3Dd p = unprojectToPlane(inverse, v.getX() / SCALE,
                            v.getY() / SCALE, sourceRef.getWorldPlane());
                        if ( p != null ) {
                            contour.add(p);
                        }
                    }
                    if ( contour.size() >= 3 ) {
                        region.add(contour);
                    }
                }
                if ( !region.isEmpty() ) {
                    litFaceRef.getRegions().add(region);
                }
            }
        }
        return lit;
    }

    private static boolean isInsideASolid(List<SimpleBody> solids, Vector3Dd p)
    {
        /// BORROW: element of `solids`; valid in this method.
        for ( SimpleBody bodyRef : solids ) {
            /// BORROW: `brepRef`: result of `SceneSolid.getGeometry`; valid in this method.
            if ( bodyRef.getGeometry() instanceof PolyhedralBoundedSolid brepRef &&
                 brepRef.doContainmentTest(bodyRef.getTransformationMatrix().inverse()
                     .multiply(p), VSDK.EPSILON) == Geometry.INSIDE ) {
                return true;
            }
        }
        return false;
    }

    /**
    @return the point of a plane seen at a point of the x-y plane of the
    normalized device coordinates of a view, or null if the line of sight
    is parallel to the plane
    */
    private static Vector3Dd unprojectToPlane(Matrix4x4d inverseProjection,
                                              double x, double y,
                                              InfinitePlane plane)
    {
        Vector4Dd a = inverseProjection.multiply(
            new Vector4Dd(x, y, -0.5, 1.0)).dividedByW();
        Vector4Dd b = inverseProjection.multiply(
            new Vector4Dd(x, y, 0.5, 1.0)).dividedByW();
        Vector3Dd p = new Vector3Dd(a.x(), a.y(), a.z());
        Vector3Dd direction = new Vector3Dd(b.x() - a.x(), b.y() - a.y(),
            b.z() - a.z());
        Vector3Dd n = plane.getNormal();
        double denominator = n.dotProduct(direction);

        if ( Math.abs(denominator) <= 1.0e-300 ) {
            return null;
        }
        double t = -(n.dotProduct(p) + plane.getD()) / denominator;
        return p.add(direction.multiply(t));
    }

    /**
    Views from a light enclosing the scene: one perspective view, or the six
    views of the faces of a cube when the light is among the solids, for a
    point (or spot) light, and one orthogonal view for a directional light.
    @param boundsRef bounding sphere of the solids, as {x, y, z, radius}
    */
    /// BORROW: `lightRef`, `boundsRef`: valid during the call.
    private static List<Camera> lightCameras(Light lightRef, double[] boundsRef)
    {
        List<Camera> cameras = new ArrayList<Camera>();
        Vector3Dd center = new Vector3Dd(boundsRef[0], boundsRef[1], boundsRef[2]);
        double radius = boundsRef[3] * LIGHT_VIEW_MARGIN + VSDK.EPSILON;

        if ( lightRef instanceof DirectionalLight ) {
            // The position of a directional light is its direction
            Vector3Dd direction = lightRef.getPosition().normalized();
            Camera camera = lightCamera(center.subtract(
                direction.multiply(2.0 * radius)), direction);
            camera.setProjectionMode(Camera.PROJECTION_MODE_ORTHOGONAL);
            camera.setOrthogonalZoom(1.0 / radius);
            camera.setNearPlaneDistance(0.5 * radius);
            camera.setFarPlaneDistance(3.5 * radius);
            camera.updateViewportResize(LIGHT_VIEW_SIZE, LIGHT_VIEW_SIZE);
            cameras.add(camera);
            return cameras;
        }

        Vector3Dd position = lightRef.getPosition();
        Vector3Dd toCenter = center.subtract(position);
        double distance = toCenter.length();
        if ( distance > radius &&
             Math.asin(radius / distance) <= MAXIMUM_LIGHT_HALF_ANGLE ) {
            Camera camera = lightCamera(position, toCenter.normalized());
            camera.setFov(2.0 * Math.toDegrees(Math.asin(radius / distance)) *
                LIGHT_VIEW_MARGIN);
            camera.setNearPlaneDistance(0.5 * (distance - radius));
            camera.setFarPlaneDistance(2.0 * (distance + radius));
            cameras.add(camera);
        }
        else {
            Vector3Dd[] directions = {
                new Vector3Dd(1.0, 0.0, 0.0), new Vector3Dd(-1.0, 0.0, 0.0),
                new Vector3Dd(0.0, 1.0, 0.0), new Vector3Dd(0.0, -1.0, 0.0),
                new Vector3Dd(0.0, 0.0, 1.0), new Vector3Dd(0.0, 0.0, -1.0)
            };
            // The views overlap a little, so no lit area is lost on their
            // common borders (the lit regions of a face may overlap: see
            // `divideByLitArea`)
            for ( Vector3Dd direction : directions ) {
                Camera camera = lightCamera(position, direction);
                camera.setFov(90.0 + CUBE_VIEW_OVERLAP);
                camera.setNearPlaneDistance(1.0e-3 * (distance + radius));
                camera.setFarPlaneDistance(2.0 * (distance + radius));
                cameras.add(camera);
            }
        }
        for ( Camera camera : cameras ) {
            camera.updateViewportResize(LIGHT_VIEW_SIZE, LIGHT_VIEW_SIZE);
        }
        return cameras;
    }

    /**
    @return a camera at a position looking along a direction
    */
    private static Camera lightCamera(Vector3Dd position, Vector3Dd front)
    {
        Camera camera = new Camera();
        Vector3Dd upHint = Math.abs(front.z()) < 0.9 ?
            new Vector3Dd(0.0, 0.0, 1.0) : new Vector3Dd(1.0, 0.0, 0.0);
        Vector3Dd left = upHint.crossProduct(front).normalized();
        Vector3Dd up = front.crossProduct(left).normalized();

        camera.setPosition(position);
        camera.setRotation(new Matrix4x4d()
            .withVal(0, 0, front.x()).withVal(0, 1, left.x()).withVal(0, 2, up.x())
            .withVal(1, 0, front.y()).withVal(1, 1, left.y()).withVal(1, 2, up.y())
            .withVal(2, 0, front.z()).withVal(2, 1, left.z()).withVal(2, 2, up.z()));
        camera.updateViewportResize(LIGHT_VIEW_SIZE, LIGHT_VIEW_SIZE);
        return camera;
    }

    /**
    @return the bounding sphere of the vertices of the solids, as {x, y, z,
    radius}, or null if they have no vertices
    */
    private static double[] boundingSphere(List<SimpleBody> solids)
    {
        double[] box = {Double.MAX_VALUE, Double.MAX_VALUE, Double.MAX_VALUE,
                        -Double.MAX_VALUE, -Double.MAX_VALUE, -Double.MAX_VALUE};
        List<Vector3Dd> points = new ArrayList<Vector3Dd>();

        /// BORROW: element of `solids`; valid in this method.
        for ( SimpleBody bodyRef : solids ) {
            /// BORROW: `brepRef`: result of `SceneSolid.getGeometry`; valid in this method.
            if ( !(bodyRef.getGeometry() instanceof PolyhedralBoundedSolid brepRef) ) {
                continue;
            }
            Matrix4x4d transform = bodyRef.getTransformationMatrix();
            for ( int i = 0; i < brepRef.getPolygonsList().size(); i++ ) {
                /// BORROW: result of `CircularArrayList.get`; valid in this method.
                _PolyhedralBoundedSolidFace faceRef = brepRef.getPolygonsList().get(i);
                for ( int j = 0; j < faceRef.getBoundariesList().size(); j++ ) {
                    /// BORROW: result of `CircularArrayList.get`; valid in this method.
                    _PolyhedralBoundedSolidLoop loopRef = faceRef.getBoundariesList().get(j);
                    /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.next`, result of
                    /// `_PolyhedralBoundedSolidLoop.getBoundaryStartHalfEdge`; valid in this
                    /// method.
                    _PolyhedralBoundedSolidHalfEdge heRef =
                        loopRef != null ? loopRef.getBoundaryStartHalfEdge() : null;
                    /// BORROW: `heRef`; valid in this method.
                    _PolyhedralBoundedSolidHalfEdge heStartRef = heRef;
                    if ( heRef == null ) {
                        continue;
                    }
                    do {
                        if ( heRef == null || heRef.getStartingVertex() == null ) {
                            break;
                        }
                        Vector3Dd p = transform.multiply(heRef.getStartingVertex().getPosition());
                        points.add(p);
                        box[0] = Math.min(box[0], p.x());
                        box[1] = Math.min(box[1], p.y());
                        box[2] = Math.min(box[2], p.z());
                        box[3] = Math.max(box[3], p.x());
                        box[4] = Math.max(box[4], p.y());
                        box[5] = Math.max(box[5], p.z());
                        heRef = heRef.next();
                    } while ( heRef != heStartRef );
                }
            }
        }
        if ( points.isEmpty() ) {
            return null;
        }
        Vector3Dd center = new Vector3Dd((box[0] + box[3]) / 2.0,
            (box[1] + box[4]) / 2.0, (box[2] + box[5]) / 2.0);
        double radius = 0.0;
        for ( Vector3Dd p : points ) {
            radius = Math.max(radius, p.subtract(center).length());
        }
        return new double[] {center.x(), center.y(), center.z(), radius};
    }

    /**
    Divides the parts of a visible area by the lit areas of its face for a
    light: the parts inside them get the light. The lit areas are projected
    to the viewing space of the observer and used as clip polygons.
    */
    /// BORROW: `litRef`: valid during the call.
    /// BORROW: `lightRef`: light of the scene of the caller.
    private List<_WeilerAthertonShadedPart> divideByLitArea(
        List<_WeilerAthertonShadedPart> parts, _WeilerAthertonLitFace litRef,
        Light lightRef, Matrix4x4d projection)
    {
        List<_WeilerAthertonShadedPart> result =
            new ArrayList<_WeilerAthertonShadedPart>();

        if ( litRef.isWhole() ) {
            for ( _WeilerAthertonShadedPart part : parts ) {
                result.add(new _WeilerAthertonShadedPart(part.getArea(),
                    withLight(part.getLights(), lightRef)));
            }
            return result;
        }

        List<_WeilerAthertonArea> regions = new ArrayList<_WeilerAthertonArea>();
        /// BORROW: element of `regions`; valid in this method.
        for ( List<List<Vector3Dd>> regionRef : litRef.getRegions() ) {
            /// ARENA: area of the current rendering; it lives while the rendering uses it.
            _WeilerAthertonArea areaRef = projectRegion(regionRef, projection);
            if ( areaRef != null ) {
                regions.add(areaRef);
            }
        }
        for ( _WeilerAthertonShadedPart part : parts ) {
            // Each lit region takes its part of what the previous ones left,
            // so regions that overlap (from the views of a cube) are counted
            // once
            List<_WeilerAthertonArea> remaining = new ArrayList<_WeilerAthertonArea>();
            List<_WeilerAthertonArea> litAreas = new ArrayList<_WeilerAthertonArea>();
            remaining.add(part.getArea());
            /// BORROW: element of `regions`; valid in this method.
            for ( _WeilerAthertonArea regionRef : regions ) {
                List<_WeilerAthertonArea> next = new ArrayList<_WeilerAthertonArea>();
                /// ARENA: area of the current rendering; it lives while the rendering uses it.
                for ( _WeilerAthertonArea areaRef : remaining ) {
                    if ( !areaRef.overlapsBox(regionRef) ) {
                        next.add(areaRef);
                        continue;
                    }
                    verifiedClip(regionRef, areaRef, litAreas, next);
                }
                remaining = next;
            }
            if ( !litAreas.isEmpty() ) {
                List<Light> lights = withLight(part.getLights(), lightRef);
                /// ARENA: area of the current rendering; it lives while the rendering uses it.
                for ( _WeilerAthertonArea areaRef : litAreas ) {
                    result.add(new _WeilerAthertonShadedPart(areaRef, lights));
                }
            }
            /// ARENA: area of the current rendering; it lives while the rendering uses it.
            for ( _WeilerAthertonArea areaRef : remaining ) {
                result.add(new _WeilerAthertonShadedPart(areaRef, part.getLights()));
            }
        }
        return result;
    }

    /// BORROW: `lightRef`: light of the scene of the caller.
    private static List<Light> withLight(List<Light> lights, Light lightRef)
    {
        List<Light> result = new ArrayList<Light>(lights);
        result.add(lightRef);
        return result;
    }

    /**
    Projects a lit region (in world coordinates) to the viewing space of the
    observer, clipped against its near and far planes.
    @return the region, with its main contours counterclockwise and its holes
    clockwise, or null if nothing of it is left
    */
    /// ARENA (return): area of the current rendering, or null; it lives while the rendering uses
    /// it.
    private static _WeilerAthertonArea projectRegion(
        List<List<Vector3Dd>> region, Matrix4x4d projection)
    {
        /// OWN: used only in this method, handed to `polygon`.
        Polygon2D polygon = new Polygon2D();
        polygon.getLoops().clear();

        for ( List<Vector3Dd> contour : region ) {
            List<Vector4Dd> clipLoop = new ArrayList<Vector4Dd>();
            for ( Vector3Dd p : contour ) {
                clipLoop.add(projection.multiply(new Vector4Dd(p)));
            }
            clipLoop = clipAgainstPlane(clipLoop, 1.0);
            clipLoop = clipAgainstPlane(clipLoop, -1.0);
            if ( clipLoop.size() < 3 ) {
                continue;
            }
            List<double[]> loop = new ArrayList<double[]>();
            for ( Vector4Dd p : clipLoop ) {
                Vector4Dd ndc = p.dividedByW();
                loop.add(new double[] {SCALE * ndc.x(), SCALE * ndc.y()});
            }
            if ( Math.abs(signedArea(loop)) > AREA_EPSILON ) {
                addLoop(polygon, loop);
            }
        }
        if ( polygon.getLoops().isEmpty() ) {
            return null;
        }
        // The light and the observer see the same side of the face, so the
        // orientation is kept; it is checked anyway
        if ( enclosedArea(polygon) < 0.0 ) {
            for ( _Polygon2DContour loop : polygon.getLoops() ) {
                Collections.reverse(loop.getVertices());
            }
        }
        /// ARENA: area of the current rendering; it lives while the rendering uses it.
        _WeilerAthertonArea areaRef = new _WeilerAthertonArea(polygon);
        return areaRef.getArea() > AREA_EPSILON ? areaRef : null;
    }

    /// BORROW: `polygonRef`: valid during the call.
    /// OWN (return): new object; the caller holds it.
    private static Polygon2D toNormalizedDeviceCoordinates(Polygon2D polygonRef)
    {
        /// OWN: returned to the caller.
        Polygon2D ndc = new Polygon2D();
        ndc.getLoops().clear();
        /// BORROW: element of a list; valid in this method.
        for ( _Polygon2DContour loopRef : polygonRef.getLoops() ) {
            ndc.nextLoop();
            for ( Vertex2D v : loopRef.getVertices() ) {
                ndc.addVertex(v.getX() / SCALE, v.getY() / SCALE);
            }
        }
        return ndc;
    }

    //= Hidden surface algorithm ==========================================

    /**
    Solves the hidden surface problem in the area of a clip polygon, as in
    [WEIL1977].215-216 (steps b, c and d), outputting the visible polygons of
    that area.
    @param clipPolygonRef source polygon whose original copy is the clip
    template
    @param polygonList polygons to sort
    @return the outside list: the parts of the polygons outside of the clip
    polygon, still to be solved
    */
    /// ARENA: `clipPolygonRef`: source of the current rendering; it lives while the rendering uses
    /// it.
    private List<_WeilerAthertonPiece> subdivide(
        _WeilerAthertonSourcePolygon clipPolygonRef,
        List<_WeilerAthertonPiece> polygonList)
    {
        List<_WeilerAthertonPiece> insideList = new ArrayList<_WeilerAthertonPiece>();
        List<_WeilerAthertonPiece> outsideList = new ArrayList<_WeilerAthertonPiece>();
        int i;

        // Step b): x-y polygon area sort to the area of the clip polygon
        for ( i = 0; i < polygonList.size(); i++ ) {
            clipPiece(clipPolygonRef, polygonList.get(i), insideList, outsideList);
        }

        // Step c): removal of the polygons behind the clip polygon
        insideList = removePolygonsBehind(clipPolygonRef, insideList);

        // Step d): a polygon in front of the clip polygon reveals an error in
        // the initial depth sort: the region is subdivided recursively with
        // the offending polygon as clip polygon and the inside list as input
        // (figure 3). If it is on the stack, it is a cyclic overlap
        // (figure 4a), and all the material behind it was already removed.
        while ( true ) {
            /// BORROW: `pieceRef`; valid in this method.
            _WeilerAthertonPiece offendingRef = null;
            for ( i = 0; i < insideList.size(); i++ ) {
                /// BORROW: element of `insideList`; valid in this method.
                _WeilerAthertonPiece pieceRef = insideList.get(i);
                if ( pieceRef.getSource() != clipPolygonRef &&
                     !clipStack.contains(pieceRef.getSource()) ) {
                    offendingRef = pieceRef;
                    break;
                }
            }
            if ( offendingRef == null ) {
                break;
            }
            clipStack.add(clipPolygonRef);
            insideList = subdivide(offendingRef.getSource(), insideList);
            clipStack.remove(clipStack.size() - 1);
        }

        // The inside list is displayed: first the parts of the clip polygon,
        // then the parts of the cyclic overlaps, which are in front of it
        for ( i = 0; i < insideList.size(); i++ ) {
            if ( insideList.get(i).getSource() == clipPolygonRef ) {
                display(insideList.get(i));
            }
        }
        for ( i = 0; i < insideList.size(); i++ ) {
            if ( insideList.get(i).getSource() != clipPolygonRef ) {
                display(insideList.get(i));
            }
        }
        return outsideList;
    }

    /**
    Clips a polygon to the area of the original copy of the clip polygon,
    placing its parts on the inside and outside lists.
    */
    /// BORROW: `clipPolygonRef`: valid during the call.
    /// ARENA: `pieceRef`: piece of the current rendering; it lives while the rendering uses it.
    private void clipPiece(_WeilerAthertonSourcePolygon clipPolygonRef,
                           _WeilerAthertonPiece pieceRef,
                           List<_WeilerAthertonPiece> insideList,
                           List<_WeilerAthertonPiece> outsideList)
    {
        // The parts of a polygon are inside its own original copy
        if ( pieceRef.getSource() == clipPolygonRef ) {
            insideList.add(pieceRef);
            return;
        }
        // Areas that do not overlap need no clip
        if ( !pieceRef.getArea().overlapsBox(clipPolygonRef.getTemplate()) ) {
            outsideList.add(pieceRef);
            return;
        }

        List<_WeilerAthertonArea> inside = new ArrayList<_WeilerAthertonArea>();
        List<_WeilerAthertonArea> outside = new ArrayList<_WeilerAthertonArea>();
        verifiedClip(clipPolygonRef.getTemplate(), pieceRef.getArea(), inside, outside);
        /// ARENA: area of the current rendering; it lives while the rendering uses it.
        for ( _WeilerAthertonArea areaRef : inside ) {
            insideList.add(new _WeilerAthertonPiece(areaRef, pieceRef.getSource()));
        }
        /// ARENA: area of the current rendering; it lives while the rendering uses it.
        for ( _WeilerAthertonArea areaRef : outside ) {
            outsideList.add(new _WeilerAthertonPiece(areaRef, pieceRef.getSource()));
        }
    }

    /**
    Step c) of [WEIL1977].216: the polygons of the inside list located behind
    the clip polygon are hidden from view. A polygon partially in front of
    it (penetrating it) is divided, and only its front part is kept.
    @return the new inside list
    */
    /// BORROW: `clipPolygonRef`: valid during the call.
    private List<_WeilerAthertonPiece> removePolygonsBehind(
        _WeilerAthertonSourcePolygon clipPolygonRef,
        List<_WeilerAthertonPiece> insideList)
    {
        List<_WeilerAthertonPiece> remaining = new ArrayList<_WeilerAthertonPiece>();
        int i;

        for ( i = 0; i < insideList.size(); i++ ) {
            /// BORROW: element of `insideList`; valid in this method.
            _WeilerAthertonPiece pieceRef = insideList.get(i);
            if ( pieceRef.getSource() == clipPolygonRef ) {
                remaining.add(pieceRef);
                continue;
            }
            switch ( classifyDepth(clipPolygonRef, pieceRef) ) {
              case IN_FRONT:
                remaining.add(pieceRef);
                break;
              case PENETRATING:
                addFrontPart(clipPolygonRef, pieceRef, remaining);
                break;
              case BEHIND:
              default:
                break;
            }
        }
        return remaining;
    }

    /**
    The difference between the depth of a piece and the depth of the clip
    polygon is an affine function over the x-y plane (both are planes in the
    viewing space), so its extremes over the piece are at its vertices.
    @return BEHIND if no part of the piece is in front of the clip polygon
    (including the coplanar case), IN_FRONT if no part is behind it, or
    PENETRATING otherwise
    */
    /// BORROW: `clipPolygonRef`, `pieceRef`: valid during the call.
    private static int classifyDepth(_WeilerAthertonSourcePolygon clipPolygonRef,
                                     _WeilerAthertonPiece pieceRef)
    {
        boolean front = false;
        boolean behind = false;

        /// BORROW: element of a list; valid in this method.
        for ( _Polygon2DContour loopRef : pieceRef.getArea().getPolygon().getLoops() ) {
            for ( Vertex2D v : loopRef.getVertices() ) {
                double difference = pieceRef.getSource().depthAt(v.getX(), v.getY()) -
                    clipPolygonRef.depthAt(v.getX(), v.getY());
                if ( difference < -DEPTH_EPSILON ) {
                    front = true;
                }
                else if ( difference > DEPTH_EPSILON ) {
                    behind = true;
                }
            }
        }
        if ( front && behind ) {
            return PENETRATING;
        }
        return front ? IN_FRONT : BEHIND;
    }

    /**
    Divides a piece penetrating the clip polygon by the projection of the
    intersection of their planes, where their depths are equal, keeping
    only the part in front of the clip polygon. The half plane in front is
    taken as a convex polygon covering the piece, to which the piece is
    clipped.
    */
    /// BORROW: `clipPolygonRef`, `pieceRef`: valid during the call.
    private void addFrontPart(_WeilerAthertonSourcePolygon clipPolygonRef,
                              _WeilerAthertonPiece pieceRef,
                              List<_WeilerAthertonPiece> remaining)
    {
        // Points with da*x + db*y + dc < 0 are in front of the clip polygon
        double da = pieceRef.getSource().getDepthSlopeX() - clipPolygonRef.getDepthSlopeX();
        double db = pieceRef.getSource().getDepthSlopeY() - clipPolygonRef.getDepthSlopeY();
        double dc = pieceRef.getSource().getDepthOffset() - clipPolygonRef.getDepthOffset();
        /// BORROW: result of `_WeilerAthertonPiece.getArea`; valid in this method.
        _WeilerAthertonArea areaRef = pieceRef.getArea();
        double margin = 1.0 + 0.01 * ((areaRef.getMaxX() - areaRef.getMinX()) +
            (areaRef.getMaxY() - areaRef.getMinY()));
        double[][] box = {
            {areaRef.getMinX() - margin, areaRef.getMinY() - margin},
            {areaRef.getMaxX() + margin, areaRef.getMinY() - margin},
            {areaRef.getMaxX() + margin, areaRef.getMaxY() + margin},
            {areaRef.getMinX() - margin, areaRef.getMaxY() + margin}
        };
        List<double[]> halfPlane = new ArrayList<double[]>();
        int i;

        // Sutherland-Hodgman clip of the (convex) box by the line
        for ( i = 0; i < box.length; i++ ) {
            /// BORROW: element of `box`; valid in this method.
            double[] pRef = box[i];
            /// BORROW: element of `box`; valid in this method.
            double[] qRef = box[(i + 1) % box.length];
            double fp = da * pRef[0] + db * pRef[1] + dc;
            double fq = da * qRef[0] + db * qRef[1] + dc;
            if ( fp <= 0.0 ) {
                halfPlane.add(pRef);
            }
            if ( (fp < 0.0 && fq > 0.0) || (fp > 0.0 && fq < 0.0) ) {
                double t = fp / (fp - fq);
                halfPlane.add(new double[] {pRef[0] + t * (qRef[0] - pRef[0]),
                                            pRef[1] + t * (qRef[1] - pRef[1])});
            }
        }
        if ( halfPlane.size() < 3 ) {
            return;
        }

        /// OWN: handed to `polygon`.
        Polygon2D frontRegion = new Polygon2D();
        /// BORROW: element of `box`; valid in this method.
        for ( double[] pRef : halfPlane ) {
            frontRegion.addVertex(pRef[0], pRef[1]);
        }
        List<_WeilerAthertonArea> front = new ArrayList<_WeilerAthertonArea>();
        List<_WeilerAthertonArea> back = new ArrayList<_WeilerAthertonArea>();
        verifiedClip(new _WeilerAthertonArea(frontRegion), areaRef, front, back);
        /// ARENA: area of the current rendering; it lives while the rendering uses it.
        for ( _WeilerAthertonArea partRef : front ) {
            remaining.add(new _WeilerAthertonPiece(partRef, pieceRef.getSource()));
        }
    }

    /// ARENA: `pieceRef`: piece of the current rendering; it lives while the rendering uses it.
    private void display(_WeilerAthertonPiece pieceRef)
    {
        output.add(pieceRef);
    }

    //= Verified clips ====================================================

    /**
    Clips a subject polygon to the area of a clip polygon with
    `WeilerAthertonPolygonClipper`, verifying the result (see the class
    documentation): if it is not consistent, the clip is repeated with the
    clip polygon slightly moved. If no attempt succeeds, the clip is solved
    by the half planes of the clip polygon (`clipByConvexPolygon`), or of
    the convex trapezoids of a concave one (`trapezoids`).
    @param clipRef clip polygon
    @param subjectRef polygon to clip
    @param inside receives the parts of the subject inside the clip polygon
    @param outside receives the parts of the subject outside of it
    */
    /// BORROW: `clipRef`: valid during the call.
    /// ARENA: `subjectRef`: area of the current rendering; it lives while the rendering uses it.
    private void verifiedClip(_WeilerAthertonArea clipRef,
                              _WeilerAthertonArea subjectRef,
                              List<_WeilerAthertonArea> inside,
                              List<_WeilerAthertonArea> outside)
    {
        int attempt;

        for ( attempt = 0; attempt <= MAXIMUM_RETRIES; attempt++ ) {
            double shift = attempt * RETRY_SHIFT;
            // Golden angle: the directions of the moves do not repeat
            double angle = attempt * 2.399963229728653;
            /// OWN: moved copy of the clip polygon, used only in this method; null at the attempt
            /// 0.
            Polygon2D moved = attempt == 0 ? null :
                translated(clipRef.getPolygon(), shift * Math.cos(angle),
                           shift * Math.sin(angle));
            /// BORROW: `moved` or polygon of the clip area; valid in this method.
            Polygon2D clipPolygonRef = moved != null ? moved : clipRef.getPolygon();
            Polygon2D insidePolygon = new Polygon2D();
            Polygon2D outsidePolygon = new Polygon2D();

            clipper.clipPolygons(clipPolygonRef, subjectRef.getPolygon(), insidePolygon,
                outsidePolygon);
            if ( clipper.isLastClipAbandoned() ) {
                continue;
            }
            /// OWN: used only in this method; released at its end.
            Polygon2D insideClean = withoutDegenerateContours(insidePolygon);
            /// OWN: used only in this method; released at its end.
            Polygon2D outsideClean = withoutDegenerateContours(outsidePolygon);
            if ( isConsistentClip(clipRef, clipPolygonRef, subjectRef, insideClean,
                                  outsideClean, shift) ) {
                addWithoutSlivers(inside, insideClean);
                addWithoutSlivers(outside, outsideClean);
                return;
            }
        }

        // The clipper could not solve the contacts: a convex clip polygon
        // (the usual case) is solved exactly by half planes instead, and a
        // concave one by the half planes of its trapezoids
        if ( isConvex(clipRef.getPolygon()) ) {
            clipByConvexPolygon(clipRef.getPolygon(), subjectRef, inside, outside);
            return;
        }
        List<_WeilerAthertonArea> remaining = new ArrayList<_WeilerAthertonArea>();
        remaining.add(subjectRef);
        /// BORROW: element of `pieces`; valid in this method.
        for ( Polygon2D trapezoidRef : trapezoids(clipRef.getPolygon()) ) {
            List<_WeilerAthertonArea> next = new ArrayList<_WeilerAthertonArea>();
            /// ARENA: area of the current rendering; it lives while the rendering uses it.
            _WeilerAthertonArea trapezoidAreaRef = new _WeilerAthertonArea(trapezoidRef);
            /// BORROW: element of `remaining`; valid in this method.
            for ( _WeilerAthertonArea areaRef : remaining ) {
                if ( areaRef.overlapsBox(trapezoidAreaRef) ) {
                    clipByConvexPolygon(trapezoidRef, areaRef, inside, next);
                }
                else {
                    next.add(areaRef);
                }
            }
            remaining = next;
        }
        outside.addAll(remaining);
    }

    /**
    Decomposes a polygon (with holes, filled by the even-odd rule) in convex
    trapezoids that do not overlap: between each pair of consecutive x
    coordinates of its vertices, the edges crossing that vertical slab,
    sorted from bottom to top, bound the polygon by pairs.
    @return the trapezoids, counterclockwise and without repeated vertices
    */
    /// BORROW: `polygonRef`: valid during the call.
    private static List<Polygon2D> trapezoids(Polygon2D polygonRef)
    {
        List<Polygon2D> result = new ArrayList<Polygon2D>();
        List<double[]> edges = new ArrayList<double[]>();
        List<Double> xs = new ArrayList<Double>();

        /// BORROW: element of a list; valid in this method.
        for ( _Polygon2DContour loopRef : polygonRef.getLoops() ) {
            int n = loopRef.getVertices().size();
            for ( int i = 0; i < n; i++ ) {
                Vertex2D p = loopRef.getVertices().get(i);
                Vertex2D q = loopRef.getVertices().get((i + 1) % n);
                xs.add(p.getX());
                if ( p.getX() != q.getX() ) {
                    edges.add(p.getX() < q.getX() ? new double[] {p.getX(), p.getY(), q.getX(), q.getY()} :
                                          new double[] {q.getX(), q.getY(), p.getX(), p.getY()});
                }
            }
        }
        Collections.sort(xs);
        for ( int i = 0; i + 1 < xs.size(); i++ ) {
            double x0 = xs.get(i);
            double x1 = xs.get(i + 1);
            if ( x1 <= x0 ) {
                continue;
            }
            double xm = (x0 + x1) / 2.0;
            List<double[]> crossing = new ArrayList<double[]>();
            for ( double[] e : edges ) {
                if ( e[0] <= x0 && e[2] >= x1 ) {
                    double slope = (e[3] - e[1]) / (e[2] - e[0]);
                    crossing.add(new double[] {e[1] + slope * (x0 - e[0]),
                        e[1] + slope * (x1 - e[0]), e[1] + slope * (xm - e[0])});
                }
            }
            crossing.sort((a, b) -> Double.compare(a[2], b[2]));
            for ( int j = 0; j + 1 < crossing.size(); j += 2 ) {
                double[] low = crossing.get(j);
                double[] high = crossing.get(j + 1);
                List<double[]> corners = new ArrayList<double[]>();
                addDistinct(corners, x0, low[0]);
                addDistinct(corners, x1, low[1]);
                addDistinct(corners, x1, high[1]);
                addDistinct(corners, x0, high[0]);
                if ( corners.size() >= 3 &&
                     Math.abs(signedArea(corners)) > AREA_EPSILON ) {
                    /// OWN: handed to list `result`.
                    Polygon2D trapezoid = new Polygon2D();
                    trapezoid.getLoops().clear();
                    addLoop(trapezoid, corners);
                    result.add(trapezoid);
                }
            }
        }
        return result;
    }

    private static void addDistinct(List<double[]> points, double x, double y)
    {
        if ( !points.isEmpty() ) {
            double[] last = points.get(points.size() - 1);
            double[] first = points.get(0);
            if ( Math.hypot(last[0] - x, last[1] - y) <= MINIMUM_EDGE_LENGTH ||
                 Math.hypot(first[0] - x, first[1] - y) <= MINIMUM_EDGE_LENGTH ) {
                return;
            }
        }
        points.add(new double[] {x, y});
    }

    /**
    Clips a polygon to a convex one, by the half planes of its edges
    (Sutherland-Hodgman, [FOLE1992].3.14.1, for each contour): the inside part
    is the subject within all the half planes, and the outside part is the
    union of the disjoint parts outside of each edge and inside of the
    previous ones. The parts may have degenerate edges along the clip edges,
    harmless for their areas.
    @param clipRef a convex counterclockwise polygon (see `isConvex`)
    */
    /// BORROW: `clipRef`, `subjectRef`: valid during the call.
    private static void clipByConvexPolygon(Polygon2D clipRef,
                                            _WeilerAthertonArea subjectRef,
                                            List<_WeilerAthertonArea> inside,
                                            List<_WeilerAthertonArea> outside)
    {
        List<Vertex2D> vertices = clipRef.getLoops().get(0).getVertices();
        /// BORROW: polygon of the subject area at first, then the last intermediate polygon, held
        /// only here; null when nothing is left; valid in this method.
        Polygon2D remainingRef = subjectRef.getPolygon();
        int n = vertices.size();

        for ( int i = 0; i < n && remainingRef != null; i++ ) {
            Vertex2D p = vertices.get(i);
            Vertex2D q = vertices.get((i + 1) % n);
            // An edge of (almost) no length gives no direction: its half
            // plane would cut at random
            if ( Math.hypot(q.getX() - p.getX(), q.getY() - p.getY()) <= MINIMUM_EDGE_LENGTH ) {
                continue;
            }
            // Inside is at the left of the edge: a*x + b*y + c >= 0
            double a = -(q.getY() - p.getY());
            double b = q.getX() - p.getX();
            double c = -(a * p.getX() + b * p.getY());
            /// OWN: used only in this method; released at its end.
            Polygon2D out = clipByHalfPlane(remainingRef, -a, -b, -c);
            if ( out != null ) {
                addWithoutSlivers(outside, out);
            }
            remainingRef = clipByHalfPlane(remainingRef, a, b, c);
        }
        if ( remainingRef != null ) {
            addWithoutSlivers(inside, remainingRef);
        }
    }

    /**
    @return the part of a polygon where a*x + b*y + c >= 0 (each contour
    clipped by Sutherland-Hodgman), or null if nothing is left
    */
    /// BORROW: `polygonRef`: valid during the call.
    /// OWN (return): new object; the caller holds it.
    private static Polygon2D clipByHalfPlane(Polygon2D polygonRef, double a,
                                             double b, double c)
    {
        /// OWN: used only in this method; released at its end.
        Polygon2D result = new Polygon2D();
        result.getLoops().clear();
        /// BORROW: element of a list; valid in this method.
        for ( _Polygon2DContour loopRef : polygonRef.getLoops() ) {
            List<double[]> clipped = new ArrayList<double[]>();
            int n = loopRef.getVertices().size();
            for ( int i = 0; i < n; i++ ) {
                Vertex2D p = loopRef.getVertices().get(i);
                Vertex2D q = loopRef.getVertices().get((i + 1) % n);
                double fp = a * p.getX() + b * p.getY() + c;
                double fq = a * q.getX() + b * q.getY() + c;
                if ( fp >= 0.0 ) {
                    clipped.add(new double[] {p.getX(), p.getY()});
                }
                if ( (fp >= 0.0) != (fq >= 0.0) ) {
                    double t = fp / (fp - fq);
                    clipped.add(new double[] {p.getX() + t * (q.getX() - p.getX()),
                                              p.getY() + t * (q.getY() - p.getY())});
                }
            }
            if ( clipped.size() >= 3 ) {
                addLoop(result, clipped);
            }
        }
        return withoutDegenerateContours(result);
    }

    /**
    @return true if the polygon has one contour, counterclockwise and convex
    */
    /// BORROW: `polygonRef`: valid during the call.
    private static boolean isConvex(Polygon2D polygonRef)
    {
        if ( polygonRef.getLoops().size() != 1 ) {
            return false;
        }
        List<Vertex2D> vertices = polygonRef.getLoops().get(0).getVertices();
        int n = vertices.size();
        if ( n < 3 || signedArea(polygonRef.getLoops().get(0)) <= 0.0 ) {
            return false;
        }
        for ( int i = 0; i < n; i++ ) {
            Vertex2D p = vertices.get(i);
            Vertex2D q = vertices.get((i + 1) % n);
            Vertex2D r = vertices.get((i + 2) % n);
            double cross = (q.getX() - p.getX()) * (r.getY() - q.getY()) - (q.getY() - p.getY()) * (r.getX() - q.getX());
            double scale = Math.hypot(q.getX() - p.getX(), q.getY() - p.getY()) *
                Math.hypot(r.getX() - q.getX(), r.getY() - q.getY());
            if ( cross < -1.0e-9 * scale ) {
                return false;
            }
        }
        return true;
    }

    /**
    @return true if the inside and outside parts of a clip add up to the
    subject and are within the expected bounds
    */
    /// BORROW: `clipRef`, `clipPolygonRef`, `subjectRef`, `insideRef`, `outsideRef`: valid during
    /// the call.
    private static boolean isConsistentClip(_WeilerAthertonArea clipRef,
                                            Polygon2D clipPolygonRef,
                                            _WeilerAthertonArea subjectRef,
                                            Polygon2D insideRef,
                                            Polygon2D outsideRef,
                                            double shift)
    {
        double insideArea = insideRef != null ? enclosedArea(insideRef) : 0.0;
        double outsideArea = outsideRef != null ? enclosedArea(outsideRef) : 0.0;
        double length = shift + SLIVER_WIDTH;
        double tolerance = 1.0e-7 * subjectRef.getArea() + AREA_EPSILON +
            4.0 * length * (subjectRef.getPerimeter() + 2.0 *
                ((subjectRef.getMaxX() - subjectRef.getMinX()) + (subjectRef.getMaxY() - subjectRef.getMinY())));

        if ( insideArea < -tolerance || outsideArea < -tolerance ) {
            return false;
        }
        if ( Math.abs(insideArea + outsideArea - subjectRef.getArea()) > tolerance ) {
            return false;
        }
        if ( insideArea > Math.min(subjectRef.getArea(), clipRef.getArea()) + tolerance ) {
            return false;
        }
        if ( insideRef != null ) {
            double[] box = boundingBox(insideRef);
            double slack = 2.0 * length;
            if ( box[0] < Math.max(subjectRef.getMinX(), clipRef.getMinX()) - slack ||
                 box[1] < Math.max(subjectRef.getMinY(), clipRef.getMinY()) - slack ||
                 box[2] > Math.min(subjectRef.getMaxX(), clipRef.getMaxX()) + slack ||
                 box[3] > Math.min(subjectRef.getMaxY(), clipRef.getMaxY()) + slack ) {
                return false;
            }
        }
        if ( outsideRef != null ) {
            double[] box = boundingBox(outsideRef);
            double slack = 2.0 * length;
            if ( box[0] < subjectRef.getMinX() - slack || box[1] < subjectRef.getMinY() - slack ||
                 box[2] > subjectRef.getMaxX() + slack || box[3] > subjectRef.getMaxY() + slack ) {
                return false;
            }
        }
        // At sample points of the four polygons, far from all their
        // borders, a point is in the inside part if and only if it is in the
        // subject and in the clip polygon, and it is in the outside part if
        // and only if it is in the subject and not in the clip polygon. It
        // fails when the clipper misses contacts of the contours: i.e. a
        // piece inscribed in the clip polygon (all its vertices on its
        // border), or a contour of the subject identical to the clip polygon
        double slack = 2.0 * length;
        List<double[]> samples = samplePoints(clipPolygonRef);
        samples.addAll(samplePoints(subjectRef.getPolygon()));
        if ( insideRef != null ) {
            samples.addAll(samplePoints(insideRef));
        }
        if ( outsideRef != null ) {
            samples.addAll(samplePoints(outsideRef));
        }
        _WeilerAthertonEdgeGrid clipBorder =
            new _WeilerAthertonEdgeGrid(clipPolygonRef, slack);
        _WeilerAthertonEdgeGrid subjectBorder =
            new _WeilerAthertonEdgeGrid(subjectRef.getPolygon(), slack);
        /// OWN: used only in this method; released at its end.
        _WeilerAthertonEdgeGrid insideBorder = insideRef != null ?
            new _WeilerAthertonEdgeGrid(insideRef, slack) : null;
        /// OWN: used only in this method; released at its end.
        _WeilerAthertonEdgeGrid outsideBorder = outsideRef != null ?
            new _WeilerAthertonEdgeGrid(outsideRef, slack) : null;
        for ( double[] point : samples ) {
            double x = point[0];
            double y = point[1];
            if ( clipBorder.isNearBorder(x, y) ||
                 subjectBorder.isNearBorder(x, y) ) {
                continue;
            }
            boolean inSubject = contains(subjectRef.getPolygon(), x, y);
            boolean inClip = contains(clipPolygonRef, x, y);
            if ( !isOnExpectedSide(insideRef, insideBorder, x, y,
                                   inSubject && inClip) ||
                 !isOnExpectedSide(outsideRef, outsideBorder, x, y,
                                   inSubject && !inClip) ) {
                return false;
            }
        }
        return true;
    }

    /**
    @param partRef a part of the clip result (null if empty)
    @param borderRef index of the edges of the part
    @param expected true if the point must be in the part
    @return true if the point is in the part as expected, or it is too close
    to its border to tell
    */
    /// BORROW: `partRef`, `borderRef`: valid during the call.
    private static boolean isOnExpectedSide(Polygon2D partRef,
                                            _WeilerAthertonEdgeGrid borderRef,
                                            double x, double y,
                                            boolean expected)
    {
        if ( partRef == null ) {
            return !expected;
        }
        return contains(partRef, x, y) == expected || borderRef.isNearBorder(x, y);
    }

    /**
    @return sample points of a polygon, as {x, y} pairs: its vertices, the
    middle points of its edges, and the centroids of the triangles at its
    vertices (inside the polygon at its ears)
    */
    /// BORROW: `polygonRef`: valid during the call.
    private static List<double[]> samplePoints(Polygon2D polygonRef)
    {
        List<double[]> points = new ArrayList<double[]>();
        /// BORROW: element of a list; valid in this method.
        for ( _Polygon2DContour loopRef : polygonRef.getLoops() ) {
            int n = loopRef.getVertices().size();
            for ( int i = 0; i < n; i++ ) {
                Vertex2D p = loopRef.getVertices().get((i + n - 1) % n);
                Vertex2D q = loopRef.getVertices().get(i);
                Vertex2D r = loopRef.getVertices().get((i + 1) % n);
                points.add(new double[] {q.getX(), q.getY()});
                points.add(new double[] {(q.getX() + r.getX()) / 2.0, (q.getY() + r.getY()) / 2.0});
                points.add(new double[] {(p.getX() + q.getX() + r.getX()) / 3.0,
                                         (p.getY() + q.getY() + r.getY()) / 3.0});
            }
        }
        return points;
    }

    /**
    Adds the parts of a clip result to a list, discarding the contours that
    are degenerate strips (see `SLIVER_WIDTH`).
    */
    /// BORROW: `polygonRef`: valid during the call.
    private static void addWithoutSlivers(List<_WeilerAthertonArea> list,
                                          Polygon2D polygonRef)
    {
        if ( polygonRef == null ) {
            return;
        }
        /// OWN: used only in this method, handed to `polygonRef`.
        Polygon2D clean = new Polygon2D();
        boolean empty = true;
        clean.getLoops().clear();
        /// BORROW: element of a list; valid in this method.
        for ( _Polygon2DContour loopRef : polygonRef.getLoops() ) {
            double area = Math.abs(signedArea(loopRef));
            double halfPerimeter = perimeter(loopRef) / 2.0;
            if ( halfPerimeter <= 0.0 || area / halfPerimeter < SLIVER_WIDTH ) {
                continue;
            }
            copyLoop(clean, loopRef);
            empty = false;
        }
        if ( !empty ) {
            /// ARENA: area of the current rendering; it lives while the rendering uses it.
            _WeilerAthertonArea areaRef = new _WeilerAthertonArea(clean);
            if ( areaRef.getArea() > AREA_EPSILON ) {
                list.add(areaRef);
            }
        }
    }

    //= Input polygons ====================================================

    /**
    Transforms the faces of the solids to the viewing space, removing the
    faces facing away from the observer and clipping them to the view.
    */
    private List<_WeilerAthertonSourcePolygon> buildInputPolygons(
        List<SimpleBody> solids, Camera camera)
    {
        List<_WeilerAthertonSourcePolygon> sources =
            new ArrayList<_WeilerAthertonSourcePolygon>();
        Matrix4x4d projection = camera.calculateProjectionMatrix();
        double depthSign = depthSign(camera, projection);
        /// OWN: handed to `polygon`.
        Polygon2D windowPolygon = new Polygon2D();
        int i;

        windowPolygon.addVertex(-SCALE, -SCALE);
        windowPolygon.addVertex(SCALE, -SCALE);
        windowPolygon.addVertex(SCALE, SCALE);
        windowPolygon.addVertex(-SCALE, SCALE);
        /// ARENA: area of the current rendering; it lives while the rendering uses it.
        _WeilerAthertonArea windowRef = new _WeilerAthertonArea(windowPolygon);

        /// BORROW: element of `solids`; valid in this method.
        for ( SimpleBody bodyRef : solids ) {
            /// BORROW: result of `SceneSolid.getGeometry`; valid in this method.
            Geometry geometryRef = bodyRef.getGeometry();
            /// BORROW: `brepRef`: `geometryRef`; valid in this method.
            if ( !(geometryRef instanceof PolyhedralBoundedSolid brepRef) ) {
                continue;
            }
            Matrix4x4d transform = bodyRef.getTransformationMatrix();
            for ( i = 0; i < brepRef.getPolygonsList().size(); i++ ) {
                /// BORROW: result of `CircularArrayList.get`; valid in this method.
                _PolyhedralBoundedSolidFace faceRef = brepRef.getPolygonsList().get(i);
                /// BORROW: result of `HiddenSurfaceRenderer.buildInputPolygon`; valid in this
                /// method.
                _WeilerAthertonSourcePolygon sourceRef = buildInputPolygon(faceRef,
                    bodyRef, transform, camera, projection, depthSign, windowRef);
                if ( sourceRef != null ) {
                    sources.add(sourceRef);
                }
            }
        }
        return sources;
    }

    /// ARENA: `faceRef`: face of the B-rep solid of its body; released with the solid.
    /// BORROW: `bodyRef`: kept in attribute `bodyRef` (see its owner).
    /// BORROW: `windowRef`: valid during the call.
    /// ARENA (return): source of the current rendering, or null; it lives while the rendering uses
    /// it.
    private _WeilerAthertonSourcePolygon buildInputPolygon(
        _PolyhedralBoundedSolidFace faceRef, SimpleBody bodyRef,
        Matrix4x4d transform, Camera camera, Matrix4x4d projection,
        double depthSign, _WeilerAthertonArea windowRef)
    {
        /// OWN: handed to `worldPlane`; it lives while the rendering uses it.
        InfinitePlane worldPlane = worldContainingPlane(faceRef, bodyRef, transform);
        if ( worldPlane == null || !isFrontFace(worldPlane, camera) ) {
            return null;
        }

        // Projection of each loop, clipped in homogeneous coordinates against
        // the near and far planes
        List<List<double[]>> loops = new ArrayList<List<double[]>>();
        boolean complete = true;
        for ( int i = 0; i < faceRef.getBoundariesList().size(); i++ ) {
            /// BORROW: result of `CircularArrayList.get`; valid in this method.
            _PolyhedralBoundedSolidLoop loopRef = faceRef.getBoundariesList().get(i);
            List<Vector4Dd> clipLoop = new ArrayList<Vector4Dd>();
            if ( loopRef == null || loopRef.getBoundaryStartHalfEdge() == null ) {
                continue;
            }
            /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.next`, result of
            /// `_PolyhedralBoundedSolidLoop.getBoundaryStartHalfEdge`; valid in this method.
            _PolyhedralBoundedSolidHalfEdge heRef = loopRef.getBoundaryStartHalfEdge();
            /// BORROW: `heRef`; valid in this method.
            _PolyhedralBoundedSolidHalfEdge heStartRef = heRef;
            do {
                if ( heRef == null || heRef.getStartingVertex() == null ) {
                    break;
                }
                clipLoop.add(projection.multiply(new Vector4Dd(
                    transform.multiply(heRef.getStartingVertex().getPosition()))));
                heRef = heRef.next();
            } while ( heRef != heStartRef );

            for ( Vector4Dd p : clipLoop ) {
                if ( p.z() + p.w() < 0.0 || p.w() - p.z() < 0.0 ) {
                    complete = false;
                }
            }
            clipLoop = clipAgainstPlane(clipLoop, 1.0);
            clipLoop = clipAgainstPlane(clipLoop, -1.0);
            if ( clipLoop.size() < 3 ) {
                complete = false;
                continue;
            }
            List<double[]> projectedLoop = new ArrayList<double[]>();
            for ( Vector4Dd p : clipLoop ) {
                Vector4Dd ndc = p.dividedByW();
                projectedLoop.add(new double[] {SCALE * ndc.x(), SCALE * ndc.y(),
                                                depthSign * ndc.z()});
            }
            if ( Math.abs(signedArea(projectedLoop)) > AREA_EPSILON ) {
                loops.add(projectedLoop);
            }
        }
        if ( loops.isEmpty() ) {
            return null;
        }

        // The polygon clipper follows main contours counterclockwise and
        // holes clockwise: the main contour is the one of largest area
        int outer = 0;
        for ( int i = 1; i < loops.size(); i++ ) {
            if ( Math.abs(signedArea(loops.get(i))) >
                 Math.abs(signedArea(loops.get(outer))) ) {
                outer = i;
            }
        }
        for ( int i = 0; i < loops.size(); i++ ) {
            double area = signedArea(loops.get(i));
            if ( (i == outer && area < 0.0) || (i != outer && area > 0.0) ) {
                Collections.reverse(loops.get(i));
            }
        }

        /// ARENA: source of the current rendering; it lives while the rendering uses it.
        _WeilerAthertonSourcePolygon sourceRef = new _WeilerAthertonSourcePolygon();
        if ( !fitDepthPlane(loops.get(outer), sourceRef) ) {
            // Seen edge-on
            return null;
        }

        /// OWN: handed to `polygon`.
        Polygon2D projected = new Polygon2D();
        projected.getLoops().clear();
        addLoop(projected, loops.get(outer));
        for ( int i = 0; i < loops.size(); i++ ) {
            if ( i != outer ) {
                addLoop(projected, loops.get(i));
            }
        }

        // Clip to the window of the view
        /// ARENA: area of the current rendering; it lives while the rendering uses it.
        _WeilerAthertonArea templateRef = new _WeilerAthertonArea(projected);
        if ( !templateRef.overlapsBox(windowRef) ) {
            return null;
        }
        if ( templateRef.getMinX() < windowRef.getMinX() || templateRef.getMaxX() > windowRef.getMaxX() ||
             templateRef.getMinY() < windowRef.getMinY() || templateRef.getMaxY() > windowRef.getMaxY() ) {
            List<_WeilerAthertonArea> inside = new ArrayList<_WeilerAthertonArea>();
            List<_WeilerAthertonArea> outside = new ArrayList<_WeilerAthertonArea>();
            verifiedClip(windowRef, templateRef, inside, outside);
            if ( inside.isEmpty() ) {
                return null;
            }
            templateRef = merged(inside);
            complete = false;
        }

        sourceRef.setTemplate(templateRef);
        sourceRef.setNearestDepth(Double.MAX_VALUE);
        /// BORROW: element of a list; valid in this method.
        for ( _Polygon2DContour loopRef : templateRef.getPolygon().getLoops() ) {
            for ( Vertex2D v : loopRef.getVertices() ) {
                sourceRef.setNearestDepth(Math.min(sourceRef.getNearestDepth(),
                    sourceRef.depthAt(v.getX(), v.getY())));
            }
        }
        sourceRef.setBody(bodyRef);
        sourceRef.setFace(faceRef);
        sourceRef.setWorldPlane(worldPlane);
        sourceRef.setComplete(complete);
        return sourceRef;
    }

    /**
    Sutherland-Hodgman clip of a loop in homogeneous coordinates against the
    near (side = 1: z >= -w) or far (side = -1: z <= w) plane.
    */
    private static List<Vector4Dd> clipAgainstPlane(List<Vector4Dd> loop,
                                                    double side)
    {
        List<Vector4Dd> result = new ArrayList<Vector4Dd>();
        int n = loop.size();
        int i;

        for ( i = 0; i < n; i++ ) {
            Vector4Dd p = loop.get(i);
            Vector4Dd q = loop.get((i + 1) % n);
            double dp = side * p.z() + p.w();
            double dq = side * q.z() + q.w();
            if ( dp >= 0.0 ) {
                result.add(p);
            }
            if ( (dp >= 0.0) != (dq >= 0.0) ) {
                double t = dp / (dp - dq);
                result.add(p.multiply(1.0 - t).add(q.multiply(t)));
            }
        }
        return result;
    }

    /**
    Fits the depth plane of a projected loop with Newell's method (robust for
    concave loops), as depth = a*x + b*y + c.
    @return false if the plane is parallel to the line of sight
    */
    /// BORROW: `sourceRef`: valid during the call.
    private static boolean fitDepthPlane(List<double[]> loop,
                                         _WeilerAthertonSourcePolygon sourceRef)
    {
        double nx = 0.0;
        double ny = 0.0;
        double nz = 0.0;
        double cx = 0.0;
        double cy = 0.0;
        double cz = 0.0;
        int n = loop.size();
        int i;

        for ( i = 0; i < n; i++ ) {
            double[] p = loop.get(i);
            double[] q = loop.get((i + 1) % n);
            nx += (p[1] - q[1]) * (p[2] + q[2]);
            ny += (p[2] - q[2]) * (p[0] + q[0]);
            nz += (p[0] - q[0]) * (p[1] + q[1]);
            cx += p[0];
            cy += p[1];
            cz += p[2];
        }
        double length = Math.sqrt(nx * nx + ny * ny + nz * nz);
        if ( length <= VSDK.EPSILON * VSDK.EPSILON ||
             Math.abs(nz) <= 1.0e-12 * length ) {
            return false;
        }
        cx /= n;
        cy /= n;
        cz /= n;
        sourceRef.setDepthSlopeX(-nx / nz);
        sourceRef.setDepthSlopeY(-ny / nz);
        sourceRef.setDepthOffset(cz - sourceRef.getDepthSlopeX() * cx - sourceRef.getDepthSlopeY() * cy);
        return true;
    }

    /**
    @return 1 if the depth of the normalized device coordinates grows away
    from the observer, -1 otherwise, so the depths used by the algorithm
    are always smaller closer to the observer
    */
    private static double depthSign(Camera camera, Matrix4x4d projection)
    {
        Vector3Dd front = camera.getFront().normalized();
        double near = camera.getNearPlaneDistance();
        double far = camera.getFarPlaneDistance();
        Vector3Dd p0 = camera.getPosition().add(front.multiply(
            near + 0.25 * (far - near)));
        Vector3Dd p1 = camera.getPosition().add(front.multiply(
            near + 0.75 * (far - near)));
        double z0 = projection.multiply(new Vector4Dd(p0)).dividedByW().z();
        double z1 = projection.multiply(new Vector4Dd(p1)).dividedByW().z();
        return z1 >= z0 ? 1.0 : -1.0;
    }

    /**
    Backplane removal: a face of a closed solid is seen only from the side
    its outward normal points to.
    */
    private static boolean isFrontFace(InfinitePlane worldPlane, Camera camera)
    {
        Vector3Dd n = worldPlane.getNormal();
        if ( camera.getProjectionMode() == Camera.PROJECTION_MODE_ORTHOGONAL ) {
            return n.dotProduct(camera.getFront()) < 0.0;
        }
        // Signed distance from the plane to the eye
        double distance = n.x() * camera.getPosition().x() +
            n.y() * camera.getPosition().y() +
            n.z() * camera.getPosition().z() + worldPlane.getD();
        return distance > 0.0;
    }

    /**
    @return the plane of a face in world coordinates, with its outward
    normal (from the maintained plane of the face, a Newell fit, not from
    three vertices that could be at a reflex corner), or null if undefined
    */
    /// BORROW: `faceRef`, `bodyRef`: valid during the call.
    /// OWN (return): new plane, or null; the caller holds it.
    private static InfinitePlane worldContainingPlane(
        _PolyhedralBoundedSolidFace faceRef, SimpleBody bodyRef, Matrix4x4d transform)
    {
        /// OWN: used only in this method; released at its end.
        InfinitePlane localPlane = faceRef.getContainingPlane();
        Vector3Dd pointOnFace = null;

        if ( localPlane == null ) {
            return null;
        }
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
        Vector3Dd worldNormal = bodyRef.transformNormalToWorld(localPlane.getNormal());
        if ( worldNormal.length() <= VSDK.EPSILON ) {
            return null;
        }
        return new InfinitePlane(worldNormal.normalized(),
            transform.multiply(pointOnFace));
    }

    //= 2D polygon utilities ==============================================

    /// BORROW: `polygonRef`: valid during the call.
    private static void addLoop(Polygon2D polygonRef, List<double[]> loop)
    {
        polygonRef.nextLoop();
        for ( double[] p : loop ) {
            polygonRef.addVertex(p[0], p[1]);
        }
    }

    /// BORROW: `polygonRef`, `loopRef`: valid during the call.
    private static void copyLoop(Polygon2D polygonRef, _Polygon2DContour loopRef)
    {
        polygonRef.nextLoop();
        for ( Vertex2D v : loopRef.getVertices() ) {
            polygonRef.addVertex(v.getX(), v.getY());
        }
    }

    /// BORROW: `polygonRef`: valid during the call.
    /// OWN (return): new object; the caller holds it.
    private static Polygon2D translated(Polygon2D polygonRef, double dx, double dy)
    {
        /// OWN: returned to the caller.
        Polygon2D result = new Polygon2D();
        result.getLoops().clear();
        /// BORROW: element of a list; valid in this method.
        for ( _Polygon2DContour loopRef : polygonRef.getLoops() ) {
            result.nextLoop();
            for ( Vertex2D v : loopRef.getVertices() ) {
                result.addVertex(v.getX() + dx, v.getY() + dy);
            }
        }
        return result;
    }

    /**
    @return one area with all the contours of several areas (that do not
    overlap)
    */
    /// ARENA (return): area of the current rendering; it lives while the rendering uses it.
    private static _WeilerAthertonArea merged(List<_WeilerAthertonArea> areas)
    {
        if ( areas.size() == 1 ) {
            return areas.get(0);
        }
        /// OWN: handed to `polygon`.
        Polygon2D result = new Polygon2D();
        result.getLoops().clear();
        /// BORROW: element of `areas`; valid in this loop.
        for ( _WeilerAthertonArea areaRef : areas ) {
            /// BORROW: element of the list of `area.getPolygon`; valid in this loop.
            for ( _Polygon2DContour loopRef : areaRef.getPolygon().getLoops() ) {
                copyLoop(result, loopRef);
            }
        }
        return new _WeilerAthertonArea(result);
    }

    private static double signedArea(List<double[]> loop)
    {
        double area = 0.0;
        int n = loop.size();
        for ( int i = 0; i < n; i++ ) {
            double[] p = loop.get(i);
            double[] q = loop.get((i + 1) % n);
            area += p[0] * q[1] - q[0] * p[1];
        }
        return area / 2.0;
    }

    /// BORROW: `loopRef`: valid during the call.
    static double signedArea(_Polygon2DContour loopRef)
    {
        double area = 0.0;
        int n = loopRef.getVertices().size();
        for ( int i = 0; i < n; i++ ) {
            Vertex2D p = loopRef.getVertices().get(i);
            Vertex2D q = loopRef.getVertices().get((i + 1) % n);
            area += p.getX() * q.getY() - q.getX() * p.getY();
        }
        return area / 2.0;
    }

    /// BORROW: `loopRef`: valid during the call.
    static double perimeter(_Polygon2DContour loopRef)
    {
        double length = 0.0;
        int n = loopRef.getVertices().size();
        for ( int i = 0; i < n; i++ ) {
            Vertex2D p = loopRef.getVertices().get(i);
            Vertex2D q = loopRef.getVertices().get((i + 1) % n);
            length += Math.hypot(q.getX() - p.getX(), q.getY() - p.getY());
        }
        return length;
    }

    /// BORROW: `polygonRef`: valid during the call.
    static double perimeter(Polygon2D polygonRef)
    {
        double length = 0.0;
        /// BORROW: element of the list of `polygon.getLoops`; valid in this loop.
        for ( _Polygon2DContour loopRef : polygonRef.getLoops() ) {
            length += perimeter(loopRef);
        }
        return length;
    }

    /**
    @return the area enclosed by the contours of a polygon: its main contours
    are counterclockwise (positive area) and its holes clockwise (negative
    area), as the clipper keeps them
    */
    /// BORROW: `polygonRef`: valid during the call.
    static double enclosedArea(Polygon2D polygonRef)
    {
        double area = 0.0;
        /// BORROW: element of the list of `polygon.getLoops`; valid in this loop.
        for ( _Polygon2DContour loopRef : polygonRef.getLoops() ) {
            area += signedArea(loopRef);
        }
        return area;
    }

    /**
    @return a copy of a clip result without its degenerate contours (with
    less than three vertices or with no area), or null if no contour is left
    */
    /// BORROW: `polygonRef`: valid during the call.
    /// OWN (return): new object; the caller holds it.
    static Polygon2D withoutDegenerateContours(Polygon2D polygonRef)
    {
        /// OWN: used only in this method, returned to the caller.
        Polygon2D clean = new Polygon2D();
        boolean empty = true;

        clean.getLoops().clear();
        /// BORROW: element of a list; valid in this method.
        for ( _Polygon2DContour loopRef : polygonRef.getLoops() ) {
            if ( loopRef.getVertices().size() < 3 ||
                 Math.abs(signedArea(loopRef)) <= AREA_EPSILON ) {
                continue;
            }
            copyLoop(clean, loopRef);
            empty = false;
        }
        return empty ? null : clean;
    }

    /**
    @return true if the point is inside the polygon, for the even-odd rule
    */
    /// BORROW: `polygonRef`: valid during the call.
    static boolean contains(Polygon2D polygonRef, double x, double y)
    {
        boolean inside = false;
        /// BORROW: element of a list; valid in this method.
        for ( _Polygon2DContour loopRef : polygonRef.getLoops() ) {
            if ( loopRef.getVertices().size() >= 3 && containsInLoop(loopRef, x, y) ) {
                inside = !inside;
            }
        }
        return inside;
    }

    /// BORROW: `loopRef`: valid during the call.
    private static boolean containsInLoop(_Polygon2DContour loopRef, double x,
                                          double y)
    {
        boolean inside = false;
        int n = loopRef.getVertices().size();
        for ( int i = 0, j = n - 1; i < n; j = i++ ) {
            Vertex2D a = loopRef.getVertices().get(i);
            Vertex2D b = loopRef.getVertices().get(j);
            if ( (a.getY() > y) != (b.getY() > y) &&
                 x < (b.getX() - a.getX()) * (y - a.getY()) / (b.getY() - a.getY()) + a.getX() ) {
                inside = !inside;
            }
        }
        return inside;
    }

    /**
    @return {minX, minY, maxX, maxY} of the vertices of a polygon
    */
    /// BORROW: `polygonRef`: valid during the call.
    static double[] boundingBox(Polygon2D polygonRef)
    {
        double[] box = {Double.MAX_VALUE, Double.MAX_VALUE,
                        -Double.MAX_VALUE, -Double.MAX_VALUE};
        /// BORROW: element of a list; valid in this method.
        for ( _Polygon2DContour loopRef : polygonRef.getLoops() ) {
            for ( Vertex2D v : loopRef.getVertices() ) {
                box[0] = Math.min(box[0], v.getX());
                box[1] = Math.min(box[1], v.getY());
                box[2] = Math.max(box[2], v.getX());
                box[3] = Math.max(box[3], v.getY());
            }
        }
        return box;
    }
}
