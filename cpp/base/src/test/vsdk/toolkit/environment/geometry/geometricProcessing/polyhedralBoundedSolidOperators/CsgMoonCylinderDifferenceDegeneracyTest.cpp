#include <map>
#include <set>
#include <gtest/gtest.h>
#include "vsdk/toolkit/common/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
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
    return first->position.subtract(second->position).length() <= TOLERANCE;
}

void auditVertices(const SolidPtr& solid)
{
    std::set<int> ids;
    int n = solid->getVerticesList().size();
    for ( int i = 0; i < n; i++ ) {
        Vertex* vertex = solid->getVerticesList().get(i);
        ASSERT_NE(nullptr, vertex);
        EXPECT_TRUE(ids.insert(vertex->id).second)
            << "vertex id " << vertex->id << " is repeated";
        ASSERT_NE(nullptr, vertex->emanatingHalfEdge) << "vertex " << vertex->id;
        EXPECT_EQ(vertex, vertex->emanatingHalfEdge->startingVertex)
            << "vertex " << vertex->id;
        for ( int j = i + 1; j < n; j++ ) {
            EXPECT_FALSE(samePosition(vertex, solid->getVerticesList().get(j)))
                << "vertices " << vertex->id << " and "
                << solid->getVerticesList().get(j)->id;
        }
    }
}

void auditEdges(const SolidPtr& solid)
{
    std::set<int> ids;
    for ( int i = 0; i < solid->getEdgesList().size(); i++ ) {
        Edge* edge = solid->getEdgesList().get(i);
        ASSERT_NE(nullptr, edge);
        EXPECT_TRUE(ids.insert(edge->id).second)
            << "edge id " << edge->id << " is repeated";
        ASSERT_NE(nullptr, edge->rightHalf) << "edge " << edge->id;
        ASSERT_NE(nullptr, edge->leftHalf) << "edge " << edge->id;
        EXPECT_EQ(edge, edge->rightHalf->parentEdge);
        EXPECT_EQ(edge, edge->leftHalf->parentEdge);
        ASSERT_NE(nullptr, edge->rightHalf->startingVertex);
        ASSERT_NE(nullptr, edge->leftHalf->startingVertex);
        EXPECT_FALSE(samePosition(edge->rightHalf->startingVertex,
            edge->leftHalf->startingVertex))
            << "edge " << edge->id << " has no length";
    }
}

void auditVertexValence(const SolidPtr& solid)
{
    std::map<Vertex*, int> edgeValence;
    std::map<Vertex*, int> outgoingHalfEdges;
    for ( int i = 0; i < solid->getEdgesList().size(); i++ ) {
        edgeValence[solid->getEdgesList().get(i)->rightHalf->startingVertex]++;
        edgeValence[solid->getEdgesList().get(i)->leftHalf->startingVertex]++;
    }
    for ( int i = 0; i < solid->getPolygonsList().size(); i++ ) {
        Face* face = solid->getPolygonsList().get(i);
        for ( int j = 0; j < face->boundariesList.size(); j++ ) {
            Loop* loop = face->boundariesList.get(j);
            for ( int k = 0; k < loop->halfEdgesList.size(); k++ ) {
                outgoingHalfEdges[loop->halfEdgesList.get(k)->startingVertex]++;
            }
        }
    }
    for ( int i = 0; i < solid->getVerticesList().size(); i++ ) {
        Vertex* vertex = solid->getVerticesList().get(i);
        EXPECT_GE(edgeValence[vertex], 3) << "vertex " << vertex->id;
        EXPECT_EQ(edgeValence[vertex], outgoingHalfEdges[vertex])
            << "vertex " << vertex->id;
    }
}

double loopAreaMagnitude(Loop* loop)
{
    Vector3Dd normal;
    for ( int i = 0; i < loop->halfEdgesList.size(); i++ ) {
        HalfEdge* halfEdge = loop->halfEdgesList.get(i);
        Vector3Dd p = halfEdge->startingVertex->position;
        Vector3Dd q = halfEdge->next()->startingVertex->position;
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
    SCOPED_TRACE(::testing::Message() << "half-edge " << halfEdge->id);
    EXPECT_EQ(loop, halfEdge->parentLoop);
    ASSERT_NE(nullptr, halfEdge->parentEdge);
    ASSERT_NE(nullptr, halfEdge->startingVertex);
    ASSERT_NE(nullptr, halfEdge->next());
    EXPECT_NE(nullptr, halfEdge->previous());
    HalfEdge* mirror = halfEdge->mirrorHalfEdge();
    ASSERT_NE(nullptr, mirror);
    EXPECT_EQ(halfEdge, mirror->mirrorHalfEdge());
    EXPECT_FALSE(samePosition(halfEdge->startingVertex,
        halfEdge->next()->startingVertex)) << "it has no length";
}

void auditFacesAndLoops(const SolidPtr& solid)
{
    std::set<int> ids;
    for ( int i = 0; i < solid->getPolygonsList().size(); i++ ) {
        Face* face = solid->getPolygonsList().get(i);
        ASSERT_NE(nullptr, face);
        SCOPED_TRACE(::testing::Message() << "face " << face->id);
        EXPECT_TRUE(ids.insert(face->id).second) << "its id is repeated";
        EXPECT_GT(face->boundariesList.size(), 0);
        java::ArrayList<Vertex*> vertices;
        for ( int j = 0; j < face->boundariesList.size(); j++ ) {
            SCOPED_TRACE(::testing::Message() << "loop " << j);
            Loop* loop = face->boundariesList.get(j);
            ASSERT_NE(nullptr, loop);
            EXPECT_EQ(face, loop->parentFace);
            EXPECT_NE(nullptr, loop->boundaryStartHalfEdge);
            EXPECT_GE(loop->halfEdgesList.size(), 3);
            for ( int k = 0; k < loop->halfEdgesList.size(); k++ ) {
                ASSERT_NO_FATAL_FAILURE(
                    auditHalfEdge(loop, loop->halfEdgesList.get(k)));
                vertices.add(loop->halfEdgesList.get(k)->startingVertex);
            }
            EXPECT_GT(loopAreaMagnitude(loop), TOLERANCE);
        }
        // Neither a loop nor the whole face passes twice by one position
        for ( int j = 0; j < (int)vertices.size(); j++ ) {
            for ( int k = j + 1; k < (int)vertices.size(); k++ ) {
                EXPECT_FALSE(samePosition(vertices.get(j), vertices.get(k)))
                    << "vertices " << vertices.get(j)->id << " and "
                    << vertices.get(k)->id;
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
