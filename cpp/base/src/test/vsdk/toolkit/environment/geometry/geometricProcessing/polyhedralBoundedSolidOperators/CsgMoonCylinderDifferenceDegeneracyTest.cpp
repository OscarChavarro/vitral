#include <map>
#include <set>
#include <gtest/gtest.h>
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/SolidPair.h"
#include "vsdk/toolkit/environment/geometry/volume/Cone.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidValidationEngine.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.h"

/*
A moon is the difference of two equal cylinders, the second one displaced: the
result has no degenerate topology whatever the divisions of both.
C++ counterpart of Java's `CsgMoonCylinderDifferenceDegeneracyTest`.
*/
namespace {

typedef _PolyhedralBoundedSolidEdge Edge;
typedef _PolyhedralBoundedSolidFace Face;
typedef _PolyhedralBoundedSolidHalfEdge HalfEdge;
typedef _PolyhedralBoundedSolidLoop Loop;
typedef _PolyhedralBoundedSolidVertex Vertex;
typedef PolyhedralBoundedSolidValidationEngine Engine;

const double RADIUS = 0.15;
const double HEIGHT = 0.5;
const double TOLERANCE = 1.0e-9;

struct Divisions {
    int aRadial;
    int aHeight;
    int bRadial;
    int bHeight;
};

void PrintTo(const Divisions& d, std::ostream* out)
{
    *out << "A(" << d.aRadial << "," << d.aHeight << ") - B(" << d.bRadial
         << "," << d.bHeight << ")";
}

const Divisions VARIANTS[] = {
    // Same radial and height; A(30,1) - B(30,1) is the kurlander baseline
    { 16, 1, 16, 1 }, { 30, 1, 30, 1 }, { 24, 8, 24, 8 }, { 30, 8, 30, 8 },
    // Same radial, one taller discretization
    { 16, 1, 16, 8 }, { 16, 8, 16, 1 }, { 30, 1, 30, 8 }, { 30, 8, 30, 1 },
    // Different radial, same height
    { 24, 1, 16, 1 }, { 16, 1, 24, 1 }, { 30, 1, 24, 1 }, { 24, 1, 30, 1 },
    { 36, 1, 30, 1 }, { 30, 1, 36, 1 },
    // Different radial and height
    { 12, 4, 16, 8 }, { 16, 8, 12, 4 }, { 30, 8, 24, 4 }, { 24, 4, 30, 8 },
    { 8, 2, 12, 3 }, { 12, 3, 8, 2 }
};

SolidPtr createCylinder(int radialDivisions, int heightDivisions)
{
    SolidPtr cylinder(Cone(RADIUS, RADIUS, HEIGHT)
        .exportToPolyhedralBoundedSolid(radialDivisions, heightDivisions));
    EXPECT_TRUE(Engine::validateIntermediate(cylinder.get(), false));
    return cylinder;
}

SolidPtr createMoon(const Divisions& d)
{
    SolidPtr a = createCylinder(d.aRadial, d.aHeight);
    SolidPtr b = createCylinder(d.bRadial, d.bHeight);
    PolyhedralBoundedSolidModeler::applyTransformation(b.get(),
        Matrix4x4d().translation(0.11, 0.0, 0.06));
    return SolidPtr(PolyhedralBoundedSolidModeler::setOp(a.get(), b.get(),
        PolyhedralBoundedSolidModeler::SUBTRACT, false, true, false));
}

bool samePosition(const Vertex* first, const Vertex* second)
{
    return first->getPosition().subtract(second->getPosition()).length() <= TOLERANCE;
}

void auditVertices(const SolidPtr& solid)
{
    std::set<int> ids;
    int n = solid->getVerticesList().size();
    for ( int i = 0; i < n; i++ ) {
        Vertex* vertex = solid->getVerticesList().get(i);
        ASSERT_NE(nullptr, vertex);
        EXPECT_TRUE(ids.insert(vertex->getId()).second)
            << "vertex id " << vertex->getId() << " is repeated";
        ASSERT_NE(nullptr, vertex->getEmanatingHalfEdge()) << "vertex " << vertex->getId();
        EXPECT_EQ(vertex, vertex->getEmanatingHalfEdge()->getStartingVertex())
            << "vertex " << vertex->getId();
        for ( int j = i + 1; j < n; j++ ) {
            EXPECT_FALSE(samePosition(vertex, solid->getVerticesList().get(j)))
                << "vertices " << vertex->getId() << " and "
                << solid->getVerticesList().get(j)->getId();
        }
    }
}

void auditEdges(const SolidPtr& solid)
{
    std::set<int> ids;
    for ( int i = 0; i < solid->getEdgesList().size(); i++ ) {
        Edge* edge = solid->getEdgesList().get(i);
        ASSERT_NE(nullptr, edge);
        EXPECT_TRUE(ids.insert(edge->getId()).second)
            << "edge id " << edge->getId() << " is repeated";
        ASSERT_NE(nullptr, edge->getRightHalf()) << "edge " << edge->getId();
        ASSERT_NE(nullptr, edge->getLeftHalf()) << "edge " << edge->getId();
        EXPECT_EQ(edge, edge->getRightHalf()->getParentEdge());
        EXPECT_EQ(edge, edge->getLeftHalf()->getParentEdge());
        ASSERT_NE(nullptr, edge->getRightHalf()->getStartingVertex());
        ASSERT_NE(nullptr, edge->getLeftHalf()->getStartingVertex());
        EXPECT_FALSE(samePosition(edge->getRightHalf()->getStartingVertex(),
            edge->getLeftHalf()->getStartingVertex()))
            << "edge " << edge->getId() << " has no length";
    }
}

void auditVertexValence(const SolidPtr& solid)
{
    std::map<Vertex*, int> edgeValence;
    std::map<Vertex*, int> outgoingHalfEdges;
    for ( int i = 0; i < solid->getEdgesList().size(); i++ ) {
        edgeValence[solid->getEdgesList().get(i)->getRightHalf()->getStartingVertex()]++;
        edgeValence[solid->getEdgesList().get(i)->getLeftHalf()->getStartingVertex()]++;
    }
    for ( int i = 0; i < solid->getPolygonsList().size(); i++ ) {
        Face* face = solid->getPolygonsList().get(i);
        for ( int j = 0; j < face->getBoundariesList().size(); j++ ) {
            Loop* loop = face->getBoundariesList().get(j);
            for ( int k = 0; k < loop->getHalfEdgesList().size(); k++ ) {
                outgoingHalfEdges[loop->getHalfEdgesList().get(k)->getStartingVertex()]++;
            }
        }
    }
    for ( int i = 0; i < solid->getVerticesList().size(); i++ ) {
        Vertex* vertex = solid->getVerticesList().get(i);
        EXPECT_GE(edgeValence[vertex], 3) << "vertex " << vertex->getId();
        EXPECT_EQ(edgeValence[vertex], outgoingHalfEdges[vertex])
            << "vertex " << vertex->getId();
    }
}

double loopAreaMagnitude(Loop* loop)
{
    Vector3Dd normal;
    for ( int i = 0; i < loop->getHalfEdgesList().size(); i++ ) {
        HalfEdge* halfEdge = loop->getHalfEdgesList().get(i);
        Vector3Dd p = halfEdge->getStartingVertex()->getPosition();
        Vector3Dd q = halfEdge->next()->getStartingVertex()->getPosition();
        normal = normal.add(Vector3Dd(
            (p.y() - q.y()) * (p.z() + q.z()),
            (p.z() - q.z()) * (p.x() + q.x()),
            (p.x() - q.x()) * (p.y() + q.y())));
    }
    return normal.length();
}

void auditHalfEdge(Loop* loop, HalfEdge* halfEdge)
{
    ASSERT_NE(nullptr, halfEdge);
    SCOPED_TRACE(::testing::Message() << "half-edge " << halfEdge->getId());
    EXPECT_EQ(loop, halfEdge->getParentLoop());
    ASSERT_NE(nullptr, halfEdge->getParentEdge());
    ASSERT_NE(nullptr, halfEdge->getStartingVertex());
    ASSERT_NE(nullptr, halfEdge->next());
    EXPECT_NE(nullptr, halfEdge->previous());
    HalfEdge* mirror = halfEdge->mirrorHalfEdge();
    ASSERT_NE(nullptr, mirror);
    EXPECT_EQ(halfEdge, mirror->mirrorHalfEdge());
    EXPECT_FALSE(samePosition(halfEdge->getStartingVertex(),
        halfEdge->next()->getStartingVertex())) << "it has no length";
}

void auditFacesAndLoops(const SolidPtr& solid)
{
    std::set<int> ids;
    for ( int i = 0; i < solid->getPolygonsList().size(); i++ ) {
        Face* face = solid->getPolygonsList().get(i);
        ASSERT_NE(nullptr, face);
        SCOPED_TRACE(::testing::Message() << "face " << face->getId());
        EXPECT_TRUE(ids.insert(face->getId()).second) << "its id is repeated";
        EXPECT_GT(face->getBoundariesList().size(), 0);
        java::ArrayList<Vertex*> vertices;
        for ( int j = 0; j < face->getBoundariesList().size(); j++ ) {
            SCOPED_TRACE(::testing::Message() << "loop " << j);
            Loop* loop = face->getBoundariesList().get(j);
            ASSERT_NE(nullptr, loop);
            EXPECT_EQ(face, loop->getParentFace());
            EXPECT_NE(nullptr, loop->getBoundaryStartHalfEdge());
            EXPECT_GE(loop->getHalfEdgesList().size(), 3);
            for ( int k = 0; k < loop->getHalfEdgesList().size(); k++ ) {
                ASSERT_NO_FATAL_FAILURE(
                    auditHalfEdge(loop, loop->getHalfEdgesList().get(k)));
                vertices.add(loop->getHalfEdgesList().get(k)->getStartingVertex());
            }
            EXPECT_GT(loopAreaMagnitude(loop), TOLERANCE);
        }
        // Neither a loop nor the whole face passes twice by one position
        for ( int j = 0; j < (int)vertices.size(); j++ ) {
            for ( int k = j + 1; k < (int)vertices.size(); k++ ) {
                EXPECT_FALSE(samePosition(vertices.get(j), vertices.get(k)))
                    << "vertices " << vertices.get(j)->getId() << " and "
                    << vertices.get(k)->getId();
            }
        }
    }
}

}

class CsgMoonCylinderDifferenceDegeneracyTest
    : public ::testing::TestWithParam<Divisions>
{
};

TEST_P(CsgMoonCylinderDifferenceDegeneracyTest, given_offsetCylindersWithResolutionVariants_when_subtracting_then_moonHasNoDegenerateTopology)
{
    // Action
    SolidPtr moon = createMoon(GetParam());

    // Assert
    ASSERT_NE(nullptr, moon);
    EXPECT_GT(moon->getVerticesList().size(), 0);
    EXPECT_GT(moon->getEdgesList().size(), 0);
    EXPECT_GT(moon->getPolygonsList().size(), 0);
    EXPECT_TRUE(Engine::validateIntermediate(moon.get(), false));
    EXPECT_TRUE(Engine::validateStrict(moon.get()));
    ASSERT_NO_FATAL_FAILURE(auditVertices(moon));
    ASSERT_NO_FATAL_FAILURE(auditEdges(moon));
    auditVertexValence(moon);
    auditFacesAndLoops(moon);
}

INSTANTIATE_TEST_SUITE_P(Resolutions, CsgMoonCylinderDifferenceDegeneracyTest,
    ::testing::ValuesIn(VARIANTS));
