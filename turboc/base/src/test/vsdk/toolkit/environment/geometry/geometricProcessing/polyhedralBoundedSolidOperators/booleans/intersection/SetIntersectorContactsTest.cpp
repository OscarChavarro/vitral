#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/CellSolid.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidVolumeOracle.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/intersection/_PolyhedralBoundedSolidSetIntersector.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidNumericPolicy.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.h"

/*
Contacts found by the generate stage ([MANT1988] Sec. 15.3): a vertex has
one contact at most, and both solids have the same position there.
C++ counterpart of Java's `SetIntersectorContactsTest`.
*/
typedef _PolyhedralBoundedSolidSetIntersector Intersector;

/** Runs the generation as the set operator prepares it. */
class GenerationFixture : public _PolyhedralBoundedSolidOperator
{
public:
    static Intersector::GenerationResult generate(PolyhedralBoundedSolid* a,
        PolyhedralBoundedSolid* b)
    {
        PolyhedralBoundedSolidNumericPolicy::ToleranceContext context =
            PolyhedralBoundedSolidNumericPolicy::forSolids(a, b);
        setNumericContext(&context);
        setIdNamespace(NULL);
        return Intersector::setOpGenerate(a, b, 1.0);
    }
};

static void addOnce(ArrayList<_PolyhedralBoundedSolidVertex*>& vertices,
    _PolyhedralBoundedSolidVertex* v)
{
    EXPECT_FALSE(vertices.contains(v));
    vertices.add(v);
}

static void expectContacts(const CellSolid& a, const CellSolid& b,
    double displacement, long vertexVertex, long vertexOfAOnFace,
    long vertexOfBOnFace)
{
    // 1. Arrange
    PolyhedralBoundedSolid* solidA = a.toSolid(Matrix4x4d());
    PolyhedralBoundedSolid* solidB = b.toSolid(
        PolyhedralBoundedSolidVolumeOracle::translation(displacement,
            -0.5 * displacement, 0.3 * displacement));
    ArrayList<_PolyhedralBoundedSolidVertex*> vertices;
    long i;

    // Action
    Intersector::GenerationResult found =
        GenerationFixture::generate(solidA, solidB);

    // Assert
    EXPECT_EQ(vertexVertex, (long)found.sonvv().size());
    EXPECT_EQ(vertexOfAOnFace, (long)found.sonva().size());
    EXPECT_EQ(vertexOfBOnFace, (long)found.sonvb().size());
    for ( i = 0; i < (long)found.sonvv().size(); i++ ) {
        _PolyhedralBoundedSolidVertex* va = found.sonvv().get(i).getVa();
        _PolyhedralBoundedSolidVertex* vb = found.sonvv().get(i).getVb();
        addOnce(vertices, va);
        addOnce(vertices, vb);
        EXPECT_EQ(va->getPosition().x(), vb->getPosition().x());
        EXPECT_EQ(va->getPosition().y(), vb->getPosition().y());
        EXPECT_EQ(va->getPosition().z(), vb->getPosition().z());
    }
    for ( i = 0; i < (long)found.sonva().size(); i++ ) {
        addOnce(vertices, found.sonva().get(i).getV());
    }
    for ( i = 0; i < (long)found.sonvb().size(); i++ ) {
        addOnce(vertices, found.sonvb().get(i).getV());
    }
    delete solidA;
    delete solidB;
}

TEST(SetIntersectorContactsTest, EqualCubesOnlyTheirVerticesTouch)
{
    CellSolid cube = CellSolid::ofBox(0, 0, 0, 1, 1, 1);

    expectContacts(cube, cube, 0.0, 8, 0, 0);
    expectContacts(cube, cube, 1.0e-5, 8, 0, 0);
}

TEST(SetIntersectorContactsTest, CubeOnTheCornerOfAnotherEdgesCrossOnce)
{
    CellSolid below = CellSolid::ofBox(0, 0, 0, 2, 2, 1);
    CellSolid above = CellSolid::ofBox(1, 1, 1, 3, 3, 2);

    // The two crossings of the edges, and a corner of each one inside the
    // face of the other
    expectContacts(below, above, 0.0, 2, 1, 1);
    expectContacts(below, above, 1.0e-5, 2, 1, 1);
}

TEST(SetIntersectorContactsTest, CrossedBarsEdgesPierceFaces)
{
    expectContacts(CellSolid::ofBox(1, 1, 0, 2, 2, 4),
        CellSolid::ofBox(0, 0, 1, 4, 4, 2), 0.0, 0, 8, 0);
}

VITRAL_TEST_MAIN()
