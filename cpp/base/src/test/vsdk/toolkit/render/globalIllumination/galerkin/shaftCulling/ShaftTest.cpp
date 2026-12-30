#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/GalerkinTestScene.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/shaftCulling/GalerkinCandidateList.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/shaftCulling/GalerkinRayExclusions.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/shaftCulling/Shaft.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/shaftCulling/ShaftCullStrategy.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/shaftCulling/ShaftPolygon.h"

/**
What a shaft between two polygons keeps of the faces of a scene, against
faces known to be inside, across or outside the prism between two squares.
*/
namespace {

const double EPSILON = 1.0e-6;

/** The unit square at height z; up tells the side of its normal */
void
square(ShaftPolygon *polygon, double z, bool up) {
    Vector3Dd vertices[4] = {Vector3Dd(0, 0, z), Vector3Dd(1, 0, z), Vector3Dd(1, 1, z), Vector3Dd(0, 1, z)};
    if ( !up ) {
        const Vector3Dd swapped = vertices[1];
        vertices[1] = vertices[3];
        vertices[3] = swapped;
    }
    polygon->setPlane(Vector3Dd(0, 0, up ? 1 : -1), up ? -z : z);
    polygon->setVertices(vertices, 4);
}

/** The number of faces that the culling of all the faces of the scene, in one node, keeps */
int
facesKept(GalerkinTestScene *scene, Shaft *shaft) {
    scene->groupFaces(scene->getFaces().getNumberOfFaces());
    GalerkinCandidateList world;
    GalerkinCandidateList culled;
    world.addNode(scene->getGeometries().getClusterRoot());
    shaft->doCulling(&world, &culled, ShaftCullStrategy::ALWAYS_OPEN, EPSILON);
    int kept = 0;
    for ( int i = 0; i < culled.size(); i++ ) {
        kept += culled.isFaceSet(i) ? culled.getNumberOfFaces(i) : scene->getGeometries().getNumberOfItems(culled.getNode(i));
    }
    return kept;
}

} // namespace

TEST(ShaftTest, theShaftOfTwoSquaresIsTheirPrismWhateverTheirSides) {
    // Arrange
    const Vector3Dd offsets[5] = {
        Vector3Dd(0.4, 0.4, 0.5), Vector3Dd(0.9, 0.4, 0.5), Vector3Dd(1.2, 0.4, 0.5), Vector3Dd(0.4, 0.4, 1.5),
        Vector3Dd(-0.5, -0.5, 0.5)};
    const int expected[5] = {1, 1, 0, 0, 0};
    for ( int sides = 0; sides < 4; sides++ ) {
        for ( int i = 0; i < 5; i++ ) {
            GalerkinTestScene scene;
            scene.addFloor(offsets[i].x(), offsets[i].y(), offsets[i].z(), 0.2, 0.5, 0);
            Shaft shaft(&scene.getFaces(), &scene.getGeometries());
            ShaftPolygon bottom;
            ShaftPolygon top;
            square(&bottom, 0, sides % 2 == 0);
            square(&top, 1, sides / 2 == 0);

            // Act
            shaft.constructFromPolygonToPolygon(&bottom, &top, EPSILON);

            // Assert
            EXPECT_EQ(expected[i], facesKept(&scene, &shaft));
            EXPECT_FALSE(shaft.isCut());
        }
    }
}

TEST(ShaftTest, aFaceAcrossTheWholeShaftCutsIt) {
    // Arrange: a large square between the two
    GalerkinTestScene scene;
    scene.addFloor(-2, -2, 0.5, 5, 0.5, 0);
    Shaft shaft(&scene.getFaces(), &scene.getGeometries());
    ShaftPolygon bottom;
    ShaftPolygon top;
    square(&bottom, 0, true);
    square(&top, 1, false);
    shaft.constructFromPolygonToPolygon(&bottom, &top, EPSILON);

    // Act
    const int kept = facesKept(&scene, &shaft);

    // Assert
    EXPECT_EQ(1, kept);
    EXPECT_TRUE(shaft.isCut());
}

TEST(ShaftTest, aFaceIsKeptWhenOnlyItsEdgesEnterTheShaft) {
    // Arrange: a strip across the shaft, and a triangle whose box enters the shaft but not itself
    GalerkinTestScene strip;
    GalerkinTestScene corner;
    strip.addRectangle(Vector3Dd(-1, 0.4, 0.5), Vector3Dd(3, 0, 0), Vector3Dd(0, 0.2, 0), 0.5, 0);
    corner.addTriangle(Vector3Dd(2.5, 0, 0.5), Vector3Dd(2.5, 2.5, 0.5), Vector3Dd(0, 2.5, 0.5), 0.5, 0);
    Shaft stripShaft(&strip.getFaces(), &strip.getGeometries());
    Shaft cornerShaft(&corner.getFaces(), &corner.getGeometries());
    ShaftPolygon bottom;
    ShaftPolygon top;
    square(&bottom, 0, true);
    square(&top, 1, false);
    stripShaft.constructFromPolygonToPolygon(&bottom, &top, EPSILON);
    cornerShaft.constructFromPolygonToPolygon(&bottom, &top, EPSILON);

    // Act / Assert
    EXPECT_EQ(1, facesKept(&strip, &stripShaft));
    EXPECT_FALSE(stripShaft.isCut());
    EXPECT_EQ(0, facesKept(&corner, &cornerShaft));
    EXPECT_FALSE(cornerShaft.isCut());
}

TEST(ShaftTest, theOmittedFacesAreNotKept) {
    // Arrange
    GalerkinTestScene scene;
    for ( int i = 1; i < 4; i++ ) {
        scene.addFloor(0.4, 0.4, 0.25 * i, 0.2, 0.5, 0);
    }
    Shaft shaft(&scene.getFaces(), &scene.getGeometries());
    ShaftPolygon bottom;
    ShaftPolygon top;
    square(&bottom, 0, true);
    square(&top, 1, false);
    shaft.constructFromPolygonToPolygon(&bottom, &top, EPSILON);

    // Act
    shaft.setShaftOmit(0);
    shaft.setShaftOmit(2);

    // Assert
    EXPECT_EQ(1, facesKept(&scene, &shaft));
}

TEST(ShaftTest, aShaftPolygonHasAtMostFourVertices) {
    Logger::setWithSystemExit(false); // A fatal error throws
    // Arrange
    ShaftPolygon polygon;
    Vector3Dd vertices[5] = {
        Vector3Dd(0, 0, 0), Vector3Dd(1, 0, 0), Vector3Dd(1, 1, 0), Vector3Dd(0, 1, 0), Vector3Dd(-1, 0, 0)};

    // Act / Assert
    EXPECT_EQ(4, ShaftPolygon::getMaximumVertices());
    EXPECT_ANY_THROW(polygon.setVertices(vertices, 5));
    polygon.setVertices(vertices, 3);
    EXPECT_EQ(3, polygon.getNumberOfVertices());
    EXPECT_DOUBLE_EQ(1.0, polygon.getBounds().extent(0));
    Logger::setWithSystemExit(true);
}

TEST(ShaftTest, exclusionsWithoutFacesExcludeNothing) {
    // Arrange / Act
    const GalerkinRayExclusions none;
    const GalerkinRayExclusions some(3, 4, -1, -1, 7, 10, 12, -1, 0, -1);

    // Assert
    for ( int i = 0; i < 20; i++ ) {
        EXPECT_FALSE(none.excludesFace(i));
        EXPECT_FALSE(none.excludesNode(i));
        EXPECT_TRUE(some.excludesFace(i) == (i == 3 || i == 4 || (i >= 10 && i <= 12)));
        EXPECT_TRUE(some.excludesNode(i) == (i == 7));
    }
}
