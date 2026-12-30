#include "java/lang/Math.h"
#include "java/lang/String.h"
#include "java/util/TreeSet.txx"
#include <cmath>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector4Dd.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidNumericPolicy.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.h"
#include "vsdk/toolkit/render/PolyhedralBoundedSolidDebugHUDPainter.h"
#include "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.h"

namespace {

const double VERTEX_LABEL_GROUPING_PIXELS =
    PolyhedralBoundedSolidDebugHUDPainter::VERTEX_LABEL_GROUPING_PIXELS;
const double SCREEN_DISTANCE_DELTA = 1.0;

double distanceSquared3D(const Vector3Dd& a, const Vector3Dd& b)
{
    double dx = a.x() - b.x();
    double dy = a.y() - b.y();
    double dz = a.z() - b.z();

    return dx * dx + dy * dy + dz * dz;
}

double distanceSquared2D(const Vector3Dd& a, const Vector3Dd& b)
{
    double dx = a.x() - b.x();
    double dy = a.y() - b.y();

    return dx * dx + dy * dy;
}

/**
Vertices labeled together, with the position of the first one.
*/
class VertexLabelGroup {
private:
    /// ARENA: vertex of the solid's `verticesList`; deleted with the solid.
    java::ArrayList<_PolyhedralBoundedSolidVertex*> vertices;
    java::ArrayList<Vector3Dd> projectedPositions;
    Vector3Dd projectedPosition;

public:
    // Only used by ArrayList
    VertexLabelGroup() {}

    /// ARENA: `vertexRef`: vertex of the solid's `verticesList`; deleted with the solid.
    VertexLabelGroup(_PolyhedralBoundedSolidVertex* vertexRef,
                     const Vector3Dd& projectedPosition)
        : projectedPosition(projectedPosition)
    {
        add(vertexRef, projectedPosition);
    }

    /// ARENA: `vertexRef`: vertex of the solid's `verticesList`; deleted with the solid.
    void add(_PolyhedralBoundedSolidVertex* vertexRef,
             const Vector3Dd& projectedPosition)
    {
        vertices.add(vertexRef);
        projectedPositions.add(projectedPosition);
    }

    /// BORROW: `vertexRef`: valid during the call; never deleted here.
    bool containsCloseVertex(_PolyhedralBoundedSolidVertex* vertexRef,
                             const Vector3Dd& projectedPosition,
                             double spatialTolerance) const
    {
        double spatialToleranceSquared = spatialTolerance * spatialTolerance;
        double viewportToleranceSquared = VERTEX_LABEL_GROUPING_PIXELS *
            VERTEX_LABEL_GROUPING_PIXELS;

        for ( long int i = 0; i < vertices.size(); i++ ) {
            if ( distanceSquared3D(vertices.get(i)->getPosition(),
                 vertexRef->getPosition()) <= spatialToleranceSquared ) {
                return true;
            }
            if ( distanceSquared2D(projectedPositions.get(i),
                 projectedPosition) <= viewportToleranceSquared ) {
                return true;
            }
        }
        return false;
    }

    /// ARENA (return): vertices of the solid's `verticesList`; deleted with the solid.
    const java::ArrayList<_PolyhedralBoundedSolidVertex*>& getVertices() const { return vertices; }
    const Vector3Dd& getProjectedPosition() const { return projectedPosition; }
};

/**
@param out receives the viewport pixel (x, y from the top) and the depth
in [0, 1] of the point
@return false if the point is outside the view volume (Java returns null)
*/
/// BORROW: `cameraRef`: valid during the call; never deleted here.
bool projectVertexToViewport(const Vector3Dd& worldPosition, Camera* cameraRef,
                             int viewportWidth, int viewportHeight,
                             Vector3Dd& out)
{
    if ( cameraRef == nullptr ) {
        return false;
    }

    Matrix4x4d projection = cameraRef->calculateProjectionMatrix();
    Vector4Dd clip = projection.multiply(Vector4Dd(worldPosition.x(),
        worldPosition.y(), worldPosition.z(), 1.0));
    if ( std::abs(clip.w()) <= VSDK::EPSILON ) {
        return false;
    }

    double ndcX = clip.x() / clip.w();
    double ndcY = clip.y() / clip.w();
    double ndcZ = clip.z() / clip.w();
    if ( ndcX < -1.0 || ndcX > 1.0 || ndcY < -1.0 || ndcY > 1.0 ||
         ndcZ < -1.0 || ndcZ > 1.0 ) {
        return false;
    }

    double width = java::Math::max(1, viewportWidth);
    double height = java::Math::max(1, viewportHeight);
    double x = ((ndcX + 1.0) * 0.5) * width;
    double y = height - (((ndcY + 1.0) * 0.5) * height);
    double z = (ndcZ + 1.0) * 0.5;
    out = Vector3Dd(x, y, z);
    return true;
}

/// BORROW: `solidRef`, `cameraRef`: valid during the call; never deleted here.
java::ArrayList<VertexLabelGroup> buildVertexGroups(
    PolyhedralBoundedSolid* solidRef, Camera* cameraRef,
    int viewportWidth, int viewportHeight)
{
    java::ArrayList<VertexLabelGroup> vertexGroups;
    PolyhedralBoundedSolidNumericPolicy::ToleranceContext numericContext =
        PolyhedralBoundedSolidNumericPolicy::forSolid(solidRef);
    double spatialTolerance = numericContext.bigEpsilon() * SCREEN_DISTANCE_DELTA;

    for ( long i = 0; i < solidRef->getVerticesList().size(); i++ ) {
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidVertex* vertexRef = solidRef->getVerticesList().get(i);
        Vector3Dd projectedPosition;

        if ( !projectVertexToViewport(vertexRef->getPosition(), cameraRef,
                 viewportWidth, viewportHeight, projectedPosition) ) {
            continue;
        }
        /// BORROW: `get`; valid in this function; never deleted here.
        VertexLabelGroup* groupRef = nullptr;
        for ( long int j = 0; j < vertexGroups.size(); j++ ) {
            if ( vertexGroups.get(j).containsCloseVertex(vertexRef,
                     projectedPosition, spatialTolerance) ) {
                groupRef = &vertexGroups.get(j);
                break;
            }
        }
        if ( groupRef == nullptr ) {
            vertexGroups.add(VertexLabelGroup(vertexRef, projectedPosition));
        }
        else {
            groupRef->add(vertexRef, projectedPosition);
        }
    }
    return vertexGroups;
}

/// BORROW: `faceRef`, `cameraRef`: valid during the call; never deleted here.
java::ArrayList<Vector3Dd> collectProjectedFaceVertices(
    _PolyhedralBoundedSolidFace* faceRef, Camera* cameraRef,
    int viewportWidth, int viewportHeight)
{
    java::ArrayList<Vector3Dd> projected;
    java::TreeSet<int> visitedVertexIds;

    for ( long i = 0; i < faceRef->getBoundariesList().size(); i++ ) {
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidLoop* loopRef = faceRef->getBoundariesList().get(i);
        if ( loopRef == nullptr || loopRef->getBoundaryStartHalfEdge() == nullptr ) {
            continue;
        }

        /// BORROW: result of `_PolyhedralBoundedSolidLoop::getBoundaryStartHalfEdge`; valid in this
        /// function; never deleted here.
        _PolyhedralBoundedSolidHalfEdge* startRef = loopRef->getBoundaryStartHalfEdge();
        /// BORROW: `startRef`, result of `_PolyhedralBoundedSolidHalfEdge::next`; valid in this
        /// function; never deleted here.
        _PolyhedralBoundedSolidHalfEdge* heRef = startRef;
        do {
            /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::getStartingVertex`; valid in
            /// this function; never deleted here.
            _PolyhedralBoundedSolidVertex* vertexRef = heRef->getStartingVertex();
            if ( vertexRef != nullptr &&
                 visitedVertexIds.add(vertexRef->getId()) ) {
                Vector3Dd projectedVertex;
                if ( projectVertexToViewport(vertexRef->getPosition(), cameraRef,
                         viewportWidth, viewportHeight, projectedVertex) ) {
                    projected.add(projectedVertex);
                }
            }
            heRef = heRef->next();
        } while ( heRef != startRef );
    }
    return projected;
}

/// BORROW: `vertexRef`, `solidRef`, `cameraRef`: valid during the call; never deleted here.
bool isVertexLabelVisible(_PolyhedralBoundedSolidVertex* vertexRef,
                          PolyhedralBoundedSolid* solidRef, Camera* cameraRef)
{
    if ( vertexRef == nullptr || cameraRef == nullptr ) {
        return true;
    }

    Ray visibilityRay(cameraRef->getPosition(),
        vertexRef->getPosition().subtract(cameraRef->getPosition()));
    double vertexRayT = vertexRef->getPosition().subtract(visibilityRay.getOrigin())
        .dotProduct(visibilityRay.getDirection());
    if ( vertexRayT <= VSDK::EPSILON ) {
        return true;
    }

    PolyhedralBoundedSolidNumericPolicy::ToleranceContext numericContext =
        PolyhedralBoundedSolidNumericPolicy::forSolid(solidRef);
    Vector3Dd closestPointOnRay = visibilityRay.getOrigin().add(
        visibilityRay.getDirection().multiply(vertexRayT));
    if ( closestPointOnRay.subtract(vertexRef->getPosition()).length() >=
         numericContext.bigEpsilon() ) {
        return true;
    }

    /// OWN: deleted in this function.
    Ray* hit = solidRef->doIntersectionFirstHit(visibilityRay);
    if ( hit == nullptr ) {
        return true;
    }
    double hitT = hit->getT();
    delete hit;

    return !(vertexRayT - hitT >= numericContext.bigEpsilon());
}

/// BORROW: `solidRef`, `cameraRef`: valid during the call; never deleted here.
java::ArrayList<_PolyhedralBoundedSolidVertex*> filterVisibleVertices(
    const java::ArrayList<_PolyhedralBoundedSolidVertex*>& vertices,
    PolyhedralBoundedSolid* solidRef, Camera* cameraRef)
{
    java::ArrayList<_PolyhedralBoundedSolidVertex*> visibleVertices;

    for ( long int i = 0; i < vertices.size(); i++ ) {
        if ( isVertexLabelVisible(vertices.get(i), solidRef, cameraRef) ) {
            visibleVertices.add(vertices.get(i));
        }
    }
    return visibleVertices;
}

Vector3Dd averageProjectedPosition(const java::ArrayList<Vector3Dd>& projectedVertices)
{
    double sx = 0.0;
    double sy = 0.0;
    double sz = 0.0;

    for ( long int i = 0; i < projectedVertices.size(); i++ ) {
        const Vector3Dd& p = projectedVertices.get(i);
        sx += p.x();
        sy += p.y();
        sz += p.z();
    }

    double n = (double)projectedVertices.size();
    return Vector3Dd(sx / n, sy / n, sz / n);
}

java::String buildVertexIdsLabel(
    const java::ArrayList<_PolyhedralBoundedSolidVertex*>& vertices)
{
    java::String label;

    for ( long int i = 0; i < vertices.size(); i++ ) {
        if ( i > 0 ) {
            label += ", ";
        }
        label += java::String::valueOf(vertices.get(i)->getId());
    }
    return java::String(label.c_str());
}

/**
As Java `Math.round`.
*/
int roundToInt(double value)
{
    return (int)std::floor(value + 0.5);
}

}

// Definitions of the constants (needed by C++11 when they are odr-used)
const ColorRgb PolyhedralBoundedSolidDebugHUDPainter::FACE_LABEL_COLOR(0, 1, 1);
const ColorRgb PolyhedralBoundedSolidDebugHUDPainter::VERTEX_LABEL_COLOR(1, 1, 1);
const int PolyhedralBoundedSolidDebugHUDPainter::VERTEX_LABEL_OFFSET;
constexpr double PolyhedralBoundedSolidDebugHUDPainter::VERTEX_LABEL_GROUPING_PIXELS;

PolyhedralBoundedSolidDebugHUDPainter::PolyhedralBoundedSolidDebugHUDPainter()
{
}

void PolyhedralBoundedSolidDebugHUDPainter::paintSelectedFaceLabel(
    Gizmo2DDrawList* outRef,
    PolyhedralBoundedSolid* solidRef,
    int faceIndex,
    Camera* cameraRef,
    int viewportWidth,
    int viewportHeight,
    int fontSize)
{
    if ( outRef == nullptr || solidRef == nullptr || faceIndex < 0 ||
         faceIndex >= solidRef->getPolygonsList().size() ) {
        return;
    }

    /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
    _PolyhedralBoundedSolidFace* faceRef = solidRef->getPolygonsList().get(faceIndex);
    java::ArrayList<Vector3Dd> projectedVertices = collectProjectedFaceVertices(
        faceRef, cameraRef, viewportWidth, viewportHeight);
    if ( projectedVertices.isEmpty() ) {
        return;
    }

    Vector3Dd projectedMidpoint = averageProjectedPosition(projectedVertices);
    outRef->addOverlayLabel(roundToInt(projectedMidpoint.x()),
        roundToInt(projectedMidpoint.y()),
        java::String(java::String::valueOf(faceRef->getId()).c_str()),
        FACE_LABEL_COLOR, fontSize, Gizmo2DDrawList::Alignment::LOWER_LEFT);
}

void PolyhedralBoundedSolidDebugHUDPainter::paintDebugVertexLabels(
    Gizmo2DDrawList* outRef,
    PolyhedralBoundedSolid* solidRef,
    Camera* cameraRef,
    int viewportWidth,
    int viewportHeight,
    int fontSize)
{
    if ( outRef == nullptr || solidRef == nullptr ) {
        return;
    }

    java::ArrayList<VertexLabelGroup> vertexGroups = buildVertexGroups(solidRef,
        cameraRef, viewportWidth, viewportHeight);

    for ( long int i = 0; i < vertexGroups.size(); i++ ) {
        const VertexLabelGroup& group = vertexGroups.get(i);
        java::ArrayList<_PolyhedralBoundedSolidVertex*> visibleVertices =
            filterVisibleVertices(group.getVertices(), solidRef, cameraRef);

        if ( !visibleVertices.isEmpty() ) {
            outRef->addOverlayLabel(
                roundToInt(group.getProjectedPosition().x()) + VERTEX_LABEL_OFFSET,
                roundToInt(group.getProjectedPosition().y()) + VERTEX_LABEL_OFFSET,
                buildVertexIdsLabel(visibleVertices), VERTEX_LABEL_COLOR,
                fontSize, Gizmo2DDrawList::Alignment::LOWER_LEFT);
        }
    }
}
