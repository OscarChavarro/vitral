//= References:                                                             =
//= [WEIL1977] Weiler, Kevin. Atherton, Peter. "Hidden surface removal      =
//=          using polygon area sorting". SIGGRAPH proceedings, 1977.       =
//= [FOLE1992] Foley, vanDam, Feiner, Hughes. "Computer Graphics,           =
//=          principles and practice" - second edition, Addison Wesley,     =
//=          1992.                                                          =

#include <math.h>

#include "vsdk/toolkit/render/hiddenSurface/HiddenSurfaceRenderer.h"
#include "java/lang/Double.h"
#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "java/util/Collections.txx"
#include "java/util/Comparator.h"
#include "java/util/TreeMap.txx"
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector4Dd.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/geometry/Geometry.h"
#include "vsdk/toolkit/environment/geometry/element/Vertex2D.h"
#include "vsdk/toolkit/environment/geometry/surface/InfinitePlane.h"
#include "vsdk/toolkit/environment/geometry/surface/polygon/Polygon2D.h"
#include "vsdk/toolkit/environment/geometry/surface/polygon/_Polygon2DContour.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.h"
#include "vsdk/toolkit/environment/light/DirectionalLight.h"
#include "vsdk/toolkit/environment/light/Light.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/common/Cpp98Support.h"

// C++ port note: the private constants of the Java class are constants of
// this file (Turbo C++ 3.0 has no static member initializers)

/// Units of the viewing space for each unit of the normalized device
/// coordinates: the tolerances of the 2D clipper are absolute (1e-4), so
/// with this scale they are around 1e-5 pixels of a usual view
static const double SCALE = 1.0e4;
/// Tolerance to compare depths in the viewing space (normalized device
/// coordinates, from -1 to 1)
static const double DEPTH_EPSILON = 1.0e-10;
/// Areas (in square units of the viewing space) under this are degenerate
static const double AREA_EPSILON = 1.0e-6;
/// Contours thinner than this (area over half perimeter, in units of the
/// viewing space) are degenerate strips
static const double SLIVER_WIDTH = 1.0e-3;
/// Distance the clip polygon is moved in the first retry of a failed
/// clip, in units of the viewing space; it grows in each retry
static const double RETRY_SHIFT = 1.0e-2;
static const int MAXIMUM_RETRIES = 6;
/// Most polygons solved together in a window of the screen subdivision
static const long int MAXIMUM_POLYGONS_PER_WINDOW = 32;
/// Deepest level of the screen subdivision (4^8 windows at most)
static const int MAXIMUM_SUBDIVISION_DEPTH = 8;
/// Edges shorter than this (in units of the viewing space) are ignored by
/// the clips by half planes
static const double MINIMUM_EDGE_LENGTH = 1.0e-6;

static const int BEHIND = 0;
static const int IN_FRONT = 1;
static const int PENETRATING = 2;

/// Relative margin of the views from the lights around the scene
static const double LIGHT_VIEW_MARGIN = 1.05;
/// Largest half angle (radians) of the scene seen from a point light
/// covered with one view; beyond it, six views of a cube are used
static const double MAXIMUM_LIGHT_HALF_ANGLE = Math::toRadians(55.0);
/// Degrees added to the field of view of the six views of a cube
static const double CUBE_VIEW_OVERLAP = 2.0;
/// Size (in pixels) of the views from the lights: only their aspect
/// ratio matters
static const int LIGHT_VIEW_SIZE = 256;

//= _WeilerAthertonTuple ================================================

_WeilerAthertonTuple
_WeilerAthertonTuple::of(double a, double b, double c, double d)
{
    _WeilerAthertonTuple tuple;
    tuple.v[0] = a;
    tuple.v[1] = b;
    tuple.v[2] = c;
    tuple.v[3] = d;
    return tuple;
}

//= _WeilerAthertonArea =================================================

_WeilerAthertonArea::_WeilerAthertonArea(Polygon2D* polygonRef)
{
    double box[4];

    HiddenSurfaceRenderer::boundingBox(polygonRef, box);
    this->polygonRef = polygonRef;
    this->minX = box[0];
    this->minY = box[1];
    this->maxX = box[2];
    this->maxY = box[3];
    this->area = HiddenSurfaceRenderer::enclosedArea(polygonRef);
    this->perimeter = HiddenSurfaceRenderer::perimeter(polygonRef);
}

BOOLEAN
_WeilerAthertonArea::overlapsBox(const _WeilerAthertonArea* otherRef) const
{
    return maxX >= otherRef->minX && minX <= otherRef->maxX &&
        maxY >= otherRef->minY && minY <= otherRef->maxY;
}

//= _WeilerAthertonSourcePolygon ========================================

_WeilerAthertonSourcePolygon::_WeilerAthertonSourcePolygon() :
    templateAreaRef(NULL), depthSlopeX(0.0), depthSlopeY(0.0), depthOffset(0.0), nearestDepth(0.0), bodyRef(NULL),
    faceRef(NULL), worldPlaneRef(NULL), complete(FALSE)
{
    originalRef = this;
}

double
_WeilerAthertonSourcePolygon::depthAt(double x, double y) const
{
    return depthSlopeX * x + depthSlopeY * y + depthOffset;
}

//= _WeilerAthertonPiece ================================================

_WeilerAthertonPiece::_WeilerAthertonPiece(_WeilerAthertonArea* areaRef,
    _WeilerAthertonSourcePolygon* sourceRef)
{
    this->areaRef = areaRef;
    this->sourceRef = sourceRef;
}

//= _WeilerAthertonLitFace ==============================================

_WeilerAthertonLitFace::_WeilerAthertonLitFace() : whole(FALSE)
{
}

//= _WeilerAthertonEdgeGrid =============================================

_WeilerAthertonEdgeGrid::_WeilerAthertonEdgeGrid(Polygon2D* polygonRef,
    double tolerance)
{
    double box[4];
    long int edges = 0;
    long int i;
    long int k;
    long int side;

    HiddenSurfaceRenderer::boundingBox(polygonRef, box);
    for ( k = 0; k < polygonRef->getLoops().size(); k++ ) {
        edges += polygonRef->getLoops().get(k)->getVertices().size();
    }
    this->tolerance = tolerance;
    this->minX = box[0] - tolerance;
    this->minY = box[1] - tolerance;
    side = (long int)Math::sqrt((double)edges);
    if ( side < 1 ) {
        side = 1;
    }
    this->columns = side;
    this->rows = side;
    this->cellWidth = Math::max((box[2] + tolerance - minX) / columns,
        Double::MIN_NORMAL);
    this->cellHeight = Math::max((box[3] + tolerance - minY) / rows,
        Double::MIN_NORMAL);
    cells.ensureCapacity(columns * rows);
    for ( i = 0; i < columns * rows; i++ ) {
        cells.add((ArrayList<_WeilerAthertonTuple>*)NULL);
    }
    for ( k = 0; k < polygonRef->getLoops().size(); k++ ) {
        /// BORROW: element of a list; valid in this function; never deleted here.
        _Polygon2DContour* loopRef = polygonRef->getLoops().get(k);
        long int n = loopRef->getVertices().size();
        for ( i = 0; i < n; i++ ) {
            const Vertex2D& a = loopRef->getVertices().get(i);
            const Vertex2D& b = loopRef->getVertices().get((i + 1) % n);
            _WeilerAthertonTuple edge = _WeilerAthertonTuple::of(a.getX(), a.getY(),
                b.getX(), b.getY());
            long int c0 = column(Math::min(a.getX(), b.getX()) - tolerance);
            long int c1 = column(Math::max(a.getX(), b.getX()) + tolerance);
            long int r0 = row(Math::min(a.getY(), b.getY()) - tolerance);
            long int r1 = row(Math::max(a.getY(), b.getY()) + tolerance);
            long int r;
            long int c;
            for ( r = r0; r <= r1; r++ ) {
                for ( c = c0; c <= c1; c++ ) {
                    /// OWN: list of `cells`, made here when the cell has none; deleted in
                    /// `_WeilerAthertonEdgeGrid::~_WeilerAthertonEdgeGrid`.
                    ArrayList<_WeilerAthertonTuple>* cell =
                        cells.get(r * columns + c);
                    if ( cell == NULL ) {
                        cell = new ArrayList<_WeilerAthertonTuple>();
                        cells.get(r * columns + c) = cell;
                    }
                    cell->add(edge);
                }
            }
        }
    }
}

_WeilerAthertonEdgeGrid::~_WeilerAthertonEdgeGrid()
{
    long int i;

    for ( i = 0; i < cells.size(); i++ ) {
        delete cells.get(i);
    }
}

long int
_WeilerAthertonEdgeGrid::column(double x) const
{
    long int value = (long int)((x - minX) / cellWidth);
    if ( value > columns - 1 ) {
        value = columns - 1;
    }
    return value < 0 ? 0 : value;
}

long int
_WeilerAthertonEdgeGrid::row(double y) const
{
    long int value = (long int)((y - minY) / cellHeight);
    if ( value > rows - 1 ) {
        value = rows - 1;
    }
    return value < 0 ? 0 : value;
}

BOOLEAN
_WeilerAthertonEdgeGrid::isNearBorder(double x, double y) const
{
    /// BORROW: element of `cells`; valid in this function; never deleted here.
    ArrayList<_WeilerAthertonTuple>* cellRef;
    double tolerance2;
    long int i;

    if ( x < minX || y < minY || x > minX + columns * cellWidth ||
         y > minY + rows * cellHeight ) {
        return FALSE;
    }
    cellRef = cells.get(row(y) * columns + column(x));
    if ( cellRef == NULL ) {
        return FALSE;
    }
    tolerance2 = tolerance * tolerance;
    for ( i = 0; i < cellRef->size(); i++ ) {
        /// BORROW: result of `_WeilerAthertonTuple::getV`; valid in this function; never deleted
        /// here.
        const double* eRef = (*cellRef).get(i).getV();
        double dx = eRef[2] - eRef[0];
        double dy = eRef[3] - eRef[1];
        double length2 = dx * dx + dy * dy;
        double t = length2 > 0.0 ? Math::max(0.0, Math::min(1.0,
            ((x - eRef[0]) * dx + (y - eRef[1]) * dy) / length2)) : 0.0;
        double ex = eRef[0] + t * dx - x;
        double ey = eRef[1] + t * dy - y;
        if ( ex * ex + ey * ey <= tolerance2 ) {
            return TRUE;
        }
    }
    return FALSE;
}

//= _WeilerAthertonShadedPart ===========================================

_WeilerAthertonShadedPart::_WeilerAthertonShadedPart(
    _WeilerAthertonArea* areaRef, const ArrayList<Light*>& lights) :
    lights(lights)
{
    this->areaRef = areaRef;
}

//= _WeilerAthertonArena ================================================

_WeilerAthertonArena::_WeilerAthertonArena()
{
}

_WeilerAthertonArena::~_WeilerAthertonArena()
{
    long int i;

    for ( i = elements.size() - 1; i >= 0; i-- ) {
        delete elements.get(i);
    }
    for ( i = entities.size() - 1; i >= 0; i-- ) {
        delete entities.get(i);
    }
}

Entity*
_WeilerAthertonArena::add(Entity* entity)
{
    entities.add(entity);
    return entity;
}

RenderingElement*
_WeilerAthertonArena::add(RenderingElement* element)
{
    elements.add(element);
    return element;
}

/**
@return true if a sorted list of addresses holds the given one
*/
static BOOLEAN containsAddress(const ArrayList<unsigned long>& addresses,
                               unsigned long address)
{
    long int low = 0;
    long int high = addresses.size() - 1;

    while ( low <= high ) {
        long int middle = (low + high) / 2;
        if ( addresses.get(middle) == address ) {
            return TRUE;
        }
        if ( addresses.get(middle) < address ) {
            low = middle + 1;
        }
        else {
            high = middle - 1;
        }
    }
    return FALSE;
}

void
_WeilerAthertonArena::moveInto(_WeilerAthertonArena* targetRef,
    const ArrayList<unsigned long>& keptAddresses)
{
    ArrayList<Entity*> remainingEntities;
    ArrayList<RenderingElement*> remainingElements;
    long int i;

    for ( i = 0; i < entities.size(); i++ ) {
        if ( containsAddress(keptAddresses, (unsigned long)entities.get(i)) ) {
            targetRef->add(entities.get(i));
        }
        else {
            remainingEntities.add(entities.get(i));
        }
    }
    for ( i = 0; i < elements.size(); i++ ) {
        if ( containsAddress(keptAddresses, (unsigned long)elements.get(i)) ) {
            targetRef->add(elements.get(i));
        }
        else {
            remainingElements.add(elements.get(i));
        }
    }
    entities = remainingEntities;
    elements = remainingElements;
}

/**
Adds to a list of addresses kept by `_WeilerAthertonArena::moveInto` a
piece, its area and the polygon of its area.
*/
/// BORROW: `pieceRef`: valid during the call; never deleted here.
static void keepPiece(ArrayList<unsigned long>& kept,
                      _WeilerAthertonPiece* pieceRef)
{
    kept.add((unsigned long)(RenderingElement*)pieceRef);
    kept.add((unsigned long)(RenderingElement*)pieceRef->getArea());
    kept.add((unsigned long)(Entity*)pieceRef->getArea()->getPolygon());
}

//= Comparators (the lambdas of the Java version) =======================

/**
C++ port note: increasing order of addresses (see
`_WeilerAthertonArena::moveInto`)
*/
class _WeilerAthertonAddressOrder : public Comparator<unsigned long>
{
public:
    virtual int compare(const unsigned long& a, const unsigned long& b) const
    {
        if ( a < b ) {
            return -1;
        }
        if ( a > b ) {
            return 1;
        }
        return 0;
    }
};

/**
C++ port note: `(p, q) -> Double.compare(p.nearestDepth, q.nearestDepth)`
*/
class _WeilerAthertonNearestDepthOrder :
    public Comparator<_WeilerAthertonSourcePolygon*>
{
public:
    /// BORROW: `pRef`, `qRef`: valid during the call; never deleted here.
    virtual int compare(_WeilerAthertonSourcePolygon* const& pRef,
                        _WeilerAthertonSourcePolygon* const& qRef) const
    {
        return Double::compare(pRef->getNearestDepth(), qRef->getNearestDepth());
    }
};

/**
C++ port note: the natural order of `Double` (`Collections.sort(xs)`)
*/
class _WeilerAthertonDoubleOrder : public Comparator<double>
{
public:
    virtual int compare(const double& a, const double& b) const
    {
        return Double::compare(a, b);
    }
};

/**
C++ port note: `(a, b) -> Double.compare(a[2], b[2])`
*/
class _WeilerAthertonMiddleOrder : public Comparator<_WeilerAthertonTuple>
{
public:
    virtual int compare(const _WeilerAthertonTuple& a,
                        const _WeilerAthertonTuple& b) const
    {
        return Double::compare(a.getV()[2], b.getV()[2]);
    }
};

//= VisiblePolygon ======================================================

HiddenSurfaceRenderer::VisiblePolygon::VisiblePolygon(Polygon2D* area,
    _WeilerAthertonSourcePolygon* sourceRef, const ArrayList<Light*>* lightsRef)
{
    this->area = area;
    this->bodyRef = sourceRef->getBody();
    this->faceRef = sourceRef->getFace();
    this->worldPlane = new InfinitePlane(*sourceRef->getWorldPlane());
    this->lights = NULL;
    if ( lightsRef != NULL ) {
        this->lights = new ArrayList<Light*>(*lightsRef);
    }
}

HiddenSurfaceRenderer::VisiblePolygon::~VisiblePolygon()
{
    delete area;
    delete worldPlane;
    if ( lights != NULL ) {
        delete lights;
    }
}

//= HiddenSurfaceRenderer ===============================================

_WeilerAthertonArena* HiddenSurfaceRenderer::arenaRef = NULL;

HiddenSurfaceRenderer::HiddenSurfaceRenderer()
{
}

/**
C++ port note: Java's `new Polygon2D()`, owned by the arena of the call.
*/
Polygon2D*
HiddenSurfaceRenderer::newPolygon()
{
    /// ARENA: new polygon; deleted with the `_WeilerAthertonArena` that keeps it.
    Polygon2D* polygonRef = new Polygon2D();
    arenaRef->add(polygonRef);
    return polygonRef;
}

/**
C++ port note: Java's `new Polygon2D()` followed by `loops.clear()`, NOT
owned by the arena (the caller deletes it, or gives it to the arena).
*/
Polygon2D*
HiddenSurfaceRenderer::newEmptyPolygon()
{
    /// OWN: returned to the caller.
    Polygon2D* polygon = new Polygon2D();
    long int i;

    for ( i = 0; i < polygon->getLoops().size(); i++ ) {
        delete polygon->getLoops().get(i);
    }
    polygon->getLoops().clear();
    return polygon;
}

/**
C++ port note: Java's `new _WeilerAthertonArea(polygon)`, owned by the
arena of the call.
*/
_WeilerAthertonArea*
HiddenSurfaceRenderer::newArea(Polygon2D* polygonRef)
{
    /// ARENA: new area; deleted with the `_WeilerAthertonArena` that keeps it.
    _WeilerAthertonArea* areaRef = new _WeilerAthertonArea(polygonRef);
    arenaRef->add(areaRef);
    return areaRef;
}

/**
C++ port note: Java's `new _WeilerAthertonPiece(area, source)`, owned by
the arena of the call.
*/
_WeilerAthertonPiece*
HiddenSurfaceRenderer::newPiece(_WeilerAthertonArea* areaRef,
                                _WeilerAthertonSourcePolygon* sourceRef)
{
    /// ARENA: new piece; deleted with the `_WeilerAthertonArena` that keeps it.
    _WeilerAthertonPiece* pieceRef = new _WeilerAthertonPiece(areaRef, sourceRef);
    arenaRef->add(pieceRef);
    return pieceRef;
}

ArrayList<HiddenSurfaceRenderer::VisiblePolygon*>
HiddenSurfaceRenderer::executeWeilerAthertonAlgorithm(
    ArrayList<SimpleBody*>& solids, Camera* cameraRef)
{
    _WeilerAthertonArena callArena;
    /// BORROW: `arenaRef`; valid in this function; never deleted here.
    _WeilerAthertonArena* previousArenaRef = arenaRef;
    /// ARENA: renderer kept in `callArena`; deleted with it at the end of this function.
    HiddenSurfaceRenderer* rendererRef;
    ArrayList<VisiblePolygon*> visible;
    long int i;

    arenaRef = &callArena;
    rendererRef = solve(solids, cameraRef);
    for ( i = 0; i < rendererRef->output.size(); i++ ) {
        /// BORROW: element of `output`; valid in this function; never deleted here.
        _WeilerAthertonPiece* pieceRef = rendererRef->output.get(i);
        visible.add(new VisiblePolygon(toNormalizedDeviceCoordinates(
            pieceRef->getArea()->getPolygon()), pieceRef->getSource(), NULL));
    }
    arenaRef = previousArenaRef;
    return visible;
}

ArrayList<HiddenSurfaceRenderer::VisiblePolygon*>
HiddenSurfaceRenderer::executeWeilerAthertonAlgorithm(
    ArrayList<SimpleBody*>& solids, Camera* cameraRef,
    ArrayList<Light*>& lights)
{
    _WeilerAthertonArena callArena;
    /// BORROW: `arenaRef`; valid in this function; never deleted here.
    _WeilerAthertonArena* previousArenaRef = arenaRef;
    /// ARENA: renderer kept in `callArena`; deleted with it at the end of this function.
    HiddenSurfaceRenderer* rendererRef;
    ArrayList<Light*> ambientLights;
    ArrayList<Light*> castingLights;
    ArrayList<_WeilerAthertonLitFaces*> litFaces;
    double bounds[4];
    BOOLEAN withBounds;
    Matrix4x4d projection = cameraRef->calculateProjectionMatrix();
    ArrayList<VisiblePolygon*> visible;
    long int i;
    long int j;
    long int k;

    arenaRef = &callArena;
    rendererRef = solve(solids, cameraRef);
    withBounds = boundingSphere(solids, bounds);

    // First pass: hidden surface removed views from the lights
    for ( i = 0; i < lights.size(); i++ ) {
        /// BORROW: element of `lights`; valid in this function; never deleted here.
        Light* lightRef = lights.get(i);
        if ( lightRef->isAmbient() ) {
            ambientLights.add(lightRef);
        }
        else if ( withBounds ) {
            castingLights.add(lightRef);
            litFaces.add(litFacesFromLight(solids, lightRef, bounds));
        }
    }

    // Second pass: the visible areas from the observer, divided by the
    // lit areas of their faces
    for ( i = 0; i < rendererRef->output.size(); i++ ) {
        /// BORROW: element of `output`; valid in this function; never deleted here.
        _WeilerAthertonPiece* pieceRef = rendererRef->output.get(i);
        // C++ port note: the objects made to divide a visible piece are
        // released after it, as the visible polygons copy what they keep
        _WeilerAthertonArena pieceArena;
        arenaRef = &pieceArena;
        ArrayList<_WeilerAthertonShadedPart*> parts;
        /// ARENA: new part; deleted with the `_WeilerAthertonArena` that keeps it.
        _WeilerAthertonShadedPart* firstRef =
            new _WeilerAthertonShadedPart(pieceRef->getArea(), ambientLights);
        arenaRef->add(firstRef);
        parts.add(firstRef);
        for ( k = 0; k < castingLights.size(); k++ ) {
            /// BORROW: result of `TreeMap::get`; valid in this function; never deleted here.
            _WeilerAthertonLitFacesOfBody** facesRef =
                litFaces.get(k)->get(pieceRef->getSource()->getBody());
            /// BORROW: element of `foundRef`; valid in this function; never deleted here.
            _WeilerAthertonLitFace* litRef = NULL;
            if ( facesRef != NULL ) {
                /// BORROW: result of `TreeMap::get`; valid in this function; never deleted here.
                _WeilerAthertonLitFace** foundRef =
                    (*facesRef)->get(pieceRef->getSource()->getFace());
                if ( foundRef != NULL ) {
                    litRef = *foundRef;
                }
            }
            if ( litRef != NULL ) {
                parts = rendererRef->divideByLitArea(parts, litRef,
                    castingLights.get(k), projection);
            }
        }
        for ( j = 0; j < parts.size(); j++ ) {
            /// BORROW: element of `parts`; valid in this function; never deleted here.
            _WeilerAthertonShadedPart* partRef = parts.get(j);
            visible.add(new VisiblePolygon(toNormalizedDeviceCoordinates(
                partRef->getArea()->getPolygon()), pieceRef->getSource(), &partRef->getLights()));
        }
        arenaRef = &callArena;
    }

    // C++ port note: release of the maps of the lit faces (their values
    // are owned by the arena)
    for ( k = 0; k < litFaces.size(); k++ ) {
        ArrayList<_WeilerAthertonLitFacesOfBody*> litValues =
            litFaces.get(k)->values();
        for ( j = 0; j < litValues.size(); j++ ) {
            delete litValues.get(j);
        }
        delete litFaces.get(k);
    }
    arenaRef = previousArenaRef;
    return visible;
}

/**
Runs the hidden surface removal of [WEIL1977] for a view.
@return the renderer, with the visible polygons in its output (owned by the
arena of the call)
*/
HiddenSurfaceRenderer*
HiddenSurfaceRenderer::solve(ArrayList<SimpleBody*>& solids, Camera* cameraRef)
{
    /// ARENA: new renderer; deleted with the `_WeilerAthertonArena` that keeps it.
    HiddenSurfaceRenderer* rendererRef = new HiddenSurfaceRenderer();
    ArrayList<_WeilerAthertonSourcePolygon*> sources;

    arenaRef->add(rendererRef);
    sources = rendererRef->buildInputPolygons(solids, cameraRef);
    rendererRef->solveWindow(-SCALE, -SCALE, SCALE, SCALE, sources, 0);
    return rendererRef;
}

//= Screen subdivision ==================================================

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
void
HiddenSurfaceRenderer::solveWindow(double minX, double minY, double maxX,
    double maxY, const ArrayList<_WeilerAthertonSourcePolygon*>& sources,
    int depth)
{
    double middleX;
    double middleY;
    double quadrants[4][4];
    int q;
    long int i;

    if ( sources.size() <= MAXIMUM_POLYGONS_PER_WINDOW ||
         depth >= MAXIMUM_SUBDIVISION_DEPTH ) {
        solveArea(sources);
        return;
    }
    middleX = (minX + maxX) / 2.0;
    middleY = (minY + maxY) / 2.0;
    quadrants[0][0] = minX;    quadrants[0][1] = minY;
    quadrants[0][2] = middleX; quadrants[0][3] = middleY;
    quadrants[1][0] = middleX; quadrants[1][1] = minY;
    quadrants[1][2] = maxX;    quadrants[1][3] = middleY;
    quadrants[2][0] = minX;    quadrants[2][1] = middleY;
    quadrants[2][2] = middleX; quadrants[2][3] = maxY;
    quadrants[3][0] = middleX; quadrants[3][1] = middleY;
    quadrants[3][2] = maxX;    quadrants[3][3] = maxY;
    for ( q = 0; q < 4; q++ ) {
        ArrayList<_WeilerAthertonSourcePolygon*> inside;
        for ( i = 0; i < sources.size(); i++ ) {
            /// ARENA: source polygon; deleted with the `_WeilerAthertonArena` that keeps it.
            _WeilerAthertonSourcePolygon* clippedRef =
                clippedToWindow(sources.get(i), quadrants[q][0], quadrants[q][1],
                    quadrants[q][2], quadrants[q][3]);
            if ( clippedRef != NULL ) {
                inside.add(clippedRef);
            }
        }
        if ( inside.size() < sources.size() ) {
            solveWindow(quadrants[q][0], quadrants[q][1], quadrants[q][2],
                quadrants[q][3], inside, depth + 1);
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
_WeilerAthertonSourcePolygon*
HiddenSurfaceRenderer::clippedToWindow(_WeilerAthertonSourcePolygon* sourceRef,
    double minX, double minY, double maxX, double maxY)
{
    /// BORROW: result of `_WeilerAthertonSourcePolygon::getTemplateArea`; valid in this function;
    /// never deleted here.
    _WeilerAthertonArea* templateAreaRef = sourceRef->getTemplateArea();
    /// OWN: deleted in this function.
    Polygon2D* polygon;
    /// OWN: deleted in this function.
    Polygon2D* next;
    ArrayList<_WeilerAthertonArea*> parts;
    /// ARENA: source polygon; deleted with the `_WeilerAthertonArena` that keeps it.
    _WeilerAthertonSourcePolygon* clippedRef;
    long int i;
    long int k;

    if ( templateAreaRef->getMaxX() <= minX || templateAreaRef->getMinX() >= maxX ||
         templateAreaRef->getMaxY() <= minY || templateAreaRef->getMinY() >= maxY ) {
        return NULL;
    }
    if ( templateAreaRef->getMinX() >= minX && templateAreaRef->getMaxX() <= maxX &&
         templateAreaRef->getMinY() >= minY && templateAreaRef->getMaxY() <= maxY ) {
        return sourceRef;
    }
    // C++ port note: the intermediate polygons are deleted as soon as the
    // next one is computed
    polygon = clipByHalfPlane(templateAreaRef->getPolygon(), 1.0, 0.0, -minX);
    if ( polygon != NULL ) {
        next = clipByHalfPlane(polygon, -1.0, 0.0, maxX);
        delete polygon;
        polygon = next;
    }
    if ( polygon != NULL ) {
        next = clipByHalfPlane(polygon, 0.0, 1.0, -minY);
        delete polygon;
        polygon = next;
    }
    if ( polygon != NULL ) {
        next = clipByHalfPlane(polygon, 0.0, -1.0, maxY);
        delete polygon;
        polygon = next;
    }
    addWithoutSlivers(parts, polygon);
    if ( polygon != NULL ) {
        delete polygon;
    }
    if ( parts.isEmpty() ) {
        return NULL;
    }

    clippedRef = new _WeilerAthertonSourcePolygon();
    arenaRef->add(clippedRef);
    clippedRef->setTemplateArea(merged(parts));
    clippedRef->setDepthSlopeX(sourceRef->getDepthSlopeX());
    clippedRef->setDepthSlopeY(sourceRef->getDepthSlopeY());
    clippedRef->setDepthOffset(sourceRef->getDepthOffset());
    clippedRef->setBody(sourceRef->getBody());
    clippedRef->setFace(sourceRef->getFace());
    clippedRef->setWorldPlane(sourceRef->getWorldPlane());
    clippedRef->setComplete(FALSE);
    clippedRef->setOriginal(sourceRef->getOriginal());
    clippedRef->setNearestDepth(Double::MAX_VALUE);
    for ( k = 0; k < clippedRef->getTemplateArea()->getPolygon()->getLoops().size(); k++ ) {
        /// BORROW: element of a list; valid in this function; never deleted here.
        _Polygon2DContour* loopRef = clippedRef->getTemplateArea()->getPolygon()->getLoops().get(k);
        for ( i = 0; i < loopRef->getVertices().size(); i++ ) {
            const Vertex2D& v = loopRef->getVertices().get(i);
            clippedRef->setNearestDepth(Math::min(clippedRef->getNearestDepth(),
                clippedRef->depthAt(v.getX(), v.getY())));
        }
    }
    return clippedRef;
}

/**
Hidden surface removal of the polygons of a window, as in
[WEIL1977].215-216.
*/
void
HiddenSurfaceRenderer::solveArea(
    const ArrayList<_WeilerAthertonSourcePolygon*>& inSources)
{
    ArrayList<_WeilerAthertonPiece*> polygonList;
    ArrayList<_WeilerAthertonSourcePolygon*> sources(inSources);
    _WeilerAthertonNearestDepthOrder nearestDepthOrder;
    long int i;

    // Step a) of [WEIL1977].215: preliminary rough depth sort, from the
    // polygons closest to the observer to those furthest away
    sources.sort(nearestDepthOrder);

    // C++ port note: the pieces and areas made while solving the window
    // are owned by an arena of the window, and only the visible pieces
    // (with their areas and polygons) are kept when it ends; the rest is
    // released, as Java's garbage collector does, which bounds the memory
    // used by a view
    _WeilerAthertonArena windowArena;
    /// BORROW: `arenaRef`; valid in this function; never deleted here.
    _WeilerAthertonArena* viewArenaRef = arenaRef;
    _WeilerAthertonAddressOrder addressOrder;
    ArrayList<unsigned long> kept;
    long int firstOutput = output.size();

    arenaRef = &windowArena;
    for ( i = 0; i < sources.size(); i++ ) {
        polygonList.add(newPiece(sources.get(i)->getTemplateArea(), sources.get(i)));
    }

    // [WEIL1977].216: the process is continued until the outside list
    // is exhausted
    while ( !polygonList.isEmpty() ) {
        // C++ port note: likewise, the objects of each step are released
        // at its end, but for the pieces that remain to be processed and
        // the visible ones
        _WeilerAthertonArena stepArena;
        ArrayList<unsigned long> remaining;
        long int stepOutput = output.size();

        arenaRef = &stepArena;
        polygonList = subdivide(polygonList.get(0)->getSource(), polygonList);
        for ( i = 0; i < polygonList.size(); i++ ) {
            keepPiece(remaining, polygonList.get(i));
        }
        for ( i = stepOutput; i < output.size(); i++ ) {
            keepPiece(remaining, output.get(i));
        }
        remaining.sort(addressOrder);
        stepArena.moveInto(&windowArena, remaining);
        arenaRef = &windowArena;
    }

    for ( i = firstOutput; i < output.size(); i++ ) {
        keepPiece(kept, output.get(i));
    }
    kept.sort(addressOrder);
    windowArena.moveInto(viewArenaRef, kept);
    arenaRef = viewArenaRef;
}

//= Shadows =============================================================

/**
Shadowing pass of [WEIL1977].218 for one light: "a hidden surface removed
view of a scene from the position of the light source", whose visible
polygons are "transformed back to the original space" as the lit areas
of their source faces.
@param boundsRef bounding sphere of the solids, as {x, y, z, radius}
@return the lit areas of the faces reached by the light, by body and face
(the maps are owned by the caller, their lit faces by the arena)
*/
_WeilerAthertonLitFaces*
HiddenSurfaceRenderer::litFacesFromLight(ArrayList<SimpleBody*>& solids,
    Light* lightRef, const double boundsRef[4])
{
    /// OWN: new map; returned to the caller.
    _WeilerAthertonLitFaces* lit = new _WeilerAthertonLitFaces();
    ArrayList<Camera*> cameras;
    long int c;
    long int i;
    long int j;
    long int k;

    // A light inside a solid sees only its inner side, the back of its
    // faces: it reaches nothing outside of it
    if ( !lightRef->instanceOf(DirectionalLight::CLASS) &&
         isInsideASolid(solids, lightRef->getPosition()) ) {
        return lit;
    }
    cameras = lightCameras(lightRef, boundsRef);
    for ( c = 0; c < cameras.size(); c++ ) {
        /// BORROW: element of `cameras`; valid in this function; never deleted here.
        Camera* cameraRef = cameras.get(c);
        // C++ port note: the polygons of each view from the light are
        // released after the view (Java leaves them to the garbage
        // collector), as only the lit faces, owned by the arena of the
        // call, are kept; this bounds the memory used by the shadows
        _WeilerAthertonArena viewArena;
        /// BORROW: `arenaRef`; valid in this function; never deleted here.
        _WeilerAthertonArena* callArenaRef = arenaRef;
        arenaRef = &viewArena;
        /// ARENA: renderer kept in `viewArena`; deleted with it at the end of the view.
        HiddenSurfaceRenderer* rendererRef = solve(solids, cameraRef);
        Matrix4x4d inverse = cameraRef->calculateProjectionMatrix().inverse();
        TreeMap<_WeilerAthertonSourcePolygon*, double> visibleAreas;

        // The visible areas of a face, added over the windows of the
        // screen subdivision
        for ( i = 0; i < rendererRef->output.size(); i++ ) {
            /// BORROW: element of `output`; valid in this function; never deleted here.
            _WeilerAthertonPiece* pieceRef = rendererRef->output.get(i);
            /// BORROW: result of `TreeMap::get`; valid in this function; never deleted here.
            double* sumRef = visibleAreas.get(pieceRef->getSource()->getOriginal());
            if ( sumRef == NULL ) {
                visibleAreas.put(pieceRef->getSource()->getOriginal(), 0.0);
                sumRef = visibleAreas.get(pieceRef->getSource()->getOriginal());
            }
            *sumRef += pieceRef->getArea()->getArea();
        }
        for ( i = 0; i < rendererRef->output.size(); i++ ) {
            /// BORROW: element of `output`; valid in this function; never deleted here.
            _WeilerAthertonPiece* pieceRef = rendererRef->output.get(i);
            /// BORROW: result of `_WeilerAthertonPiece::getSource`; valid in this function; never
            /// deleted here.
            _WeilerAthertonSourcePolygon* sourceRef = pieceRef->getSource();
            /// OWN: map kept in `lit`, made here when the body has none; deleted by the caller of
            /// this function with `lit`.
            _WeilerAthertonLitFacesOfBody* faces;
            /// BORROW: result of `TreeMap::get`; valid in this function; never deleted here.
            _WeilerAthertonLitFacesOfBody** foundFacesRef = lit->get(sourceRef->getBody());
            /// ARENA: lit face kept in `callArenaRef`; deleted with it.
            _WeilerAthertonLitFace* litFaceRef;
            /// BORROW: result of `TreeMap::get`; valid in this function; never deleted here.
            _WeilerAthertonLitFace** foundFaceRef;
            /// BORROW: result of `_WeilerAthertonSourcePolygon::getOriginal`; valid in this
            /// function; never deleted here.
            _WeilerAthertonSourcePolygon* originalRef;
            ArrayList<ArrayList<Vector3Dd> > region;

            if ( foundFacesRef == NULL ) {
                faces = new _WeilerAthertonLitFacesOfBody();
                lit->put(sourceRef->getBody(), faces);
            }
            else {
                faces = *foundFacesRef;
            }
            foundFaceRef = faces->get(sourceRef->getFace());
            if ( foundFaceRef == NULL ) {
                litFaceRef = new _WeilerAthertonLitFace();
                callArenaRef->add(litFaceRef);
                faces->put(sourceRef->getFace(), litFaceRef);
            }
            else {
                litFaceRef = *foundFaceRef;
            }
            if ( litFaceRef->isWhole() ) {
                continue;
            }
            // A face entirely in the view and not hidden at all is lit
            // whole: its visible pieces add up to its area (but for the
            // slivers the screen subdivision may discard)
            originalRef = sourceRef->getOriginal();
            if ( originalRef->isComplete() && *visibleAreas.get(originalRef) >=
                 originalRef->getTemplateArea()->getArea() * (1.0 - 1.0e-9) - AREA_EPSILON -
                 SLIVER_WIDTH * originalRef->getTemplateArea()->getPerimeter() ) {
                litFaceRef->setWhole(TRUE);
                litFaceRef->getRegions().clear();
                continue;
            }
            for ( k = 0; k < pieceRef->getArea()->getPolygon()->getLoops().size(); k++ ) {
                /// BORROW: element of a list; valid in this function; never deleted here.
                _Polygon2DContour* loopRef = pieceRef->getArea()->getPolygon()->getLoops().get(k);
                ArrayList<Vector3Dd> contour;
                for ( j = 0; j < loopRef->getVertices().size(); j++ ) {
                    const Vertex2D& v = loopRef->getVertices().get(j);
                    Vector3Dd p;
                    if ( unprojectToPlane(inverse, v.getX() / SCALE,
                             v.getY() / SCALE, sourceRef->getWorldPlane(), p) ) {
                        contour.add(p);
                    }
                }
                if ( contour.size() >= 3 ) {
                    region.add(contour);
                }
            }
            if ( !region.isEmpty() ) {
                litFaceRef->getRegions().add(region);
            }
        }
        arenaRef = callArenaRef;
    }
    return lit;
}

BOOLEAN
HiddenSurfaceRenderer::isInsideASolid(ArrayList<SimpleBody*>& solids,
                                      const Vector3Dd& p)
{
    long int i;

    for ( i = 0; i < solids.size(); i++ ) {
        /// BORROW: element of `solids`; valid in this function; never deleted here.
        SimpleBody* bodyRef = solids.get(i);
        /// BORROW: result of `SceneSolid::getGeometry`; valid in this function; never deleted here.
        Geometry* geometryRef = bodyRef->getGeometry();
        if ( geometryRef != NULL &&
             geometryRef->instanceOf(PolyhedralBoundedSolid::CLASS) &&
             ((PolyhedralBoundedSolid*)geometryRef)->doContainmentTest(
                 bodyRef->getTransformationMatrix().inverse().multiply(p),
                 VSDK::EPSILON) == Geometry::INSIDE ) {
            return TRUE;
        }
    }
    return FALSE;
}

/**
@param out the point of a plane seen at a point of the x-y plane of the
normalized device coordinates of a view
@return false if the line of sight is parallel to the plane (the Java
version returns null)
*/
BOOLEAN
HiddenSurfaceRenderer::unprojectToPlane(const Matrix4x4d& inverseProjection,
    double x, double y, const InfinitePlane* planeRef, Vector3Dd& out)
{
    Vector4Dd a = inverseProjection.multiply(
        Vector4Dd(x, y, -0.5, 1.0)).dividedByW();
    Vector4Dd b = inverseProjection.multiply(
        Vector4Dd(x, y, 0.5, 1.0)).dividedByW();
    Vector3Dd p(a.x(), a.y(), a.z());
    Vector3Dd direction(b.x() - a.x(), b.y() - a.y(), b.z() - a.z());
    Vector3Dd n = planeRef->getNormal();
    double denominator = n.dotProduct(direction);
    double t;

    if ( Math::abs(denominator) <= 1.0e-300 ) {
        return FALSE;
    }
    t = -(n.dotProduct(p) + planeRef->getD()) / denominator;
    out = p.add(direction.multiply(t));
    return TRUE;
}

/**
Views from a light enclosing the scene: one perspective view, or the six
views of the faces of a cube when the light is among the solids, for a
point (or spot) light, and one orthogonal view for a directional light.
@param boundsRef bounding sphere of the solids, as {x, y, z, radius}
@return the cameras (owned by the arena)
*/
ArrayList<Camera*>
HiddenSurfaceRenderer::lightCameras(Light* lightRef, const double boundsRef[4])
{
    ArrayList<Camera*> cameras;
    Vector3Dd center(boundsRef[0], boundsRef[1], boundsRef[2]);
    double radius = boundsRef[3] * LIGHT_VIEW_MARGIN + VSDK::EPSILON;
    Vector3Dd position;
    Vector3Dd toCenter;
    double distance;
    long int i;

    if ( lightRef->instanceOf(DirectionalLight::CLASS) ) {
        // The position of a directional light is its direction
        Vector3Dd direction = lightRef->getPosition().normalized();
        /// ARENA: new camera of `lightCamera`; deleted with the `_WeilerAthertonArena` that keeps
        /// it.
        Camera* cameraRef = lightCamera(center.subtract(
            direction.multiply(2.0 * radius)), direction);
        cameraRef->setProjectionMode(Camera::PROJECTION_MODE_ORTHOGONAL);
        cameraRef->setOrthogonalZoom(1.0 / radius);
        cameraRef->setNearPlaneDistance(0.5 * radius);
        cameraRef->setFarPlaneDistance(3.5 * radius);
        cameraRef->updateViewportResize(LIGHT_VIEW_SIZE, LIGHT_VIEW_SIZE);
        cameras.add(cameraRef);
        return cameras;
    }

    position = lightRef->getPosition();
    toCenter = center.subtract(position);
    distance = toCenter.length();
    if ( distance > radius &&
         Math::asin(radius / distance) <= MAXIMUM_LIGHT_HALF_ANGLE ) {
        /// ARENA: new camera of `lightCamera`; deleted with the `_WeilerAthertonArena` that keeps
        /// it.
        Camera* cameraRef = lightCamera(position, toCenter.normalized());
        cameraRef->setFov(2.0 * Math::toDegrees(Math::asin(radius / distance)) *
            LIGHT_VIEW_MARGIN);
        cameraRef->setNearPlaneDistance(0.5 * (distance - radius));
        cameraRef->setFarPlaneDistance(2.0 * (distance + radius));
        cameras.add(cameraRef);
    }
    else {
        Vector3Dd directions[6];
        directions[0] = Vector3Dd(1.0, 0.0, 0.0);
        directions[1] = Vector3Dd(-1.0, 0.0, 0.0);
        directions[2] = Vector3Dd(0.0, 1.0, 0.0);
        directions[3] = Vector3Dd(0.0, -1.0, 0.0);
        directions[4] = Vector3Dd(0.0, 0.0, 1.0);
        directions[5] = Vector3Dd(0.0, 0.0, -1.0);
        // The views overlap a little, so no lit area is lost on their
        // common borders (the lit regions of a face may overlap: see
        // `divideByLitArea`)
        for ( i = 0; i < 6; i++ ) {
            /// ARENA: new camera of `lightCamera`; deleted with the `_WeilerAthertonArena` that
            /// keeps it.
            Camera* cameraRef = lightCamera(position, directions[i]);
            cameraRef->setFov(90.0 + CUBE_VIEW_OVERLAP);
            cameraRef->setNearPlaneDistance(1.0e-3 * (distance + radius));
            cameraRef->setFarPlaneDistance(2.0 * (distance + radius));
            cameras.add(cameraRef);
        }
    }
    for ( i = 0; i < cameras.size(); i++ ) {
        cameras.get(i)->updateViewportResize(LIGHT_VIEW_SIZE, LIGHT_VIEW_SIZE);
    }
    return cameras;
}

/**
@return a camera at a position looking along a direction (owned by the
arena)
*/
Camera*
HiddenSurfaceRenderer::lightCamera(const Vector3Dd& position,
                                   const Vector3Dd& front)
{
    /// ARENA: new camera; deleted with the `_WeilerAthertonArena` that keeps it.
    Camera* cameraRef = new Camera();
    Vector3Dd upHint;
    Vector3Dd left;
    Vector3Dd up;

    arenaRef->add(cameraRef);
    if ( Math::abs(front.z()) < 0.9 ) {
        upHint = Vector3Dd(0.0, 0.0, 1.0);
    }
    else {
        upHint = Vector3Dd(1.0, 0.0, 0.0);
    }
    left = upHint.crossProduct(front).normalized();
    up = front.crossProduct(left).normalized();

    cameraRef->setPosition(position);
    cameraRef->setRotation(Matrix4x4d()
        .withVal(0, 0, front.x()).withVal(0, 1, left.x()).withVal(0, 2, up.x())
        .withVal(1, 0, front.y()).withVal(1, 1, left.y()).withVal(1, 2, up.y())
        .withVal(2, 0, front.z()).withVal(2, 1, left.z()).withVal(2, 2, up.z()));
    cameraRef->updateViewportResize(LIGHT_VIEW_SIZE, LIGHT_VIEW_SIZE);
    return cameraRef;
}

/**
@param boundsRef the bounding sphere of the vertices of the solids, as {x, y,
z, radius}
@return false if they have no vertices (the Java version returns null)
*/
BOOLEAN
HiddenSurfaceRenderer::boundingSphere(ArrayList<SimpleBody*>& solids,
                                      double boundsRef[4])
{
    double box[6];
    ArrayList<Vector3Dd> points;
    Vector3Dd center;
    double radius;
    long int b;
    long int i;
    long int j;

    box[0] = Double::MAX_VALUE;
    box[1] = Double::MAX_VALUE;
    box[2] = Double::MAX_VALUE;
    box[3] = -Double::MAX_VALUE;
    box[4] = -Double::MAX_VALUE;
    box[5] = -Double::MAX_VALUE;
    for ( b = 0; b < solids.size(); b++ ) {
        /// BORROW: element of `solids`; valid in this function; never deleted here.
        SimpleBody* bodyRef = solids.get(b);
        /// BORROW: result of `SceneSolid::getGeometry`; valid in this function; never deleted here.
        Geometry* geometryRef = bodyRef->getGeometry();
        /// BORROW: `geometryRef`; valid in this function; never deleted here.
        PolyhedralBoundedSolid* brepRef;
        Matrix4x4d transform;
        if ( geometryRef == NULL ||
             !geometryRef->instanceOf(PolyhedralBoundedSolid::CLASS) ) {
            continue;
        }
        brepRef = (PolyhedralBoundedSolid*)geometryRef;
        transform = bodyRef->getTransformationMatrix();
        for ( i = 0; i < brepRef->getPolygonsList().size(); i++ ) {
            /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted
            /// here.
            _PolyhedralBoundedSolidFace* faceRef = brepRef->getPolygonsList().get(i);
            for ( j = 0; j < faceRef->getBoundariesList().size(); j++ ) {
                /// BORROW: result of `CircularArrayList::get`; valid in this function; never
                /// deleted here.
                _PolyhedralBoundedSolidLoop* loopRef = faceRef->getBoundariesList().get(j);
                /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::next`, result of
                /// `_PolyhedralBoundedSolidLoop::getBoundaryStartHalfEdge`; valid in this function;
                /// never deleted here.
                _PolyhedralBoundedSolidHalfEdge* heRef =
                    loopRef != NULL ? loopRef->getBoundaryStartHalfEdge() :
                    (_PolyhedralBoundedSolidHalfEdge*)NULL;
                /// BORROW: `heRef`; valid in this function; never deleted here.
                _PolyhedralBoundedSolidHalfEdge* heStartRef = heRef;
                if ( heRef == NULL ) {
                    continue;
                }
                do {
                    Vector3Dd p;
                    if ( heRef == NULL || heRef->getStartingVertex() == NULL ) {
                        break;
                    }
                    p = transform.multiply(heRef->getStartingVertex()->getPosition());
                    points.add(p);
                    box[0] = Math::min(box[0], p.x());
                    box[1] = Math::min(box[1], p.y());
                    box[2] = Math::min(box[2], p.z());
                    box[3] = Math::max(box[3], p.x());
                    box[4] = Math::max(box[4], p.y());
                    box[5] = Math::max(box[5], p.z());
                    heRef = heRef->next();
                } while ( heRef != heStartRef );
            }
        }
    }
    if ( points.isEmpty() ) {
        return FALSE;
    }
    center = Vector3Dd((box[0] + box[3]) / 2.0,
        (box[1] + box[4]) / 2.0, (box[2] + box[5]) / 2.0);
    radius = 0.0;
    for ( i = 0; i < points.size(); i++ ) {
        radius = Math::max(radius, points.get(i).subtract(center).length());
    }
    boundsRef[0] = center.x();
    boundsRef[1] = center.y();
    boundsRef[2] = center.z();
    boundsRef[3] = radius;
    return TRUE;
}

/**
Divides the parts of a visible area by the lit areas of its face for a
light: the parts inside them get the light. The lit areas are projected
to the viewing space of the observer and used as clip polygons.
*/
ArrayList<_WeilerAthertonShadedPart*>
HiddenSurfaceRenderer::divideByLitArea(
    const ArrayList<_WeilerAthertonShadedPart*>& parts,
    _WeilerAthertonLitFace* litRef, Light* lightRef, const Matrix4x4d& projection)
{
    ArrayList<_WeilerAthertonShadedPart*> result;
    ArrayList<_WeilerAthertonArea*> regions;
    /// ARENA: new part; deleted with the `_WeilerAthertonArena` that keeps it.
    _WeilerAthertonShadedPart* shadedRef;
    long int i;
    long int j;
    long int k;
    long int p;

    if ( litRef->isWhole() ) {
        for ( p = 0; p < parts.size(); p++ ) {
            shadedRef = new _WeilerAthertonShadedPart(parts.get(p)->getArea(),
                withLight(parts.get(p)->getLights(), lightRef));
            arenaRef->add(shadedRef);
            result.add(shadedRef);
        }
        return result;
    }

    for ( i = 0; i < litRef->getRegions().size(); i++ ) {
        /// BORROW: result of `HiddenSurfaceRenderer::projectRegion`; valid in this function; never
        /// deleted here.
        _WeilerAthertonArea* areaRef = projectRegion(litRef->getRegions().get(i), projection);
        if ( areaRef != NULL ) {
            regions.add(areaRef);
        }
    }
    for ( p = 0; p < parts.size(); p++ ) {
        /// BORROW: element of `parts`; valid in this function; never deleted here.
        _WeilerAthertonShadedPart* partRef = parts.get(p);
        // Each lit region takes its part of what the previous ones left,
        // so regions that overlap (from the views of a cube) are counted
        // once
        ArrayList<_WeilerAthertonArea*> remaining;
        ArrayList<_WeilerAthertonArea*> litAreas;
        remaining.add(partRef->getArea());
        for ( k = 0; k < regions.size(); k++ ) {
            /// BORROW: element of `regions`; valid in this function; never deleted here.
            _WeilerAthertonArea* regionRef = regions.get(k);
            ArrayList<_WeilerAthertonArea*> next;
            for ( j = 0; j < remaining.size(); j++ ) {
                /// BORROW: element of `remaining`; valid in this function; never deleted here.
                _WeilerAthertonArea* areaRef = remaining.get(j);
                if ( !areaRef->overlapsBox(regionRef) ) {
                    next.add(areaRef);
                    continue;
                }
                verifiedClip(regionRef, areaRef, litAreas, next);
            }
            remaining = next;
        }
        if ( !litAreas.isEmpty() ) {
            ArrayList<Light*> lights = withLight(partRef->getLights(), lightRef);
            for ( j = 0; j < litAreas.size(); j++ ) {
                shadedRef = new _WeilerAthertonShadedPart(litAreas.get(j), lights);
                arenaRef->add(shadedRef);
                result.add(shadedRef);
            }
        }
        for ( j = 0; j < remaining.size(); j++ ) {
            shadedRef = new _WeilerAthertonShadedPart(remaining.get(j), partRef->getLights());
            arenaRef->add(shadedRef);
            result.add(shadedRef);
        }
    }
    return result;
}

ArrayList<Light*>
HiddenSurfaceRenderer::withLight(const ArrayList<Light*>& lights,
                                 Light* lightRef)
{
    ArrayList<Light*> result(lights);
    result.add(lightRef);
    return result;
}

/**
Projects a lit region (in world coordinates) to the viewing space of the
observer, clipped against its near and far planes.
@return the region, with its main contours counterclockwise and its holes
clockwise, or null if nothing of it is left
*/
_WeilerAthertonArea*
HiddenSurfaceRenderer::projectRegion(
    const ArrayList<ArrayList<Vector3Dd> >& region,
    const Matrix4x4d& projection)
{
    /// ARENA: new polygon; deleted with the `_WeilerAthertonArena` that keeps it.
    Polygon2D* polygonRef = newEmptyPolygon();
    /// ARENA: area; deleted with the `_WeilerAthertonArena` that keeps it.
    _WeilerAthertonArea* areaRef;
    long int i;
    long int k;

    arenaRef->add(polygonRef);
    for ( k = 0; k < region.size(); k++ ) {
        const ArrayList<Vector3Dd>& contour = region.get(k);
        ArrayList<Vector4Dd> clipLoop;
        ArrayList<_WeilerAthertonTuple> loop;
        for ( i = 0; i < contour.size(); i++ ) {
            clipLoop.add(projection.multiply(Vector4Dd(contour.get(i))));
        }
        clipLoop = clipAgainstPlane(clipLoop, 1.0);
        clipLoop = clipAgainstPlane(clipLoop, -1.0);
        if ( clipLoop.size() < 3 ) {
            continue;
        }
        for ( i = 0; i < clipLoop.size(); i++ ) {
            Vector4Dd ndc = clipLoop.get(i).dividedByW();
            loop.add(_WeilerAthertonTuple::of(SCALE * ndc.x(),
                SCALE * ndc.y()));
        }
        if ( Math::abs(signedArea(loop)) > AREA_EPSILON ) {
            addLoop(polygonRef, loop);
        }
    }
    if ( polygonRef->getLoops().isEmpty() ) {
        return NULL;
    }
    // The light and the observer see the same side of the face, so the
    // orientation is kept; it is checked anyway
    if ( enclosedArea(polygonRef) < 0.0 ) {
        for ( k = 0; k < polygonRef->getLoops().size(); k++ ) {
            Collections<Vertex2D>::reverse(polygonRef->getLoops().get(k)->getVertices());
        }
    }
    areaRef = newArea(polygonRef);
    return areaRef->getArea() > AREA_EPSILON ? areaRef : (_WeilerAthertonArea*)NULL;
}

/**
@return a polygon owned by the caller (C++ port note)
*/
Polygon2D*
HiddenSurfaceRenderer::toNormalizedDeviceCoordinates(Polygon2D* polygonRef)
{
    /// OWN: returned to the caller.
    Polygon2D* ndc = newEmptyPolygon();
    long int i;
    long int k;

    for ( k = 0; k < polygonRef->getLoops().size(); k++ ) {
        /// BORROW: element of a list; valid in this function; never deleted here.
        _Polygon2DContour* loopRef = polygonRef->getLoops().get(k);
        ndc->nextLoop();
        for ( i = 0; i < loopRef->getVertices().size(); i++ ) {
            const Vertex2D& v = loopRef->getVertices().get(i);
            ndc->addVertex(v.getX() / SCALE, v.getY() / SCALE);
        }
    }
    return ndc;
}

//= Hidden surface algorithm ============================================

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
ArrayList<_WeilerAthertonPiece*>
HiddenSurfaceRenderer::subdivide(_WeilerAthertonSourcePolygon* clipPolygonRef,
    const ArrayList<_WeilerAthertonPiece*>& polygonList)
{
    ArrayList<_WeilerAthertonPiece*> insideList;
    ArrayList<_WeilerAthertonPiece*> outsideList;
    long int i;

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
    while ( TRUE ) {
        /// BORROW: `pieceRef`; valid in this function; never deleted here.
        _WeilerAthertonPiece* offendingRef = NULL;
        ArrayList<_WeilerAthertonPiece*> next;
        for ( i = 0; i < insideList.size(); i++ ) {
            /// BORROW: element of `insideList`; valid in this function; never deleted here.
            _WeilerAthertonPiece* pieceRef = insideList.get(i);
            if ( pieceRef->getSource() != clipPolygonRef &&
                 !clipStack.contains(pieceRef->getSource()) ) {
                offendingRef = pieceRef;
                break;
            }
        }
        if ( offendingRef == NULL ) {
            break;
        }
        clipStack.add(clipPolygonRef);
        next = subdivide(offendingRef->getSource(), insideList);
        insideList = next;
        clipStack.remove(clipStack.size() - 1);
    }

    // The inside list is displayed: first the parts of the clip polygon,
    // then the parts of the cyclic overlaps, which are in front of it
    for ( i = 0; i < insideList.size(); i++ ) {
        if ( insideList.get(i)->getSource() == clipPolygonRef ) {
            display(insideList.get(i));
        }
    }
    for ( i = 0; i < insideList.size(); i++ ) {
        if ( insideList.get(i)->getSource() != clipPolygonRef ) {
            display(insideList.get(i));
        }
    }
    return outsideList;
}

/**
Clips a polygon to the area of the original copy of the clip polygon,
placing its parts on the inside and outside lists.
*/
void
HiddenSurfaceRenderer::clipPiece(_WeilerAthertonSourcePolygon* clipPolygonRef,
    _WeilerAthertonPiece* pieceRef,
    ArrayList<_WeilerAthertonPiece*>& insideList,
    ArrayList<_WeilerAthertonPiece*>& outsideList)
{
    ArrayList<_WeilerAthertonArea*> inside;
    ArrayList<_WeilerAthertonArea*> outside;
    long int i;

    // The parts of a polygon are inside its own original copy
    if ( pieceRef->getSource() == clipPolygonRef ) {
        insideList.add(pieceRef);
        return;
    }
    // Areas that do not overlap need no clip
    if ( !pieceRef->getArea()->overlapsBox(clipPolygonRef->getTemplateArea()) ) {
        outsideList.add(pieceRef);
        return;
    }

    verifiedClip(clipPolygonRef->getTemplateArea(), pieceRef->getArea(), inside, outside);
    for ( i = 0; i < inside.size(); i++ ) {
        insideList.add(newPiece(inside.get(i), pieceRef->getSource()));
    }
    for ( i = 0; i < outside.size(); i++ ) {
        outsideList.add(newPiece(outside.get(i), pieceRef->getSource()));
    }
}

/**
Step c) of [WEIL1977].216: the polygons of the inside list located behind
the clip polygon are hidden from view. A polygon partially in front of
it (penetrating it) is divided, and only its front part is kept.
@return the new inside list
*/
ArrayList<_WeilerAthertonPiece*>
HiddenSurfaceRenderer::removePolygonsBehind(
    _WeilerAthertonSourcePolygon* clipPolygonRef,
    const ArrayList<_WeilerAthertonPiece*>& insideList)
{
    ArrayList<_WeilerAthertonPiece*> remaining;
    long int i;

    for ( i = 0; i < insideList.size(); i++ ) {
        /// BORROW: element of `insideList`; valid in this function; never deleted here.
        _WeilerAthertonPiece* pieceRef = insideList.get(i);
        if ( pieceRef->getSource() == clipPolygonRef ) {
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
int
HiddenSurfaceRenderer::classifyDepth(
    _WeilerAthertonSourcePolygon* clipPolygonRef, _WeilerAthertonPiece* pieceRef)
{
    BOOLEAN front = FALSE;
    BOOLEAN behind = FALSE;
    long int i;
    long int k;

    for ( k = 0; k < pieceRef->getArea()->getPolygon()->getLoops().size(); k++ ) {
        /// BORROW: element of a list; valid in this function; never deleted here.
        _Polygon2DContour* loopRef = pieceRef->getArea()->getPolygon()->getLoops().get(k);
        for ( i = 0; i < loopRef->getVertices().size(); i++ ) {
            const Vertex2D& v = loopRef->getVertices().get(i);
            double difference = pieceRef->getSource()->depthAt(v.getX(), v.getY()) -
                clipPolygonRef->depthAt(v.getX(), v.getY());
            if ( difference < -DEPTH_EPSILON ) {
                front = TRUE;
            }
            else if ( difference > DEPTH_EPSILON ) {
                behind = TRUE;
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
void
HiddenSurfaceRenderer::addFrontPart(
    _WeilerAthertonSourcePolygon* clipPolygonRef, _WeilerAthertonPiece* pieceRef,
    ArrayList<_WeilerAthertonPiece*>& remaining)
{
    // Points with da*x + db*y + dc < 0 are in front of the clip polygon
    double da = pieceRef->getSource()->getDepthSlopeX() - clipPolygonRef->getDepthSlopeX();
    double db = pieceRef->getSource()->getDepthSlopeY() - clipPolygonRef->getDepthSlopeY();
    double dc = pieceRef->getSource()->getDepthOffset() - clipPolygonRef->getDepthOffset();
    /// BORROW: result of `_WeilerAthertonPiece::getArea`; valid in this function; never deleted
    /// here.
    _WeilerAthertonArea* areaRef = pieceRef->getArea();
    double margin = 1.0 + 0.01 * ((areaRef->getMaxX() - areaRef->getMinX()) +
        (areaRef->getMaxY() - areaRef->getMinY()));
    double box[4][2];
    ArrayList<_WeilerAthertonTuple> halfPlane;
    /// ARENA: new polygon of `newPolygon`; deleted with the `_WeilerAthertonArena` that keeps it.
    Polygon2D* frontRegionRef;
    ArrayList<_WeilerAthertonArea*> front;
    ArrayList<_WeilerAthertonArea*> back;
    int i;
    long int k;

    box[0][0] = areaRef->getMinX() - margin; box[0][1] = areaRef->getMinY() - margin;
    box[1][0] = areaRef->getMaxX() + margin; box[1][1] = areaRef->getMinY() - margin;
    box[2][0] = areaRef->getMaxX() + margin; box[2][1] = areaRef->getMaxY() + margin;
    box[3][0] = areaRef->getMinX() - margin; box[3][1] = areaRef->getMaxY() + margin;

    // Sutherland-Hodgman clip of the (convex) box by the line
    for ( i = 0; i < 4; i++ ) {
        /// BORROW: element of `box`; valid in this function; never deleted here.
        const double* pRef = box[i];
        /// BORROW: element of `box`; valid in this function; never deleted here.
        const double* qRef = box[(i + 1) % 4];
        double fp = da * pRef[0] + db * pRef[1] + dc;
        double fq = da * qRef[0] + db * qRef[1] + dc;
        if ( fp <= 0.0 ) {
            halfPlane.add(_WeilerAthertonTuple::of(pRef[0], pRef[1]));
        }
        if ( (fp < 0.0 && fq > 0.0) || (fp > 0.0 && fq < 0.0) ) {
            double t = fp / (fp - fq);
            halfPlane.add(_WeilerAthertonTuple::of(pRef[0] + t * (qRef[0] - pRef[0]),
                                                   pRef[1] + t * (qRef[1] - pRef[1])));
        }
    }
    if ( halfPlane.size() < 3 ) {
        return;
    }

    frontRegionRef = newPolygon();
    for ( k = 0; k < halfPlane.size(); k++ ) {
        frontRegionRef->addVertex(halfPlane.get(k).getV()[0], halfPlane.get(k).getV()[1]);
    }
    verifiedClip(newArea(frontRegionRef), areaRef, front, back);
    for ( k = 0; k < front.size(); k++ ) {
        remaining.add(newPiece(front.get(k), pieceRef->getSource()));
    }
}

void
HiddenSurfaceRenderer::display(_WeilerAthertonPiece* pieceRef)
{
    output.add(pieceRef);
}

//= Verified clips ======================================================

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
void
HiddenSurfaceRenderer::verifiedClip(_WeilerAthertonArea* clipRef,
    _WeilerAthertonArea* subjectRef, ArrayList<_WeilerAthertonArea*>& inside,
    ArrayList<_WeilerAthertonArea*>& outside)
{
    int attempt;
    ArrayList<_WeilerAthertonArea*> remaining;
    ArrayList<Polygon2D*> pieces;
    long int i;
    long int t;

    for ( attempt = 0; attempt <= MAXIMUM_RETRIES; attempt++ ) {
        double shift = attempt * RETRY_SHIFT;
        // Golden angle: the directions of the moves do not repeat
        double angle = attempt * 2.399963229728653;
        // C++ port note: the polygons of an attempt are deleted at its end
        // (addWithoutSlivers copies the contours it keeps)
        /// OWN: moved copy of the clip polygon, deleted in this function; null at the attempt 0.
        Polygon2D* moved = attempt == 0 ? (Polygon2D*)NULL :
            translated(clipRef->getPolygon(), shift * Math::cos(angle),
                       shift * Math::sin(angle));
        /// BORROW: `moved` or polygon of the clip area; never deleted here.
        Polygon2D* clipPolygonRef = moved != NULL ? moved : clipRef->getPolygon();
        /// OWN: deleted in this function.
        Polygon2D* insidePolygon = new Polygon2D();
        /// OWN: deleted in this function.
        Polygon2D* outsidePolygon = new Polygon2D();
        /// OWN: deleted in this function.
        Polygon2D* insideClean;
        /// OWN: deleted in this function.
        Polygon2D* outsideClean;
        BOOLEAN consistent;

        clipper.clipPolygons(clipPolygonRef, subjectRef->getPolygon(), insidePolygon,
            outsidePolygon);
        if ( clipper.isLastClipAbandoned() ) {
            delete insidePolygon;
            delete outsidePolygon;
            delete moved;
            continue;
        }
        insideClean = withoutDegenerateContours(insidePolygon);
        outsideClean = withoutDegenerateContours(outsidePolygon);
        consistent = isConsistentClip(clipRef, clipPolygonRef, subjectRef, insideClean,
                                      outsideClean, shift);
        if ( consistent ) {
            addWithoutSlivers(inside, insideClean);
            addWithoutSlivers(outside, outsideClean);
        }
        delete insidePolygon;
        delete outsidePolygon;
        if ( insideClean != NULL ) {
            delete insideClean;
        }
        if ( outsideClean != NULL ) {
            delete outsideClean;
        }
        delete moved;
        if ( consistent ) {
            return;
        }
    }

    // The clipper could not solve the contacts: a convex clip polygon
    // (the usual case) is solved exactly by half planes instead, and a
    // concave one by the half planes of its trapezoids
    if ( isConvex(clipRef->getPolygon()) ) {
        clipByConvexPolygon(clipRef->getPolygon(), subjectRef, inside, outside);
        return;
    }
    remaining.add(subjectRef);
    pieces = trapezoids(clipRef->getPolygon());
    for ( t = 0; t < pieces.size(); t++ ) {
        /// BORROW: element of `pieces`; valid in this function; never deleted here.
        Polygon2D* trapezoidRef = pieces.get(t);
        ArrayList<_WeilerAthertonArea*> next;
        /// ARENA: area; deleted with the `_WeilerAthertonArena` that keeps it.
        _WeilerAthertonArea* trapezoidAreaRef = newArea(trapezoidRef);
        for ( i = 0; i < remaining.size(); i++ ) {
            /// BORROW: element of `remaining`; valid in this function; never deleted here.
            _WeilerAthertonArea* areaRef = remaining.get(i);
            if ( areaRef->overlapsBox(trapezoidAreaRef) ) {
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
(owned by the arena)
*/
ArrayList<Polygon2D*>
HiddenSurfaceRenderer::trapezoids(Polygon2D* polygonRef)
{
    ArrayList<Polygon2D*> result;
    ArrayList<_WeilerAthertonTuple> edges;
    ArrayList<double> xs;
    _WeilerAthertonDoubleOrder doubleOrder;
    _WeilerAthertonMiddleOrder middleOrder;
    long int i;
    long int j;
    long int k;

    for ( k = 0; k < polygonRef->getLoops().size(); k++ ) {
        /// BORROW: element of a list; valid in this function; never deleted here.
        _Polygon2DContour* loopRef = polygonRef->getLoops().get(k);
        long int n = loopRef->getVertices().size();
        for ( i = 0; i < n; i++ ) {
            const Vertex2D& p = loopRef->getVertices().get(i);
            const Vertex2D& q = loopRef->getVertices().get((i + 1) % n);
            xs.add(p.getX());
            if ( p.getX() != q.getX() ) {
                if ( p.getX() < q.getX() ) {
                    edges.add(_WeilerAthertonTuple::of(p.getX(), p.getY(), q.getX(), q.getY()));
                }
                else {
                    edges.add(_WeilerAthertonTuple::of(q.getX(), q.getY(), p.getX(), p.getY()));
                }
            }
        }
    }
    xs.sort(doubleOrder);
    for ( i = 0; i + 1 < xs.size(); i++ ) {
        double x0 = xs.get(i);
        double x1 = xs.get(i + 1);
        double xm;
        ArrayList<_WeilerAthertonTuple> crossing;
        if ( x1 <= x0 ) {
            continue;
        }
        xm = (x0 + x1) / 2.0;
        for ( k = 0; k < edges.size(); k++ ) {
            /// BORROW: result of `_WeilerAthertonTuple::getV`; valid in this function; never
            /// deleted here.
            const double* eRef = edges.get(k).getV();
            if ( eRef[0] <= x0 && eRef[2] >= x1 ) {
                double slope = (eRef[3] - eRef[1]) / (eRef[2] - eRef[0]);
                crossing.add(_WeilerAthertonTuple::of(eRef[1] + slope * (x0 - eRef[0]),
                    eRef[1] + slope * (x1 - eRef[0]), eRef[1] + slope * (xm - eRef[0])));
            }
        }
        crossing.sort(middleOrder);
        for ( j = 0; j + 1 < crossing.size(); j += 2 ) {
            _WeilerAthertonTuple low = crossing.get(j);
            _WeilerAthertonTuple high = crossing.get(j + 1);
            ArrayList<_WeilerAthertonTuple> corners;
            addDistinct(corners, x0, low.getV()[0]);
            addDistinct(corners, x1, low.getV()[1]);
            addDistinct(corners, x1, high.getV()[1]);
            addDistinct(corners, x0, high.getV()[0]);
            if ( corners.size() >= 3 &&
                 Math::abs(signedArea(corners)) > AREA_EPSILON ) {
                /// ARENA: new polygon; deleted with the `_WeilerAthertonArena` that keeps it.
                Polygon2D* trapezoidRef = newEmptyPolygon();
                arenaRef->add(trapezoidRef);
                addLoop(trapezoidRef, corners);
                result.add(trapezoidRef);
            }
        }
    }
    return result;
}

void
HiddenSurfaceRenderer::addDistinct(ArrayList<_WeilerAthertonTuple>& points,
                                   double x, double y)
{
    if ( !points.isEmpty() ) {
        /// BORROW: result of `_WeilerAthertonTuple::getV`; valid in this function; never deleted
        /// here.
        const double* lastRef = points.get(points.size() - 1).getV();
        /// BORROW: result of `_WeilerAthertonTuple::getV`; valid in this function; never deleted
        /// here.
        const double* firstRef = points.get(0).getV();
        if ( Math::hypot(lastRef[0] - x, lastRef[1] - y) <= MINIMUM_EDGE_LENGTH ||
             Math::hypot(firstRef[0] - x, firstRef[1] - y) <= MINIMUM_EDGE_LENGTH ) {
            return;
        }
    }
    points.add(_WeilerAthertonTuple::of(x, y));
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
void
HiddenSurfaceRenderer::clipByConvexPolygon(Polygon2D* clipRef,
    _WeilerAthertonArea* subjectRef, ArrayList<_WeilerAthertonArea*>& inside,
    ArrayList<_WeilerAthertonArea*>& outside)
{
    const ArrayList<Vertex2D>& vertices = clipRef->getLoops().get(0)->getVertices();
    /// C++ port note: the last intermediate polygon.
    /// OWN: deleted in this function; null at first, and when nothing is left.
    Polygon2D* clipped = NULL;
    /// BORROW: `clipped`, or polygon of the subject area at first; null when nothing is left; never
    /// deleted here.
    Polygon2D* remainingRef = subjectRef->getPolygon();
    long int n = vertices.size();
    long int i;

    for ( i = 0; i < n && remainingRef != NULL; i++ ) {
        const Vertex2D& p = vertices.get(i);
        const Vertex2D& q = vertices.get((i + 1) % n);
        double a;
        double b;
        double c;
        /// OWN: deleted in this function.
        Polygon2D* out;
        /// OWN: deleted in this function.
        Polygon2D* next;
        // An edge of (almost) no length gives no direction: its half
        // plane would cut at random
        if ( Math::hypot(q.getX() - p.getX(), q.getY() - p.getY()) <= MINIMUM_EDGE_LENGTH ) {
            continue;
        }
        // Inside is at the left of the edge: a*x + b*y + c >= 0
        a = -(q.getY() - p.getY());
        b = q.getX() - p.getX();
        c = -(a * p.getX() + b * p.getY());
        out = clipByHalfPlane(remainingRef, -a, -b, -c);
        if ( out != NULL ) {
            addWithoutSlivers(outside, out);
            delete out;
        }
        next = clipByHalfPlane(remainingRef, a, b, c);
        delete clipped;
        clipped = next;
        remainingRef = clipped;
    }
    if ( remainingRef != NULL ) {
        addWithoutSlivers(inside, remainingRef);
    }
    delete clipped;
}

/**
@return the part of a polygon where a*x + b*y + c >= 0 (each contour
clipped by Sutherland-Hodgman), or null if nothing is left (C++ port note:
owned by the caller)
*/
Polygon2D*
HiddenSurfaceRenderer::clipByHalfPlane(Polygon2D* polygonRef, double a,
                                       double b, double c)
{
    /// OWN: deleted in this function.
    Polygon2D* result = newEmptyPolygon();
    /// OWN: returned to the caller.
    Polygon2D* clean;
    long int i;
    long int k;

    for ( k = 0; k < polygonRef->getLoops().size(); k++ ) {
        /// BORROW: element of a list; valid in this function; never deleted here.
        _Polygon2DContour* loopRef = polygonRef->getLoops().get(k);
        ArrayList<_WeilerAthertonTuple> clipped;
        long int n = loopRef->getVertices().size();
        for ( i = 0; i < n; i++ ) {
            const Vertex2D& p = loopRef->getVertices().get(i);
            const Vertex2D& q = loopRef->getVertices().get((i + 1) % n);
            double fp = a * p.getX() + b * p.getY() + c;
            double fq = a * q.getX() + b * q.getY() + c;
            if ( fp >= 0.0 ) {
                clipped.add(_WeilerAthertonTuple::of(p.getX(), p.getY()));
            }
            if ( (fp >= 0.0) != (fq >= 0.0) ) {
                double t = fp / (fp - fq);
                clipped.add(_WeilerAthertonTuple::of(p.getX() + t * (q.getX() - p.getX()),
                                                     p.getY() + t * (q.getY() - p.getY())));
            }
        }
        if ( clipped.size() >= 3 ) {
            addLoop(result, clipped);
        }
    }
    clean = withoutDegenerateContours(result);
    delete result;
    return clean;
}

/**
@return true if the polygon has one contour, counterclockwise and convex
*/
BOOLEAN
HiddenSurfaceRenderer::isConvex(Polygon2D* polygonRef)
{
    long int n;
    long int i;

    if ( polygonRef->getLoops().size() != 1 ) {
        return FALSE;
    }
    const ArrayList<Vertex2D>& vertices = polygonRef->getLoops().get(0)->getVertices();
    n = vertices.size();
    if ( n < 3 || signedArea(polygonRef->getLoops().get(0)) <= 0.0 ) {
        return FALSE;
    }
    for ( i = 0; i < n; i++ ) {
        const Vertex2D& p = vertices.get(i);
        const Vertex2D& q = vertices.get((i + 1) % n);
        const Vertex2D& r = vertices.get((i + 2) % n);
        double cross = (q.getX() - p.getX()) * (r.getY() - q.getY()) - (q.getY() - p.getY()) * (r.getX() - q.getX());
        double scale = Math::hypot(q.getX() - p.getX(), q.getY() - p.getY()) *
            Math::hypot(r.getX() - q.getX(), r.getY() - q.getY());
        if ( cross < -1.0e-9 * scale ) {
            return FALSE;
        }
    }
    return TRUE;
}

/**
@return true if the inside and outside parts of a clip add up to the
subject and are within the expected bounds
*/
BOOLEAN
HiddenSurfaceRenderer::isConsistentClip(_WeilerAthertonArea* clipRef,
    Polygon2D* clipPolygonRef, _WeilerAthertonArea* subjectRef, Polygon2D* insideRef,
    Polygon2D* outsideRef, double shift)
{
    double insideArea = insideRef != NULL ? enclosedArea(insideRef) : 0.0;
    double outsideArea = outsideRef != NULL ? enclosedArea(outsideRef) : 0.0;
    double length = shift + SLIVER_WIDTH;
    double tolerance = 1.0e-7 * subjectRef->getArea() + AREA_EPSILON +
        4.0 * length * (subjectRef->getPerimeter() + 2.0 *
            ((subjectRef->getMaxX() - subjectRef->getMinX()) + (subjectRef->getMaxY() - subjectRef->getMinY())));
    double slack;
    ArrayList<_WeilerAthertonTuple> samples;
    /// OWN: deleted in this function.
    _WeilerAthertonEdgeGrid* clipBorder;
    /// OWN: deleted in this function.
    _WeilerAthertonEdgeGrid* subjectBorder;
    /// OWN: deleted in this function.
    _WeilerAthertonEdgeGrid* insideBorder;
    /// OWN: deleted in this function.
    _WeilerAthertonEdgeGrid* outsideBorder;
    BOOLEAN consistent;
    long int i;

    if ( insideArea < -tolerance || outsideArea < -tolerance ) {
        return FALSE;
    }
    if ( Math::abs(insideArea + outsideArea - subjectRef->getArea()) > tolerance ) {
        return FALSE;
    }
    if ( insideArea > Math::min(subjectRef->getArea(), clipRef->getArea()) + tolerance ) {
        return FALSE;
    }
    if ( insideRef != NULL ) {
        double box[4];
        boundingBox(insideRef, box);
        slack = 2.0 * length;
        if ( box[0] < Math::max(subjectRef->getMinX(), clipRef->getMinX()) - slack ||
             box[1] < Math::max(subjectRef->getMinY(), clipRef->getMinY()) - slack ||
             box[2] > Math::min(subjectRef->getMaxX(), clipRef->getMaxX()) + slack ||
             box[3] > Math::min(subjectRef->getMaxY(), clipRef->getMaxY()) + slack ) {
            return FALSE;
        }
    }
    if ( outsideRef != NULL ) {
        double box[4];
        boundingBox(outsideRef, box);
        slack = 2.0 * length;
        if ( box[0] < subjectRef->getMinX() - slack || box[1] < subjectRef->getMinY() - slack ||
             box[2] > subjectRef->getMaxX() + slack || box[3] > subjectRef->getMaxY() + slack ) {
            return FALSE;
        }
    }
    // At sample points of the four polygons, far from all their
    // borders, a point is in the inside part if and only if it is in the
    // subject and in the clip polygon, and it is in the outside part if
    // and only if it is in the subject and not in the clip polygon. It
    // fails when the clipper misses contacts of the contours: i.e. a
    // piece inscribed in the clip polygon (all its vertices on its
    // border), or a contour of the subject identical to the clip polygon
    slack = 2.0 * length;
    samplePoints(clipPolygonRef, samples);
    samplePoints(subjectRef->getPolygon(), samples);
    if ( insideRef != NULL ) {
        samplePoints(insideRef, samples);
    }
    if ( outsideRef != NULL ) {
        samplePoints(outsideRef, samples);
    }
    clipBorder = new _WeilerAthertonEdgeGrid(clipPolygonRef, slack);
    subjectBorder = new _WeilerAthertonEdgeGrid(subjectRef->getPolygon(), slack);
    insideBorder = NULL;
    if ( insideRef != NULL ) {
        insideBorder = new _WeilerAthertonEdgeGrid(insideRef, slack);
    }
    outsideBorder = NULL;
    if ( outsideRef != NULL ) {
        outsideBorder = new _WeilerAthertonEdgeGrid(outsideRef, slack);
    }
    consistent = TRUE;
    for ( i = 0; i < samples.size(); i++ ) {
        double x = samples.get(i).getV()[0];
        double y = samples.get(i).getV()[1];
        BOOLEAN inSubject;
        BOOLEAN inClip;
        if ( clipBorder->isNearBorder(x, y) ||
             subjectBorder->isNearBorder(x, y) ) {
            continue;
        }
        inSubject = contains(subjectRef->getPolygon(), x, y);
        inClip = contains(clipPolygonRef, x, y);
        if ( !isOnExpectedSide(insideRef, insideBorder, x, y,
                               inSubject && inClip) ||
             !isOnExpectedSide(outsideRef, outsideBorder, x, y,
                               inSubject && !inClip) ) {
            consistent = FALSE;
            break;
        }
    }
    delete clipBorder;
    delete subjectBorder;
    if ( insideBorder != NULL ) {
        delete insideBorder;
    }
    if ( outsideBorder != NULL ) {
        delete outsideBorder;
    }
    return consistent;
}

/**
@param partRef a part of the clip result (null if empty)
@param borderRef index of the edges of the part
@param expected true if the point must be in the part
@return true if the point is in the part as expected, or it is too close
to its border to tell
*/
BOOLEAN
HiddenSurfaceRenderer::isOnExpectedSide(Polygon2D* partRef,
    const _WeilerAthertonEdgeGrid* borderRef, double x, double y,
    BOOLEAN expected)
{
    if ( partRef == NULL ) {
        return !expected;
    }
    return (contains(partRef, x, y) ? TRUE : FALSE) == (expected ? TRUE : FALSE) ||
        borderRef->isNearBorder(x, y);
}

/**
Appends the sample points of a polygon, as {x, y} pairs: its vertices, the
middle points of its edges, and the centroids of the triangles at its
vertices (inside the polygon at its ears). C++ port note: the Java version
returns them in a new list.
*/
void
HiddenSurfaceRenderer::samplePoints(Polygon2D* polygonRef,
                                    ArrayList<_WeilerAthertonTuple>& points)
{
    long int i;
    long int k;

    for ( k = 0; k < polygonRef->getLoops().size(); k++ ) {
        /// BORROW: element of a list; valid in this function; never deleted here.
        _Polygon2DContour* loopRef = polygonRef->getLoops().get(k);
        long int n = loopRef->getVertices().size();
        for ( i = 0; i < n; i++ ) {
            const Vertex2D& p = loopRef->getVertices().get((i + n - 1) % n);
            const Vertex2D& q = loopRef->getVertices().get(i);
            const Vertex2D& r = loopRef->getVertices().get((i + 1) % n);
            points.add(_WeilerAthertonTuple::of(q.getX(), q.getY()));
            points.add(_WeilerAthertonTuple::of((q.getX() + r.getX()) / 2.0,
                (q.getY() + r.getY()) / 2.0));
            points.add(_WeilerAthertonTuple::of((p.getX() + q.getX() + r.getX()) / 3.0,
                (p.getY() + q.getY() + r.getY()) / 3.0));
        }
    }
}

/**
Adds the parts of a clip result to a list, discarding the contours that
are degenerate strips (see `SLIVER_WIDTH`). C++ port note: the contours
kept are copied, so the polygon stays owned by the caller.
*/
void
HiddenSurfaceRenderer::addWithoutSlivers(ArrayList<_WeilerAthertonArea*>& list,
                                         Polygon2D* polygonRef)
{
    /// OWN: new polygon; given to the current arena when a contour is kept, else deleted here.
    Polygon2D* clean;
    BOOLEAN empty = TRUE;
    long int k;

    if ( polygonRef == NULL ) {
        return;
    }
    clean = newEmptyPolygon();
    for ( k = 0; k < polygonRef->getLoops().size(); k++ ) {
        /// BORROW: element of a list; valid in this function; never deleted here.
        _Polygon2DContour* loopRef = polygonRef->getLoops().get(k);
        double area = Math::abs(signedArea(loopRef));
        double halfPerimeter = perimeter(loopRef) / 2.0;
        if ( halfPerimeter <= 0.0 || area / halfPerimeter < SLIVER_WIDTH ) {
            continue;
        }
        copyLoop(clean, loopRef);
        empty = FALSE;
    }
    if ( !empty ) {
        /// ARENA: area; deleted with the `_WeilerAthertonArena` that keeps it.
        _WeilerAthertonArea* areaRef;
        arenaRef->add(clean);
        areaRef = newArea(clean);
        if ( areaRef->getArea() > AREA_EPSILON ) {
            list.add(areaRef);
        }
    }
    else {
        delete clean;
    }
}

//= Input polygons ======================================================

/**
Transforms the faces of the solids to the viewing space, removing the
faces facing away from the observer and clipping them to the view.
*/
ArrayList<_WeilerAthertonSourcePolygon*>
HiddenSurfaceRenderer::buildInputPolygons(ArrayList<SimpleBody*>& solids,
                                          Camera* cameraRef)
{
    ArrayList<_WeilerAthertonSourcePolygon*> sources;
    Matrix4x4d projection = cameraRef->calculateProjectionMatrix();
    // C++ port note: qualified, as the local variable hides the method
    double depthSign = HiddenSurfaceRenderer::depthSign(cameraRef, projection);
    /// ARENA: new polygon of `newPolygon`; deleted with the `_WeilerAthertonArena` that keeps it.
    Polygon2D* windowPolygonRef = newPolygon();
    /// ARENA: area; deleted with the `_WeilerAthertonArena` that keeps it.
    _WeilerAthertonArea* windowRef;
    long int b;
    long int i;

    windowPolygonRef->addVertex(-SCALE, -SCALE);
    windowPolygonRef->addVertex(SCALE, -SCALE);
    windowPolygonRef->addVertex(SCALE, SCALE);
    windowPolygonRef->addVertex(-SCALE, SCALE);
    windowRef = newArea(windowPolygonRef);

    for ( b = 0; b < solids.size(); b++ ) {
        /// BORROW: element of `solids`; valid in this function; never deleted here.
        SimpleBody* bodyRef = solids.get(b);
        /// BORROW: result of `SceneSolid::getGeometry`; valid in this function; never deleted here.
        Geometry* geometryRef = bodyRef->getGeometry();
        /// BORROW: `geometryRef`; valid in this function; never deleted here.
        PolyhedralBoundedSolid* brepRef;
        Matrix4x4d transform;
        if ( geometryRef == NULL ||
             !geometryRef->instanceOf(PolyhedralBoundedSolid::CLASS) ) {
            continue;
        }
        brepRef = (PolyhedralBoundedSolid*)geometryRef;
        transform = bodyRef->getTransformationMatrix();
        for ( i = 0; i < brepRef->getPolygonsList().size(); i++ ) {
            /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted
            /// here.
            _PolyhedralBoundedSolidFace* faceRef = brepRef->getPolygonsList().get(i);
            /// BORROW: result of `HiddenSurfaceRenderer::buildInputPolygon`; valid in this
            /// function; never deleted here.
            _WeilerAthertonSourcePolygon* sourceRef = buildInputPolygon(faceRef,
                bodyRef, transform, cameraRef, projection, depthSign, windowRef);
            if ( sourceRef != NULL ) {
                sources.add(sourceRef);
            }
        }
    }
    return sources;
}

_WeilerAthertonSourcePolygon*
HiddenSurfaceRenderer::buildInputPolygon(_PolyhedralBoundedSolidFace* faceRef,
    SimpleBody* bodyRef, const Matrix4x4d& transform, Camera* cameraRef,
    const Matrix4x4d& projection, double depthSign,
    _WeilerAthertonArea* windowRef)
{
    /// ARENA: plane of `worldContainingPlane`, or null; deleted with the `_WeilerAthertonArena`
    /// that keeps it.
    InfinitePlane* worldPlaneRef = worldContainingPlane(faceRef, bodyRef, transform);
    ArrayList<ArrayList<_WeilerAthertonTuple> > loops;
    BOOLEAN complete = TRUE;
    long int outer;
    /// ARENA: source polygon; deleted with the `_WeilerAthertonArena` that keeps it.
    _WeilerAthertonSourcePolygon* sourceRef;
    /// ARENA: new polygon; deleted with the `_WeilerAthertonArena` that keeps it.
    Polygon2D* projectedRef;
    /// ARENA: area; deleted with the `_WeilerAthertonArena` that keeps it.
    _WeilerAthertonArea* templateAreaRef;
    long int i;
    long int j;
    long int k;

    if ( worldPlaneRef == NULL || !isFrontFace(worldPlaneRef, cameraRef) ) {
        return NULL;
    }

    // Projection of each loop, clipped in homogeneous coordinates against
    // the near and far planes
    for ( i = 0; i < faceRef->getBoundariesList().size(); i++ ) {
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidLoop* loopRef = faceRef->getBoundariesList().get(i);
        ArrayList<Vector4Dd> clipLoop;
        ArrayList<_WeilerAthertonTuple> projectedLoop;
        /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::next`, result of
        /// `_PolyhedralBoundedSolidLoop::getBoundaryStartHalfEdge`; valid in this function; never
        /// deleted here.
        _PolyhedralBoundedSolidHalfEdge* heRef;
        /// BORROW: `heRef`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidHalfEdge* heStartRef;
        if ( loopRef == NULL || loopRef->getBoundaryStartHalfEdge() == NULL ) {
            continue;
        }
        heRef = loopRef->getBoundaryStartHalfEdge();
        heStartRef = heRef;
        do {
            if ( heRef == NULL || heRef->getStartingVertex() == NULL ) {
                break;
            }
            clipLoop.add(projection.multiply(Vector4Dd(
                transform.multiply(heRef->getStartingVertex()->getPosition()))));
            heRef = heRef->next();
        } while ( heRef != heStartRef );

        for ( j = 0; j < clipLoop.size(); j++ ) {
            const Vector4Dd& p = clipLoop.get(j);
            if ( p.z() + p.w() < 0.0 || p.w() - p.z() < 0.0 ) {
                complete = FALSE;
            }
        }
        clipLoop = clipAgainstPlane(clipLoop, 1.0);
        clipLoop = clipAgainstPlane(clipLoop, -1.0);
        if ( clipLoop.size() < 3 ) {
            complete = FALSE;
            continue;
        }
        for ( j = 0; j < clipLoop.size(); j++ ) {
            Vector4Dd ndc = clipLoop.get(j).dividedByW();
            projectedLoop.add(_WeilerAthertonTuple::of(SCALE * ndc.x(),
                SCALE * ndc.y(), depthSign * ndc.z()));
        }
        if ( Math::abs(signedArea(projectedLoop)) > AREA_EPSILON ) {
            loops.add(projectedLoop);
        }
    }
    if ( loops.isEmpty() ) {
        return NULL;
    }

    // The polygon clipper follows main contours counterclockwise and
    // holes clockwise: the main contour is the one of largest area
    outer = 0;
    for ( i = 1; i < loops.size(); i++ ) {
        if ( Math::abs(signedArea(loops.get(i))) >
             Math::abs(signedArea(loops.get(outer))) ) {
            outer = i;
        }
    }
    for ( i = 0; i < loops.size(); i++ ) {
        double area = signedArea(loops.get(i));
        if ( (i == outer && area < 0.0) || (i != outer && area > 0.0) ) {
            Collections<_WeilerAthertonTuple>::reverse(loops.get(i));
        }
    }

    sourceRef = new _WeilerAthertonSourcePolygon();
    arenaRef->add(sourceRef);
    if ( !fitDepthPlane(loops.get(outer), sourceRef) ) {
        // Seen edge-on
        return NULL;
    }

    projectedRef = newEmptyPolygon();
    arenaRef->add(projectedRef);
    addLoop(projectedRef, loops.get(outer));
    for ( i = 0; i < loops.size(); i++ ) {
        if ( i != outer ) {
            addLoop(projectedRef, loops.get(i));
        }
    }

    // Clip to the window of the view
    templateAreaRef = newArea(projectedRef);
    if ( !templateAreaRef->overlapsBox(windowRef) ) {
        return NULL;
    }
    if ( templateAreaRef->getMinX() < windowRef->getMinX() || templateAreaRef->getMaxX() > windowRef->getMaxX() ||
         templateAreaRef->getMinY() < windowRef->getMinY() || templateAreaRef->getMaxY() > windowRef->getMaxY() ) {
        ArrayList<_WeilerAthertonArea*> inside;
        ArrayList<_WeilerAthertonArea*> outside;
        verifiedClip(windowRef, templateAreaRef, inside, outside);
        if ( inside.isEmpty() ) {
            return NULL;
        }
        templateAreaRef = merged(inside);
        complete = FALSE;
    }

    sourceRef->setTemplateArea(templateAreaRef);
    sourceRef->setNearestDepth(Double::MAX_VALUE);
    for ( k = 0; k < templateAreaRef->getPolygon()->getLoops().size(); k++ ) {
        /// BORROW: element of a list; valid in this function; never deleted here.
        _Polygon2DContour* loopRef = templateAreaRef->getPolygon()->getLoops().get(k);
        for ( j = 0; j < loopRef->getVertices().size(); j++ ) {
            const Vertex2D& v = loopRef->getVertices().get(j);
            sourceRef->setNearestDepth(Math::min(sourceRef->getNearestDepth(),
                sourceRef->depthAt(v.getX(), v.getY())));
        }
    }
    sourceRef->setBody(bodyRef);
    sourceRef->setFace(faceRef);
    sourceRef->setWorldPlane(worldPlaneRef);
    sourceRef->setComplete(complete);
    return sourceRef;
}

/**
Sutherland-Hodgman clip of a loop in homogeneous coordinates against the
near (side = 1: z >= -w) or far (side = -1: z <= w) plane.
*/
ArrayList<Vector4Dd>
HiddenSurfaceRenderer::clipAgainstPlane(const ArrayList<Vector4Dd>& loop,
                                        double side)
{
    ArrayList<Vector4Dd> result;
    long int n = loop.size();
    long int i;

    for ( i = 0; i < n; i++ ) {
        const Vector4Dd& p = loop.get(i);
        const Vector4Dd& q = loop.get((i + 1) % n);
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
BOOLEAN
HiddenSurfaceRenderer::fitDepthPlane(
    const ArrayList<_WeilerAthertonTuple>& loop,
    _WeilerAthertonSourcePolygon* sourceRef)
{
    double nx = 0.0;
    double ny = 0.0;
    double nz = 0.0;
    double cx = 0.0;
    double cy = 0.0;
    double cz = 0.0;
    long int n = loop.size();
    long int i;
    double length;

    for ( i = 0; i < n; i++ ) {
        /// BORROW: result of `_WeilerAthertonTuple::getV`; valid in this function; never deleted
        /// here.
        const double* pRef = loop.get(i).getV();
        /// BORROW: result of `_WeilerAthertonTuple::getV`; valid in this function; never deleted
        /// here.
        const double* qRef = loop.get((i + 1) % n).getV();
        nx += (pRef[1] - qRef[1]) * (pRef[2] + qRef[2]);
        ny += (pRef[2] - qRef[2]) * (pRef[0] + qRef[0]);
        nz += (pRef[0] - qRef[0]) * (pRef[1] + qRef[1]);
        cx += pRef[0];
        cy += pRef[1];
        cz += pRef[2];
    }
    length = Math::sqrt(nx * nx + ny * ny + nz * nz);
    if ( length <= VSDK::EPSILON * VSDK::EPSILON ||
         Math::abs(nz) <= 1.0e-12 * length ) {
        return FALSE;
    }
    cx /= n;
    cy /= n;
    cz /= n;
    sourceRef->setDepthSlopeX(-nx / nz);
    sourceRef->setDepthSlopeY(-ny / nz);
    sourceRef->setDepthOffset(cz - sourceRef->getDepthSlopeX() * cx - sourceRef->getDepthSlopeY() * cy);
    return TRUE;
}

/**
@return 1 if the depth of the normalized device coordinates grows away
from the observer, -1 otherwise, so the depths used by the algorithm
are always smaller closer to the observer
*/
double
HiddenSurfaceRenderer::depthSign(Camera* cameraRef, const Matrix4x4d& projection)
{
    Vector3Dd front = cameraRef->getFront().normalized();
    // C++ port note: `near` and `far` are keywords of Turbo C++
    double nearDistance = cameraRef->getNearPlaneDistance();
    double farDistance = cameraRef->getFarPlaneDistance();
    Vector3Dd p0 = cameraRef->getPosition().add(front.multiply(
        nearDistance + 0.25 * (farDistance - nearDistance)));
    Vector3Dd p1 = cameraRef->getPosition().add(front.multiply(
        nearDistance + 0.75 * (farDistance - nearDistance)));
    double z0 = projection.multiply(Vector4Dd(p0)).dividedByW().z();
    double z1 = projection.multiply(Vector4Dd(p1)).dividedByW().z();
    return z1 >= z0 ? 1.0 : -1.0;
}

/**
Backplane removal: a face of a closed solid is seen only from the side
its outward normal points to.
*/
BOOLEAN
HiddenSurfaceRenderer::isFrontFace(const InfinitePlane* worldPlaneRef,
                                   Camera* cameraRef)
{
    Vector3Dd n = worldPlaneRef->getNormal();
    double distance;

    if ( cameraRef->getProjectionMode() == Camera::PROJECTION_MODE_ORTHOGONAL ) {
        return n.dotProduct(cameraRef->getFront()) < 0.0;
    }
    // Signed distance from the plane to the eye
    distance = n.x() * cameraRef->getPosition().x() +
        n.y() * cameraRef->getPosition().y() +
        n.z() * cameraRef->getPosition().z() + worldPlaneRef->getD();
    return distance > 0.0;
}

/**
@return the plane of a face in world coordinates, with its outward
normal (from the maintained plane of the face, a Newell fit, not from
three vertices that could be at a reflex corner), or null if undefined
(owned by the arena)
*/
InfinitePlane*
HiddenSurfaceRenderer::worldContainingPlane(_PolyhedralBoundedSolidFace* faceRef,
    SimpleBody* bodyRef, const Matrix4x4d& transform)
{
    /// OWN: deleted in this function.
    InfinitePlane* localPlane = faceRef->getContainingPlane();
    Vector3Dd pointOnFace;
    BOOLEAN withPoint = FALSE;
    Vector3Dd worldNormal;
    /// ARENA: new plane; deleted with the `_WeilerAthertonArena` that keeps it.
    InfinitePlane* planeRef;
    long int i;

    if ( localPlane == NULL ) {
        return NULL;
    }
    for ( i = 0; i < faceRef->getBoundariesList().size() && !withPoint; i++ ) {
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidLoop* loopRef = faceRef->getBoundariesList().get(i);
        /// BORROW: result of `_PolyhedralBoundedSolidLoop::getBoundaryStartHalfEdge`; valid in this
        /// function; never deleted here.
        _PolyhedralBoundedSolidHalfEdge* heRef =
            loopRef != NULL ? loopRef->getBoundaryStartHalfEdge() :
            (_PolyhedralBoundedSolidHalfEdge*)NULL;
        if ( heRef != NULL && heRef->getStartingVertex() != NULL ) {
            pointOnFace = heRef->getStartingVertex()->getPosition();
            withPoint = TRUE;
        }
    }
    if ( !withPoint ) {
        delete localPlane;
        return NULL;
    }
    worldNormal = bodyRef->transformNormalToWorld(localPlane->getNormal());
    delete localPlane;
    if ( worldNormal.length() <= VSDK::EPSILON ) {
        return NULL;
    }
    planeRef = new InfinitePlane(worldNormal.normalized(),
        transform.multiply(pointOnFace));
    arenaRef->add(planeRef);
    return planeRef;
}

//= 2D polygon utilities ================================================

void
HiddenSurfaceRenderer::addLoop(Polygon2D* polygonRef,
                               const ArrayList<_WeilerAthertonTuple>& loop)
{
    long int i;

    polygonRef->nextLoop();
    for ( i = 0; i < loop.size(); i++ ) {
        polygonRef->addVertex(loop.get(i).getV()[0], loop.get(i).getV()[1]);
    }
}

void
HiddenSurfaceRenderer::copyLoop(Polygon2D* polygonRef, _Polygon2DContour* loopRef)
{
    long int i;

    polygonRef->nextLoop();
    for ( i = 0; i < loopRef->getVertices().size(); i++ ) {
        polygonRef->addVertex(loopRef->getVertices().get(i).getX(), loopRef->getVertices().get(i).getY());
    }
}

/**
@return a moved copy of a polygon (C++ port note: owned by the caller)
*/
Polygon2D*
HiddenSurfaceRenderer::translated(Polygon2D* polygonRef, double dx, double dy)
{
    /// OWN: returned to the caller.
    Polygon2D* result = newEmptyPolygon();
    long int i;
    long int k;

    for ( k = 0; k < polygonRef->getLoops().size(); k++ ) {
        /// BORROW: element of a list; valid in this function; never deleted here.
        _Polygon2DContour* loopRef = polygonRef->getLoops().get(k);
        result->nextLoop();
        for ( i = 0; i < loopRef->getVertices().size(); i++ ) {
            result->addVertex(loopRef->getVertices().get(i).getX() + dx,
                              loopRef->getVertices().get(i).getY() + dy);
        }
    }
    return result;
}

/**
@return one area with all the contours of several areas (that do not
overlap)
*/
_WeilerAthertonArea*
HiddenSurfaceRenderer::merged(const ArrayList<_WeilerAthertonArea*>& areas)
{
    /// ARENA: new polygon; deleted with the `_WeilerAthertonArena` that keeps it.
    Polygon2D* resultRef;
    long int i;
    long int k;

    if ( areas.size() == 1 ) {
        return areas.get(0);
    }
    resultRef = newEmptyPolygon();
    arenaRef->add(resultRef);
    for ( i = 0; i < areas.size(); i++ ) {
        /// BORROW: result of `_WeilerAthertonArea::getPolygon`; valid in this function; never
        /// deleted here.
        Polygon2D* polygonRef = areas.get(i)->getPolygon();
        for ( k = 0; k < polygonRef->getLoops().size(); k++ ) {
            copyLoop(resultRef, polygonRef->getLoops().get(k));
        }
    }
    return newArea(resultRef);
}

double
HiddenSurfaceRenderer::signedArea(const ArrayList<_WeilerAthertonTuple>& loop)
{
    double area = 0.0;
    long int n = loop.size();
    long int i;

    for ( i = 0; i < n; i++ ) {
        /// BORROW: result of `_WeilerAthertonTuple::getV`; valid in this function; never deleted
        /// here.
        const double* pRef = loop.get(i).getV();
        /// BORROW: result of `_WeilerAthertonTuple::getV`; valid in this function; never deleted
        /// here.
        const double* qRef = loop.get((i + 1) % n).getV();
        area += pRef[0] * qRef[1] - qRef[0] * pRef[1];
    }
    return area / 2.0;
}

double
HiddenSurfaceRenderer::signedArea(_Polygon2DContour* loopRef)
{
    double area = 0.0;
    long int n = loopRef->getVertices().size();
    long int i;

    for ( i = 0; i < n; i++ ) {
        const Vertex2D& p = loopRef->getVertices().get(i);
        const Vertex2D& q = loopRef->getVertices().get((i + 1) % n);
        area += p.getX() * q.getY() - q.getX() * p.getY();
    }
    return area / 2.0;
}

double
HiddenSurfaceRenderer::perimeter(_Polygon2DContour* loopRef)
{
    double length = 0.0;
    long int n = loopRef->getVertices().size();
    long int i;

    for ( i = 0; i < n; i++ ) {
        const Vertex2D& p = loopRef->getVertices().get(i);
        const Vertex2D& q = loopRef->getVertices().get((i + 1) % n);
        length += Math::hypot(q.getX() - p.getX(), q.getY() - p.getY());
    }
    return length;
}

double
HiddenSurfaceRenderer::perimeter(Polygon2D* polygonRef)
{
    double length = 0.0;
    long int k;

    for ( k = 0; k < polygonRef->getLoops().size(); k++ ) {
        length += perimeter(polygonRef->getLoops().get(k));
    }
    return length;
}

/**
@return the area enclosed by the contours of a polygon: its main contours
are counterclockwise (positive area) and its holes clockwise (negative
area), as the clipper keeps them
*/
double
HiddenSurfaceRenderer::enclosedArea(Polygon2D* polygonRef)
{
    double area = 0.0;
    long int k;

    for ( k = 0; k < polygonRef->getLoops().size(); k++ ) {
        area += signedArea(polygonRef->getLoops().get(k));
    }
    return area;
}

/**
@return a copy of a clip result without its degenerate contours (with
less than three vertices or with no area), or null if no contour is left
(C++ port note: owned by the caller)
*/
Polygon2D*
HiddenSurfaceRenderer::withoutDegenerateContours(Polygon2D* polygonRef)
{
    /// OWN: deleted in this function, returned to the caller.
    Polygon2D* clean = newEmptyPolygon();
    BOOLEAN empty = TRUE;
    long int k;

    for ( k = 0; k < polygonRef->getLoops().size(); k++ ) {
        /// BORROW: element of a list; valid in this function; never deleted here.
        _Polygon2DContour* loopRef = polygonRef->getLoops().get(k);
        if ( loopRef->getVertices().size() < 3 ||
             Math::abs(signedArea(loopRef)) <= AREA_EPSILON ) {
            continue;
        }
        copyLoop(clean, loopRef);
        empty = FALSE;
    }
    if ( empty ) {
        delete clean;
        return NULL;
    }
    return clean;
}

/**
@return true if the point is inside the polygon, for the even-odd rule
*/
BOOLEAN
HiddenSurfaceRenderer::contains(Polygon2D* polygonRef, double x, double y)
{
    BOOLEAN inside = FALSE;
    long int k;

    for ( k = 0; k < polygonRef->getLoops().size(); k++ ) {
        /// BORROW: element of a list; valid in this function; never deleted here.
        _Polygon2DContour* loopRef = polygonRef->getLoops().get(k);
        if ( loopRef->getVertices().size() >= 3 && containsInLoop(loopRef, x, y) ) {
            inside = !inside;
        }
    }
    return inside;
}

BOOLEAN
HiddenSurfaceRenderer::containsInLoop(_Polygon2DContour* loopRef, double x,
                                      double y)
{
    BOOLEAN inside = FALSE;
    long int n = loopRef->getVertices().size();
    long int i;
    long int j;

    for ( i = 0, j = n - 1; i < n; j = i++ ) {
        const Vertex2D& a = loopRef->getVertices().get(i);
        const Vertex2D& b = loopRef->getVertices().get(j);
        if ( (a.getY() > y) != (b.getY() > y) &&
             x < (b.getX() - a.getX()) * (y - a.getY()) / (b.getY() - a.getY()) + a.getX() ) {
            inside = !inside;
        }
    }
    return inside;
}

/**
@param boxRef receives {minX, minY, maxX, maxY} of the vertices of a polygon
*/
void
HiddenSurfaceRenderer::boundingBox(Polygon2D* polygonRef, double boxRef[4])
{
    long int i;
    long int k;

    boxRef[0] = Double::MAX_VALUE;
    boxRef[1] = Double::MAX_VALUE;
    boxRef[2] = -Double::MAX_VALUE;
    boxRef[3] = -Double::MAX_VALUE;
    for ( k = 0; k < polygonRef->getLoops().size(); k++ ) {
        /// BORROW: element of a list; valid in this function; never deleted here.
        _Polygon2DContour* loopRef = polygonRef->getLoops().get(k);
        for ( i = 0; i < loopRef->getVertices().size(); i++ ) {
            const Vertex2D& v = loopRef->getVertices().get(i);
            boxRef[0] = Math::min(boxRef[0], v.getX());
            boxRef[1] = Math::min(boxRef[1], v.getY());
            boxRef[2] = Math::max(boxRef[2], v.getX());
            boxRef[3] = Math::max(boxRef[3], v.getY());
        }
    }
}
