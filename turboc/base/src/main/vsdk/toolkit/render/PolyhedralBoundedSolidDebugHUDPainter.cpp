#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Math.h"
#include "java/lang/String.h"
#include "java/util/TreeSet.txx"
#include <math.h>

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


static const double SCREEN_DISTANCE_DELTA = 1.0;

static double distanceSquared3D(const Vector3Dd& a, const Vector3Dd& b)
{
    double dx = a.x() - b.x();
    double dy = a.y() - b.y();
    double dz = a.z() - b.z();

    return dx * dx + dy * dy + dz * dz;
}

static double distanceSquared2D(const Vector3Dd& a, const Vector3Dd& b)
{
    double dx = a.x() - b.x();
    double dy = a.y() - b.y();

    return dx * dx + dy * dy;
}

/**
Vertices labeled together, with the position of the first one.
*/
class HudVertexLabelGroup {
private:
    /// ARENA: vertex of the solid's `verticesList`; deleted with the solid.
    ArrayList<_PolyhedralBoundedSolidVertex*> vertices;
    ArrayList<Vector3Dd> projectedPositions;
    Vector3Dd projectedPosition;

public:
    // Only used by ArrayList
    HudVertexLabelGroup() {}

    /// ARENA: `vertexRef`: vertex of the solid's `verticesList`; deleted with the solid.
    HudVertexLabelGroup(_PolyhedralBoundedSolidVertex* vertexRef,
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
    BOOLEAN containsCloseVertex(_PolyhedralBoundedSolidVertex* vertexRef,
                             const Vector3Dd& projectedPosition,
                             double spatialTolerance) const
    {
        double spatialToleranceSquared = spatialTolerance * spatialTolerance;
        double viewportToleranceSquared =
            PolyhedralBoundedSolidDebugHUDPainter::VERTEX_LABEL_GROUPING_PIXELS *
            PolyhedralBoundedSolidDebugHUDPainter::VERTEX_LABEL_GROUPING_PIXELS;

        for ( long i = 0; i < (long)vertices.size(); i++ ) {
            if ( distanceSquared3D(vertices.get(i)->getPosition(),
                 vertexRef->getPosition()) <= spatialToleranceSquared ) {
                return TRUE;
            }
            if ( distanceSquared2D(projectedPositions.get(i),
                 projectedPosition) <= viewportToleranceSquared ) {
                return TRUE;
            }
        }
        return FALSE;
    }

    /// ARENA (return): vertices of the solid's `verticesList`; deleted with the solid.
    const ArrayList<_PolyhedralBoundedSolidVertex*>& getVertices() const { return vertices; }
    const Vector3Dd& getProjectedPosition() const { return projectedPosition; }
};

/**
@param out receives the viewport pixel (x, y from the top) and the depth
in [0, 1] of the point
@return FALSE if the point is outside the view volume (Java returns null)
*/
/// BORROW: `cameraRef`: valid during the call; never deleted here.
static BOOLEAN projectVertexToViewport(const Vector3Dd& worldPosition, Camera* cameraRef,
                             int viewportWidth, int viewportHeight,
                             Vector3Dd& out)
{
    if ( cameraRef == NULL ) {
        return FALSE;
    }

    Matrix4x4d projection = cameraRef->calculateProjectionMatrix();
    Vector4Dd clip = projection.multiply(Vector4Dd(worldPosition.x(),
        worldPosition.y(), worldPosition.z(), 1.0));
    if ( fabs(clip.w()) <= VSDK::EPSILON ) {
        return FALSE;
    }

    double ndcX = clip.x() / clip.w();
    double ndcY = clip.y() / clip.w();
    double ndcZ = clip.z() / clip.w();
    if ( ndcX < -1.0 || ndcX > 1.0 || ndcY < -1.0 || ndcY > 1.0 ||
         ndcZ < -1.0 || ndcZ > 1.0 ) {
        return FALSE;
    }

    double width = Math::max(1, viewportWidth);
    double height = Math::max(1, viewportHeight);
    double x = ((ndcX + 1.0) * 0.5) * width;
    double y = height - (((ndcY + 1.0) * 0.5) * height);
    double z = (ndcZ + 1.0) * 0.5;
    out = Vector3Dd(x, y, z);
    return TRUE;
}

/// BORROW: `solidRef`, `cameraRef`: valid during the call; never deleted here.
static ArrayList<HudVertexLabelGroup> buildVertexGroups(
    PolyhedralBoundedSolid* solidRef, Camera* cameraRef,
    int viewportWidth, int viewportHeight)
{
    ArrayList<HudVertexLabelGroup> vertexGroups;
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
        HudVertexLabelGroup* groupRef = NULL;
        for ( long j = 0; j < (long)vertexGroups.size(); j++ ) {
            if ( vertexGroups.get(j).containsCloseVertex(vertexRef,
                     projectedPosition, spatialTolerance) ) {
                groupRef = &vertexGroups.get(j);
                break;
            }
        }
        if ( groupRef == NULL ) {
            vertexGroups.add(HudVertexLabelGroup(vertexRef, projectedPosition));
        }
        else {
            groupRef->add(vertexRef, projectedPosition);
        }
    }
    return vertexGroups;
}

/// BORROW: `faceRef`, `cameraRef`: valid during the call; never deleted here.
static ArrayList<Vector3Dd> collectProjectedFaceVertices(
    _PolyhedralBoundedSolidFace* faceRef, Camera* cameraRef,
    int viewportWidth, int viewportHeight)
{
    ArrayList<Vector3Dd> projected;
    TreeSet<int> visitedVertexIds;

    for ( long i = 0; i < faceRef->getBoundariesList().size(); i++ ) {
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidLoop* loopRef = faceRef->getBoundariesList().get(i);
        if ( loopRef == NULL || loopRef->getBoundaryStartHalfEdge() == NULL ) {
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
            if ( vertexRef != NULL &&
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
static BOOLEAN isVertexLabelVisible(_PolyhedralBoundedSolidVertex* vertexRef,
                          PolyhedralBoundedSolid* solidRef, Camera* cameraRef)
{
    if ( vertexRef == NULL || cameraRef == NULL ) {
        return TRUE;
    }

    Ray visibilityRay(cameraRef->getPosition(),
        vertexRef->getPosition().subtract(cameraRef->getPosition()));
    double vertexRayT = vertexRef->getPosition().subtract(visibilityRay.getOrigin())
        .dotProduct(visibilityRay.getDirection());
    if ( vertexRayT <= VSDK::EPSILON ) {
        return TRUE;
    }

    PolyhedralBoundedSolidNumericPolicy::ToleranceContext numericContext =
        PolyhedralBoundedSolidNumericPolicy::forSolid(solidRef);
    Vector3Dd closestPointOnRay = visibilityRay.getOrigin().add(
        visibilityRay.getDirection().multiply(vertexRayT));
    if ( closestPointOnRay.subtract(vertexRef->getPosition()).length() >=
         numericContext.bigEpsilon() ) {
        return TRUE;
    }

    /// OWN: deleted in this function.
    Ray* hit = solidRef->doIntersectionFirstHit(visibilityRay);
    if ( hit == NULL ) {
        return TRUE;
    }
    double hitT = hit->getT();
    delete hit;

    return !(vertexRayT - hitT >= numericContext.bigEpsilon());
}

/// BORROW: `solidRef`, `cameraRef`: valid during the call; never deleted here.
static ArrayList<_PolyhedralBoundedSolidVertex*> filterVisibleVertices(
    const ArrayList<_PolyhedralBoundedSolidVertex*>& vertices,
    PolyhedralBoundedSolid* solidRef, Camera* cameraRef)
{
    ArrayList<_PolyhedralBoundedSolidVertex*> visibleVertices;

    for ( long i = 0; i < (long)vertices.size(); i++ ) {
        if ( isVertexLabelVisible(vertices.get(i), solidRef, cameraRef) ) {
            visibleVertices.add(vertices.get(i));
        }
    }
    return visibleVertices;
}

static Vector3Dd averageProjectedPosition(const ArrayList<Vector3Dd>& projectedVertices)
{
    double sx = 0.0;
    double sy = 0.0;
    double sz = 0.0;

    for ( long i = 0; i < (long)projectedVertices.size(); i++ ) {
        const Vector3Dd& p = projectedVertices.get(i);
        sx += p.x();
        sy += p.y();
        sz += p.z();
    }

    double n = (double)projectedVertices.size();
    return Vector3Dd(sx / n, sy / n, sz / n);
}

static String buildVertexIdsLabel(
    const ArrayList<_PolyhedralBoundedSolidVertex*>& vertices)
{
    String label;

    for ( long i = 0; i < (long)vertices.size(); i++ ) {
        if ( i > 0 ) {
            label += ", ";
        }
        label += String::valueOf(vertices.get(i)->getId());
    }
    return label;
}

/**
As Java `Math.round`.
*/
static int roundToInt(double value)
{
    return (int)floor(value + 0.5);
}

const ColorRgb PolyhedralBoundedSolidDebugHUDPainter::FACE_LABEL_COLOR(0, 1, 1);
const ColorRgb PolyhedralBoundedSolidDebugHUDPainter::VERTEX_LABEL_COLOR(1, 1, 1);
const double PolyhedralBoundedSolidDebugHUDPainter::VERTEX_LABEL_GROUPING_PIXELS = 18.0;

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
    if ( outRef == NULL || solidRef == NULL || faceIndex < 0 ||
         faceIndex >= solidRef->getPolygonsList().size() ) {
        return;
    }

    /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
    _PolyhedralBoundedSolidFace* faceRef = solidRef->getPolygonsList().get(faceIndex);
    ArrayList<Vector3Dd> projectedVertices = collectProjectedFaceVertices(
        faceRef, cameraRef, viewportWidth, viewportHeight);
    if ( projectedVertices.isEmpty() ) {
        return;
    }

    Vector3Dd projectedMidpoint = averageProjectedPosition(projectedVertices);
    outRef->addOverlayLabel(roundToInt(projectedMidpoint.x()),
        roundToInt(projectedMidpoint.y()),
        String::valueOf(faceRef->getId()),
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
    if ( outRef == NULL || solidRef == NULL ) {
        return;
    }

    ArrayList<HudVertexLabelGroup> vertexGroups = buildVertexGroups(solidRef,
        cameraRef, viewportWidth, viewportHeight);

    for ( long i = 0; i < (long)vertexGroups.size(); i++ ) {
        const HudVertexLabelGroup& group = vertexGroups.get(i);
        ArrayList<_PolyhedralBoundedSolidVertex*> visibleVertices =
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
