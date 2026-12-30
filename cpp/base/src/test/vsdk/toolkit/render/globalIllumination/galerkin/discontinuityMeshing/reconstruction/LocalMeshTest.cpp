#include <cmath>
#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector2Dd.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/delaunay/DelaunayTriangulator.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/cubatureRules/CubatureDegree.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/cubatureRules/CubatureFamily.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/cubatureRules/TriangleCubatureRule.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/GalerkinTestScene.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/discontinuities/DiscontinuityLocator.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/discontinuities/DiscontinuitySegment.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/discontinuities/OccluderIndex.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/geometry/PatchFrame.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/geometry/SourcePolygon.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/geometry/SourcePolygonBuilder.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/hierarchy/PatchMesh.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/hierarchy/TriangleElement.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/hierarchy/TriangleSplitter.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/linking/InitialLinker.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/reconstruction/LinkShader.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/reconstruction/LocalMesh.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/solver/WorkerScratch.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/transport/PointFormFactor.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/transport/VisibilityClassifier.h"

/**
The local pass of a patch: a continuous radiance between the elements, but for
the contact lines, and the three ways to shade its nodes.
*/
namespace {

const double EPSILON = 1.0e-6;

ColorRgb
gray(double value) {
    return ColorRgb(value, value, value);
}

void
setLeafRadiance(TriangleElement *element, double left, double right) {
    if ( element->isLeaf() ) {
        const Vector2Dd centre = element->getPlaneCentroid();
        element->setRadiance(gray(element->getMesh()->getFrame().toSpace(centre).x() < 0.5 ? left : right));
        return;
    }
    for ( int i = 0; i < element->getNumberOfChildren(); i++ ) {
        setLeafRadiance(element->getChild(i), left, right);
    }
}

/** Cuts the unit floor of the scene at x = 0.5 with a segment of the type and gives each side its radiance */
void
cutInHalves(GalerkinTestScene *scene, DiscontinuitySegment::Type type) {
    scene->addFloor(0, 0, 0, 1, 0.5, 0);
    scene->buildMeshes();
    PatchMesh *mesh = scene->getMeshes().get(0);
    java::ArrayList<DiscontinuitySegment> segments;
    segments.add(DiscontinuitySegment(
        mesh->getFrame().toPlane(Vector3Dd(0.5, 0, 0)), mesh->getFrame().toPlane(Vector3Dd(0.5, 1, 0)), type, 1, 0, 0));
    mesh->getDiscontinuitiesForUpdate()->setSegments(segments);
    mesh->assignSegmentsToRoots();
    int nextId[1] = {2};
    for ( int i = 0; i < mesh->getNumberOfRoots(); i++ ) {
        TriangleSplitter::split(mesh->getRoot(i), nextId, 0.0, mesh->getLengthTolerance());
        setLeafRadiance(mesh->getRoot(i), 1.0, 3.0);
    }
}

/** The finished local mesh of a patch, shaded with the method in two ranges of nodes */
LocalMesh *
shaded(GalerkinTestScene *scene, int index, LinkShader::Method method, bool recompute) {
    const DelaunayTriangulator triangulator;
    LocalMesh *mesh = new LocalMesh(scene->getMeshes().get(index), triangulator);
    WorkerScratch scratch(scene->getVisibility());
    const int n = mesh->getNumberOfNodes();
    mesh->shadeNodes(0, n / 2, method, recompute, scene->getVisibility(), &scratch, EPSILON);
    mesh->shadeNodes(n / 2, n, method, recompute, scene->getVisibility(), &scratch, EPSILON);
    mesh->finish();
    return mesh;
}

double
radianceAt(const LocalMesh *mesh, const PatchMesh *patch, double x, double y) {
    return mesh->radianceAt(patch->getFrame().toPlane(Vector3Dd(x, y, 0))).getR();
}

/** A receiver of 5 x 5, a light of radiance 1 at z = 2 and an occluder between, linked with their regions */
void
shadowScene(GalerkinTestScene *scene) {
    scene->addFloor(-2, -2, 0, 5, 0.5, 0);
    scene->addCeiling(0, 0, 2, 1, 0, M_PI);
    scene->addFloor(0, 0, 1, 1, 0.5, 0);
    scene->buildMeshes();
    scene->getMeshes().get(1)->setSourceLevel(1);
    java::ArrayList<SourcePolygon *> sources;
    SourcePolygonBuilder::build(&scene->getMeshes(), 1, &sources);
    const OccluderIndex index(&scene->getMeshes());
    WorkerScratch scratch(scene->getVisibility());
    PatchMesh *receiver = scene->getMeshes().get(0);
    DiscontinuityLocator::locate(receiver, &scene->getMeshes(), &sources, &index, true, scratch.getClipper());
    delete sources.get(0);
    receiver->assignSegmentsToRoots();
    const TriangleCubatureRule rule(CubatureDegree::DEGREE_5, CubatureFamily::NON_PRODUCT);
    const VisibilityClassifier classifier(true);
    InitialLinker::linkReceiver(
        receiver, &scene->getMeshes(), rule, rule, classifier, scene->getVisibility(), &scratch, EPSILON);
}

/** The unoccluded radiance that the light of shadowScene leaves on the floor at a point */
double
unoccludedRadiance(double x, double y) {
    const Vector3Dd p(x, y, 0);
    const Vector3Dd first[3] = {Vector3Dd(0, 0, 2), Vector3Dd(0, 1, 2), Vector3Dd(1, 1, 2)};
    const Vector3Dd second[3] = {Vector3Dd(0, 0, 2), Vector3Dd(1, 1, 2), Vector3Dd(1, 0, 2)};
    return 0.5 * (PointFormFactor::toTriangle(p, Vector3Dd(0, 0, 1), first, Vector3Dd(0, 0, -1))
        + PointFormFactor::toTriangle(p, Vector3Dd(0, 0, 1), second, Vector3Dd(0, 0, -1)));
}

double
shadeAt(GalerkinTestScene *scene, LinkShader::Method method, bool recompute, double x, double y) {
    PatchMesh *mesh = scene->getMeshes().get(0);
    WorkerScratch scratch(scene->getVisibility());
    const Vector2Dd point = mesh->getFrame().toPlane(Vector3Dd(x, y, 0));
    return LinkShader::radianceAt(
        method, mesh, mesh->leafAt(point), point, recompute, scene->getVisibility(), &scratch, EPSILON).getR();
}

} // namespace

TEST(LocalMeshTest, aConstantRadianceStaysConstant) {
    // Arrange: two triangles: 4 vertices and 5 edges
    GalerkinTestScene scene;
    scene.addFloor(0, 0, 0, 1, 0.5, 0);
    scene.buildMeshes();
    PatchMesh *patch = scene.getMeshes().get(0);
    patch->getRoot(0)->setRadiance(gray(2));
    patch->getRoot(1)->setRadiance(gray(2));
    const DelaunayTriangulator triangulator;
    LocalMesh unfinished(patch, triangulator);

    // Act
    const LocalMesh *mesh = shaded(&scene, 0, LinkShader::Method::METHOD_A, false);

    // Assert
    EXPECT_EQ(9, unfinished.getNumberOfNodes());
    EXPECT_NEAR(2.0, radianceAt(&unfinished, patch, 0.3, 0.6), 1.0e-12);
    EXPECT_EQ(2, mesh->getNumberOfTriangles());
    for ( int i = 0; i <= 10; i++ ) {
        for ( int j = 0; j <= 10; j++ ) {
            EXPECT_NEAR(2.0, radianceAt(mesh, patch, 0.1 * i, 0.1 * j), 1.0e-12);
        }
    }
    delete mesh;
}

TEST(LocalMeshTest, aContactLineKeepsTheTwoSidesApart) {
    // Arrange
    GalerkinTestScene scene;
    cutInHalves(&scene, DiscontinuitySegment::Type::D0);
    const PatchMesh *patch = scene.getMeshes().get(0);

    // Act
    const LocalMesh *mesh = shaded(&scene, 0, LinkShader::Method::METHOD_A, false);

    // Assert
    for ( int j = 1; j < 10; j++ ) {
        EXPECT_NEAR(1.0, radianceAt(mesh, patch, 0.4999, 0.1 * j + 0.013), 1.0e-9);
        EXPECT_NEAR(3.0, radianceAt(mesh, patch, 0.5001, 0.1 * j + 0.013), 1.0e-9);
        EXPECT_NEAR(1.0, radianceAt(mesh, patch, 0.05, 0.1 * j), 1.0e-9);
        EXPECT_NEAR(3.0, radianceAt(mesh, patch, 0.95, 0.1 * j), 1.0e-9);
    }
    delete mesh;
}

TEST(LocalMeshTest, anEventLineIsContinuous) {
    // Arrange
    GalerkinTestScene scene;
    cutInHalves(&scene, DiscontinuitySegment::Type::VE);
    const PatchMesh *patch = scene.getMeshes().get(0);

    // Act
    const LocalMesh *mesh = shaded(&scene, 0, LinkShader::Method::METHOD_A, false);

    // Assert: the mean of both sides on the line, and the same value beside it
    for ( int j = 1; j < 10; j++ ) {
        const double y = 0.1 * j + 0.013;
        EXPECT_NEAR(radianceAt(mesh, patch, 0.5 - 1.0e-7, y), radianceAt(mesh, patch, 0.5 + 1.0e-7, y), 1.0e-5);
    }
    const PatchFrame &frame = patch->getFrame();
    WorkerScratch scratch(scene.getVisibility());
    const Vector2Dd outside = frame.toPlane(Vector3Dd(7, 7, 0));
    EXPECT_NEAR(patch->getRoot(1)->getRadiance().getR(), LinkShader::radianceAt(
        LinkShader::Method::METHOD_A, patch, patch->getRoot(1), outside, false, scene.getVisibility(), &scratch,
        EPSILON).getR(), 1.0e-12);
    delete mesh;
}

TEST(LocalMeshTest, shadingByLinksIsAnalyticWithoutOccluders) {
    // Arrange: the corners of the shadow scene see the whole light
    GalerkinTestScene scene;
    shadowScene(&scene);

    // Act / Assert
    EXPECT_NEAR(unoccludedRadiance(2.5, 2.7), shadeAt(&scene, LinkShader::Method::METHOD_D, true, 2.5, 2.7), 1.0e-12);
    EXPECT_NEAR(unoccludedRadiance(-1.5, 0.3), shadeAt(&scene, LinkShader::Method::METHOD_D, true, -1.5, 0.3), 1.0e-12);
}

TEST(LocalMeshTest, methodDRecomputesTheVisibilityOfTheNode) {
    // Arrange
    GalerkinTestScene scene;
    shadowScene(&scene);

    // Act: in the umbra, in the penumbra, and with the visible fraction of the links
    const double umbra = shadeAt(&scene, LinkShader::Method::METHOD_D, true, 0.5, 0.45);
    const double penumbra = shadeAt(&scene, LinkShader::Method::METHOD_D, true, 1.5, 0.5);
    const double byLinks = shadeAt(&scene, LinkShader::Method::METHOD_B, true, 0.5, 0.45);
    const double notRecomputed = shadeAt(&scene, LinkShader::Method::METHOD_D, false, 0.5, 0.45);

    // Assert: at x = 1.5 the half x < 0.5 of the light is hidden, the half farther from the point
    EXPECT_DOUBLE_EQ(0.0, umbra);
    EXPECT_GT(penumbra, 0.3 * unoccludedRadiance(1.5, 0.5));
    EXPECT_LT(penumbra, 0.7 * unoccludedRadiance(1.5, 0.5));
    EXPECT_GT(byLinks, 0.0);
    EXPECT_LT(byLinks, unoccludedRadiance(0.5, 0.45));
    EXPECT_DOUBLE_EQ(byLinks, notRecomputed);
}

TEST(LocalMeshTest, aLightThatReceivesNothingShowsItsEmission) {
    // Arrange
    GalerkinTestScene scene;
    shadowScene(&scene);

    // Act
    const LocalMesh *mesh = shaded(&scene, 1, LinkShader::Method::METHOD_B, false);

    // Assert
    const PatchMesh *patch = scene.getMeshes().get(1);
    EXPECT_NEAR(1.0, mesh->radianceAt(patch->getFrame().toPlane(Vector3Dd(0.3, 0.4, 2))).getG(), 1.0e-12);
    delete mesh;
}
