#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector2Dd.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/surface/polygon/Polygon2D.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/GalerkinTestScene.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/discontinuities/DiscontinuitySegment.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/discontinuities/ShadowRegions.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonClippers/planarPolygonClipper/PlanarPolygonClipper.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/hierarchy/PatchMesh.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/hierarchy/TriangleElement.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/transport/VisibilityClassifier.h"

/**
When the shadow regions decide the visibility of a link, and when the
shadow rays must.
*/
namespace {

Polygon2D *
squareOn(const PatchMesh *mesh, double x0, double y0, double x1, double y1) {
    Polygon2D *result = new Polygon2D();
    java::ArrayList<Vector2Dd> corners;
    corners.add(mesh->getFrame().toPlane(Vector3Dd(x0, y0, 0)));
    corners.add(mesh->getFrame().toPlane(Vector3Dd(x1, y0, 0)));
    corners.add(mesh->getFrame().toPlane(Vector3Dd(x1, y1, 0)));
    corners.add(mesh->getFrame().toPlane(Vector3Dd(x0, y1, 0)));
    PlanarPolygonClipper::setPolygon(corners, result);
    return result;
}

} // namespace

TEST(VisibilityClassifierTest, theRegionsDecideOnlyForSourcesOfLevelOne) {
    // Arrange: a triangle whose centroid, (1, 1), lies in an umbra
    GalerkinTestScene scene;
    scene.addTriangle(Vector3Dd(0, 0, 0), Vector3Dd(3, 0, 0), Vector3Dd(0, 3, 0), 0.5, 0);
    scene.addCeiling(0, 0, 2, 1, 0, 1);
    scene.buildMeshes();
    PatchMesh *receiverMesh = scene.getMeshes().get(0);
    PatchMesh *sourceMesh = scene.getMeshes().get(1);
    TriangleElement *receiver = receiverMesh->getRoot(0);
    const TriangleElement *source = sourceMesh->getRoot(0);
    const Vector2Dd centre = receiver->getPlaneCentroid();
    const VisibilityClassifier rays(false);
    const VisibilityClassifier regions(true);

    // Act / Assert: without regions, without polygon, of another level
    EXPECT_TRUE(rays.classify(receiver, source) == ShadowRegions::Visibility::PARTIAL);
    EXPECT_TRUE(regions.classify(receiver, source) == ShadowRegions::Visibility::PARTIAL);
    EXPECT_TRUE(
        VisibilityClassifier::classifyPoint(receiverMesh, sourceMesh, centre) == ShadowRegions::Visibility::PARTIAL);
    sourceMesh->setSourcePolygonIndex(0);
    sourceMesh->setSourceLevel(2);
    EXPECT_TRUE(regions.classify(receiver, source) == ShadowRegions::Visibility::PARTIAL);

    // Level 1 and no occluders
    sourceMesh->setSourceLevel(1);
    EXPECT_TRUE(regions.classify(receiver, source) == ShadowRegions::Visibility::VISIBLE);
    EXPECT_TRUE(
        VisibilityClassifier::classifyPoint(receiverMesh, sourceMesh, centre) == ShadowRegions::Visibility::VISIBLE);

    // In the umbra
    receiverMesh->getDiscontinuitiesForUpdate()->setRegions(
        0, new ShadowRegions(squareOn(receiverMesh, 0.5, 0.5, 1.5, 1.5), squareOn(receiverMesh, 0, 0, 2, 2)));
    EXPECT_TRUE(regions.classify(receiver, source) == ShadowRegions::Visibility::OCCLUDED);
    EXPECT_TRUE(
        VisibilityClassifier::classifyPoint(receiverMesh, sourceMesh, centre) == ShadowRegions::Visibility::OCCLUDED);

    // With a segment of the source inside, some of the element may see it
    java::ArrayList<DiscontinuitySegment> segments;
    segments.add(DiscontinuitySegment(
        receiverMesh->getFrame().toPlane(Vector3Dd(0.5, 0.5, 0)), receiverMesh->getFrame().toPlane(Vector3Dd(1.5, 0.5, 0)),
        DiscontinuitySegment::Type::VE, 1, 0, 0));
    receiver->setSegments(segments, 1.0e-9);
    EXPECT_TRUE(regions.classify(receiver, source) == ShadowRegions::Visibility::PARTIAL);
}
