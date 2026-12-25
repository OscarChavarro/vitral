#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/element/GeometryBounds.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayBoundary.h"
#include "vsdk/toolkit/environment/geometry/element/RayCrossingQuery.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/geometry/surface/PolygonMesh.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidTopologySummary.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidValidationEngine.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.h"
#include "../element/RayCrossingTestCollector.h"

// Meshes of polygons of any number of sides, kept without triangulation.

namespace {

const double TOLERANCE = 1.0e-9;

java::ArrayList<Vector3Dd> points(const double (*xyz)[3], int n) {
    java::ArrayList<Vector3Dd> result;
    for ( int i = 0; i < n; i++ ) {
        result.add(Vector3Dd(xyz[i][0], xyz[i][1], xyz[i][2]));
    }
    return result;
}

java::ArrayList<java::ArrayList<int> > polygons(const int* indexes, int n) {
    java::ArrayList<java::ArrayList<int> > result;
    java::ArrayList<int> face;
    for ( int i = 0; i < n; i++ ) {
        if ( indexes[i] < 0 ) {
            result.add(face);
            face.clear();
        }
        else {
            face.add(indexes[i]);
        }
    }
    return result;
}

// An L shaped hexagon on z = 0: the square [0, 2]^2 without [0.7, 2]^2
const double L_POINTS[6][3] = { {0,0,0}, {2,0,0}, {2,0.7,0}, {0.7,0.7,0}, {0.7,2,0}, {0,2,0} };
const int L_FACE[7] = { 0, 1, 2, 3, 4, 5, -1 };

// A unit cube of quadrilaterals, looking out
const double CUBE_POINTS[8][3] = { {0,0,0}, {1,0,0}, {1,1,0}, {0,1,0}, {0,0,1}, {1,0,1}, {1,1,1}, {0,1,1} };
const int CUBE_FACES[30] = { 0,3,2,1,-1, 4,5,6,7,-1, 0,1,5,4,-1, 1,2,6,5,-1, 2,3,7,6,-1, 3,0,4,7,-1 };

Ray downAt(double x, double y) {
    return Ray::fromAffine(Vector3Dd(x, y, 5), Vector3Dd(0, 0, -1));
}

double firstHit(const Geometry& geometry, const Ray& ray) {
    RayHit hit;
    return geometry.doIntersectionFirstHit(ray, &hit) ? hit.getHitDistance() : -1.0;
}

double brepVolume(PolyhedralBoundedSolid* solid) {
    double sum = 0;
    for ( long i = 0; i < solid->getPolygonsList().size(); i++ ) {
        _PolyhedralBoundedSolidFace* face = solid->getPolygonsList().get(i);
        for ( long j = 0; j < face->getBoundariesList().size(); j++ ) {
            _PolyhedralBoundedSolidHalfEdge* first = face->getBoundariesList().get(j)->getBoundaryStartHalfEdge();
            _PolyhedralBoundedSolidHalfEdge* he = first;
            do {
                const Vector3Dd a = he->getStartingVertex()->getPosition();
                const Vector3Dd b = he->next()->getStartingVertex()->getPosition();
                sum += first->getStartingVertex()->getPosition().dotProduct(a.crossProduct(b)) / 6.0;
                he = he->next();
            } while ( he != first );
        }
    }
    return sum;
}

}

TEST(PolygonMeshTest, AConcaveFaceIsHitOnlyInside) {
    // 1. Arrange
    PolygonMesh mesh(points(L_POINTS, 6), polygons(L_FACE, 7));

    // Action
    const double inArm = firstHit(mesh, downAt(1.5, 0.3));
    const double inNotch = firstHit(mesh, downAt(1.5, 1.5));
    const double onBorder = firstHit(mesh, downAt(0.7, 1.5));
    const double outside = firstHit(mesh, downAt(-0.1, 1));

    // Assert
    EXPECT_TRUE(mesh.isValid());
    EXPECT_EQ(1, mesh.getFaceCount());
    EXPECT_EQ(6, (int)mesh.getFace(0).size());
    EXPECT_NEAR(5.0, inArm, TOLERANCE);
    EXPECT_EQ(-1.0, inNotch);
    EXPECT_NEAR(5.0, onBorder, TOLERANCE);
    EXPECT_EQ(-1.0, outside);
}

TEST(PolygonMeshTest, MeanValueCoordinatesInterpolateLinearAttributesExactly) {
    // 1. Arrange
    // u = x / 2 and v = y / 2, a linear function, on the concave hexagon;
    // the normals lean along x linearly
    java::ArrayList<Vector3Dd> positions = points(L_POINTS, 6);
    java::ArrayList<Vector2Dd> uvs;
    java::ArrayList<Vector3Dd> normals;
    for ( int i = 0; i < 6; i++ ) {
        uvs.add(Vector2Dd(L_POINTS[i][0] / 2, L_POINTS[i][1] / 2));
        normals.add(Vector3Dd(L_POINTS[i][0] - 1, 0, 1));
    }
    PolygonMesh mesh(positions, polygons(L_FACE, 7), normals, java::ArrayList<ColorRgb>(), uvs, false, true, 0.5);
    RayHit hit(RayHit::DETAIL_POINT | RayHit::DETAIL_NORMAL | RayHit::DETAIL_UV, false);
    RayBoundary boundary;

    // Action
    const RayFirstHitStatus status = mesh.queryFirstHit(downAt(0.3, 1.6), RayCrossingQuery(0, 10), &hit, &boundary);

    // Assert
    ASSERT_EQ(RayFirstHitStatus::Hit, status);
    EXPECT_EQ(0, boundary.getSurfaceIndex());
    EXPECT_NEAR(0.15, hit.getU(), TOLERANCE);
    EXPECT_NEAR(0.8, hit.getV(), TOLERANCE);
    EXPECT_NEAR(0, hit.getNormal().subtract(Vector3Dd(-0.7, 0, 1).normalized()).length(), TOLERANCE);
    EXPECT_FALSE(mesh.isConvex());
    EXPECT_TRUE(mesh.isSolid());
    EXPECT_EQ(0.5, mesh.getCreaseAngle());

    // Action
    RayHit detail(RayHit::DETAIL_UV, false);
    const RayFirstHitStatus status2 = mesh.querySurfaceDetail(downAt(0.3, 1.6), boundary, &detail);

    // Assert
    ASSERT_EQ(RayFirstHitStatus::Hit, status2);
    EXPECT_NEAR(0.15, detail.getU(), TOLERANCE);
}

TEST(PolygonMeshTest, EmitsEveryFaceCrossedInOrder) {
    // 1. Arrange
    PolygonMesh cube(points(CUBE_POINTS, 8), polygons(CUBE_FACES, 30));
    RayCrossingTestCollector crossings;

    // Action
    const RayCrossingSupport support = cube.emitRayCrossings(downAt(0.5, 0.25), RayCrossingQuery(0, 10), crossings);

    // Assert
    ASSERT_EQ(RayCrossingSupport::Supported, support);
    ASSERT_EQ(2, crossings.roots.size());
    EXPECT_NEAR(4.0, crossings.roots.get(0), TOLERANCE);
    EXPECT_NEAR(5.0, crossings.roots.get(1), TOLERANCE);
    EXPECT_EQ(1, crossings.surfaceIndices.get(0));
    EXPECT_EQ(0, crossings.surfaceIndices.get(1));
    EXPECT_EQ(RayCrossingKind::Unclassified, crossings.kinds.get(0));
}

TEST(PolygonMeshTest, AClosedMeshExportsTheSolidItBounds) {
    // 1. Arrange
    PolygonMesh cube(points(CUBE_POINTS, 8), polygons(CUBE_FACES, 30));

    // Action
    PolyhedralBoundedSolid* solid = cube.exportToPolyhedralBoundedSolid();

    // Assert
    ASSERT_NE(nullptr, solid);
    EXPECT_TRUE(PolyhedralBoundedSolidValidationEngine::validateIntermediate(solid, false));
    EXPECT_EQ(6, solid->getPolygonsList().size());
    EXPECT_NEAR(1.0, brepVolume(solid), TOLERANCE);
    delete solid;
}

TEST(PolygonMeshTest, AnOpenMeshExportsALaminaWithItsChordsSplitOnTheBack) {
    // 1. Arrange
    // Two triangles sharing the chord 0-2 (both ends on the border), and a
    // pentagon with a quadrilateral and a triangle around an inner vertex 6
    const double squarePoints[4][3] = { {0,0,0}, {2,0,0}, {2,2,0}, {0,2,0} };
    const int squareFaces[8] = { 0,1,2,-1, 0,2,3,-1 };
    const double fanPoints[7][3] = { {0,0,0}, {2,0,0}, {3,1,0}, {2,2,0}, {0,2,0}, {-1,1,0}, {1,1,0} };
    const int fanFaces[16] = { 0,1,2,3,6,-1, 3,4,5,6,-1, 5,0,6,-1 };
    PolygonMesh square(points(squarePoints, 4), polygons(squareFaces, 8));
    PolygonMesh fan(points(fanPoints, 7), polygons(fanFaces, 16));

    // Action
    PolyhedralBoundedSolid* squareSolid = square.exportToPolyhedralBoundedSolid();
    PolyhedralBoundedSolid* fanSolid = fan.exportToPolyhedralBoundedSolid();

    // Assert
    ASSERT_NE(nullptr, squareSolid);
    EXPECT_TRUE(PolyhedralBoundedSolidValidationEngine::validateIntermediate(squareSolid, false));
    PolyhedralBoundedSolidTopologySummary summary = PolyhedralBoundedSolidTopologySummary::from(squareSolid);
    EXPECT_EQ(1, summary.getShellCount());
    EXPECT_EQ(4, summary.getFaceCount());
    // The 4 corners are shared; the back chord has its middle vertex
    EXPECT_EQ(5, summary.getVertexCount());
    EXPECT_NEAR(0.0, brepVolume(squareSolid), TOLERANCE);
    EXPECT_NEAR(firstHit(square, downAt(1.5, 0.5)), firstHit(*squareSolid, downAt(1.5, 0.5)), TOLERANCE);

    ASSERT_NE(nullptr, fanSolid);
    EXPECT_TRUE(PolyhedralBoundedSolidValidationEngine::validateIntermediate(fanSolid, false));
    summary = PolyhedralBoundedSolidTopologySummary::from(fanSolid);
    EXPECT_EQ(6, summary.getFaceCount());
    // 6 border vertices shared, the inner one copied
    EXPECT_EQ(8, summary.getVertexCount());
    EXPECT_NEAR(0.0, brepVolume(fanSolid), TOLERANCE);
    delete squareSolid;
    delete fanSolid;
}

TEST(PolygonMeshTest, InvalidAndNonManifoldMeshesAreReported) {
    // 1. Arrange
    const int outOfRange[5] = { 0, 1, 9, -1, 0 };
    const int fin[12] = { 0,1,2,-1, 1,0,3,-1, 0,1,4,-1 };
    const double finPoints[5][3] = { {0,0,0}, {1,0,0}, {0,1,0}, {0,-1,0}, {0,0,1} };
    PolygonMesh invalid(points(L_POINTS, 6), polygons(outOfRange, 4));
    PolygonMesh nonManifold(points(finPoints, 5), polygons(fin, 12));
    GeometryBounds bounds;

    // Action
    invalid.getBounds(bounds);

    // Assert
    EXPECT_FALSE(invalid.isValid());
    EXPECT_EQ(GeometryBounds::Kind::Indeterminate, bounds.getKind());
    EXPECT_EQ(-1.0, firstHit(invalid, downAt(0.2, 0.2)));
    EXPECT_EQ(nullptr, invalid.exportToPolyhedralBoundedSolid());
    // Two faces on the same side of edge 0-1
    EXPECT_TRUE(nonManifold.isValid());
    EXPECT_EQ(nullptr, nonManifold.exportToPolyhedralBoundedSolid());
}

TEST(PolygonMeshTest, given_aHit_when_askingItsDetailAgain_then_itIsTheSame) {
    // 1. Arrange
    const PolygonMesh cube(points(CUBE_POINTS, 8), polygons(CUBE_FACES, 30));
    const Ray ray = downAt(0.25, 0.5);
    RayHit hit(RayHit::DETAIL_ALL);
    RayHit detail(RayHit::DETAIL_ALL);
    RayHit extra(RayHit::DETAIL_ALL);
    RayBoundary boundary;
    ASSERT_EQ(RayFirstHitStatus::Hit, cube.queryFirstHit(ray, RayCrossingQuery(0, 100), &hit, &boundary));

    // Action
    const RayFirstHitStatus status = cube.querySurfaceDetail(ray, boundary, &detail);
    cube.doExtraInformation(ray, boundary.getT(), &extra);

    // Assert
    EXPECT_EQ(RayFirstHitStatus::Hit, status);
    EXPECT_EQ(1, boundary.getSurfaceIndex());
    EXPECT_NEAR(0, hit.getPoint().subtract(Vector3Dd(0.25, 0.5, 1)).length(), TOLERANCE);
    EXPECT_NEAR(0, hit.getNormal().subtract(Vector3Dd(0, 0, 1)).length(), TOLERANCE);
    EXPECT_NEAR(0, detail.getPoint().subtract(hit.getPoint()).length(), TOLERANCE);
    EXPECT_NEAR(0, detail.getNormal().subtract(hit.getNormal()).length(), TOLERANCE);
    EXPECT_NEAR(0, extra.getPoint().subtract(hit.getPoint()).length(), TOLERANCE);
    EXPECT_NEAR(0, extra.getNormal().subtract(hit.getNormal()).length(), TOLERANCE);
}

TEST(PolygonMeshTest, given_aBoundaryWhichIsNotOfTheMesh_when_askingItsDetail_then_itIsRejected) {
    // 1. Arrange
    const PolygonMesh cube(points(CUBE_POINTS, 8), polygons(CUBE_FACES, 30));
    const PolygonMesh other(points(CUBE_POINTS, 8), polygons(CUBE_FACES, 30));
    const Ray ray = downAt(0.25, 0.5);
    RayHit hit;
    RayBoundary good;
    ASSERT_EQ(RayFirstHitStatus::Hit, cube.queryFirstHit(ray, RayCrossingQuery(0, 100), &hit, &good));
    RayBoundary wrongFace(good);
    RayBoundary otherFace(good);
    wrongFace.setSurfaceIndex(6);
    // The ray does not cross the bottom at that distance
    otherFace.setSurfaceIndex(0);

    // Action
    const RayFirstHitStatus ofOtherMesh = other.querySurfaceDetail(ray, good, &hit);
    const RayFirstHitStatus ofWrongFace = cube.querySurfaceDetail(ray, wrongFace, &hit);
    const RayFirstHitStatus ofOtherFace = cube.querySurfaceDetail(ray, otherFace, &hit);

    // Assert
    EXPECT_EQ(RayFirstHitStatus::InvalidInput, ofOtherMesh);
    EXPECT_EQ(RayFirstHitStatus::InvalidInput, ofWrongFace);
    EXPECT_EQ(RayFirstHitStatus::Miss, ofOtherFace);
}

TEST(PolygonMeshTest, given_aQueryWithChords_when_asked_then_itIsNotSupported) {
    // 1. Arrange
    const PolygonMesh cube(points(CUBE_POINTS, 8), polygons(CUBE_FACES, 30));
    RayCrossingQuery query(0, 100);
    RayCrossingTestCollector crossings;
    query.setMinimumChordSquared(0.5);

    // Action
    const RayFirstHitStatus first = cube.queryFirstHit(downAt(0.5, 0.5), query, nullptr);
    const RayCrossingSupport all = cube.emitRayCrossings(downAt(0.5, 0.5), query, crossings);

    // Assert
    EXPECT_EQ(RayFirstHitStatus::Unsupported, first);
    EXPECT_EQ(RayCrossingSupport::Unsupported, all);
    EXPECT_EQ(0, crossings.roots.size());
}

TEST(PolygonMeshTest, given_aMesh_when_copied_then_theCopyIsTheSameMesh) {
    // 1. Arrange
    static const double EXPECTED[6] = {0, 0, 0, 1, 1, 1};
    java::ArrayList<Vector3Dd> normals;
    java::ArrayList<ColorRgb> colors;
    java::ArrayList<Vector2Dd> uvs;
    for ( int i = 0; i < 8; i++ ) {
        normals.add(Vector3Dd(0, 0, 1));
        colors.add(ColorRgb(i/8.0, 0, 0));
        uvs.add(Vector2Dd(i, -i));
    }
    const PolygonMesh cube(points(CUBE_POINTS, 8), polygons(CUBE_FACES, 30), normals, colors, uvs, true, true, 0.5);

    // Action
    Geometry* geometry = cube.copyGeometry();

    // Assert
    const PolygonMesh* copy = dynamic_cast<const PolygonMesh*>(geometry);
    ASSERT_NE(nullptr, copy);
    EXPECT_NE(&cube, copy);
    EXPECT_TRUE(copy->isValid());
    EXPECT_EQ(8, copy->getVertexCount());
    EXPECT_EQ(6, copy->getFaceCount());
    EXPECT_TRUE(copy->hasNormals());
    EXPECT_TRUE(copy->hasColors());
    EXPECT_TRUE(copy->hasUvs());
    EXPECT_NEAR(0, copy->getNormal(3).subtract(Vector3Dd(0, 0, 1)).length(), TOLERANCE);
    EXPECT_EQ(0.375, copy->getColor(3).r());
    EXPECT_EQ(3, copy->getUv(3).x());
    EXPECT_EQ(-3, copy->getUv(3).y());
    EXPECT_EQ(0.5, copy->getCreaseAngle());
    double* minMax = copy->getMinMax();
    for ( int i = 0; i < 6; i++ ) {
        EXPECT_EQ(EXPECTED[i], minMax[i]) << i;
    }
    delete[] minMax;
    delete geometry;
}

TEST(PolygonMeshTest, given_aMeshWithoutFaces_when_askingItsBounds_then_theyAreEmpty) {
    // 1. Arrange
    const PolygonMesh empty(points(CUBE_POINTS, 8), java::ArrayList<java::ArrayList<int> >());
    GeometryBounds bounds;

    // Action
    empty.getBounds(bounds);

    // Assert
    EXPECT_EQ(GeometryBounds::Kind::Empty, bounds.getKind());
}

TEST(PolygonMeshTest, given_aRoundedDistance_when_theExtraInformationIsAsked_then_itIsThatOfTheNearestFace) {
    // 1. Arrange
    const PolygonMesh cube(points(CUBE_POINTS, 8), polygons(CUBE_FACES, 30));
    const Ray ray = downAt(0.3, 0.6);
    const double roundings[3] = {-1e-9, 0, 1e-9};

    for ( int i = 0; i < 3; i++ ) {
        RayHit top;
        RayHit bottom;
        RayHit none;
        double t = 0;

        // Action
        cube.doExtraInformation(ray, 4 + roundings[i], &top);
        cube.doExtraInformation(ray, 5 + roundings[i], &bottom);
        const int face = cube.getFaceNear(ray, 4.5, t);

        // Assert
        EXPECT_NEAR(0, top.getNormal().subtract(Vector3Dd(0, 0, 1)).length(), TOLERANCE);
        EXPECT_NEAR(0, bottom.getNormal().subtract(Vector3Dd(0, 0, -1)).length(), TOLERANCE);
        EXPECT_EQ(-1, face);
    }
}
