#include <cmath>
#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/element/PlanarFace.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/delaunay/DelaunayTriangulator.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/GalerkinTestScene.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/clustering/ClusterNode.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/geometry/PatchFrame.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonClippers/planarPolygonClipper/PlanarPolygonClipper.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/hierarchy/PatchMesh.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/hierarchy/TriangleElement.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/hierarchy/TriangleSplitter.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/reconstruction/LocalMesh.h"

/**
The element tree of one patch: its root triangles and what they inherit from
the face.
*/

TEST(PatchMeshTest, aTriangleHasOneRootThatEmitsItsEmittanceOverPi) {
    // Arrange
    GalerkinTestScene scene;
    scene.addTriangle(Vector3Dd(0, 0, 0), Vector3Dd(3, 0, 0), Vector3Dd(0, 4, 0), 0.25, M_PI);
    int nextId[1] = {5};

    // Act
    PatchMesh mesh(scene.getFaces(), 0, 9, 2, nextId);

    // Assert
    EXPECT_EQ(1, mesh.getNumberOfRoots());
    EXPECT_EQ(6, nextId[0]);
    EXPECT_EQ(5, mesh.getRoot(0)->getId());
    EXPECT_NEAR(6.0, mesh.getRoot(0)->getArea(), 1.0e-12);
    EXPECT_NEAR(5.0, mesh.getSize(), 1.0e-12);
    EXPECT_NEAR(5.0e-7, mesh.getLengthTolerance(), 1.0e-15);
    EXPECT_NEAR(1.0, mesh.getSelfEmittedRadiance().getR(), 1.0e-12);
    EXPECT_NEAR(1.0, mesh.getRoot(0)->getRadiance().getG(), 1.0e-12);
    EXPECT_DOUBLE_EQ(0.25, mesh.getReflectance().getB());
    EXPECT_EQ(0, mesh.getFaceIndex());
    EXPECT_EQ(-1, mesh.getTwinFaceIndex());
    EXPECT_EQ(9, mesh.getMaterialId());
    EXPECT_EQ(2, mesh.getIndex());
    EXPECT_EQ(3, mesh.getOutline().size());
    EXPECT_NEAR(12.0, PlanarPolygonClipper::doubleSignedArea(mesh.getOutline()), 1.0e-9);
    EXPECT_EQ(3, mesh.getFace().getNumberOfVertices());
}

TEST(PatchMeshTest, aQuadrilateralIsCutAlongItsShorterDiagonal) {
    // Arrange: a rhombus along x, and the same one along y
    const Vector3Dd wide[4] = {Vector3Dd(-2, 0, 0), Vector3Dd(0, -1, 0), Vector3Dd(2, 0, 0), Vector3Dd(0, 1, 0)};
    const Vector3Dd tall[4] = {Vector3Dd(-1, 0, 0), Vector3Dd(0, -2, 0), Vector3Dd(1, 0, 0), Vector3Dd(0, 2, 0)};
    GalerkinTestScene scene;
    scene.add(PlanarFace(4, wide), 0.5, 0);
    scene.add(PlanarFace(4, tall), 0.5, 0);

    // Act
    scene.buildMeshes();

    // Assert: two triangles of area 2 whose longest side is never the long diagonal
    for ( int m = 0; m < 2; m++ ) {
        const PatchMesh *mesh = scene.getMeshes().get(m);
        ASSERT_EQ(2, mesh->getNumberOfRoots());
        EXPECT_NEAR(4.0, mesh->getSize(), 1.0e-12);
        for ( int r = 0; r < 2; r++ ) {
            const TriangleElement *root = mesh->getRoot(r);
            EXPECT_NEAR(2.0, root->getArea(), 1.0e-12);
            for ( int i = 0; i < 3; i++ ) {
                EXPECT_LT(root->getSpaceVertex(i).distance(root->getSpaceVertex((i + 1) % 3)), 2.5);
            }
        }
        EXPECT_DOUBLE_EQ(0.0, mesh->getSelfEmittedRadiance().getR());
    }
}

TEST(PatchMeshTest, leafAtFallsBackToTheNearestLeafAndThenToTheFirst) {
    // Arrange
    GalerkinTestScene scene;
    scene.addFloor(0, 0, 0, 1, 0.5, 0);
    scene.buildMeshes();
    PatchMesh *mesh = scene.getMeshes().get(0);
    int nextId[1] = {10};
    TriangleSplitter::split(mesh->getRoot(0), nextId, 0.0, 1.0e-9);
    const double slightlyOut = 1.0 + 100.0 * mesh->getFace().getTolerance();
    const PatchFrame &frame = mesh->getFrame();

    // Act
    const TriangleElement *inside = mesh->leafAt(frame.toPlane(Vector3Dd(0.8, 0.3, 0)));
    const TriangleElement *rounded = mesh->leafAt(frame.toPlane(Vector3Dd(0.3, slightlyOut, 0)));
    const TriangleElement *outside = mesh->leafAt(frame.toPlane(Vector3Dd(50, 50, 0)));

    // Assert
    EXPECT_TRUE(inside->isLeaf());
    EXPECT_TRUE(inside->contains(frame.toPlane(Vector3Dd(0.8, 0.3, 0)), 1.0e-9));
    EXPECT_TRUE(rounded->isLeaf());
    EXPECT_TRUE(rounded->contains(frame.toPlane(Vector3Dd(0.3, 0.999, 0)), 1.0e-2));
    EXPECT_TRUE(outside->isLeaf());
}

TEST(PatchMeshTest, theStateOfTheMeshIsWhatWasSet) {
    // Arrange
    GalerkinTestScene scene;
    scene.addFloor(0, 0, 0, 1, 0.5, 0);
    scene.buildMeshes();
    PatchMesh *mesh = scene.getMeshes().get(0);
    ClusterNode node;
    const DelaunayTriangulator triangulator;

    // Act
    mesh->setSourceLevel(2);
    mesh->setDirectlyLit(true);
    mesh->setSourcePolygonIndex(4);
    mesh->setClusterNode(&node);
    mesh->setLocalMesh(new LocalMesh(mesh, triangulator));

    // Assert
    EXPECT_EQ(2, mesh->getSourceLevel());
    EXPECT_TRUE(mesh->isDirectlyLit());
    EXPECT_EQ(4, mesh->getSourcePolygonIndex());
    EXPECT_TRUE(mesh->getClusterNode() == &node);
    EXPECT_TRUE(mesh->getLocalMesh() == mesh->getLocalMeshForUpdate());
    mesh->setLocalMesh(nullptr);
    EXPECT_TRUE(mesh->getLocalMesh() == nullptr);
}
