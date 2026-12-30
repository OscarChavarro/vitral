#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/Geometry.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidTestFixtures.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/SolidPair.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/classification/_PolyhedralBoundedSolidInteriorOverlap.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/classification/_PolyhedralBoundedSolidSetNonIntersectingClassifier.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/classification/_PolyhedralBoundedSolidSetOperatorVertexFace.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/classification/_PolyhedralBoundedSolidSetOperatorVertexVertex.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidFaceGeometry.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.h"

/*
The classifiers of the set operations with solids that are empty or have a
face without boundary.
C++ counterpart of Java's `ClassifierDamagedOperandsTest`.
*/
typedef _PolyhedralBoundedSolidSetNonIntersectingClassifier Classifier;

static SolidPtr createBox(double x)
{
    return SolidPtr(PolyhedralBoundedSolidTestFixtures::createBoxSolid(1, 1, 1, x, 0, 0));
}

TEST(ClassifierDamagedOperandsTest, given_anEmptySolid_when_classified_then_everythingIsOutsideOfIt)
{
    // 1. Arrange
    SolidPtr box = createBox(0);
    PolyhedralBoundedSolid empty;
    const java::ArrayList<PolyhedralBoundedSolidFaceGeometry*> noFaces;

    // Action / Assert
    EXPECT_EQ(Geometry::OUTSIDE, Classifier::classifyPointAgainstSolid(&empty, noFaces, Vector3Dd(0, 0, 0)));
    EXPECT_FALSE(Classifier::interiorsOverlap(&empty, box.get()));
    EXPECT_FALSE(Classifier::interiorsOverlap(box.get(), &empty));
    EXPECT_FALSE(_PolyhedralBoundedSolidInteriorOverlap::interiorsOverlap(&empty, box.get()));
    EXPECT_FALSE(_PolyhedralBoundedSolidInteriorOverlap::interiorsOverlap(box.get(), &empty));
}

TEST(ClassifierDamagedOperandsTest, given_aFaceWithoutBoundary_when_aWitnessIsAsked_then_thereIsNone)
{
    // 1. Arrange
    SolidPtr box = createBox(0);
    _PolyhedralBoundedSolidFace* face = box->getPolygonsList().get(0);
    _PolyhedralBoundedSolidHalfEdge* start = face->getBoundariesList().get(0)->getBoundaryStartHalfEdge();
    Vector3Dd witness;

    // Action
    const bool isFoundInTheFace = Classifier::faceInteriorWitness(face, &witness);
    face->getBoundariesList().get(0)->setBoundaryStartHalfEdge(nullptr);
    const bool isFoundWithoutBoundary = Classifier::faceInteriorWitness(face, &witness);
    face->getBoundariesList().get(0)->setBoundaryStartHalfEdge(start);

    // Assert
    EXPECT_TRUE(isFoundInTheFace);
    EXPECT_FALSE(isFoundWithoutBoundary);
    EXPECT_FALSE(Classifier::faceInteriorWitness(nullptr, &witness));
}

TEST(ClassifierDamagedOperandsTest, given_aContact_when_described_then_theTextHasItsTwoParts)
{
    // 1. Arrange
    SolidPtr a = createBox(0);
    SolidPtr b = createBox(1);
    _PolyhedralBoundedSolidSetOperatorVertexVertex vertices;
    _PolyhedralBoundedSolidSetOperatorVertexFace vertexAndFace;
    vertices.setVa(a->getVerticesList().get(0));
    vertices.setVb(b->getVerticesList().get(1));
    vertexAndFace.setV(a->getVerticesList().get(0));
    vertexAndFace.setF(b->getPolygonsList().get(0));

    // Action
    const java::String first = vertices.toString();
    const java::String second = vertexAndFace.toString();

    // Assert
    EXPECT_TRUE(first.contains(vertices.getVa()->toString().c_str()));
    EXPECT_TRUE(first.contains(vertices.getVb()->toString().c_str()));
    EXPECT_TRUE(second.contains(vertexAndFace.getV()->toString().c_str()));
    EXPECT_TRUE(second.contains(vertexAndFace.getF()->toString().c_str()));
}
