#include <gtest/gtest.h>
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidTestFixtures.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidVolumeOracle.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/SolidPair.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/_PolyhedralBoundedSolidOperator.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidValidationEngine.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.h"

/*
The services that the splitter and the set operations share.
C++ counterpart of Java's `_PolyhedralBoundedSolidOperatorTest`.
*/
namespace {

/** Gives the tests the services that the operators inherit */
class OperatorServices : public _PolyhedralBoundedSolidOperator
{
  public:
    using _PolyhedralBoundedSolidOperator::cleanup;
    using _PolyhedralBoundedSolidOperator::movefac;
};

}

// movefac moves the face and the ones that it reaches; cleanup lists their
// edges and vertices
TEST(_PolyhedralBoundedSolidOperatorTest, given_aFaceOfABox_when_moved_then_theWholeShellIsInTheOtherSolid)
{
    // 1. Arrange
    SolidPtr source(PolyhedralBoundedSolidTestFixtures::createBoxSolid(1, 2, 3, 0, 0, 0));
    SolidPtr target(new PolyhedralBoundedSolid());

    // Action
    OperatorServices::movefac(source->getPolygonsList().get(0), target.get());
    OperatorServices::cleanup(target.get());

    // Assert
    EXPECT_EQ(0, source->getPolygonsList().size());
    EXPECT_EQ(6, target->getPolygonsList().size());
    EXPECT_EQ(12, target->getEdgesList().size());
    EXPECT_EQ(8, target->getVerticesList().size());
    EXPECT_TRUE(PolyhedralBoundedSolidValidationEngine::validateStrict(target.get()));
    EXPECT_NEAR(6, PolyhedralBoundedSolidVolumeOracle::solidVolume(target.get()), 1e-9);
    source->unlistNodesOwnedBy(target.get());
}

TEST(_PolyhedralBoundedSolidOperatorTest, given_aDamagedFace_when_moved_then_itStaysInItsSolid)
{
    // 1. Arrange
    SolidPtr source(PolyhedralBoundedSolidTestFixtures::createBoxSolid(1, 2, 3, 0, 0, 0));
    SolidPtr target(new PolyhedralBoundedSolid());
    _PolyhedralBoundedSolidFace* face = source->getPolygonsList().get(0);
    _PolyhedralBoundedSolidLoop* loop = face->getBoundariesList().get(0);
    _PolyhedralBoundedSolidHalfEdge* start = loop->getBoundaryStartHalfEdge();
    _PolyhedralBoundedSolidEdge* edge = start->getParentEdge();

    // Action
    OperatorServices::movefac(nullptr, target.get());
    loop->setBoundaryStartHalfEdge(nullptr);
    OperatorServices::movefac(face, target.get());
    loop->setBoundaryStartHalfEdge(start);
    start->setParentEdge(nullptr);
    OperatorServices::movefac(face, target.get());
    start->setParentEdge(edge);

    // Assert
    EXPECT_EQ(0, target->getPolygonsList().size());
    EXPECT_EQ(6, source->getPolygonsList().size());
    EXPECT_EQ(source.get(), face->getParentSolid());
}
