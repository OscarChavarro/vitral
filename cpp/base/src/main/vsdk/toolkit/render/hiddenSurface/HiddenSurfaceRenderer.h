//= References:                                                             =
//= [WEIL1977] Weiler, Kevin. Atherton, Peter. "Hidden surface removal      =
//=          using polygon area sorting". SIGGRAPH proceedings, 1977.       =
//= [FOLE1992] Foley, vanDam, Feiner, Hughes. "Computer Graphics,           =
//=          principles and practice" - second edition, Addison Wesley,     =
//=          1992.                                                          =

#ifndef __HIDDEN_SURFACE_RENDERER__
#define __HIDDEN_SURFACE_RENDERER__

#include "java/util/ArrayList.h"
#include "java/util/HashMap.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector4Dd.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/genericPolygonClipper/WeilerAthertonPolygonClipper.h"
#include "vsdk/toolkit/environment/geometry/surface/InfinitePlane.h"
#include "vsdk/toolkit/render/RenderingElement.h"

class Light;
class Polygon2D;
class SimpleBody;
class _Polygon2DContour;
class _PolyhedralBoundedSolidFace;

/**
An area of the x-y plane of the viewing space (a polygon with holes, maybe
with several main contours), with the measures used to sort and to clip it.

C++ port: it owns its polygon; the areas are owned by the
`HiddenSurfaceRenderer` that creates them (see `HiddenSurfaceRenderer::newArea`).
*/
class _WeilerAthertonArea : public RenderingElement {
private:
    /// OWN: deleted in `_WeilerAthertonArea::~_WeilerAthertonArea`.
    Polygon2D* const polygon;
    double minX;
    double minY;
    double maxX;
    double maxY;
    /// Area enclosed (holes discounted)
    double area;
    /// Length of all the contours
    double perimeter;

public:

    /// OWN: `polygon`: ownership passes to this area; deleted in the destructor.
    explicit _WeilerAthertonArea(Polygon2D* polygon);
    virtual ~_WeilerAthertonArea();

    /// BORROW: `otherRef`: valid during the call; never deleted here.
    bool overlapsBox(const _WeilerAthertonArea* otherRef) const;

private:
    _WeilerAthertonArea(const _WeilerAthertonArea&);
    _WeilerAthertonArea& operator=(const _WeilerAthertonArea&);

public:
    /// BORROW (return): attribute `polygon`; never deleted by the caller.
    Polygon2D *getPolygon() const { return polygon; }
    double getMinX() const { return minX; }
    double getMinY() const { return minY; }
    double getMaxX() const { return maxX; }
    double getMaxY() const { return maxY; }
    double getArea() const { return area; }
    double getPerimeter() const { return perimeter; }
};

/**
Original copy of an input polygon of [WEIL1977]: a front face of a solid,
transformed and clipped to the viewing space, with its plane in that space.
As noted in [WEIL1977].216, the clip template is always this copy of the
original polygon, not the pieces left of it after previous clips.
*/
class _WeilerAthertonSourcePolygon : public RenderingElement {
private:
    /// Area of the polygon on the x-y plane of the viewing space
    /// ARENA: area kept in `ownedAreas`; deleted with the renderer.
    _WeilerAthertonArea* templateAreaRef;
    /// Plane of the polygon in the viewing space, as depth =
    /// depthSlopeX * x + depthSlopeY * y + depthOffset,
    /// where a smaller depth is closer to the observer
    double depthSlopeX;
    double depthSlopeY;
    double depthOffset;
    /// Key of the preliminary depth sort: the nearest depth of the polygon
    double nearestDepth;
    /// BORROW: body of the scene of the caller; must outlive this object; never deleted here.
    SimpleBody* bodyRef;
    /// ARENA: face of the B-rep solid of its body; deleted with the solid.
    _PolyhedralBoundedSolidFace* faceRef;
    /// C++ port: owned by the renderer that created the source
    /// ARENA: plane kept in `ownedPlanes`; deleted with the renderer.
    InfinitePlane* worldPlaneRef;
    /// False if the near, far or window clips of the view removed part of
    /// the face
    bool complete;
    /// Polygon of the whole view this one was clipped from by the screen
    /// subdivision (itself if it was not clipped)
    /// ARENA: source kept in `ownedSources`; deleted with the renderer.
    _WeilerAthertonSourcePolygon* originalRef;

public:

    _WeilerAthertonSourcePolygon();

    double depthAt(double x, double y) const;

    /// ARENA (return): area kept in `ownedAreas`; deleted with the renderer.
    _WeilerAthertonArea *getTemplateArea() const { return templateAreaRef; }
    /// ARENA: `valueRef`: area kept in `ownedAreas`; deleted with the renderer.
    void setTemplateArea(_WeilerAthertonArea *valueRef) { templateAreaRef = valueRef; }
    double getDepthSlopeX() const { return depthSlopeX; }
    void setDepthSlopeX(double value) { depthSlopeX = value; }
    double getDepthSlopeY() const { return depthSlopeY; }
    void setDepthSlopeY(double value) { depthSlopeY = value; }
    double getDepthOffset() const { return depthOffset; }
    void setDepthOffset(double value) { depthOffset = value; }
    double getNearestDepth() const { return nearestDepth; }
    void setNearestDepth(double value) { nearestDepth = value; }
    /// BORROW (return): attribute `bodyRef`; never deleted by the caller.
    SimpleBody *getBody() const { return bodyRef; }
    /// BORROW: `valueRef`: kept in attribute `bodyRef` (see its owner); never deleted here.
    void setBody(SimpleBody *valueRef) { bodyRef = valueRef; }
    /// ARENA (return): face of the B-rep solid of its body; deleted with the solid.
    _PolyhedralBoundedSolidFace *getFace() const { return faceRef; }
    /// ARENA: `valueRef`: face of the B-rep solid of its body; deleted with the solid.
    void setFace(_PolyhedralBoundedSolidFace *valueRef) { faceRef = valueRef; }
    /// ARENA (return): plane kept in `ownedPlanes`; deleted with the renderer.
    InfinitePlane *getWorldPlane() const { return worldPlaneRef; }
    /// ARENA: `valueRef`: plane kept in `ownedPlanes`; deleted with the renderer.
    void setWorldPlane(InfinitePlane *valueRef) { worldPlaneRef = valueRef; }
    bool isComplete() const { return complete; }
    void setComplete(bool value) { complete = value; }
    /// ARENA (return): source kept in `ownedSources`; deleted with the renderer.
    _WeilerAthertonSourcePolygon *getOriginal() const { return originalRef; }
    /// ARENA: `valueRef`: source kept in `ownedSources`; deleted with the renderer.
    void setOriginal(_WeilerAthertonSourcePolygon *valueRef) { originalRef = valueRef; }
};

/**
Part of a `_WeilerAthertonSourcePolygon` left by the x-y clips: the
elements of the inside and outside lists of [WEIL1977].216, figure 2.
*/
class _WeilerAthertonPiece : public RenderingElement {
private:
    /// ARENA: area kept in `ownedAreas`; deleted with the renderer.
    _WeilerAthertonArea* const areaRef;
    /// ARENA: source kept in `ownedSources`; deleted with the renderer.
    _WeilerAthertonSourcePolygon* const sourceRef;

public:

    /// ARENA: `inAreaRef`: area kept in `ownedAreas`; deleted with the renderer.
    /// ARENA: `inSourceRef`: source kept in `ownedSources`; deleted with the renderer.
    _WeilerAthertonPiece(_WeilerAthertonArea* inAreaRef,
                         _WeilerAthertonSourcePolygon* inSourceRef);

    /// ARENA (return): area kept in `ownedAreas`; deleted with the renderer.
    _WeilerAthertonArea *getArea() const { return areaRef; }
    /// ARENA (return): source kept in `ownedSources`; deleted with the renderer.
    _WeilerAthertonSourcePolygon *getSource() const { return sourceRef; }
};

/**
Areas of a face of a solid reached by a light (the "surface detail of a
lighter shade" of [WEIL1977].218), in world coordinates: the visible
polygons of a view from the light, transformed back to the plane of their
source face.
*/
class _WeilerAthertonLitFace : public RenderingElement {
private:
    /// The whole face is visible from the light
    bool whole;
    /// Otherwise, the lit regions: each one a list of contours (main
    /// contours and holes), each contour a list of points
    java::ArrayList<java::ArrayList<java::ArrayList<Vector3Dd> > > regions;

public:

    _WeilerAthertonLitFace();

    bool isWhole() const { return whole; }
    void setWhole(bool value) { whole = value; }
    const java::ArrayList<java::ArrayList<java::ArrayList<Vector3Dd>>> &getRegions() const { return regions; }
    java::ArrayList<java::ArrayList<java::ArrayList<Vector3Dd>>> &getRegions() { return regions; }
};

/**
Uniform grid over the edges of a polygon, telling quickly whether a point is
near its border: the verification of the clips tests it at a number of
points that grows with the number of vertices.
*/
class _WeilerAthertonEdgeGrid : public RenderingElement {
private:
    double tolerance;
    double minX;
    double minY;
    double cellWidth;
    double cellHeight;
    int columns;
    int rows;
    /// For each cell, the edges {ax, ay, bx, by} near it (C++ port: an empty
    /// list where Java keeps null)
    java::ArrayList<java::ArrayList<Vector4Dd> > cells;

    int column(double x) const;
    int row(double y) const;

public:
    /// BORROW: `polygonRef`: valid during the call; never deleted here.
    _WeilerAthertonEdgeGrid(Polygon2D* polygonRef, double tolerance);

    /**
    @return true if the point is at a distance from the border of the
    polygon not greater than the tolerance
    */
    bool isNearBorder(double x, double y) const;
};

/**
Part of a visible area of a face, with the lights that reach it.
*/
class _WeilerAthertonShadedPart : public RenderingElement {
private:
    /// ARENA: area kept in `ownedAreas`; deleted with the renderer.
    _WeilerAthertonArea* areaRef;
    /// BORROW: lights of the scene of the caller; never deleted here.
    java::ArrayList<Light*> lights;

public:

    // Only used by ArrayList
    _WeilerAthertonShadedPart();
    /// ARENA: `areaRef`: area kept in `ownedAreas`; deleted with the renderer.
    _WeilerAthertonShadedPart(_WeilerAthertonArea* areaRef,
                              const java::ArrayList<Light*>& lights);

    /// ARENA (return): area kept in `ownedAreas`; deleted with the renderer.
    _WeilerAthertonArea *getArea() const { return areaRef; }
    const java::ArrayList<Light *> &getLights() const { return lights; }
};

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

C++ port: the intermediate polygons, areas, pieces and planes are owned by
the renderer of each view, and freed with it; the helpers that create them
are instance methods instead of static ones. The `double[]` arrays of the
Java port are `Vector3Dd` / `Vector4Dd` values.
*/
class HiddenSurfaceRenderer : public RenderingElement {
public:
    /**
    A visible area of a face of a solid, output of the algorithm.

    C++ port: it owns its area and its list of lights.
    */
    class VisiblePolygon : public RenderingElement {
    private:
        /// Visible area, on the x-y plane of the normalized device coordinates
        /// of the camera (from <-1, -1> at the lower left corner of the view
        /// to <1, 1> at its upper right corner). Main contours are
        /// counterclockwise and holes clockwise.
        /// OWN: deleted in `VisiblePolygon::~VisiblePolygon`.
        Polygon2D* const area;
        /// Body the face belongs to
        /// BORROW: body of the scene of the caller; must outlive this object; never deleted here.
        SimpleBody* const bodyRef;
        /// Face whose visible area is given
        /// ARENA: face of the B-rep solid of its body; deleted with the solid.
        _PolyhedralBoundedSolidFace* const faceRef;
        /// Plane of the face in world coordinates, with an outward normal
        const InfinitePlane worldPlane;
        /// Lights reaching the area (ambient lights included), or null if
        /// shadows were not computed
        /// OWN: deleted in `VisiblePolygon::~VisiblePolygon`.
        java::ArrayList<Light*>* const lights;

    public:

        /// OWN: `area`: ownership passes to this object; deleted in the destructor.
        /// BORROW: `sourceRef`: valid during the call; never deleted here.
        /// OWN: `lights`: list; ownership passes to this object; deleted in the destructor; its
        /// lights belong to the scene.
        VisiblePolygon(Polygon2D* area, _WeilerAthertonSourcePolygon* sourceRef,
                       java::ArrayList<Light*>* lights);
        virtual ~VisiblePolygon();

    private:
        VisiblePolygon(const VisiblePolygon&);
        VisiblePolygon& operator=(const VisiblePolygon&);

    public:
        /// BORROW (return): attribute `area`; never deleted by the caller.
        Polygon2D *getArea() const { return area; }
        /// BORROW (return): attribute `bodyRef`; never deleted by the caller.
        SimpleBody *getBody() const { return bodyRef; }
        /// ARENA (return): face of the B-rep solid of its body; deleted with the solid.
        _PolyhedralBoundedSolidFace *getFace() const { return faceRef; }
        const InfinitePlane &getWorldPlane() const { return worldPlane; }
        /// BORROW (return): attribute `lights`; never deleted by the caller.
        java::ArrayList<Light *> *getLights() const { return lights; }
    };

private:
    typedef java::HashMap<_PolyhedralBoundedSolidFace*, _WeilerAthertonLitFace> LitFacesOfBody;
    typedef java::HashMap<SimpleBody*, LitFacesOfBody> LitFaces;

    /// Units of the viewing space for each unit of the normalized device
    /// coordinates: the tolerances of the 2D clipper are absolute (1e-4), so
    /// with this scale they are around 1e-5 pixels of a usual view
    static constexpr double SCALE = 1.0e4;
    /// Tolerance to compare depths in the viewing space (normalized device
    /// coordinates, from -1 to 1)
    static constexpr double DEPTH_EPSILON = 1.0e-10;
    /// Areas (in square units of the viewing space) under this are degenerate
    static constexpr double AREA_EPSILON = 1.0e-6;
    /// Contours thinner than this (area over half perimeter, in units of the
    /// viewing space) are degenerate strips
    static constexpr double SLIVER_WIDTH = 1.0e-3;
    /// Distance the clip polygon is moved in the first retry of a failed
    /// clip, in units of the viewing space; it grows in each retry
    static constexpr double RETRY_SHIFT = 1.0e-2;
    static const int MAXIMUM_RETRIES = 6;
    /// Most polygons solved together in a window of the screen subdivision
    static const int MAXIMUM_POLYGONS_PER_WINDOW = 32;
    /// Deepest level of the screen subdivision (4^8 windows at most)
    static const int MAXIMUM_SUBDIVISION_DEPTH = 8;
    /// Edges shorter than this (in units of the viewing space) are ignored by
    /// the clips by half planes
    static constexpr double MINIMUM_EDGE_LENGTH = 1.0e-6;

    static const int BEHIND = 0;
    static const int IN_FRONT = 1;
    static const int PENETRATING = 2;

    /// Relative margin of the views from the lights around the scene
    static constexpr double LIGHT_VIEW_MARGIN = 1.05;
    /// Largest half angle (radians) of the scene seen from a point light
    /// covered with one view; beyond it, six views of a cube are used
    static constexpr double MAXIMUM_LIGHT_HALF_ANGLE = 55.0 * 0.017453292519943295;
    /// Degrees added to the field of view of the six views of a cube
    static constexpr double CUBE_VIEW_OVERLAP = 2.0;
    /// Size (in pixels) of the views from the lights: only their aspect
    /// ratio matters
    static const int LIGHT_VIEW_SIZE = 256;

    WeilerAthertonPolygonClipper clipper;
    /// ARENA: source kept in `ownedSources`; deleted with the renderer.
    java::ArrayList<_WeilerAthertonSourcePolygon*> clipStack;
    /// Visible polygons, in the viewing space
    /// ARENA: piece kept in `ownedPieces`; deleted with the renderer.
    java::ArrayList<_WeilerAthertonPiece*> output;

    /// C++ port: the objects created by this renderer, freed with it
    /// OWN: elements deleted in `HiddenSurfaceRenderer::~HiddenSurfaceRenderer`.
    java::ArrayList<_WeilerAthertonArea*> ownedAreas;
    /// OWN: elements deleted in `HiddenSurfaceRenderer::~HiddenSurfaceRenderer`.
    java::ArrayList<_WeilerAthertonSourcePolygon*> ownedSources;
    /// OWN: elements deleted in `HiddenSurfaceRenderer::~HiddenSurfaceRenderer`.
    java::ArrayList<_WeilerAthertonPiece*> ownedPieces;
    /// OWN: elements deleted in `HiddenSurfaceRenderer::~HiddenSurfaceRenderer`.
    java::ArrayList<InfinitePlane*> ownedPlanes;

    HiddenSurfaceRenderer();
    HiddenSurfaceRenderer(const HiddenSurfaceRenderer&);
    HiddenSurfaceRenderer& operator=(const HiddenSurfaceRenderer&);

    /// OWN: `polygon`: ownership passes to the new area; deleted with it.
    /// ARENA (return): area kept in `ownedAreas`; deleted with the renderer.
    _WeilerAthertonArea* newArea(Polygon2D* polygon);
    /// ARENA (return): source kept in `ownedSources`; deleted with the renderer.
    _WeilerAthertonSourcePolygon* newSource();
    /// ARENA: `areaRef`: area kept in `ownedAreas`; deleted with the renderer.
    /// ARENA: `sourceRef`: source kept in `ownedSources`; deleted with the renderer.
    /// ARENA (return): piece kept in `ownedPieces`; deleted with the renderer.
    _WeilerAthertonPiece* newPiece(_WeilerAthertonArea* areaRef,
                                   _WeilerAthertonSourcePolygon* sourceRef);

    /// OWN (return): new object; the caller deletes it.
    static HiddenSurfaceRenderer* solve(java::ArrayList<SimpleBody*>& solids,
                                        const Camera& camera);

    //= Screen subdivision ================================================
    void solveWindow(double minX, double minY, double maxX, double maxY,
                     const java::ArrayList<_WeilerAthertonSourcePolygon*>& sources,
                     int depth);
    /// ARENA: `sourceRef`: source kept in `ownedSources`; deleted with the renderer.
    /// ARENA (return): source kept in `ownedSources`, or null; deleted with the renderer.
    _WeilerAthertonSourcePolygon* clippedToWindow(
        _WeilerAthertonSourcePolygon* sourceRef, double minX, double minY,
        double maxX, double maxY);
    void solveArea(const java::ArrayList<_WeilerAthertonSourcePolygon*>& sources);

    //= Shadows ===========================================================
    /// BORROW: `lightRef`, `boundsRef`: valid during the call; never deleted here.
    static void litFacesFromLight(java::ArrayList<SimpleBody*>& solids,
                                  Light* lightRef, const double boundsRef[4],
                                  LitFaces& lit);
    static bool isInsideASolid(java::ArrayList<SimpleBody*>& solids,
                               const Vector3Dd& p);
    static bool unprojectToPlane(const Matrix4x4d& inverseProjection,
                                 double x, double y,
                                 const InfinitePlane& plane, Vector3Dd& out);
    /// BORROW: `lightRef`, `boundsRef`: valid during the call; never deleted here.
    static java::ArrayList<Camera> lightCameras(Light* lightRef,
                                                const double boundsRef[4]);
    static Camera lightCamera(const Vector3Dd& position, const Vector3Dd& front);
    /// BORROW: `boundsRef`: valid during the call; never deleted here.
    static bool boundingSphere(java::ArrayList<SimpleBody*>& solids,
                               double boundsRef[4]);
    /// BORROW: `litRef`: valid during the call; never deleted here.
    /// BORROW: `lightRef`: light of the scene of the caller; never deleted here.
    java::ArrayList<_WeilerAthertonShadedPart> divideByLitArea(
        const java::ArrayList<_WeilerAthertonShadedPart>& parts,
        _WeilerAthertonLitFace* litRef, Light* lightRef,
        const Matrix4x4d& projection);
    /// BORROW: `lightRef`: light of the scene of the caller; never deleted here.
    static java::ArrayList<Light*> withLight(
        const java::ArrayList<Light*>& lights, Light* lightRef);
    /// ARENA (return): area kept in `ownedAreas`, or null; deleted with the renderer.
    _WeilerAthertonArea* projectRegion(
        const java::ArrayList<java::ArrayList<Vector3Dd> >& region,
        const Matrix4x4d& projection);
    /// BORROW: `polygonRef`: valid during the call; never deleted here.
    /// OWN (return): new object; the caller deletes it.
    static Polygon2D* toNormalizedDeviceCoordinates(Polygon2D* polygonRef);

    //= Hidden surface algorithm ==========================================
    /// ARENA: `clipPolygonRef`: source kept in `ownedSources`; deleted with the renderer.
    java::ArrayList<_WeilerAthertonPiece*> subdivide(
        _WeilerAthertonSourcePolygon* clipPolygonRef,
        const java::ArrayList<_WeilerAthertonPiece*>& polygonList);
    /// BORROW: `clipPolygonRef`: valid during the call; never deleted here.
    /// ARENA: `pieceRef`: piece kept in `ownedPieces`; deleted with the renderer.
    void clipPiece(_WeilerAthertonSourcePolygon* clipPolygonRef,
                   _WeilerAthertonPiece* pieceRef,
                   java::ArrayList<_WeilerAthertonPiece*>& insideList,
                   java::ArrayList<_WeilerAthertonPiece*>& outsideList);
    /// BORROW: `clipPolygonRef`: valid during the call; never deleted here.
    java::ArrayList<_WeilerAthertonPiece*> removePolygonsBehind(
        _WeilerAthertonSourcePolygon* clipPolygonRef,
        const java::ArrayList<_WeilerAthertonPiece*>& insideList);
    /// BORROW: `clipPolygonRef`, `pieceRef`: valid during the call; never deleted here.
    static int classifyDepth(_WeilerAthertonSourcePolygon* clipPolygonRef,
                             _WeilerAthertonPiece* pieceRef);
    /// BORROW: `clipPolygonRef`, `pieceRef`: valid during the call; never deleted here.
    void addFrontPart(_WeilerAthertonSourcePolygon* clipPolygonRef,
                      _WeilerAthertonPiece* pieceRef,
                      java::ArrayList<_WeilerAthertonPiece*>& remaining);
    /// ARENA: `pieceRef`: piece kept in `ownedPieces`; deleted with the renderer.
    void display(_WeilerAthertonPiece* pieceRef);

    //= Verified clips ====================================================
    /// BORROW: `clipRef`: valid during the call; never deleted here.
    /// ARENA: `subjectRef`: area kept in `ownedAreas`; deleted with the renderer.
    void verifiedClip(_WeilerAthertonArea* clipRef, _WeilerAthertonArea* subjectRef,
                      java::ArrayList<_WeilerAthertonArea*>& inside,
                      java::ArrayList<_WeilerAthertonArea*>& outside);
    /// BORROW: `polygonRef`: valid during the call; never deleted here.
    static java::ArrayList<Polygon2D*> trapezoids(Polygon2D* polygonRef);
    static void addDistinct(java::ArrayList<Vector3Dd>& points, double x,
                            double y);
    /// BORROW: `clipRef`, `subjectRef`: valid during the call; never deleted here.
    void clipByConvexPolygon(Polygon2D* clipRef, _WeilerAthertonArea* subjectRef,
                             java::ArrayList<_WeilerAthertonArea*>& inside,
                             java::ArrayList<_WeilerAthertonArea*>& outside);
    /// BORROW: `polygonRef`: valid during the call; never deleted here.
    /// OWN (return): new object; the caller deletes it.
    static Polygon2D* clipByHalfPlane(Polygon2D* polygonRef, double a, double b,
                                      double c);
    /// BORROW: `polygonRef`: valid during the call; never deleted here.
    static bool isConvex(Polygon2D* polygonRef);
    /// BORROW: `clipRef`, `clipPolygonRef`, `subjectRef`, `insideRef`, `outsideRef`: valid during
    /// the call; never deleted here.
    static bool isConsistentClip(_WeilerAthertonArea* clipRef,
                                 Polygon2D* clipPolygonRef,
                                 _WeilerAthertonArea* subjectRef,
                                 Polygon2D* insideRef, Polygon2D* outsideRef,
                                 double shift);
    /// BORROW: `partRef`, `borderRef`: valid during the call; never deleted here.
    static bool isOnExpectedSide(Polygon2D* partRef,
                                 const _WeilerAthertonEdgeGrid* borderRef,
                                 double x, double y, bool expected);
    /// BORROW: `polygonRef`: valid during the call; never deleted here.
    static java::ArrayList<Vector3Dd> samplePoints(Polygon2D* polygonRef);
    /// BORROW: `polygonRef`: valid during the call; never deleted here.
    void addWithoutSlivers(java::ArrayList<_WeilerAthertonArea*>& list,
                           Polygon2D* polygonRef);

    //= Input polygons ====================================================
    java::ArrayList<_WeilerAthertonSourcePolygon*> buildInputPolygons(
        java::ArrayList<SimpleBody*>& solids, const Camera& camera);
    /// ARENA: `faceRef`: face of the B-rep solid of its body; deleted with the solid.
    /// BORROW: `bodyRef`: kept in attribute `bodyRef` (see its owner); never deleted here.
    /// BORROW: `windowRef`: valid during the call; never deleted here.
    /// ARENA (return): source kept in `ownedSources`, or null; deleted with the renderer.
    _WeilerAthertonSourcePolygon* buildInputPolygon(
        _PolyhedralBoundedSolidFace* faceRef, SimpleBody* bodyRef,
        const Matrix4x4d& transform, const Camera& camera,
        const Matrix4x4d& projection, double depthSign,
        _WeilerAthertonArea* windowRef);
    static java::ArrayList<Vector4Dd> clipAgainstPlane(
        const java::ArrayList<Vector4Dd>& loop, double side);
    /// BORROW: `sourceRef`: valid during the call; never deleted here.
    static bool fitDepthPlane(const java::ArrayList<Vector3Dd>& loop,
                              _WeilerAthertonSourcePolygon* sourceRef);
    static double depthSign(const Camera& camera, const Matrix4x4d& projection);
    static bool isFrontFace(const InfinitePlane& worldPlane,
                            const Camera& camera);
    /// BORROW: `faceRef`, `bodyRef`: valid during the call; never deleted here.
    /// OWN (return): new plane, or null; the caller keeps it in `ownedPlanes`.
    static InfinitePlane* worldContainingPlane(
        _PolyhedralBoundedSolidFace* faceRef, SimpleBody* bodyRef,
        const Matrix4x4d& transform);

    //= 2D polygon utilities ==============================================
    /// OWN (return): new object; the caller deletes it.
    static Polygon2D* emptyPolygon();
    /// BORROW: `polygonRef`: valid during the call; never deleted here.
    static void addLoop(Polygon2D* polygonRef,
                        const java::ArrayList<Vector3Dd>& loop);
    /// BORROW: `polygonRef`, `loopRef`: valid during the call; never deleted here.
    static void copyLoop(Polygon2D* polygonRef, _Polygon2DContour* loopRef);
    /// BORROW: `polygonRef`: valid during the call; never deleted here.
    /// OWN (return): new object; the caller deletes it.
    static Polygon2D* translated(Polygon2D* polygonRef, double dx, double dy);
    /// ARENA (return): area kept in `ownedAreas`; deleted with the renderer.
    _WeilerAthertonArea* merged(
        const java::ArrayList<_WeilerAthertonArea*>& areas);
    static double signedArea(const java::ArrayList<Vector3Dd>& loop);
    /// BORROW: `loopRef`: valid during the call; never deleted here.
    static bool containsInLoop(_Polygon2DContour* loopRef, double x, double y);

public:
    virtual ~HiddenSurfaceRenderer();

    /**
    Solves the visible surfaces of a set of solids seen from a camera.
    @param solids bodies whose geometry is a `PolyhedralBoundedSolid` (other
    bodies are ignored)
    @param camera camera of the view; its viewport size must be already
    updated (it gives the aspect ratio)
    @return the visible areas of the faces of the solids, which do not
    overlap each other on the view (C++ port: owned by the caller)
    */
    static java::ArrayList<VisiblePolygon*> executeWeilerAthertonAlgorithm(
        java::ArrayList<SimpleBody*>& solids, const Camera& camera);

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
    (C++ port: owned by the caller)
    */
    static java::ArrayList<VisiblePolygon*> executeWeilerAthertonAlgorithm(
        java::ArrayList<SimpleBody*>& solids, const Camera& camera,
        const java::ArrayList<Light*>& lights);

    // Package level helpers of the Java port, used by the classes above
    /// BORROW: `polygonRef`, `boxRef`: valid during the call; never deleted here.
    static void boundingBox(Polygon2D* polygonRef, double boxRef[4]);
    /// BORROW: `loopRef`: valid during the call; never deleted here.
    static double signedArea(_Polygon2DContour* loopRef);
    /// BORROW: `loopRef`: valid during the call; never deleted here.
    static double perimeter(_Polygon2DContour* loopRef);
    /// BORROW: `polygonRef`: valid during the call; never deleted here.
    static double perimeter(Polygon2D* polygonRef);
    /// BORROW: `polygonRef`: valid during the call; never deleted here.
    static double enclosedArea(Polygon2D* polygonRef);
    /// BORROW: `polygonRef`: valid during the call; never deleted here.
    /// OWN (return): new object; the caller deletes it.
    static Polygon2D* withoutDegenerateContours(Polygon2D* polygonRef);
    /// BORROW: `polygonRef`: valid during the call; never deleted here.
    static bool contains(Polygon2D* polygonRef, double x, double y);
};

#endif
