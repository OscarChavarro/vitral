#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidMeshConstructions.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidValidationEngine.h"

/*
Elements of a solid that are near each other without touching, and elements
that do touch: what the strict validation must tell apart ([MANT1988] Sec.
15.2, criterion 3).
C++ counterpart of Java's `PolyhedralBoundedSolidStrictContactsTest`.
*/
typedef ArrayList<ArrayList<int> > FaceList;

static void addFace(FaceList& faces, int count, const int* vertices)
{
    ArrayList<int> face;
    int i;

    for ( i = 0; i < count; i++ ) {
        face.add(vertices[i]);
    }
    faces.add(face);
}

static BOOLEAN isStrictlyValid(const ArrayList<Vector3Dd>& positions,
    const FaceList& faces)
{
    PolyhedralBoundedSolid* solid = PolyhedralBoundedSolidMeshConstructions
        ::createFromPolygonMesh(positions, faces);
    BOOLEAN valid =
        PolyhedralBoundedSolidValidationEngine::validateStrict(solid);

    delete solid;
    return valid;
}

/**
Wedge of unit length whose thick end has the given height. Seen from above,
the two edges of that end are one on the other.
*/
static BOOLEAN isWedgeValid(double height)
{
    static const int bottom[4] = { 0, 3, 2, 1 };
    static const int top[4] = { 0, 4, 5, 3 };
    static const int end[4] = { 1, 2, 5, 4 };
    static const int left[3] = { 0, 1, 4 };
    static const int right[3] = { 3, 5, 2 };
    ArrayList<Vector3Dd> positions;
    FaceList faces;

    positions.add(Vector3Dd(0, 0, 0));
    positions.add(Vector3Dd(1, 0, 0));
    positions.add(Vector3Dd(1, 1, 0));
    positions.add(Vector3Dd(0, 1, 0));
    positions.add(Vector3Dd(1, -0.2, height));
    positions.add(Vector3Dd(1, 1.2, height));
    addFace(faces, 4, bottom);
    addFace(faces, 4, top);
    addFace(faces, 4, end);
    addFace(faces, 3, left);
    addFace(faces, 3, right);
    return isStrictlyValid(positions, faces);
}

/** Prism over a square with a notch that ends near the opposite side. */
static BOOLEAN isNotchedPrismValid(double remaining)
{
    enum { n = 7 };
    double profile[n][2] = { {0, 0}, {1, 0}, {1, 1}, {0.6, 1},
        {0.5, 0}, {0.4, 1}, {0, 1} };
    ArrayList<Vector3Dd> positions;
    FaceList faces;
    int bottom[n];
    int top[n];
    int i;

    profile[4][1] = remaining;
    for ( i = 0; i < 2 * n; i++ ) {
        positions.add(Vector3Dd(profile[i % n][0], profile[i % n][1],
            i < n ? 0 : 1));
    }
    for ( i = 0; i < n; i++ ) {
        int side[4];
        side[0] = i;
        side[1] = (i + 1) % n;
        side[2] = n + (i + 1) % n;
        side[3] = n + i;
        addFace(faces, 4, side);
        bottom[i] = n - 1 - i;
        top[i] = n + i;
    }
    addFace(faces, n, bottom);
    addFace(faces, n, top);
    return isStrictlyValid(positions, faces);
}

TEST(PolyhedralBoundedSolidStrictContactsTest, WedgeOfASmallAngleItsSidesAreNotTakenForCoplanar)
{
    // Action and Assert
    EXPECT_TRUE(isWedgeValid(0.5));
    EXPECT_TRUE(isWedgeValid(0.005));
}

TEST(PolyhedralBoundedSolidStrictContactsTest, NotchThatReachesTheOppositeSideIsRejected)
{
    // Action and Assert
    EXPECT_TRUE(isNotchedPrismValid(0.2));
    EXPECT_TRUE(isNotchedPrismValid(1.0e-3));
    EXPECT_FALSE(isNotchedPrismValid(0.0));
    EXPECT_FALSE(isNotchedPrismValid(-0.1));
}

VITRAL_TEST_MAIN()
