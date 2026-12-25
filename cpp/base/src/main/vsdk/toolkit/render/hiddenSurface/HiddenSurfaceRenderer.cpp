//= References:                                                             =
//= [WEIL1977] Weiler, Kevin. Atherton, Peter. "Hidden surface removal      =
//=          using polygon area sorting". SIGGRAPH proceedings, 1977.       =
//= [FOLE1992] Foley, vanDam, Feiner, Hughes. "Computer Graphics,           =
//=          principles and practice" - second edition, Addison Wesley,     =
//=          1992.                                                          =

#include <cfloat>
#include <cmath>
#include <typeinfo>

#include "java/lang/Double.h"
#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "java/util/Collections.txx"
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/geometry/Geometry.h"
#include "vsdk/toolkit/environment/geometry/element/Vertex2D.h"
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
#include "vsdk/toolkit/render/hiddenSurface/HiddenSurfaceRenderer.h"

constexpr double HiddenSurfaceRenderer::SCALE;
constexpr double HiddenSurfaceRenderer::DEPTH_EPSILON;
constexpr double HiddenSurfaceRenderer::AREA_EPSILON;
constexpr double HiddenSurfaceRenderer::SLIVER_WIDTH;
constexpr double HiddenSurfaceRenderer::RETRY_SHIFT;
constexpr double HiddenSurfaceRenderer::MINIMUM_EDGE_LENGTH;
constexpr double HiddenSurfaceRenderer::LIGHT_VIEW_MARGIN;
constexpr double HiddenSurfaceRenderer::MAXIMUM_LIGHT_HALF_ANGLE;
constexpr double HiddenSurfaceRenderer::CUBE_VIEW_OVERLAP;

/**
Emulation of the Java conversion of a double to an int: NaN is 0 and the
values out of range saturate.
*/
static int
hiddenSurfaceToInt(double value)
{
    if ( value != value ) {
        return 0;
    }
    if ( value >= 2147483647.0 ) {
        return 2147483647;
    }
    if ( value <= -2147483648.0 ) {
        return -2147483647 - 1;
    }
    return (int)value;
}

//= _WeilerAthertonArea ===================================================

_WeilerAthertonArea::_WeilerAthertonArea(Polygon2D* inPolygon)
    : polygon(inPolygon)
{
    double box[4];
    HiddenSurfaceRenderer::boundingBox(polygon, box);
    minX = box[0];
    minY = box[1];
    maxX = box[2];
    maxY = box[3];
    area = HiddenSurfaceRenderer::enclosedArea(polygon);
    perimeter = HiddenSurfaceRenderer::perimeter(polygon);
}

_WeilerAthertonArea::~_WeilerAthertonArea()
{
    delete polygon;
}

bool
_WeilerAthertonArea::overlapsBox(const _WeilerAthertonArea* otherRef) const
{
    return maxX >= otherRef->minX && minX <= otherRef->maxX &&
        maxY >= otherRef->minY && minY <= otherRef->maxY;
}

//= _WeilerAthertonSourcePolygon ==========================================

_WeilerAthertonSourcePolygon::_WeilerAthertonSourcePolygon()
    : templateAreaRef(nullptr), depthSlopeX(0.0), depthSlopeY(0.0), depthOffset(0.0), nearestDepth(0.0),
      bodyRef(nullptr), faceRef(nullptr), worldPlaneRef(nullptr), complete(false),
      originalRef(this)
{
}

double
_WeilerAthertonSourcePolygon::depthAt(double x, double y) const
{
    return depthSlopeX * x + depthSlopeY * y + depthOffset;
}

//= _WeilerAthertonPiece ==================================================

_WeilerAthertonPiece::_WeilerAthertonPiece(_WeilerAthertonArea* inAreaRef,
    _WeilerAthertonSourcePolygon* inSourceRef)
    : areaRef(inAreaRef), sourceRef(inSourceRef)
{
}

//= _WeilerAthertonLitFace ================================================

_WeilerAthertonLitFace::_WeilerAthertonLitFace() : whole(false)
{
}

//= _WeilerAthertonEdgeGrid ===============================================

_WeilerAthertonEdgeGrid::_WeilerAthertonEdgeGrid(Polygon2D* polygonRef,
                                                 double inTolerance)
{
    double box[4];
    int edges = 0;

    HiddenSurfaceRenderer::boundingBox(polygonRef, box);
    for ( long l = 0; l < polygonRef->getLoops().size(); l++ ) {
        edges += (int)polygonRef->getLoops().get(l)->getVertices().size();
    }
    tolerance = inTolerance;
    minX = box[0] - tolerance;
    minY = box[1] - tolerance;
    int side = java::Math::max(1, hiddenSurfaceToInt(std::sqrt((double)edges)));
    columns = side;
    rows = side;
    cellWidth = java::Math::max((box[2] + tolerance - minX) / columns,
        DBL_MIN);
    cellHeight = java::Math::max((box[3] + tolerance - minY) / rows,
        DBL_MIN);
    for ( int i = 0; i < columns * rows; i++ ) {
        cells.add(java::ArrayList<Vector4Dd>());
    }
    for ( long l = 0; l < polygonRef->getLoops().size(); l++ ) {
        /// BORROW: element of a list; valid in this function; never deleted here.
        _Polygon2DContour* loopRef = polygonRef->getLoops().get(l);
        long n = loopRef->getVertices().size();
        for ( long i = 0; i < n; i++ ) {
            const Vertex2D& a = loopRef->getVertices().get(i);
            const Vertex2D& b = loopRef->getVertices().get((i + 1) % n);
            Vector4Dd edge(a.getX(), a.getY(), b.getX(), b.getY());
            int c0 = column(java::Math::min(a.getX(), b.getX()) - tolerance);
            int c1 = column(java::Math::max(a.getX(), b.getX()) + tolerance);
            int r0 = row(java::Math::min(a.getY(), b.getY()) - tolerance);
            int r1 = row(java::Math::max(a.getY(), b.getY()) + tolerance);
            for ( int r = r0; r <= r1; r++ ) {
                for ( int c = c0; c <= c1; c++ ) {
                    cells.get(r * columns + c).add(edge);
                }
            }
        }
    }
}

int
_WeilerAthertonEdgeGrid::column(double x) const
{
    return java::Math::max(0, java::Math::min(columns - 1,
        hiddenSurfaceToInt((x - minX) / cellWidth)));
}

int
_WeilerAthertonEdgeGrid::row(double y) const
{
    return java::Math::max(0, java::Math::min(rows - 1,
        hiddenSurfaceToInt((y - minY) / cellHeight)));
}

bool
_WeilerAthertonEdgeGrid::isNearBorder(double x, double y) const
{
    if ( x < minX || y < minY || x > minX + columns * cellWidth ||
         y > minY + rows * cellHeight ) {
        return false;
    }
    const java::ArrayList<Vector4Dd>& cell = cells.get(row(y) * columns + column(x));
    if ( cell.isEmpty() ) {
        return false;
    }
    double tolerance2 = tolerance * tolerance;
    for ( long i = 0; i < cell.size(); i++ ) {
        const Vector4Dd& e = cell.get(i);
        double dx = e.z() - e.x();
        double dy = e.w() - e.y();
        double length2 = dx * dx + dy * dy;
        double t = length2 > 0.0 ? java::Math::max(0.0, java::Math::min(1.0,
            ((x - e.x()) * dx + (y - e.y()) * dy) / length2)) : 0.0;
        double ex = e.x() + t * dx - x;
        double ey = e.y() + t * dy - y;
        if ( ex * ex + ey * ey <= tolerance2 ) {
            return true;
        }
    }
    return false;
}

//= _WeilerAthertonShadedPart =============================================

_WeilerAthertonShadedPart::_WeilerAthertonShadedPart() : areaRef(nullptr)
{
}

_WeilerAthertonShadedPart::_WeilerAthertonShadedPart(
    _WeilerAthertonArea* inAreaRef, const java::ArrayList<Light*>& inLights)
    : areaRef(inAreaRef), lights(inLights)
{
}

//= HiddenSurfaceRenderer::VisiblePolygon =================================

HiddenSurfaceRenderer::VisiblePolygon::VisiblePolygon(Polygon2D* inArea,
    _WeilerAthertonSourcePolygon* sourceRef, java::ArrayList<Light*>* inLights)
    : area(inArea), bodyRef(sourceRef->getBody()), faceRef(sourceRef->getFace()),
      worldPlane(*sourceRef->getWorldPlane()), lights(inLights)
{
}

HiddenSurfaceRenderer::VisiblePolygon::~VisiblePolygon()
{
    delete area;
    delete lights;
}

//= HiddenSurfaceRenderer =================================================

HiddenSurfaceRenderer::HiddenSurfaceRenderer()
{
}

HiddenSurfaceRenderer::~HiddenSurfaceRenderer()
{
    for ( long i = 0; i < ownedPieces.size(); i++ ) {
        delete ownedPieces.get(i);
    }
    for ( long i = 0; i < ownedSources.size(); i++ ) {
        delete ownedSources.get(i);
    }
    for ( long i = 0; i < ownedAreas.size(); i++ ) {
        delete ownedAreas.get(i);
    }
    for ( long i = 0; i < ownedPlanes.size(); i++ ) {
        delete ownedPlanes.get(i);
    }
}

_WeilerAthertonArea*
HiddenSurfaceRenderer::newArea(Polygon2D* polygon)
{
    /// OWN: handed to list `ownedAreas`, returned to the caller.
    _WeilerAthertonArea* area = new _WeilerAthertonArea(polygon);
    ownedAreas.add(area);
    return area;
}

_WeilerAthertonSourcePolygon*
HiddenSurfaceRenderer::newSource()
{
    /// OWN: handed to list `ownedSources`, returned to the caller.
    _WeilerAthertonSourcePolygon* source = new _WeilerAthertonSourcePolygon();
    ownedSources.add(source);
    return source;
}

_WeilerAthertonPiece*
HiddenSurfaceRenderer::newPiece(_WeilerAthertonArea* areaRef,
                                _WeilerAthertonSourcePolygon* sourceRef)
{
    /// OWN: handed to list `ownedPieces`, returned to the caller.
    _WeilerAthertonPiece* piece = new _WeilerAthertonPiece(areaRef, sourceRef);
    ownedPieces.add(piece);
    return piece;
}

java::ArrayList<HiddenSurfaceRenderer::VisiblePolygon*>
HiddenSurfaceRenderer::executeWeilerAthertonAlgorithm(
    java::ArrayList<SimpleBody*>& solids, const Camera& camera)
{
    /// OWN: deleted in this function.
    HiddenSurfaceRenderer* renderer = solve(solids, camera);
    java::ArrayList<VisiblePolygon*> visible;

    for ( long i = 0; i < renderer->output.size(); i++ ) {
        /// BORROW: element of `output`; valid in this function; never deleted here.
        _WeilerAthertonPiece* pieceRef = renderer->output.get(i);
        visible.add(new VisiblePolygon(toNormalizedDeviceCoordinates(
            pieceRef->getArea()->getPolygon()), pieceRef->getSource(), nullptr));
    }
    delete renderer;
    return visible;
}

java::ArrayList<HiddenSurfaceRenderer::VisiblePolygon*>
HiddenSurfaceRenderer::executeWeilerAthertonAlgorithm(
    java::ArrayList<SimpleBody*>& solids, const Camera& camera,
    const java::ArrayList<Light*>& lights)
{
    /// OWN: deleted in this function.
    HiddenSurfaceRenderer* renderer = solve(solids, camera);
    java::ArrayList<Light*> ambientLights;
    java::ArrayList<Light*> castingLights;
    java::ArrayList<LitFaces*> litFaces;
    double bounds[4];
    bool withBounds = boundingSphere(solids, bounds);
    Matrix4x4d projection = camera.calculateProjectionMatrix();
    java::ArrayList<VisiblePolygon*> visible;

    // First pass: hidden surface removed views from the lights
    for ( long i = 0; i < lights.size(); i++ ) {
        /// BORROW: element of `lights`; valid in this function; never deleted here.
        Light* lightRef = lights.get(i);
        if ( lightRef->isAmbient() ) {
            ambientLights.add(lightRef);
        }
        else if ( withBounds ) {
            castingLights.add(lightRef);
            /// OWN: handed to list `litFaces`.
            LitFaces* lit = new LitFaces();
            litFacesFromLight(solids, lightRef, bounds, *lit);
            litFaces.add(lit);
        }
    }

    // Second pass: the visible areas from the observer, divided by the
    // lit areas of their faces
    for ( long i = 0; i < renderer->output.size(); i++ ) {
        /// BORROW: element of `output`; valid in this function; never deleted here.
        _WeilerAthertonPiece* pieceRef = renderer->output.get(i);
        java::ArrayList<_WeilerAthertonShadedPart> parts;
        parts.add(_WeilerAthertonShadedPart(pieceRef->getArea(), ambientLights));
        for ( long k = 0; k < castingLights.size(); k++ ) {
            /// BORROW: result of `HashMap::get`; valid in this function; never deleted here.
            LitFacesOfBody* facesRef = litFaces.get(k)->get(pieceRef->getSource()->getBody());
            /// BORROW: result of `HashMap::get`; valid in this function; never deleted here.
            _WeilerAthertonLitFace* litRef = facesRef != nullptr ?
                facesRef->get(pieceRef->getSource()->getFace()) : nullptr;
            if ( litRef != nullptr ) {
                parts = renderer->divideByLitArea(parts, litRef,
                    castingLights.get(k), projection);
            }
        }
        for ( long j = 0; j < parts.size(); j++ ) {
            const _WeilerAthertonShadedPart& part = parts.get(j);
            visible.add(new VisiblePolygon(toNormalizedDeviceCoordinates(
                part.getArea()->getPolygon()), pieceRef->getSource(),
                new java::ArrayList<Light*>(part.getLights())));
        }
    }
    for ( long i = 0; i < litFaces.size(); i++ ) {
        delete litFaces.get(i);
    }
    delete renderer;
    return visible;
}

/**
Runs the hidden surface removal of [WEIL1977] for a view.
@return the renderer, with the visible polygons in its output (C++ port:
owned by the caller)
*/
HiddenSurfaceRenderer*
HiddenSurfaceRenderer::solve(java::ArrayList<SimpleBody*>& solids,
                             const Camera& camera)
{
    /// OWN: returned to the caller.
    HiddenSurfaceRenderer* renderer = new HiddenSurfaceRenderer();

    renderer->solveWindow(-SCALE, -SCALE, SCALE, SCALE,
        renderer->buildInputPolygons(solids, camera), 0);
    return renderer;
}

//= Screen subdivision ====================================================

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
    double maxY, const java::ArrayList<_WeilerAthertonSourcePolygon*>& sources,
    int depth)
{
    if ( sources.size() <= MAXIMUM_POLYGONS_PER_WINDOW ||
         depth >= MAXIMUM_SUBDIVISION_DEPTH ) {
        solveArea(sources);
        return;
    }
    double middleX = (minX + maxX) / 2.0;
    double middleY = (minY + maxY) / 2.0;
    double quadrants[4][4] = {
        {minX, minY, middleX, middleY}, {middleX, minY, maxX, middleY},
        {minX, middleY, middleX, maxY}, {middleX, middleY, maxX, maxY}
    };
    for ( int k = 0; k < 4; k++ ) {
        /// BORROW: element of `quadrants`; valid in this function; never deleted here.
        const double* qRef = quadrants[k];
        java::ArrayList<_WeilerAthertonSourcePolygon*> inside;
        for ( long i = 0; i < sources.size(); i++ ) {
            /// ARENA: source kept in `ownedSources`; deleted with the renderer.
            _WeilerAthertonSourcePolygon* clippedRef =
                clippedToWindow(sources.get(i), qRef[0], qRef[1], qRef[2], qRef[3]);
            if ( clippedRef != nullptr ) {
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
_WeilerAthertonSourcePolygon*
HiddenSurfaceRenderer::clippedToWindow(_WeilerAthertonSourcePolygon* sourceRef,
    double minX, double minY, double maxX, double maxY)
{
    /// BORROW: result of `_WeilerAthertonSourcePolygon::getTemplateArea`; valid in this function;
    /// never deleted here.
    _WeilerAthertonArea* templateAreaRef = sourceRef->getTemplateArea();

    if ( templateAreaRef->getMaxX() <= minX || templateAreaRef->getMinX() >= maxX ||
         templateAreaRef->getMaxY() <= minY || templateAreaRef->getMinY() >= maxY ) {
        return nullptr;
    }
    if ( templateAreaRef->getMinX() >= minX && templateAreaRef->getMaxX() <= maxX &&
         templateAreaRef->getMinY() >= minY && templateAreaRef->getMaxY() <= maxY ) {
        return sourceRef;
    }
    /// OWN: deleted in this function.
    Polygon2D* polygon = clipByHalfPlane(templateAreaRef->getPolygon(), 1.0, 0.0, -minX);
    /// OWN: deleted in this function.
    Polygon2D* next;
    if ( polygon != nullptr ) {
        next = clipByHalfPlane(polygon, -1.0, 0.0, maxX);
        delete polygon;
        polygon = next;
    }
    if ( polygon != nullptr ) {
        next = clipByHalfPlane(polygon, 0.0, 1.0, -minY);
        delete polygon;
        polygon = next;
    }
    if ( polygon != nullptr ) {
        next = clipByHalfPlane(polygon, 0.0, -1.0, maxY);
        delete polygon;
        polygon = next;
    }
    java::ArrayList<_WeilerAthertonArea*> parts;
    addWithoutSlivers(parts, polygon);
    delete polygon;
    if ( parts.isEmpty() ) {
        return nullptr;
    }

    /// ARENA: source kept in `ownedSources`; deleted with the renderer.
    _WeilerAthertonSourcePolygon* clippedRef = newSource();
    clippedRef->setTemplateArea(merged(parts));
    clippedRef->setDepthSlopeX(sourceRef->getDepthSlopeX());
    clippedRef->setDepthSlopeY(sourceRef->getDepthSlopeY());
    clippedRef->setDepthOffset(sourceRef->getDepthOffset());
    clippedRef->setBody(sourceRef->getBody());
    clippedRef->setFace(sourceRef->getFace());
    clippedRef->setWorldPlane(sourceRef->getWorldPlane());
    clippedRef->setComplete(false);
    clippedRef->setOriginal(sourceRef->getOriginal());
    clippedRef->setNearestDepth(java::Double::MAX_VALUE);
    /// BORROW: result of `_WeilerAthertonArea::getPolygon`; valid in this function; never deleted
    /// here.
    Polygon2D* clippedPolygonRef = clippedRef->getTemplateArea()->getPolygon();
    for ( long l = 0; l < clippedPolygonRef->getLoops().size(); l++ ) {
        /// BORROW: element of a list; valid in this function; never deleted here.
        _Polygon2DContour* loopRef = clippedPolygonRef->getLoops().get(l);
        for ( long i = 0; i < loopRef->getVertices().size(); i++ ) {
            const Vertex2D& v = loopRef->getVertices().get(i);
            clippedRef->setNearestDepth(java::Math::min(clippedRef->getNearestDepth(),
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
    const java::ArrayList<_WeilerAthertonSourcePolygon*>& inSources)
{
    java::ArrayList<_WeilerAthertonPiece*> polygonList;
    long i;

    java::ArrayList<_WeilerAthertonSourcePolygon*> sources(inSources);

    // Step a) of [WEIL1977].215: preliminary rough depth sort, from the
    // polygons closest to the observer to those furthest away
    java::Collections::sort(sources, [](_WeilerAthertonSourcePolygon* const& pRef,
                                        _WeilerAthertonSourcePolygon* const& qRef) -> int {
        return java::Double::compare(pRef->getNearestDepth(), qRef->getNearestDepth());
    });

    for ( i = 0; i < sources.size(); i++ ) {
        polygonList.add(newPiece(sources.get(i)->getTemplateArea(), sources.get(i)));
    }

    // [WEIL1977].216: the process is continued until the outside list
    // is exhausted
    while ( !polygonList.isEmpty() ) {
        polygonList = subdivide(polygonList.get(0)->getSource(), polygonList);
    }
}

//= Shadows ===============================================================

/**
Shadowing pass of [WEIL1977].218 for one light: "a hidden surface removed
view of a scene from the position of the light source", whose visible
polygons are "transformed back to the original space" as the lit areas
of their source faces.
@param boundsRef bounding sphere of the solids, as {x, y, z, radius}
@param lit receives the lit areas of the faces reached by the light, by body
and face (C++ port: an output parameter instead of the return value)
*/
void
HiddenSurfaceRenderer::litFacesFromLight(java::ArrayList<SimpleBody*>& solids,
    Light* lightRef, const double boundsRef[4], LitFaces& lit)
{
    // A light inside a solid sees only its inner side, the back of its
    // faces: it reaches nothing outside of it
    if ( dynamic_cast<DirectionalLight*>(lightRef) == nullptr &&
         isInsideASolid(solids, lightRef->getPosition()) ) {
        return;
    }
    java::ArrayList<Camera> cameras = lightCameras(lightRef, boundsRef);
    for ( long ci = 0; ci < cameras.size(); ci++ ) {
        const Camera& camera = cameras.get(ci);
        /// OWN: deleted in this function.
        HiddenSurfaceRenderer* renderer = solve(solids, camera);
        Matrix4x4d inverse = camera.calculateProjectionMatrix().inverse();
        java::HashMap<_WeilerAthertonSourcePolygon*, double> visibleAreas;

        // The visible areas of a face, added over the windows of the
        // screen subdivision
        for ( long i = 0; i < renderer->output.size(); i++ ) {
            /// BORROW: element of `output`; valid in this function; never deleted here.
            _WeilerAthertonPiece* pieceRef = renderer->output.get(i);
            /// BORROW: result of `HashMap::get`; valid in this function; never deleted here.
            double* sumRef = visibleAreas.get(pieceRef->getSource()->getOriginal());
            if ( sumRef == nullptr ) {
                visibleAreas.put(pieceRef->getSource()->getOriginal(), 0.0);
                sumRef = visibleAreas.get(pieceRef->getSource()->getOriginal());
            }
            *sumRef += pieceRef->getArea()->getArea();
        }
        for ( long i = 0; i < renderer->output.size(); i++ ) {
            /// BORROW: element of `output`; valid in this function; never deleted here.
            _WeilerAthertonPiece* pieceRef = renderer->output.get(i);
            /// BORROW: result of `_WeilerAthertonPiece::getSource`; valid in this function; never
            /// deleted here.
            _WeilerAthertonSourcePolygon* sourceRef = pieceRef->getSource();
            /// BORROW: result of `HashMap::get`; valid in this function; never deleted here.
            LitFacesOfBody* facesRef = lit.get(sourceRef->getBody());
            if ( facesRef == nullptr ) {
                lit.put(sourceRef->getBody(), LitFacesOfBody());
                facesRef = lit.get(sourceRef->getBody());
            }
            /// BORROW: result of `HashMap::get`; valid in this function; never deleted here.
            _WeilerAthertonLitFace* litFaceRef = facesRef->get(sourceRef->getFace());
            if ( litFaceRef == nullptr ) {
                facesRef->put(sourceRef->getFace(), _WeilerAthertonLitFace());
                litFaceRef = facesRef->get(sourceRef->getFace());
            }
            if ( litFaceRef->isWhole() ) {
                continue;
            }
            // A face entirely in the view and not hidden at all is lit
            // whole: its visible pieces add up to its area (but for the
            // slivers the screen subdivision may discard)
            /// BORROW: result of `_WeilerAthertonSourcePolygon::getOriginal`; valid in this
            /// function; never deleted here.
            _WeilerAthertonSourcePolygon* originalRef = sourceRef->getOriginal();
            if ( originalRef->isComplete() && *visibleAreas.get(originalRef) >=
                 originalRef->getTemplateArea()->getArea() * (1.0 - 1.0e-9) - AREA_EPSILON -
                 SLIVER_WIDTH * originalRef->getTemplateArea()->getPerimeter() ) {
                litFaceRef->setWhole(true);
                litFaceRef->getRegions().clear();
                continue;
            }
            java::ArrayList<java::ArrayList<Vector3Dd> > region;
            /// BORROW: result of `_WeilerAthertonArea::getPolygon`; valid in this function; never
            /// deleted here.
            Polygon2D* polygonRef = pieceRef->getArea()->getPolygon();
            for ( long l = 0; l < polygonRef->getLoops().size(); l++ ) {
                /// BORROW: element of a list; valid in this function; never deleted here.
                _Polygon2DContour* loopRef = polygonRef->getLoops().get(l);
                java::ArrayList<Vector3Dd> contour;
                for ( long j = 0; j < loopRef->getVertices().size(); j++ ) {
                    const Vertex2D& v = loopRef->getVertices().get(j);
                    Vector3Dd p;
                    if ( unprojectToPlane(inverse, v.getX() / SCALE,
                                          v.getY() / SCALE, *sourceRef->getWorldPlane(), p) ) {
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
        delete renderer;
    }
}

bool
HiddenSurfaceRenderer::isInsideASolid(java::ArrayList<SimpleBody*>& solids,
                                      const Vector3Dd& p)
{
    for ( long i = 0; i < solids.size(); i++ ) {
        /// BORROW: element of `solids`; valid in this function; never deleted here.
        SimpleBody* bodyRef = solids.get(i);
        /// BORROW: result of `SceneSolid::getGeometry`; valid in this function; never deleted here.
        PolyhedralBoundedSolid* brepRef =
            dynamic_cast<PolyhedralBoundedSolid*>(bodyRef->getGeometry());
        if ( brepRef != nullptr &&
             brepRef->doContainmentTest(bodyRef->getTransformationMatrix().inverse()
                 .multiply(p), VSDK::EPSILON) == Geometry::INSIDE ) {
            return true;
        }
    }
    return false;
}

/**
@param out receives the point of a plane seen at a point of the x-y plane of
the normalized device coordinates of a view
@return false if the line of sight is parallel to the plane (C++ port: where
Java returns null)
*/
bool
HiddenSurfaceRenderer::unprojectToPlane(const Matrix4x4d& inverseProjection,
    double x, double y, const InfinitePlane& plane, Vector3Dd& out)
{
    Vector4Dd a = inverseProjection.multiply(
        Vector4Dd(x, y, -0.5, 1.0)).dividedByW();
    Vector4Dd b = inverseProjection.multiply(
        Vector4Dd(x, y, 0.5, 1.0)).dividedByW();
    Vector3Dd p(a.x(), a.y(), a.z());
    Vector3Dd direction(b.x() - a.x(), b.y() - a.y(), b.z() - a.z());
    Vector3Dd n = plane.getNormal();
    double denominator = n.dotProduct(direction);

    if ( std::fabs(denominator) <= 1.0e-300 ) {
        return false;
    }
    double t = -(n.dotProduct(p) + plane.getD()) / denominator;
    out = p.add(direction.multiply(t));
    return true;
}

/**
Views from a light enclosing the scene: one perspective view, or the six
views of the faces of a cube when the light is among the solids, for a
point (or spot) light, and one orthogonal view for a directional light.
@param boundsRef bounding sphere of the solids, as {x, y, z, radius}
*/
java::ArrayList<Camera>
HiddenSurfaceRenderer::lightCameras(Light* lightRef, const double boundsRef[4])
{
    java::ArrayList<Camera> cameras;
    Vector3Dd center(boundsRef[0], boundsRef[1], boundsRef[2]);
    double radius = boundsRef[3] * LIGHT_VIEW_MARGIN + VSDK::EPSILON;

    if ( dynamic_cast<DirectionalLight*>(lightRef) != nullptr ) {
        // The position of a directional light is its direction
        Vector3Dd direction = lightRef->getPosition().normalized();
        Camera camera = lightCamera(center.subtract(
            direction.multiply(2.0 * radius)), direction);
        camera.setProjectionMode(Camera::PROJECTION_MODE_ORTHOGONAL);
        camera.setOrthogonalZoom(1.0 / radius);
        camera.setNearPlaneDistance(0.5 * radius);
        camera.setFarPlaneDistance(3.5 * radius);
        camera.updateViewportResize(LIGHT_VIEW_SIZE, LIGHT_VIEW_SIZE);
        cameras.add(camera);
        return cameras;
    }

    Vector3Dd position = lightRef->getPosition();
    Vector3Dd toCenter = center.subtract(position);
    double distance = toCenter.length();
    if ( distance > radius &&
         java::Math::asin(radius / distance) <= MAXIMUM_LIGHT_HALF_ANGLE ) {
        Camera camera = lightCamera(position, toCenter.normalized());
        camera.setFov(2.0 * java::Math::toDegrees(java::Math::asin(radius / distance)) *
            LIGHT_VIEW_MARGIN);
        camera.setNearPlaneDistance(0.5 * (distance - radius));
        camera.setFarPlaneDistance(2.0 * (distance + radius));
        cameras.add(camera);
    }
    else {
        Vector3Dd directions[6] = {
            Vector3Dd(1.0, 0.0, 0.0), Vector3Dd(-1.0, 0.0, 0.0),
            Vector3Dd(0.0, 1.0, 0.0), Vector3Dd(0.0, -1.0, 0.0),
            Vector3Dd(0.0, 0.0, 1.0), Vector3Dd(0.0, 0.0, -1.0)
        };
        // The views overlap a little, so no lit area is lost on their
        // common borders (the lit regions of a face may overlap: see
        // `divideByLitArea`)
        for ( int i = 0; i < 6; i++ ) {
            Camera camera = lightCamera(position, directions[i]);
            camera.setFov(90.0 + CUBE_VIEW_OVERLAP);
            camera.setNearPlaneDistance(1.0e-3 * (distance + radius));
            camera.setFarPlaneDistance(2.0 * (distance + radius));
            cameras.add(camera);
        }
    }
    for ( long i = 0; i < cameras.size(); i++ ) {
        cameras.get(i).updateViewportResize(LIGHT_VIEW_SIZE, LIGHT_VIEW_SIZE);
    }
    return cameras;
}

/**
@return a camera at a position looking along a direction
*/
Camera
HiddenSurfaceRenderer::lightCamera(const Vector3Dd& position,
                                   const Vector3Dd& front)
{
    Camera camera;
    Vector3Dd upHint = std::fabs(front.z()) < 0.9 ?
        Vector3Dd(0.0, 0.0, 1.0) : Vector3Dd(1.0, 0.0, 0.0);
    Vector3Dd left = upHint.crossProduct(front).normalized();
    Vector3Dd up = front.crossProduct(left).normalized();

    camera.setPosition(position);
    camera.setRotation(Matrix4x4d()
        .withVal(0, 0, front.x()).withVal(0, 1, left.x()).withVal(0, 2, up.x())
        .withVal(1, 0, front.y()).withVal(1, 1, left.y()).withVal(1, 2, up.y())
        .withVal(2, 0, front.z()).withVal(2, 1, left.z()).withVal(2, 2, up.z()));
    camera.updateViewportResize(LIGHT_VIEW_SIZE, LIGHT_VIEW_SIZE);
    return camera;
}

/**
@param boundsRef receives the bounding sphere of the vertices of the solids, as
{x, y, z, radius}
@return false if they have no vertices (C++ port: where Java returns null)
*/
bool
HiddenSurfaceRenderer::boundingSphere(java::ArrayList<SimpleBody*>& solids,
                                      double boundsRef[4])
{
    double box[6] = {java::Double::MAX_VALUE, java::Double::MAX_VALUE,
                     java::Double::MAX_VALUE, -java::Double::MAX_VALUE,
                     -java::Double::MAX_VALUE, -java::Double::MAX_VALUE};
    java::ArrayList<Vector3Dd> points;

    for ( long b = 0; b < solids.size(); b++ ) {
        /// BORROW: element of `solids`; valid in this function; never deleted here.
        SimpleBody* bodyRef = solids.get(b);
        /// BORROW: result of `SceneSolid::getGeometry`; valid in this function; never deleted here.
        PolyhedralBoundedSolid* brepRef =
            dynamic_cast<PolyhedralBoundedSolid*>(bodyRef->getGeometry());
        if ( brepRef == nullptr ) {
            continue;
        }
        Matrix4x4d transform = bodyRef->getTransformationMatrix();
        for ( long i = 0; i < brepRef->getPolygonsList().size(); i++ ) {
            /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted
            /// here.
            _PolyhedralBoundedSolidFace* faceRef = brepRef->getPolygonsList().get(i);
            for ( long j = 0; j < faceRef->getBoundariesList().size(); j++ ) {
                /// BORROW: result of `CircularArrayList::get`; valid in this function; never
                /// deleted here.
                _PolyhedralBoundedSolidLoop* loopRef = faceRef->getBoundariesList().get(j);
                /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::next`, result of
                /// `_PolyhedralBoundedSolidLoop::getBoundaryStartHalfEdge`; valid in this function;
                /// never deleted here.
                _PolyhedralBoundedSolidHalfEdge* heRef =
                    loopRef != nullptr ? loopRef->getBoundaryStartHalfEdge() : nullptr;
                /// BORROW: `heRef`; valid in this function; never deleted here.
                _PolyhedralBoundedSolidHalfEdge* heStartRef = heRef;
                if ( heRef == nullptr ) {
                    continue;
                }
                do {
                    if ( heRef == nullptr || heRef->getStartingVertex() == nullptr ) {
                        break;
                    }
                    Vector3Dd p = transform.multiply(heRef->getStartingVertex()->getPosition());
                    points.add(p);
                    box[0] = java::Math::min(box[0], p.x());
                    box[1] = java::Math::min(box[1], p.y());
                    box[2] = java::Math::min(box[2], p.z());
                    box[3] = java::Math::max(box[3], p.x());
                    box[4] = java::Math::max(box[4], p.y());
                    box[5] = java::Math::max(box[5], p.z());
                    heRef = heRef->next();
                } while ( heRef != heStartRef );
            }
        }
    }
    if ( points.isEmpty() ) {
        return false;
    }
    Vector3Dd center((box[0] + box[3]) / 2.0,
        (box[1] + box[4]) / 2.0, (box[2] + box[5]) / 2.0);
    double radius = 0.0;
    for ( long i = 0; i < points.size(); i++ ) {
        radius = java::Math::max(radius, points.get(i).subtract(center).length());
    }
    boundsRef[0] = center.x();
    boundsRef[1] = center.y();
    boundsRef[2] = center.z();
    boundsRef[3] = radius;
    return true;
}

/**
Divides the parts of a visible area by the lit areas of its face for a
light: the parts inside them get the light. The lit areas are projected
to the viewing space of the observer and used as clip polygons.
*/
java::ArrayList<_WeilerAthertonShadedPart>
HiddenSurfaceRenderer::divideByLitArea(
    const java::ArrayList<_WeilerAthertonShadedPart>& parts,
    _WeilerAthertonLitFace* litRef, Light* lightRef, const Matrix4x4d& projection)
{
    java::ArrayList<_WeilerAthertonShadedPart> result;

    if ( litRef->isWhole() ) {
        for ( long i = 0; i < parts.size(); i++ ) {
            const _WeilerAthertonShadedPart& part = parts.get(i);
            result.add(_WeilerAthertonShadedPart(part.getArea(),
                withLight(part.getLights(), lightRef)));
        }
        return result;
    }

    java::ArrayList<_WeilerAthertonArea*> regions;
    for ( long i = 0; i < litRef->getRegions().size(); i++ ) {
        /// BORROW: result of `HiddenSurfaceRenderer::projectRegion`; valid in this function; never
        /// deleted here.
        _WeilerAthertonArea* areaRef = projectRegion(litRef->getRegions().get(i), projection);
        if ( areaRef != nullptr ) {
            regions.add(areaRef);
        }
    }
    for ( long p = 0; p < parts.size(); p++ ) {
        const _WeilerAthertonShadedPart& part = parts.get(p);
        // Each lit region takes its part of what the previous ones left,
        // so regions that overlap (from the views of a cube) are counted
        // once
        java::ArrayList<_WeilerAthertonArea*> remaining;
        java::ArrayList<_WeilerAthertonArea*> litAreas;
        remaining.add(part.getArea());
        for ( long r = 0; r < regions.size(); r++ ) {
            /// BORROW: element of `regions`; valid in this function; never deleted here.
            _WeilerAthertonArea* regionRef = regions.get(r);
            java::ArrayList<_WeilerAthertonArea*> next;
            for ( long i = 0; i < remaining.size(); i++ ) {
                /// BORROW: element of `remaining`; valid in this function; never deleted here.
                _WeilerAthertonArea* areaRef = remaining.get(i);
                if ( !areaRef->overlapsBox(regionRef) ) {
                    next.add(areaRef);
                    continue;
                }
                verifiedClip(regionRef, areaRef, litAreas, next);
            }
            remaining = next;
        }
        if ( !litAreas.isEmpty() ) {
            java::ArrayList<Light*> lights = withLight(part.getLights(), lightRef);
            for ( long i = 0; i < litAreas.size(); i++ ) {
                result.add(_WeilerAthertonShadedPart(litAreas.get(i), lights));
            }
        }
        for ( long i = 0; i < remaining.size(); i++ ) {
            result.add(_WeilerAthertonShadedPart(remaining.get(i), part.getLights()));
        }
    }
    return result;
}

java::ArrayList<Light*>
HiddenSurfaceRenderer::withLight(const java::ArrayList<Light*>& lights,
                                 Light* lightRef)
{
    java::ArrayList<Light*> result(lights);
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
    const java::ArrayList<java::ArrayList<Vector3Dd> >& region,
    const Matrix4x4d& projection)
{
    /// OWN: deleted in this function, handed to `polygon`.
    Polygon2D* polygon = emptyPolygon();

    for ( long r = 0; r < region.size(); r++ ) {
        const java::ArrayList<Vector3Dd>& contour = region.get(r);
        java::ArrayList<Vector4Dd> clipLoop;
        for ( long i = 0; i < contour.size(); i++ ) {
            clipLoop.add(projection.multiply(Vector4Dd(contour.get(i))));
        }
        clipLoop = clipAgainstPlane(clipLoop, 1.0);
        clipLoop = clipAgainstPlane(clipLoop, -1.0);
        if ( clipLoop.size() < 3 ) {
            continue;
        }
        java::ArrayList<Vector3Dd> loop;
        for ( long i = 0; i < clipLoop.size(); i++ ) {
            Vector4Dd ndc = clipLoop.get(i).dividedByW();
            loop.add(Vector3Dd(SCALE * ndc.x(), SCALE * ndc.y(), 0.0));
        }
        if ( std::fabs(signedArea(loop)) > AREA_EPSILON ) {
            addLoop(polygon, loop);
        }
    }
    if ( polygon->getLoops().isEmpty() ) {
        delete polygon;
        return nullptr;
    }
    // The light and the observer see the same side of the face, so the
    // orientation is kept; it is checked anyway
    if ( enclosedArea(polygon) < 0.0 ) {
        for ( long l = 0; l < polygon->getLoops().size(); l++ ) {
            java::Collections::reverse(polygon->getLoops().get(l)->getVertices());
        }
    }
    /// ARENA: area kept in `ownedAreas`; deleted with the renderer.
    _WeilerAthertonArea* areaRef = newArea(polygon);
    return areaRef->getArea() > AREA_EPSILON ? areaRef : nullptr;
}

Polygon2D*
HiddenSurfaceRenderer::toNormalizedDeviceCoordinates(Polygon2D* polygonRef)
{
    /// OWN: returned to the caller.
    Polygon2D* ndc = emptyPolygon();
    for ( long l = 0; l < polygonRef->getLoops().size(); l++ ) {
        /// BORROW: element of a list; valid in this function; never deleted here.
        _Polygon2DContour* loopRef = polygonRef->getLoops().get(l);
        ndc->nextLoop();
        for ( long i = 0; i < loopRef->getVertices().size(); i++ ) {
            const Vertex2D& v = loopRef->getVertices().get(i);
            ndc->addVertex(v.getX() / SCALE, v.getY() / SCALE);
        }
    }
    return ndc;
}

//= Hidden surface algorithm ==============================================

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
java::ArrayList<_WeilerAthertonPiece*>
HiddenSurfaceRenderer::subdivide(_WeilerAthertonSourcePolygon* clipPolygonRef,
    const java::ArrayList<_WeilerAthertonPiece*>& polygonList)
{
    java::ArrayList<_WeilerAthertonPiece*> insideList;
    java::ArrayList<_WeilerAthertonPiece*> outsideList;
    long i;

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
        /// BORROW: `pieceRef`; valid in this function; never deleted here.
        _WeilerAthertonPiece* offendingRef = nullptr;
        for ( i = 0; i < insideList.size(); i++ ) {
            /// BORROW: element of `insideList`; valid in this function; never deleted here.
            _WeilerAthertonPiece* pieceRef = insideList.get(i);
            if ( pieceRef->getSource() != clipPolygonRef &&
                 !clipStack.contains(pieceRef->getSource()) ) {
                offendingRef = pieceRef;
                break;
            }
        }
        if ( offendingRef == nullptr ) {
            break;
        }
        clipStack.add(clipPolygonRef);
        insideList = subdivide(offendingRef->getSource(), insideList);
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
    java::ArrayList<_WeilerAthertonPiece*>& insideList,
    java::ArrayList<_WeilerAthertonPiece*>& outsideList)
{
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

    java::ArrayList<_WeilerAthertonArea*> inside;
    java::ArrayList<_WeilerAthertonArea*> outside;
    verifiedClip(clipPolygonRef->getTemplateArea(), pieceRef->getArea(), inside, outside);
    for ( long i = 0; i < inside.size(); i++ ) {
        insideList.add(newPiece(inside.get(i), pieceRef->getSource()));
    }
    for ( long i = 0; i < outside.size(); i++ ) {
        outsideList.add(newPiece(outside.get(i), pieceRef->getSource()));
    }
}

/**
Step c) of [WEIL1977].216: the polygons of the inside list located behind
the clip polygon are hidden from view. A polygon partially in front of
it (penetrating it) is divided, and only its front part is kept.
@return the new inside list
*/
java::ArrayList<_WeilerAthertonPiece*>
HiddenSurfaceRenderer::removePolygonsBehind(
    _WeilerAthertonSourcePolygon* clipPolygonRef,
    const java::ArrayList<_WeilerAthertonPiece*>& insideList)
{
    java::ArrayList<_WeilerAthertonPiece*> remaining;
    long i;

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
HiddenSurfaceRenderer::classifyDepth(_WeilerAthertonSourcePolygon* clipPolygonRef,
                                     _WeilerAthertonPiece* pieceRef)
{
    bool front = false;
    bool behind = false;
    /// BORROW: result of `_WeilerAthertonArea::getPolygon`; valid in this function; never deleted
    /// here.
    Polygon2D* polygonRef = pieceRef->getArea()->getPolygon();

    for ( long l = 0; l < polygonRef->getLoops().size(); l++ ) {
        /// BORROW: element of a list; valid in this function; never deleted here.
        _Polygon2DContour* loopRef = polygonRef->getLoops().get(l);
        for ( long i = 0; i < loopRef->getVertices().size(); i++ ) {
            const Vertex2D& v = loopRef->getVertices().get(i);
            double difference = pieceRef->getSource()->depthAt(v.getX(), v.getY()) -
                clipPolygonRef->depthAt(v.getX(), v.getY());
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
void
HiddenSurfaceRenderer::addFrontPart(_WeilerAthertonSourcePolygon* clipPolygonRef,
    _WeilerAthertonPiece* pieceRef,
    java::ArrayList<_WeilerAthertonPiece*>& remaining)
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
    double box[4][2] = {
        {areaRef->getMinX() - margin, areaRef->getMinY() - margin},
        {areaRef->getMaxX() + margin, areaRef->getMinY() - margin},
        {areaRef->getMaxX() + margin, areaRef->getMaxY() + margin},
        {areaRef->getMinX() - margin, areaRef->getMaxY() + margin}
    };
    java::ArrayList<Vector3Dd> halfPlane;
    int i;

    // Sutherland-Hodgman clip of the (convex) box by the line
    for ( i = 0; i < 4; i++ ) {
        /// BORROW: element of `box`; valid in this function; never deleted here.
        const double* pRef = box[i];
        /// BORROW: element of `box`; valid in this function; never deleted here.
        const double* qRef = box[(i + 1) % 4];
        double fp = da * pRef[0] + db * pRef[1] + dc;
        double fq = da * qRef[0] + db * qRef[1] + dc;
        if ( fp <= 0.0 ) {
            halfPlane.add(Vector3Dd(pRef[0], pRef[1], 0.0));
        }
        if ( (fp < 0.0 && fq > 0.0) || (fp > 0.0 && fq < 0.0) ) {
            double t = fp / (fp - fq);
            halfPlane.add(Vector3Dd(pRef[0] + t * (qRef[0] - pRef[0]),
                                    pRef[1] + t * (qRef[1] - pRef[1]), 0.0));
        }
    }
    if ( halfPlane.size() < 3 ) {
        return;
    }

    /// OWN: handed to `polygon`.
    Polygon2D* frontRegion = new Polygon2D();
    for ( long j = 0; j < halfPlane.size(); j++ ) {
        frontRegion->addVertex(halfPlane.get(j).x(), halfPlane.get(j).y());
    }
    java::ArrayList<_WeilerAthertonArea*> front;
    java::ArrayList<_WeilerAthertonArea*> back;
    verifiedClip(newArea(frontRegion), areaRef, front, back);
    for ( long j = 0; j < front.size(); j++ ) {
        remaining.add(newPiece(front.get(j), pieceRef->getSource()));
    }
}

void
HiddenSurfaceRenderer::display(_WeilerAthertonPiece* pieceRef)
{
    output.add(pieceRef);
}

//= Verified clips ========================================================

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
    _WeilerAthertonArea* subjectRef,
    java::ArrayList<_WeilerAthertonArea*>& inside,
    java::ArrayList<_WeilerAthertonArea*>& outside)
{
    int attempt;

    for ( attempt = 0; attempt <= MAXIMUM_RETRIES; attempt++ ) {
        double shift = attempt * RETRY_SHIFT;
        // Golden angle: the directions of the moves do not repeat
        double angle = attempt * 2.399963229728653;
        /// OWN: moved copy of the clip polygon, deleted in this function; null at the attempt 0.
        Polygon2D* moved = attempt == 0 ? nullptr :
            translated(clipRef->getPolygon(), shift * std::cos(angle),
                       shift * std::sin(angle));
        /// BORROW: `moved` or polygon of the clip area; never deleted here.
        Polygon2D* clipPolygonRef = moved != nullptr ? moved : clipRef->getPolygon();
        Polygon2D insidePolygon;
        Polygon2D outsidePolygon;

        clipper.clipPolygons(clipPolygonRef, subjectRef->getPolygon(), &insidePolygon,
            &outsidePolygon);
        if ( clipper.isLastClipAbandoned() ) {
            delete moved;
            continue;
        }
        /// OWN: deleted in this function.
        Polygon2D* insideClean = withoutDegenerateContours(&insidePolygon);
        /// OWN: deleted in this function.
        Polygon2D* outsideClean = withoutDegenerateContours(&outsidePolygon);
        bool consistent = isConsistentClip(clipRef, clipPolygonRef, subjectRef,
            insideClean, outsideClean, shift);
        if ( consistent ) {
            addWithoutSlivers(inside, insideClean);
            addWithoutSlivers(outside, outsideClean);
        }
        delete insideClean;
        delete outsideClean;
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
    java::ArrayList<_WeilerAthertonArea*> remaining;
    remaining.add(subjectRef);
    java::ArrayList<Polygon2D*> pieces = trapezoids(clipRef->getPolygon());
    for ( long t = 0; t < pieces.size(); t++ ) {
        /// BORROW: element of `pieces`; valid in this function; never deleted here.
        Polygon2D* trapezoidRef = pieces.get(t);
        java::ArrayList<_WeilerAthertonArea*> next;
        // C++ port: the area owns its polygon, so the trapezoid itself is
        // the one clipped by
        /// ARENA: area kept in `ownedAreas`; deleted with the renderer.
        _WeilerAthertonArea* trapezoidAreaRef = newArea(trapezoidRef);
        for ( long i = 0; i < remaining.size(); i++ ) {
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
(C++ port: owned by the caller)
*/
java::ArrayList<Polygon2D*>
HiddenSurfaceRenderer::trapezoids(Polygon2D* polygonRef)
{
    java::ArrayList<Polygon2D*> result;
    java::ArrayList<Vector4Dd> edges;
    java::ArrayList<double> xs;

    for ( long l = 0; l < polygonRef->getLoops().size(); l++ ) {
        /// BORROW: element of a list; valid in this function; never deleted here.
        _Polygon2DContour* loopRef = polygonRef->getLoops().get(l);
        long n = loopRef->getVertices().size();
        for ( long i = 0; i < n; i++ ) {
            const Vertex2D& p = loopRef->getVertices().get(i);
            const Vertex2D& q = loopRef->getVertices().get((i + 1) % n);
            xs.add(p.getX());
            if ( p.getX() != q.getX() ) {
                edges.add(p.getX() < q.getX() ? Vector4Dd(p.getX(), p.getY(), q.getX(), q.getY()) :
                                      Vector4Dd(q.getX(), q.getY(), p.getX(), p.getY()));
            }
        }
    }
    java::Collections::sort(xs, [](const double& a, const double& b) -> int {
        return java::Double::compare(a, b);
    });
    for ( long i = 0; i + 1 < xs.size(); i++ ) {
        double x0 = xs.get(i);
        double x1 = xs.get(i + 1);
        if ( x1 <= x0 ) {
            continue;
        }
        double xm = (x0 + x1) / 2.0;
        java::ArrayList<Vector3Dd> crossing;
        for ( long k = 0; k < edges.size(); k++ ) {
            const Vector4Dd& e = edges.get(k);
            if ( e.x() <= x0 && e.z() >= x1 ) {
                double slope = (e.w() - e.y()) / (e.z() - e.x());
                crossing.add(Vector3Dd(e.y() + slope * (x0 - e.x()),
                    e.y() + slope * (x1 - e.x()), e.y() + slope * (xm - e.x())));
            }
        }
        crossing.sort([](const Vector3Dd& a, const Vector3Dd& b) -> int {
            return java::Double::compare(a.z(), b.z());
        });
        for ( long j = 0; j + 1 < crossing.size(); j += 2 ) {
            const Vector3Dd& low = crossing.get(j);
            const Vector3Dd& high = crossing.get(j + 1);
            java::ArrayList<Vector3Dd> corners;
            addDistinct(corners, x0, low.x());
            addDistinct(corners, x1, low.y());
            addDistinct(corners, x1, high.y());
            addDistinct(corners, x0, high.x());
            if ( corners.size() >= 3 &&
                 std::fabs(signedArea(corners)) > AREA_EPSILON ) {
                /// OWN: handed to list `result`.
                Polygon2D* trapezoid = emptyPolygon();
                addLoop(trapezoid, corners);
                result.add(trapezoid);
            }
        }
    }
    return result;
}

void
HiddenSurfaceRenderer::addDistinct(java::ArrayList<Vector3Dd>& points,
                                   double x, double y)
{
    if ( !points.isEmpty() ) {
        const Vector3Dd& last = points.get(points.size() - 1);
        const Vector3Dd& first = points.get(0);
        if ( std::hypot(last.x() - x, last.y() - y) <= MINIMUM_EDGE_LENGTH ||
             std::hypot(first.x() - x, first.y() - y) <= MINIMUM_EDGE_LENGTH ) {
            return;
        }
    }
    points.add(Vector3Dd(x, y, 0.0));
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
    _WeilerAthertonArea* subjectRef,
    java::ArrayList<_WeilerAthertonArea*>& inside,
    java::ArrayList<_WeilerAthertonArea*>& outside)
{
    java::ArrayList<Vertex2D>& vertices = clipRef->getLoops().get(0)->getVertices();
    /// C++ port: the last intermediate polygon.
    /// OWN: deleted in this function; null at first, and when nothing is left.
    Polygon2D* clipped = nullptr;
    /// BORROW: `clipped`, or polygon of the subject area at first; null when nothing is left; never
    /// deleted here.
    Polygon2D* remainingRef = subjectRef->getPolygon();
    long n = vertices.size();

    for ( long i = 0; i < n && remainingRef != nullptr; i++ ) {
        const Vertex2D& p = vertices.get(i);
        const Vertex2D& q = vertices.get((i + 1) % n);
        // An edge of (almost) no length gives no direction: its half
        // plane would cut at random
        if ( std::hypot(q.getX() - p.getX(), q.getY() - p.getY()) <= MINIMUM_EDGE_LENGTH ) {
            continue;
        }
        // Inside is at the left of the edge: a*x + b*y + c >= 0
        double a = -(q.getY() - p.getY());
        double b = q.getX() - p.getX();
        double c = -(a * p.getX() + b * p.getY());
        /// OWN: deleted in this function.
        Polygon2D* out = clipByHalfPlane(remainingRef, -a, -b, -c);
        if ( out != nullptr ) {
            addWithoutSlivers(outside, out);
            delete out;
        }
        /// OWN: moved to `clipped`.
        Polygon2D* next = clipByHalfPlane(remainingRef, a, b, c);
        delete clipped;
        clipped = next;
        remainingRef = clipped;
    }
    if ( remainingRef != nullptr ) {
        addWithoutSlivers(inside, remainingRef);
    }
    delete clipped;
}

/**
@return the part of a polygon where a*x + b*y + c >= 0 (each contour
clipped by Sutherland-Hodgman), or null if nothing is left (C++ port: owned
by the caller)
*/
Polygon2D*
HiddenSurfaceRenderer::clipByHalfPlane(Polygon2D* polygonRef, double a,
                                       double b, double c)
{
    /// OWN: deleted in this function.
    Polygon2D* result = emptyPolygon();
    for ( long l = 0; l < polygonRef->getLoops().size(); l++ ) {
        /// BORROW: element of a list; valid in this function; never deleted here.
        _Polygon2DContour* loopRef = polygonRef->getLoops().get(l);
        java::ArrayList<Vector3Dd> clipped;
        long n = loopRef->getVertices().size();
        for ( long i = 0; i < n; i++ ) {
            const Vertex2D& p = loopRef->getVertices().get(i);
            const Vertex2D& q = loopRef->getVertices().get((i + 1) % n);
            double fp = a * p.getX() + b * p.getY() + c;
            double fq = a * q.getX() + b * q.getY() + c;
            if ( fp >= 0.0 ) {
                clipped.add(Vector3Dd(p.getX(), p.getY(), 0.0));
            }
            if ( (fp >= 0.0) != (fq >= 0.0) ) {
                double t = fp / (fp - fq);
                clipped.add(Vector3Dd(p.getX() + t * (q.getX() - p.getX()),
                                      p.getY() + t * (q.getY() - p.getY()), 0.0));
            }
        }
        if ( clipped.size() >= 3 ) {
            addLoop(result, clipped);
        }
    }
    /// OWN: returned to the caller.
    Polygon2D* clean = withoutDegenerateContours(result);
    delete result;
    return clean;
}

/**
@return true if the polygon has one contour, counterclockwise and convex
*/
bool
HiddenSurfaceRenderer::isConvex(Polygon2D* polygonRef)
{
    if ( polygonRef->getLoops().size() != 1 ) {
        return false;
    }
    java::ArrayList<Vertex2D>& vertices = polygonRef->getLoops().get(0)->getVertices();
    long n = vertices.size();
    if ( n < 3 || signedArea(polygonRef->getLoops().get(0)) <= 0.0 ) {
        return false;
    }
    for ( long i = 0; i < n; i++ ) {
        const Vertex2D& p = vertices.get(i);
        const Vertex2D& q = vertices.get((i + 1) % n);
        const Vertex2D& r = vertices.get((i + 2) % n);
        double cross = (q.getX() - p.getX()) * (r.getY() - q.getY()) - (q.getY() - p.getY()) * (r.getX() - q.getX());
        double scale = std::hypot(q.getX() - p.getX(), q.getY() - p.getY()) *
            std::hypot(r.getX() - q.getX(), r.getY() - q.getY());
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
bool
HiddenSurfaceRenderer::isConsistentClip(_WeilerAthertonArea* clipRef,
    Polygon2D* clipPolygonRef, _WeilerAthertonArea* subjectRef, Polygon2D* insideRef,
    Polygon2D* outsideRef, double shift)
{
    double insideArea = insideRef != nullptr ? enclosedArea(insideRef) : 0.0;
    double outsideArea = outsideRef != nullptr ? enclosedArea(outsideRef) : 0.0;
    double length = shift + SLIVER_WIDTH;
    double tolerance = 1.0e-7 * subjectRef->getArea() + AREA_EPSILON +
        4.0 * length * (subjectRef->getPerimeter() + 2.0 *
            ((subjectRef->getMaxX() - subjectRef->getMinX()) + (subjectRef->getMaxY() - subjectRef->getMinY())));

    if ( insideArea < -tolerance || outsideArea < -tolerance ) {
        return false;
    }
    if ( std::fabs(insideArea + outsideArea - subjectRef->getArea()) > tolerance ) {
        return false;
    }
    if ( insideArea > java::Math::min(subjectRef->getArea(), clipRef->getArea()) + tolerance ) {
        return false;
    }
    if ( insideRef != nullptr ) {
        double box[4];
        boundingBox(insideRef, box);
        double slack = 2.0 * length;
        if ( box[0] < java::Math::max(subjectRef->getMinX(), clipRef->getMinX()) - slack ||
             box[1] < java::Math::max(subjectRef->getMinY(), clipRef->getMinY()) - slack ||
             box[2] > java::Math::min(subjectRef->getMaxX(), clipRef->getMaxX()) + slack ||
             box[3] > java::Math::min(subjectRef->getMaxY(), clipRef->getMaxY()) + slack ) {
            return false;
        }
    }
    if ( outsideRef != nullptr ) {
        double box[4];
        boundingBox(outsideRef, box);
        double slack = 2.0 * length;
        if ( box[0] < subjectRef->getMinX() - slack || box[1] < subjectRef->getMinY() - slack ||
             box[2] > subjectRef->getMaxX() + slack || box[3] > subjectRef->getMaxY() + slack ) {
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
    java::ArrayList<Vector3Dd> samples = samplePoints(clipPolygonRef);
    samples.addAll(samplePoints(subjectRef->getPolygon()));
    if ( insideRef != nullptr ) {
        samples.addAll(samplePoints(insideRef));
    }
    if ( outsideRef != nullptr ) {
        samples.addAll(samplePoints(outsideRef));
    }
    _WeilerAthertonEdgeGrid clipBorder(clipPolygonRef, slack);
    _WeilerAthertonEdgeGrid subjectBorder(subjectRef->getPolygon(), slack);
    /// OWN: deleted in this function.
    _WeilerAthertonEdgeGrid* insideBorder = insideRef != nullptr ?
        new _WeilerAthertonEdgeGrid(insideRef, slack) : nullptr;
    /// OWN: deleted in this function.
    _WeilerAthertonEdgeGrid* outsideBorder = outsideRef != nullptr ?
        new _WeilerAthertonEdgeGrid(outsideRef, slack) : nullptr;
    bool consistent = true;
    for ( long i = 0; i < samples.size(); i++ ) {
        double x = samples.get(i).x();
        double y = samples.get(i).y();
        if ( clipBorder.isNearBorder(x, y) ||
             subjectBorder.isNearBorder(x, y) ) {
            continue;
        }
        bool inSubject = contains(subjectRef->getPolygon(), x, y);
        bool inClip = contains(clipPolygonRef, x, y);
        if ( !isOnExpectedSide(insideRef, insideBorder, x, y,
                               inSubject && inClip) ||
             !isOnExpectedSide(outsideRef, outsideBorder, x, y,
                               inSubject && !inClip) ) {
            consistent = false;
            break;
        }
    }
    delete insideBorder;
    delete outsideBorder;
    return consistent;
}

/**
@param partRef a part of the clip result (null if empty)
@param borderRef index of the edges of the part
@param expected true if the point must be in the part
@return true if the point is in the part as expected, or it is too close
to its border to tell
*/
bool
HiddenSurfaceRenderer::isOnExpectedSide(Polygon2D* partRef,
    const _WeilerAthertonEdgeGrid* borderRef, double x, double y, bool expected)
{
    if ( partRef == nullptr ) {
        return !expected;
    }
    return contains(partRef, x, y) == expected || borderRef->isNearBorder(x, y);
}

/**
@return sample points of a polygon, as {x, y} pairs: its vertices, the
middle points of its edges, and the centroids of the triangles at its
vertices (inside the polygon at its ears)
*/
java::ArrayList<Vector3Dd>
HiddenSurfaceRenderer::samplePoints(Polygon2D* polygonRef)
{
    java::ArrayList<Vector3Dd> points;
    for ( long l = 0; l < polygonRef->getLoops().size(); l++ ) {
        /// BORROW: element of a list; valid in this function; never deleted here.
        _Polygon2DContour* loopRef = polygonRef->getLoops().get(l);
        long n = loopRef->getVertices().size();
        for ( long i = 0; i < n; i++ ) {
            const Vertex2D& p = loopRef->getVertices().get((i + n - 1) % n);
            const Vertex2D& q = loopRef->getVertices().get(i);
            const Vertex2D& r = loopRef->getVertices().get((i + 1) % n);
            points.add(Vector3Dd(q.getX(), q.getY(), 0.0));
            points.add(Vector3Dd((q.getX() + r.getX()) / 2.0, (q.getY() + r.getY()) / 2.0, 0.0));
            points.add(Vector3Dd((p.getX() + q.getX() + r.getX()) / 3.0,
                                 (p.getY() + q.getY() + r.getY()) / 3.0, 0.0));
        }
    }
    return points;
}

/**
Adds the parts of a clip result to a list, discarding the contours that
are degenerate strips (see `SLIVER_WIDTH`). C++ port: the polygon is
copied, so it stays owned by the caller.
*/
void
HiddenSurfaceRenderer::addWithoutSlivers(
    java::ArrayList<_WeilerAthertonArea*>& list, Polygon2D* polygonRef)
{
    if ( polygonRef == nullptr ) {
        return;
    }
    /// OWN: deleted in this function, handed to `polygon`.
    Polygon2D* clean = emptyPolygon();
    bool empty = true;
    for ( long l = 0; l < polygonRef->getLoops().size(); l++ ) {
        /// BORROW: element of a list; valid in this function; never deleted here.
        _Polygon2DContour* loopRef = polygonRef->getLoops().get(l);
        double area = std::fabs(signedArea(loopRef));
        double halfPerimeter = perimeter(loopRef) / 2.0;
        if ( halfPerimeter <= 0.0 || area / halfPerimeter < SLIVER_WIDTH ) {
            continue;
        }
        copyLoop(clean, loopRef);
        empty = false;
    }
    if ( !empty ) {
        /// ARENA: area kept in `ownedAreas`; deleted with the renderer.
        _WeilerAthertonArea* areaRef = newArea(clean);
        if ( areaRef->getArea() > AREA_EPSILON ) {
            list.add(areaRef);
        }
    }
    else {
        delete clean;
    }
}

//= Input polygons ========================================================

/**
Transforms the faces of the solids to the viewing space, removing the
faces facing away from the observer and clipping them to the view.
*/
java::ArrayList<_WeilerAthertonSourcePolygon*>
HiddenSurfaceRenderer::buildInputPolygons(java::ArrayList<SimpleBody*>& solids,
                                          const Camera& camera)
{
    java::ArrayList<_WeilerAthertonSourcePolygon*> sources;
    Matrix4x4d projection = camera.calculateProjectionMatrix();
    double sign = depthSign(camera, projection);
    /// OWN: handed to `polygon`.
    Polygon2D* windowPolygon = new Polygon2D();
    long i;

    windowPolygon->addVertex(-SCALE, -SCALE);
    windowPolygon->addVertex(SCALE, -SCALE);
    windowPolygon->addVertex(SCALE, SCALE);
    windowPolygon->addVertex(-SCALE, SCALE);
    /// ARENA: area kept in `ownedAreas`; deleted with the renderer.
    _WeilerAthertonArea* windowRef = newArea(windowPolygon);

    for ( long b = 0; b < solids.size(); b++ ) {
        /// BORROW: element of `solids`; valid in this function; never deleted here.
        SimpleBody* bodyRef = solids.get(b);
        /// BORROW: result of `SceneSolid::getGeometry`; valid in this function; never deleted here.
        Geometry* geometryRef = bodyRef->getGeometry();
        /// BORROW: `geometryRef`; valid in this function; never deleted here.
        PolyhedralBoundedSolid* brepRef = dynamic_cast<PolyhedralBoundedSolid*>(geometryRef);
        if ( brepRef == nullptr ) {
            continue;
        }
        Matrix4x4d transform = bodyRef->getTransformationMatrix();
        for ( i = 0; i < brepRef->getPolygonsList().size(); i++ ) {
            /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted
            /// here.
            _PolyhedralBoundedSolidFace* faceRef = brepRef->getPolygonsList().get(i);
            /// BORROW: result of `HiddenSurfaceRenderer::buildInputPolygon`; valid in this
            /// function; never deleted here.
            _WeilerAthertonSourcePolygon* sourceRef = buildInputPolygon(faceRef,
                bodyRef, transform, camera, projection, sign, windowRef);
            if ( sourceRef != nullptr ) {
                sources.add(sourceRef);
            }
        }
    }
    return sources;
}

_WeilerAthertonSourcePolygon*
HiddenSurfaceRenderer::buildInputPolygon(_PolyhedralBoundedSolidFace* faceRef,
    SimpleBody* bodyRef, const Matrix4x4d& transform, const Camera& camera,
    const Matrix4x4d& projection, double depthSign,
    _WeilerAthertonArea* windowRef)
{
    /// OWN: handed to list `ownedPlanes`, handed to `worldPlaneRef`.
    InfinitePlane* worldPlane = worldContainingPlane(faceRef, bodyRef, transform);
    if ( worldPlane == nullptr ) {
        return nullptr;
    }
    ownedPlanes.add(worldPlane);
    if ( !isFrontFace(*worldPlane, camera) ) {
        return nullptr;
    }

    // Projection of each loop, clipped in homogeneous coordinates against
    // the near and far planes
    java::ArrayList<java::ArrayList<Vector3Dd> > loops;
    bool complete = true;
    for ( long i = 0; i < faceRef->getBoundariesList().size(); i++ ) {
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidLoop* loopRef = faceRef->getBoundariesList().get(i);
        java::ArrayList<Vector4Dd> clipLoop;
        if ( loopRef == nullptr || loopRef->getBoundaryStartHalfEdge() == nullptr ) {
            continue;
        }
        /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::next`, result of
        /// `_PolyhedralBoundedSolidLoop::getBoundaryStartHalfEdge`; valid in this function; never
        /// deleted here.
        _PolyhedralBoundedSolidHalfEdge* heRef = loopRef->getBoundaryStartHalfEdge();
        /// BORROW: `heRef`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidHalfEdge* heStartRef = heRef;
        do {
            if ( heRef == nullptr || heRef->getStartingVertex() == nullptr ) {
                break;
            }
            clipLoop.add(projection.multiply(Vector4Dd(
                transform.multiply(heRef->getStartingVertex()->getPosition()))));
            heRef = heRef->next();
        } while ( heRef != heStartRef );

        for ( long j = 0; j < clipLoop.size(); j++ ) {
            const Vector4Dd& p = clipLoop.get(j);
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
        java::ArrayList<Vector3Dd> projectedLoop;
        for ( long j = 0; j < clipLoop.size(); j++ ) {
            Vector4Dd ndc = clipLoop.get(j).dividedByW();
            projectedLoop.add(Vector3Dd(SCALE * ndc.x(), SCALE * ndc.y(),
                                        depthSign * ndc.z()));
        }
        if ( std::fabs(signedArea(projectedLoop)) > AREA_EPSILON ) {
            loops.add(projectedLoop);
        }
    }
    if ( loops.isEmpty() ) {
        return nullptr;
    }

    // The polygon clipper follows main contours counterclockwise and
    // holes clockwise: the main contour is the one of largest area
    long outer = 0;
    for ( long i = 1; i < loops.size(); i++ ) {
        if ( std::fabs(signedArea(loops.get(i))) >
             std::fabs(signedArea(loops.get(outer))) ) {
            outer = i;
        }
    }
    for ( long i = 0; i < loops.size(); i++ ) {
        double area = signedArea(loops.get(i));
        if ( (i == outer && area < 0.0) || (i != outer && area > 0.0) ) {
            java::Collections::reverse(loops.get(i));
        }
    }

    /// ARENA: source kept in `ownedSources`; deleted with the renderer.
    _WeilerAthertonSourcePolygon* sourceRef = newSource();
    if ( !fitDepthPlane(loops.get(outer), sourceRef) ) {
        // Seen edge-on
        return nullptr;
    }

    /// OWN: handed to `polygon`.
    Polygon2D* projected = emptyPolygon();
    addLoop(projected, loops.get(outer));
    for ( long i = 0; i < loops.size(); i++ ) {
        if ( i != outer ) {
            addLoop(projected, loops.get(i));
        }
    }

    // Clip to the window of the view
    /// ARENA: area kept in `ownedAreas`; deleted with the renderer.
    _WeilerAthertonArea* templateAreaRef = newArea(projected);
    if ( !templateAreaRef->overlapsBox(windowRef) ) {
        return nullptr;
    }
    if ( templateAreaRef->getMinX() < windowRef->getMinX() || templateAreaRef->getMaxX() > windowRef->getMaxX() ||
         templateAreaRef->getMinY() < windowRef->getMinY() || templateAreaRef->getMaxY() > windowRef->getMaxY() ) {
        java::ArrayList<_WeilerAthertonArea*> inside;
        java::ArrayList<_WeilerAthertonArea*> outside;
        verifiedClip(windowRef, templateAreaRef, inside, outside);
        if ( inside.isEmpty() ) {
            return nullptr;
        }
        templateAreaRef = merged(inside);
        complete = false;
    }

    sourceRef->setTemplateArea(templateAreaRef);
    sourceRef->setNearestDepth(java::Double::MAX_VALUE);
    /// BORROW: result of `_WeilerAthertonArea::getPolygon`; valid in this function; never deleted
    /// here.
    Polygon2D* polygonRef = templateAreaRef->getPolygon();
    for ( long l = 0; l < polygonRef->getLoops().size(); l++ ) {
        /// BORROW: element of a list; valid in this function; never deleted here.
        _Polygon2DContour* loopRef = polygonRef->getLoops().get(l);
        for ( long i = 0; i < loopRef->getVertices().size(); i++ ) {
            const Vertex2D& v = loopRef->getVertices().get(i);
            sourceRef->setNearestDepth(java::Math::min(sourceRef->getNearestDepth(),
                sourceRef->depthAt(v.getX(), v.getY())));
        }
    }
    sourceRef->setBody(bodyRef);
    sourceRef->setFace(faceRef);
    sourceRef->setWorldPlane(worldPlane);
    sourceRef->setComplete(complete);
    return sourceRef;
}

/**
Sutherland-Hodgman clip of a loop in homogeneous coordinates against the
near (side = 1: z >= -w) or far (side = -1: z <= w) plane.
*/
java::ArrayList<Vector4Dd>
HiddenSurfaceRenderer::clipAgainstPlane(const java::ArrayList<Vector4Dd>& loop,
                                        double side)
{
    java::ArrayList<Vector4Dd> result;
    long n = loop.size();
    long i;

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
bool
HiddenSurfaceRenderer::fitDepthPlane(const java::ArrayList<Vector3Dd>& loop,
                                     _WeilerAthertonSourcePolygon* sourceRef)
{
    double nx = 0.0;
    double ny = 0.0;
    double nz = 0.0;
    double cx = 0.0;
    double cy = 0.0;
    double cz = 0.0;
    long n = loop.size();
    long i;

    for ( i = 0; i < n; i++ ) {
        const Vector3Dd& p = loop.get(i);
        const Vector3Dd& q = loop.get((i + 1) % n);
        nx += (p.y() - q.y()) * (p.z() + q.z());
        ny += (p.z() - q.z()) * (p.x() + q.x());
        nz += (p.x() - q.x()) * (p.y() + q.y());
        cx += p.x();
        cy += p.y();
        cz += p.z();
    }
    double length = std::sqrt(nx * nx + ny * ny + nz * nz);
    if ( length <= VSDK::EPSILON * VSDK::EPSILON ||
         std::fabs(nz) <= 1.0e-12 * length ) {
        return false;
    }
    cx /= n;
    cy /= n;
    cz /= n;
    sourceRef->setDepthSlopeX(-nx / nz);
    sourceRef->setDepthSlopeY(-ny / nz);
    sourceRef->setDepthOffset(cz - sourceRef->getDepthSlopeX() * cx - sourceRef->getDepthSlopeY() * cy);
    return true;
}

/**
@return 1 if the depth of the normalized device coordinates grows away
from the observer, -1 otherwise, so the depths used by the algorithm
are always smaller closer to the observer
*/
double
HiddenSurfaceRenderer::depthSign(const Camera& camera,
                                 const Matrix4x4d& projection)
{
    Vector3Dd front = camera.getFront().normalized();
    double nearDistance = camera.getNearPlaneDistance();
    double farDistance = camera.getFarPlaneDistance();
    Vector3Dd p0 = camera.getPosition().add(front.multiply(
        nearDistance + 0.25 * (farDistance - nearDistance)));
    Vector3Dd p1 = camera.getPosition().add(front.multiply(
        nearDistance + 0.75 * (farDistance - nearDistance)));
    double z0 = projection.multiply(Vector4Dd(p0)).dividedByW().z();
    double z1 = projection.multiply(Vector4Dd(p1)).dividedByW().z();
    return z1 >= z0 ? 1.0 : -1.0;
}

/**
Backplane removal: a face of a closed solid is seen only from the side
its outward normal points to.
*/
bool
HiddenSurfaceRenderer::isFrontFace(const InfinitePlane& worldPlane,
                                   const Camera& camera)
{
    Vector3Dd n = worldPlane.getNormal();
    if ( camera.getProjectionMode() == Camera::PROJECTION_MODE_ORTHOGONAL ) {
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
(C++ port: owned by the caller)
*/
InfinitePlane*
HiddenSurfaceRenderer::worldContainingPlane(_PolyhedralBoundedSolidFace* faceRef,
    SimpleBody* bodyRef, const Matrix4x4d& transform)
{
    /// OWN: deleted in this function.
    InfinitePlane* localPlane = faceRef->getContainingPlane();
    Vector3Dd pointOnFace;
    bool foundPoint = false;

    if ( localPlane == nullptr ) {
        return nullptr;
    }
    for ( long i = 0; i < faceRef->getBoundariesList().size() && !foundPoint; i++ ) {
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidLoop* loopRef = faceRef->getBoundariesList().get(i);
        /// BORROW: result of `_PolyhedralBoundedSolidLoop::getBoundaryStartHalfEdge`; valid in this
        /// function; never deleted here.
        _PolyhedralBoundedSolidHalfEdge* heRef =
            loopRef != nullptr ? loopRef->getBoundaryStartHalfEdge() : nullptr;
        if ( heRef != nullptr && heRef->getStartingVertex() != nullptr ) {
            pointOnFace = heRef->getStartingVertex()->getPosition();
            foundPoint = true;
        }
    }
    if ( !foundPoint ) {
        delete localPlane;
        return nullptr;
    }
    Vector3Dd worldNormal = bodyRef->transformNormalToWorld(localPlane->getNormal());
    delete localPlane;
    if ( worldNormal.length() <= VSDK::EPSILON ) {
        return nullptr;
    }
    return new InfinitePlane(worldNormal.normalized(),
        transform.multiply(pointOnFace));
}

//= 2D polygon utilities ==================================================

/**
C++ port: Java's `new Polygon2D()` followed by `loops.clear()`, freeing the
initial contour.
*/
Polygon2D*
HiddenSurfaceRenderer::emptyPolygon()
{
    /// OWN: returned to the caller.
    Polygon2D* polygon = new Polygon2D();
    for ( long i = 0; i < polygon->getLoops().size(); i++ ) {
        delete polygon->getLoops().get(i);
    }
    polygon->getLoops().clear();
    return polygon;
}

void
HiddenSurfaceRenderer::addLoop(Polygon2D* polygonRef,
                               const java::ArrayList<Vector3Dd>& loop)
{
    polygonRef->nextLoop();
    for ( long i = 0; i < loop.size(); i++ ) {
        polygonRef->addVertex(loop.get(i).x(), loop.get(i).y());
    }
}

void
HiddenSurfaceRenderer::copyLoop(Polygon2D* polygonRef, _Polygon2DContour* loopRef)
{
    polygonRef->nextLoop();
    for ( long i = 0; i < loopRef->getVertices().size(); i++ ) {
        const Vertex2D& v = loopRef->getVertices().get(i);
        polygonRef->addVertex(v.getX(), v.getY());
    }
}

/**
C++ port: the result is owned by the caller.
*/
Polygon2D*
HiddenSurfaceRenderer::translated(Polygon2D* polygonRef, double dx, double dy)
{
    /// OWN: returned to the caller.
    Polygon2D* result = emptyPolygon();
    for ( long l = 0; l < polygonRef->getLoops().size(); l++ ) {
        /// BORROW: element of a list; valid in this function; never deleted here.
        _Polygon2DContour* loopRef = polygonRef->getLoops().get(l);
        result->nextLoop();
        for ( long i = 0; i < loopRef->getVertices().size(); i++ ) {
            const Vertex2D& v = loopRef->getVertices().get(i);
            result->addVertex(v.getX() + dx, v.getY() + dy);
        }
    }
    return result;
}

/**
@return one area with all the contours of several areas (that do not
overlap)
*/
_WeilerAthertonArea*
HiddenSurfaceRenderer::merged(const java::ArrayList<_WeilerAthertonArea*>& areas)
{
    if ( areas.size() == 1 ) {
        return areas.get(0);
    }
    /// OWN: handed to `polygon`.
    Polygon2D* result = emptyPolygon();
    for ( long a = 0; a < areas.size(); a++ ) {
        /// BORROW: result of `_WeilerAthertonArea::getPolygon`; valid in this function; never
        /// deleted here.
        Polygon2D* polygonRef = areas.get(a)->getPolygon();
        for ( long l = 0; l < polygonRef->getLoops().size(); l++ ) {
            copyLoop(result, polygonRef->getLoops().get(l));
        }
    }
    return newArea(result);
}

double
HiddenSurfaceRenderer::signedArea(const java::ArrayList<Vector3Dd>& loop)
{
    double area = 0.0;
    long n = loop.size();
    for ( long i = 0; i < n; i++ ) {
        const Vector3Dd& p = loop.get(i);
        const Vector3Dd& q = loop.get((i + 1) % n);
        area += p.x() * q.y() - q.x() * p.y();
    }
    return area / 2.0;
}

double
HiddenSurfaceRenderer::signedArea(_Polygon2DContour* loopRef)
{
    double area = 0.0;
    long n = loopRef->getVertices().size();
    for ( long i = 0; i < n; i++ ) {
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
    long n = loopRef->getVertices().size();
    for ( long i = 0; i < n; i++ ) {
        const Vertex2D& p = loopRef->getVertices().get(i);
        const Vertex2D& q = loopRef->getVertices().get((i + 1) % n);
        length += std::hypot(q.getX() - p.getX(), q.getY() - p.getY());
    }
    return length;
}

double
HiddenSurfaceRenderer::perimeter(Polygon2D* polygonRef)
{
    double length = 0.0;
    for ( long l = 0; l < polygonRef->getLoops().size(); l++ ) {
        length += perimeter(polygonRef->getLoops().get(l));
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
    for ( long l = 0; l < polygonRef->getLoops().size(); l++ ) {
        area += signedArea(polygonRef->getLoops().get(l));
    }
    return area;
}

/**
@return a copy of a clip result without its degenerate contours (with
less than three vertices or with no area), or null if no contour is left
(C++ port: owned by the caller)
*/
Polygon2D*
HiddenSurfaceRenderer::withoutDegenerateContours(Polygon2D* polygonRef)
{
    /// OWN: deleted in this function, returned to the caller.
    Polygon2D* clean = emptyPolygon();
    bool empty = true;

    for ( long l = 0; l < polygonRef->getLoops().size(); l++ ) {
        /// BORROW: element of a list; valid in this function; never deleted here.
        _Polygon2DContour* loopRef = polygonRef->getLoops().get(l);
        if ( loopRef->getVertices().size() < 3 ||
             std::fabs(signedArea(loopRef)) <= AREA_EPSILON ) {
            continue;
        }
        copyLoop(clean, loopRef);
        empty = false;
    }
    if ( empty ) {
        delete clean;
        return nullptr;
    }
    return clean;
}

/**
@return true if the point is inside the polygon, for the even-odd rule
*/
bool
HiddenSurfaceRenderer::contains(Polygon2D* polygonRef, double x, double y)
{
    bool inside = false;
    for ( long l = 0; l < polygonRef->getLoops().size(); l++ ) {
        /// BORROW: element of a list; valid in this function; never deleted here.
        _Polygon2DContour* loopRef = polygonRef->getLoops().get(l);
        if ( loopRef->getVertices().size() >= 3 && containsInLoop(loopRef, x, y) ) {
            inside = !inside;
        }
    }
    return inside;
}

bool
HiddenSurfaceRenderer::containsInLoop(_Polygon2DContour* loopRef, double x,
                                      double y)
{
    bool inside = false;
    long n = loopRef->getVertices().size();
    for ( long i = 0, j = n - 1; i < n; j = i++ ) {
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
(C++ port: an output parameter instead of the returned array)
*/
void
HiddenSurfaceRenderer::boundingBox(Polygon2D* polygonRef, double boxRef[4])
{
    boxRef[0] = java::Double::MAX_VALUE;
    boxRef[1] = java::Double::MAX_VALUE;
    boxRef[2] = -java::Double::MAX_VALUE;
    boxRef[3] = -java::Double::MAX_VALUE;
    for ( long l = 0; l < polygonRef->getLoops().size(); l++ ) {
        /// BORROW: element of a list; valid in this function; never deleted here.
        _Polygon2DContour* loopRef = polygonRef->getLoops().get(l);
        for ( long i = 0; i < loopRef->getVertices().size(); i++ ) {
            const Vertex2D& v = loopRef->getVertices().get(i);
            boxRef[0] = java::Math::min(boxRef[0], v.getX());
            boxRef[1] = java::Math::min(boxRef[1], v.getY());
            boxRef[2] = java::Math::max(boxRef[2], v.getX());
            boxRef[3] = java::Math::max(boxRef[3], v.getY());
        }
    }
}
