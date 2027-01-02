#include <algorithm>
#include <initializer_list>
#include <memory>
#include <string>
#include <gtest/gtest.h>
#include "java/util/Random.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidModeler.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidEulerConstructions.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/skin/SolidSkin.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/skin/SolidSkinGridPatchBuilder.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/skin/SolidSkinLargestPatchBuilder.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/skin/SolidSkinValidator.h"

typedef std::unique_ptr<PolyhedralBoundedSolid> SolidPointer;
typedef java::ArrayList<SolidSurfaceClaim> Claims;
typedef java::ArrayList<SolidSkinPatch> Patches;

static const double TOLERANCE = 1.0e-5;
static const int FUZZ_COUNT = 150;

static java::ArrayList<Vector3Dd> polygon(double height, std::initializer_list<double> outline) {
    java::ArrayList<Vector3Dd> points;
    for ( const double *value = outline.begin(); value != outline.end(); value += 2 ) {
        points.add(Vector3Dd(value[0], value[1], height));
    }
    return points;
}

/* A prism of points `x, y, x, y...` */
static SolidPointer prism(double bottom, double top, std::initializer_list<double> outline) {
    return SolidPointer(PolyhedralBoundedSolidEulerConstructions::createExtrudedLamina(polygon(bottom, outline),
        top - bottom));
}

static SolidPointer box(double x0, double y0, double z0, double x1, double y1, double z1) {
    return prism(z0, z1, {x0, y0, x1, y0, x1, y1, x0, y1});
}

static SolidPointer subtract(const SolidPointer &first, const SolidPointer &second) {
    return SolidPointer(PolyhedralBoundedSolidModeler::setOp(first.get(), second.get(),
        PolyhedralBoundedSolidModeler::SUBTRACT));
}

static SolidSurfaceClaim top(int slot, int order, std::initializer_list<double> outline) {
    return SolidSurfaceClaim(polygon(1.0, outline), slot, order);
}

/* One slot for all the sides of a solid: what is not claimed by another */
static Claims withAllFaces(const SolidPointer &solid, int slot, std::initializer_list<SolidSurfaceClaim> others = {}) {
    Claims claims;
    for ( const SolidSurfaceClaim &other : others ) {
        claims.add(other);
    }
    const SolidSkin whole(*solid, Claims(), TOLERANCE);
    for ( long i = 0; i < whole.getFaces().size(); i++ ) {
        const SolidSkinFace &face = whole.getFaces().get(i);
        java::ArrayList<Vector3Dd> outline;
        for ( long j = 0; j < face.getContours().get(0).size(); j++ ) {
            outline.add(face.getPlane().unproject(face.getContours().get(0).get(j)));
        }
        claims.add(SolidSurfaceClaim(outline, slot, 100));
    }
    return claims;
}

static const SolidSkinFace &topFace(const SolidSkin &skin) {
    long i = 0;
    while ( skin.getFaces().get(i).getPlane().getNormal().z() <= 0.9 ) {
        i++;
    }
    return skin.getFaces().get(i);
}

static double areaOf(const SolidSkin &skin, int slot) {
    double sum = 0.0;
    for ( long i = 0; i < skin.getFaces().size(); i++ ) {
        const java::ArrayList<SolidSkinRegion> &regions = skin.getFaces().get(i).getRegions();
        for ( long j = 0; j < regions.size(); j++ ) {
            sum += regions.get(j).getSlot() == slot ? regions.get(j).getArea() : 0.0;
        }
    }
    return sum;
}

static Patches patchesOf(const SolidSkin &skin, const SolidSkinPatchBuilder &builder, int slot) {
    const Patches all = builder.build(skin);
    Patches patches;
    for ( long i = 0; i < all.size(); i++ ) {
        if ( all.get(i).getSlot() == slot ) {
            patches.add(all.get(i));
        }
    }
    return patches;
}

static std::string problemsOf(const SolidSkin &skin, const Patches &patches, bool isMatched) {
    const java::ArrayList<java::String> problems = SolidSkinValidator::validate(skin, patches, isMatched);
    std::string text;
    for ( long i = 0; i < problems.size(); i++ ) {
        text += std::string(problems.get(i).c_str()) + "\n";
    }
    return text;
}

static void check(const SolidSkin &skin) {
    EXPECT_EQ(problemsOf(skin, SolidSkinGridPatchBuilder(0.0, 0.0, 0.0).build(skin), true), "");
    EXPECT_EQ(problemsOf(skin, SolidSkinGridPatchBuilder(1.0, 2.0, 0.25).build(skin), true), "");
    EXPECT_EQ(problemsOf(skin, SolidSkinLargestPatchBuilder().build(skin), false), "");
}

TEST(SolidSkinTest, given_claimsOverAFace_when_skinned_then_theLowestOrderWinsAndLargeOnesAreCut) {
    const SolidPointer solid = box(0, 0, 0, 4, 2, 1);

    const SolidSkin skin(*solid, withAllFaces(solid, 0, {top(1, 2, {-5, -5, 2, -5, 2, 9, -5, 9}),
        top(2, 1, {1, 0.5, 3, 0.5, 3, 1.5, 1, 1.5})}), TOLERANCE);

    EXPECT_NEAR(areaOf(skin, 1), 3.0, 1.0e-9);
    EXPECT_NEAR(areaOf(skin, 2), 2.0, 1.0e-9);
    EXPECT_NEAR(areaOf(skin, 0), 3.0 + 8.0 + 12.0, 1.0e-9);
    check(skin);
}

TEST(SolidSkinTest, given_aFaceWithItsHoleFirst_when_skinned_then_itStillLooksToItsSide) {
    const SolidPointer solid = subtract(box(0, 0, 0, 4, 4, 1), box(1, 1, 0.5, 3, 3, 2));
    for ( int i = 0; i < solid->getPolygonsList().size(); i++ ) {
        _PolyhedralBoundedSolidFace *face = solid->getPolygonsList().get(i);
        if ( face->getBoundariesList().size() == 2 ) {
            _PolyhedralBoundedSolidLoop *first = face->getBoundariesList().get(0);
            face->getBoundariesList().remove(0);
            face->getBoundariesList().add(first);
        }
    }
    Claims claims;
    claims.add(top(1, 1, {0, 0, 4, 0, 4, 4, 0, 4}));

    const SolidSkin skin(*solid, claims, TOLERANCE);

    EXPECT_NEAR(areaOf(skin, 1), 12.0, 1.0e-9);
}

TEST(SolidSkinTest, given_aClaimThatLooksToTheOtherSide_when_skinned_then_takesNothing) {
    const SolidPointer solid = box(0, 0, 0, 4, 2, 1);

    const SolidSkin skin(*solid, withAllFaces(solid, 0, {top(1, 1, {0, 0, 0, 2, 4, 2, 4, 0})}), TOLERANCE);

    EXPECT_EQ(areaOf(skin, 1), 0.0);
}

TEST(SolidSkinTest, given_aPlaceWithoutClaim_when_validated_then_isReportedWithItsPlace) {
    const SolidPointer solid = box(0, 0, 0, 4, 2, 1);
    const Claims all = withAllFaces(solid, 0);
    Claims claims;
    for ( long i = 0; i < all.size(); i++ ) {
        if ( all.get(i).getNormal().z() <= 0.9 ) {
            claims.add(all.get(i));
        }
    }
    claims.add(top(1, 0, {0, 0, 3, 0, 3, 2, 0, 2}));

    const SolidSkin skin(*solid, claims, TOLERANCE);

    EXPECT_NEAR(areaOf(skin, SolidSkin::UNCLAIMED), 2.0, 1.0e-9);
    const java::ArrayList<java::String> problems =
        SolidSkinValidator::validate(skin, SolidSkinGridPatchBuilder(0.0, 0.0, 0.0).build(skin), true);
    ASSERT_EQ(problems.size(), 1);
    EXPECT_TRUE(problems.get(0).contains("nothing claims 2.0"));
    EXPECT_TRUE(problems.get(0).contains("1.0)"));
}

TEST(SolidSkinTest, given_aClaimWithAHole_when_skinned_then_theHoleIsOfAnother) {
    const SolidPointer solid = box(0, 0, 0, 4, 4, 1);
    SolidSurfaceClaim ring = top(1, 1, {0, 0, 4, 0, 4, 4, 0, 4});
    ring.addHole(polygon(1.0, {1, 1, 3, 1, 3, 3, 1, 3}));

    const SolidSkin skin(*solid, withAllFaces(solid, 0, {ring}), TOLERANCE);

    EXPECT_NEAR(areaOf(skin, 1), 12.0, 1.0e-9);
    // A ring has 4 convex parts, and no fewer
    EXPECT_EQ(patchesOf(skin, SolidSkinLargestPatchBuilder(), 1).size(), 4);
    check(skin);
}

TEST(SolidSkinTest, given_twoRegionsSideBySide_when_divided_then_theCornersOfOneAreInTheOther) {
    // The corner of the small one is in the middle of the side of the large one
    const SolidPointer solid = box(0, 0, 0, 4, 2, 1);
    const SolidSkin skin(*solid, withAllFaces(solid, 0, {top(1, 1, {0, 0, 2, 0, 2, 2, 0, 2}),
        top(2, 2, {2, 0, 4, 0, 4, 0.5, 2, 0.5})}), TOLERANCE);

    const Patches patches = patchesOf(skin, SolidSkinGridPatchBuilder(0.0, 0.0, 0.0), 1);

    ASSERT_EQ(patches.size(), 2);
    for ( long i = 0; i < patches.size(); i++ ) {
        bool isFound = false;
        for ( long j = 0; j < patches.get(i).getCorners().size(); j++ ) {
            isFound = isFound || patches.get(i).getCorners().get(j).distance(Vector3Dd(2, 0.5, 1)) < TOLERANCE;
        }
        EXPECT_TRUE(isFound);
    }
}

TEST(SolidSkinTest, given_sizesAndProportions_when_divided_then_noPatchGoesOver) {
    const SolidPointer solid = box(0, 0, 0, 7, 0.3, 1);
    const SolidSkin skin(*solid, withAllFaces(solid, 0), TOLERANCE);

    const Patches patches = SolidSkinGridPatchBuilder(1.5, 4.0, 0.1).build(skin);

    for ( long i = 0; i < patches.size(); i++ ) {
        const java::ArrayList<Vector3Dd> &corners = patches.get(i).getCorners();
        const double side1 = corners.get(0).distance(corners.get(1));
        const double side2 = corners.get(1).distance(corners.get(2));
        EXPECT_LE(std::max(side1, side2), 1.5 + 1.0e-9);
        EXPECT_LE(std::max(side1, side2)/std::min(side1, side2), 4.0 + 1.0e-5);
    }
}

TEST(SolidSkinTest, given_wrongPatches_when_validated_then_eachProblemIsReported) {
    // 1. Arrange: a top of 2 x 2 rectangles
    const SolidPointer solid = box(0, 0, 0, 2, 2, 1);
    const SolidSkin skin(*solid, withAllFaces(solid, 0), TOLERANCE);
    Patches valid = SolidSkinGridPatchBuilder(1.0, 0.0, 0.0).build(skin);
    long place = 0;
    while ( valid.get(place).getNormal().z() <= 0.9 ) {
        place++;
    }
    const SolidSkinPatch patch = valid.get(place);
    const Vector3Dd moves[] = {Vector3Dd(0, 0, 0.1), Vector3Dd(0.5, 0, 0), Vector3Dd(-9, 0, 0)};
    const char *const problems[] = {"out of the plane", "the same place", "goes out of its region"};

    for ( int i = 0; i < 3; i++ ) {
        // Action
        java::ArrayList<Vector3Dd> corners;
        for ( long j = 0; j < patch.getCorners().size(); j++ ) {
            corners.add(patch.getCorners().get(j).add(moves[i]));
        }
        Patches wrong = valid;
        wrong.set(place, SolidSkinPatch(0, patch.getFace(), patch.getRegion(), patch.getNormal(), corners));

        // Assert
        EXPECT_NE(problemsOf(skin, wrong, true).find(problems[i]), std::string::npos) << problems[i];
    }
    valid.remove(place);
    const java::ArrayList<java::String> problem = SolidSkinValidator::validate(skin, valid, true);
    ASSERT_EQ(problem.size(), 1);
    EXPECT_TRUE(problem.get(0).contains("m2"));
}

TEST(SolidSkinTest, given_twoLinesVeryNear_when_divided_then_theProportionDoesNotFillTheRegion) {
    const SolidPointer solid = box(0, 0, 0, 4, 4, 1);
    const SolidSkin skin(*solid, withAllFaces(solid, 0, {top(1, 1, {0, 0, 2, 0, 2, 4, 0, 4}),
        top(2, 2, {2, 1, 3, 1, 3, 2, 2, 2}), top(3, 3, {2, 2.001, 3, 2.001, 3, 3, 2, 3})}), TOLERANCE);

    // 2 m in parts of 0.25 m, and its height of 4 m has 4 lines inside
    EXPECT_LT(patchesOf(skin, SolidSkinGridPatchBuilder(0.0, 4.0, 0.25), 1).size(), 8*20);
}

TEST(SolidSkinTest, given_slotsOfOneGroup_when_grouped_then_theirRegionsAreJoined) {
    const SolidPointer solid = box(0, 0, 0, 4, 2, 1);
    const SolidSkin skin(*solid, withAllFaces(solid, 0, {top(1, 1, {0, 0, 2, 0, 2, 2, 0, 2}),
        top(2, 2, {2, 0, 4, 0, 4, 2, 2, 2})}), TOLERANCE);
    java::ArrayList<int> groups;
    groups.add(0);
    groups.add(1);
    groups.add(1);

    const SolidSkin grouped = skin.grouped(groups);

    EXPECT_EQ(topFace(skin).getRegions().size(), 2);
    EXPECT_EQ(topFace(grouped).getRegions().size(), 1);
    EXPECT_EQ(patchesOf(grouped, SolidSkinLargestPatchBuilder(), 1).size(), 1);
    check(grouped);
}

TEST(SolidSkinTest, given_aTurnedSolid_when_divided_then_itsRectanglesAreTurnedToo) {
    const SolidPointer solid = prism(0, 1, {0, 0, 4, 3, 1, 7, -3, 4});
    const SolidSkin skin(*solid, withAllFaces(solid, 0), TOLERANCE);

    const Patches patches = SolidSkinGridPatchBuilder(1.0, 4.0, 0.1).build(skin);

    for ( long i = 0; i < patches.size(); i++ ) {
        EXPECT_EQ(patches.get(i).getCorners().size(), 4);
    }
    check(skin);
}

TEST(SolidSkinTest, given_randomSolidsAndClaims_when_divided_then_theSkinIsValid) {
    java::Random random(20270101);
    long holes = 0;
    for ( int i = 0; i < FUZZ_COUNT; i++ ) {
        // 1. Arrange: cuts that do not touch make holes, and others make steps
        SolidPointer solid = box(0, 0, 0, 10, 10, 1);
        const bool isSlanted = i % 3 == 0;
        for ( int j = 0; j < 4; j++ ) {
            const double x = 0.25 + 0.5*random.nextInt(18);
            const double y = 2.5*j + 0.5*random.nextInt(2) + 0.25;
            const double width = 0.5 + 0.5*random.nextInt(4);
            const double slant = isSlanted ? 0.3*random.nextInt(3) : 0.0;
            solid = subtract(solid, prism(-1, 2,
                {x, y, x + width, y, x + width + slant, y + 1.5, x + slant, y + 1.5}));
        }
        Claims claims = withAllFaces(solid, 0);
        const int count = 1 + random.nextInt(5);
        for ( int j = 1; j <= count; j++ ) {
            const double x = 0.25*random.nextInt(36);
            const double y = 0.25*random.nextInt(36);
            const double slant = isSlanted ? random.nextDouble() : 0.0;
            const double width = 0.5 + random.nextInt(8);
            const double depth = 0.5 + random.nextInt(8);
            claims.add(top(j, j, {x, y, x + width, y + slant, x + width, y + depth + slant, x, y + depth}));
        }

        // Action
        const SolidSkin skin(*solid, claims, TOLERANCE);

        // Assert
        holes += topFace(skin).getContours().size() - 1;
        check(skin);
    }
    EXPECT_GT(holes, FUZZ_COUNT);
}
