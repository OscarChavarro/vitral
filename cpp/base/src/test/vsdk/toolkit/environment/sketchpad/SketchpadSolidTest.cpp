#include <cmath>

#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidModeler.h"
#include "vsdk/toolkit/environment/geometry/volume/Box.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/sketchpad/constraints/SketchpadTransform3D.h"
#include "vsdk/toolkit/environment/sketchpad/interaction/SketchpadDocument.h"
#include "vsdk/toolkit/environment/sketchpad/persistence/SketchpadPersistence.h"
#include "vsdk/toolkit/environment/sketchpad/solids/SketchpadAppelBackend.h"
#include "vsdk/toolkit/environment/sketchpad/solids/SketchpadSolidBuilder.h"
#include "vsdk/toolkit/environment/sketchpad/solids/SketchpadSolidCommands.h"
#include "vsdk/toolkit/environment/sketchpad/solids/SketchpadSolidDrawing.h"
#include "vsdk/toolkit/environment/sketchpad/solids/SketchpadSolidScene.h"
#include "vsdk/toolkit/environment/sketchpad/threeD/SketchpadView3.h"
#include "vsdk/toolkit/io/json/JsonWriter.h"

typedef SketchpadSolidBuilder B;
typedef SketchpadSolidCommands C;
typedef SketchpadEntityKind K;
typedef SketchpadSolidProblem P;

namespace {

/** A document with an empty picture of the space */
class SpaceDocument {
  public:
    SketchpadDocument document;
    int picture;

    SpaceDocument()
    {
        document.setMode(SketchpadMode::VITRAL);
        picture = document.createPicture("space", true).getId();
        EXPECT_TRUE(document.selectPicture(picture).isOk());
    }

    SketchpadModel &model() { return document.getModel(); }
    long count(K::Value kind) { return model().getEntities(picture, kind).size(); }
    void expectValid() { EXPECT_STREQ("", model().validate().c_str()); }
};

/** The points of a cube of side 1, as loops for its faces */
class Cube {
  public:
    SketchpadModel model;
    int picture;
    int points[8];
    java::ArrayList<int> faces;

    Cube()
    {
        picture = model.createPicture("space", true);
        for ( int i = 0; i < 8; i++ ) {
            points[i] = model.addPoint3(picture, i & 1, (i >> 1) & 1, (i >> 2) & 1);
        }
    }

    static const int (*loops())[4]
    {
        static const int LOOPS[6][4] = {{0, 2, 3, 1}, {4, 5, 7, 6}, {0, 1, 5, 4}, {2, 6, 7, 3}, {0, 4, 6, 2},
            {1, 3, 7, 5}};
        return LOOPS;
    }

    int face(int a, int b, int c, int d)
    {
        java::ArrayList<int> loop;
        loop.add(points[a]);
        loop.add(points[b]);
        loop.add(points[c]);
        loop.add(points[d]);
        return model.addFace3(picture, loop);
    }

    void addFaces(int count)
    {
        for ( int i = 0; i < count; i++ ) {
            faces.add(face(loops()[i][0], loops()[i][1], loops()[i][2], loops()[i][3]));
        }
    }

    SketchpadSolidCheck solid(bool correct = false)
    {
        SketchpadSolidCheck check;
        const SketchpadResult result = B::createSolid(model, picture, faces, correct, check);
        EXPECT_EQ(check.isOk(), result.isOk());
        return check;
    }
};

}

TEST(SketchpadSolidTest, given_eachShape_when_created_then_itIsASolidWithSharedPointsAndLines)
{
    // 1. Arrange: points, lines and faces of each one
    static const int EXPECTED[4][3] = {{8, 12, 6}, {12, 18, 8}, {6, 10, 6}, {6, 9, 5}};
    const Vector3Dd base(1, 2, 3);
    for ( int shape = 0; shape < 4; shape++ ) {
        SpaceDocument d;

        // Action
        const SketchpadResult result = shape == 0 ? C::createBox(d.document, base, 1, 2, 3) :
            (shape == 1 ? C::createPrism(d.document, base, 6, 1, 2) :
            (shape == 2 ? C::createPyramid(d.document, base, 5, 1, 2) : C::createWedge(d.document, base, 1, 2, 3)));

        // Assert
        ASSERT_TRUE(result.isOk()) << result.getMessage().c_str();
        d.expectValid();
        EXPECT_EQ(EXPECTED[shape][0], d.count(K::POINT3));
        EXPECT_EQ(EXPECTED[shape][1], d.count(K::LINE3));
        EXPECT_EQ(EXPECTED[shape][2], d.count(K::FACE3));
        EXPECT_EQ(1, d.count(K::SOLID3));
        java::ArrayList<SketchpadSolidCheck> checks;
        EXPECT_TRUE(C::check(d.document, result.getId(), true, checks).isOk());
        EXPECT_TRUE(checks.get(0L).isOk()) << checks.get(0L).getMessage().c_str();
        EXPECT_TRUE(d.document.undo().isOk());
        EXPECT_EQ(0, d.count(K::POINT3));
    }
}

TEST(SketchpadSolidTest, given_chairAndHouse_when_created_then_theirModulesAreConvexAndShareEntities)
{
    // 1. Arrange
    SpaceDocument d;
    java::ArrayList<int> chair;
    java::ArrayList<int> house;

    // Action
    const SketchpadResult first = C::createChair(d.document, Vector3Dd(0, 0, 0), 1.5, 1.6, 1.5, 3.2, chair);
    const long chairPoints = d.count(K::POINT3);
    const SketchpadResult second = C::createHouse(d.document, Vector3Dd(9, 0, 0), 3, 2, 1.5, 2.6, house);

    // Assert: less points than 6 x 8 and than 8 + 6
    ASSERT_TRUE(first.isOk()) << first.getMessage().c_str();
    ASSERT_TRUE(second.isOk()) << second.getMessage().c_str();
    EXPECT_EQ(6, chair.size());
    EXPECT_EQ(2, house.size());
    EXPECT_LT(chairPoints, 48);
    EXPECT_EQ(10, d.count(K::POINT3) - chairPoints);
    java::ArrayList<SketchpadSolidCheck> checks;
    EXPECT_TRUE(C::check(d.document, 0, true, checks).isOk());
    ASSERT_EQ(8, checks.size());
    for ( long i = 0; i < checks.size(); i++ ) {
        EXPECT_TRUE(checks.get(i).isOk()) << checks.get(i).getMessage().c_str();
    }
    d.expectValid();
}

TEST(SketchpadSolidTest, given_badArgumentsOrPlaces_when_created_then_nothingChanges)
{
    // 1. Arrange
    SpaceDocument d;
    java::ArrayList<int> solids;

    // Action and Assert
    EXPECT_EQ(SketchpadResult::INVALID_ARGUMENT, C::createBox(d.document, Vector3Dd(), 1, -1, 1).getCode());
    EXPECT_EQ(SketchpadResult::INVALID_ARGUMENT, C::createPrism(d.document, Vector3Dd(), 2, 1, 1).getCode());
    EXPECT_EQ(SketchpadResult::INVALID_ARGUMENT, C::createBox(d.document, Vector3Dd(NAN, 0, 0), 1, 1, 1).getCode());
    EXPECT_EQ(SketchpadResult::INVALID_ARGUMENT,
        C::createHouse(d.document, Vector3Dd(), 1, 1, 2, 1, solids).getCode());
    EXPECT_EQ(0, d.count(K::POINT3));
    d.document.setMode(SketchpadMode::HISTORICAL_1963);
    EXPECT_EQ(SketchpadResult::NOT_IN_THIS_MODE, C::createBox(d.document, Vector3Dd(), 1, 1, 1).getCode());
    d.document.setMode(SketchpadMode::VITRAL);
    const int flat = d.document.createPicture("flat", false).getId();
    ASSERT_TRUE(d.document.selectPicture(flat).isOk());
    EXPECT_EQ(SketchpadResult::INCOMPATIBLE, C::createBox(d.document, Vector3Dd(), 1, 1, 1).getCode());
}

TEST(SketchpadSolidTest, given_facesOfPoints_when_aFaceIsWrong_then_theReasonIsSaid)
{
    // 1. Arrange
    SpaceDocument d;
    const int a = d.model().addPoint3(d.picture, 0, 0, 0);
    const int b = d.model().addPoint3(d.picture, 1, 0, 0);
    const int c = d.model().addPoint3(d.picture, 1, 1, 0);
    const int e = d.model().addPoint3(d.picture, 0, 1, 0);
    const int up = d.model().addPoint3(d.picture, 0, 1, 0.5);
    const int line = d.model().addPoint3(d.picture, 2, 0, 0);
    const int loops[5][4] = {{a, b, c, e}, {a, b, c, up}, {a, c, b, e}, {a, b, line, 0}, {a, b, 999, 0}};
    const P::Value expected[5] = {P::NONE, P::NON_PLANAR_FACE, P::SELF_INTERSECTION, P::DEGENERATE_FACE,
        P::UNKNOWN_ENTITY};
    for ( int i = 0; i < 5; i++ ) {
        java::ArrayList<int> loop;
        for ( int j = 0; j < 4 && loops[i][j] != 0; j++ ) {
            loop.add(loops[i][j]);
        }
        SketchpadSolidCheck check;

        // Action
        const SketchpadResult result = C::createFace(d.document, loop, check);

        // Assert
        EXPECT_EQ(expected[i], check.getProblem()) << check.getMessage().c_str();
        EXPECT_EQ(i == 0, result.isOk());
        EXPECT_EQ(1, d.count(K::FACE3));
        EXPECT_EQ(4, d.count(K::LINE3));
    }
}

TEST(SketchpadSolidTest, given_closedFaces_when_converted_then_theyAreASolid)
{
    // 1. Arrange
    Cube cube;
    cube.addFaces(6);

    // Action
    const SketchpadSolidCheck check = cube.solid();

    // Assert
    EXPECT_TRUE(check.isOk()) << check.getMessage().c_str();
    EXPECT_EQ(12, cube.model.getEntities(cube.picture, K::LINE3).size());
    EXPECT_STREQ("", cube.model.validate().c_str());
}

TEST(SketchpadSolidTest, given_fiveFacesOfACube_when_converted_then_theBoundaryIsOpen)
{
    // 1. Arrange
    Cube cube;
    cube.addFaces(5);

    // Action
    const SketchpadSolidCheck check = cube.solid();

    // Assert
    EXPECT_EQ(P::OPEN_LOOP, check.getProblem());
    EXPECT_NE(0, check.getPointId());
    EXPECT_NE(0, check.getFaceId());
    EXPECT_FALSE(check.isCorrectable());
    EXPECT_EQ(0, cube.model.getEntities(cube.picture, K::SOLID3).size());
}

TEST(SketchpadSolidTest, given_anEdgeWithThreeFaces_when_converted_then_itIsNotManifold)
{
    // 1. Arrange: a fin between two opposite edges, by the inside
    Cube cube;
    cube.addFaces(6);
    cube.faces.add(cube.face(0, 1, 7, 6));

    // Action and Assert
    EXPECT_EQ(P::NON_MANIFOLD_EDGE, cube.solid().getProblem());
}

TEST(SketchpadSolidTest, given_twoTetrahedraWithACommonPoint_when_converted_then_theVertexIsNotManifold)
{
    // 1. Arrange
    SketchpadModel model;
    const int picture = model.createPicture("space", true);
    int points[7];
    points[0] = model.addPoint3(picture, 0, 0, 0);
    for ( int i = 0; i < 6; i++ ) {
        const double side = i < 3 ? 1.0 : -1.0;
        points[i + 1] = model.addPoint3(picture, i % 3 == 0 ? side : 0, i % 3 == 1 ? side : 0,
            i % 3 == 2 ? side : 0);
    }
    static const int LOOPS[4][3] = {{0, 2, 1}, {0, 3, 2}, {0, 1, 3}, {1, 2, 3}};
    java::ArrayList<int> faces;
    for ( int i = 0; i < 8; i++ ) {
        java::ArrayList<int> loop;
        for ( int j = 0; j < 3; j++ ) {
            const int corner = LOOPS[i % 4][i < 4 ? j : 2 - j];
            loop.add(points[corner == 0 || i < 4 ? corner : corner + 3]);
        }
        faces.add(model.addFace3(picture, loop));
    }
    SketchpadSolidCheck check;

    // Action
    const SketchpadResult result = B::createSolid(model, picture, faces, true, check);

    // Assert
    EXPECT_FALSE(result.isOk());
    EXPECT_EQ(P::NON_MANIFOLD_VERTEX, check.getProblem()) << check.getMessage().c_str();
    EXPECT_EQ(points[0], check.getPointId());
}

TEST(SketchpadSolidTest, given_aFaceThatTurnsWrong_when_correctionIsAccepted_then_theSolidIsMade)
{
    // 1. Arrange
    Cube cube;
    cube.addFaces(5);
    cube.faces.add(cube.face(5, 7, 3, 1));

    // Action
    const SketchpadSolidCheck offered = cube.solid(false);
    const SketchpadSolidCheck corrected = cube.solid(true);

    // Assert
    EXPECT_EQ(P::INCONSISTENT_ORIENTATION, offered.getProblem());
    EXPECT_TRUE(offered.isCorrectable());
    EXPECT_TRUE(corrected.isOk());
    EXPECT_EQ(cube.points[1], cube.model.get(cube.faces.get(5L))->getReference(0));
    EXPECT_STREQ("", cube.model.validate().c_str());
}

TEST(SketchpadSolidTest, given_facesThatLookInside_when_converted_then_allAreTurned)
{
    // 1. Arrange
    Cube cube;
    for ( int i = 0; i < 6; i++ ) {
        const int *loop = Cube::loops()[i];
        cube.faces.add(cube.face(loop[3], loop[2], loop[1], loop[0]));
    }

    // Action
    const SketchpadSolidCheck offered = cube.solid(false);

    // Assert
    EXPECT_EQ(P::INWARD_ORIENTATION, offered.getProblem());
    EXPECT_TRUE(offered.isCorrectable());
    EXPECT_TRUE(cube.solid(true).isOk());
}

TEST(SketchpadSolidTest, given_aFaceOfOtherSolid_when_itMustTurn_then_theOtherSolidKeepsIt)
{
    // 1. Arrange: a second cube on the face x = 1 of the first
    Cube cube;
    cube.addFaces(6);
    ASSERT_TRUE(cube.solid().isOk());
    const int common = cube.faces.get(5L);
    int more[4];
    for ( int i = 0; i < 4; i++ ) {
        more[i] = cube.model.addPoint3(cube.picture, 2, i & 1, i >> 1);
    }
    const int inner[4] = {cube.points[1], cube.points[3], cube.points[5], cube.points[7]};
    static const int SIDES[4][2] = {{0, 1}, {1, 3}, {3, 2}, {2, 0}};
    cube.faces.clear();
    cube.faces.add(common);
    java::ArrayList<int> lid;
    lid.add(more[0]);
    lid.add(more[1]);
    lid.add(more[3]);
    lid.add(more[2]);
    cube.faces.add(cube.model.addFace3(cube.picture, lid));
    for ( int i = 0; i < 4; i++ ) {
        java::ArrayList<int> side;
        side.add(inner[SIDES[i][0]]);
        side.add(inner[SIDES[i][1]]);
        side.add(more[SIDES[i][1]]);
        side.add(more[SIDES[i][0]]);
        cube.faces.add(cube.model.addFace3(cube.picture, side));
    }

    // Action
    const SketchpadSolidCheck check = cube.solid(true);

    // Assert
    ASSERT_TRUE(check.isOk()) << check.getMessage().c_str();
    const java::ArrayList<int> solids = cube.model.getEntities(cube.picture, K::SOLID3);
    ASSERT_EQ(2, solids.size());
    EXPECT_TRUE(B::check(cube.model, solids.get(0L), true).isOk());
    EXPECT_TRUE(B::check(cube.model, solids.get(1L), true).isOk());
    EXPECT_FALSE(cube.model.get(solids.get(1L))->getReferences().contains(common));
    EXPECT_STREQ("", cube.model.validate().c_str());
}

TEST(SketchpadSolidTest, given_aSolidWhosePointsMove_when_checked_then_theProblemIsFound)
{
    // 1. Arrange
    SpaceDocument d;
    java::ArrayList<Vector3Dd> profile;
    static const double CORNERS[6][2] = {{0, 0}, {2, 0}, {2, 1}, {1, 1}, {1, 2}, {0, 2}};
    for ( int i = 0; i < 6; i++ ) {
        profile.add(Vector3Dd(CORNERS[i][0], CORNERS[i][1], 0));
    }
    const int id = B::createPrism(d.model(), d.picture, profile, Vector3Dd(0, 0, 1)).getId();
    ASSERT_NE(0, id);
    const java::ArrayList<int> points = d.model().getEntities(d.picture, K::POINT3);

    // Action and Assert: concave, crossed by itself, and not flat
    EXPECT_TRUE(B::check(d.model(), id, false).isOk());
    EXPECT_EQ(P::NOT_CONVEX, B::check(d.model(), id, true).getProblem());
    for ( long i = 3; i < points.size(); i += 6 ) {
        d.model().get(points.get(i))->setValue(0, -1.0);
    }
    EXPECT_EQ(P::SELF_INTERSECTION, B::check(d.model(), id, false).getProblem());
    for ( long i = 3; i < points.size(); i += 6 ) {
        d.model().get(points.get(i))->setValue(0, 1.0);
    }
    d.model().get(points.get(3L))->setValue(2, 0.5);
    const SketchpadSolidCheck check = B::check(d.model(), id, false);
    EXPECT_EQ(P::NON_PLANAR_FACE, check.getProblem());
    EXPECT_EQ(id, check.getSolidId());
    SketchpadSolidScene scene;
    scene.addPicture(d.model(), d.picture);
    EXPECT_TRUE(scene.getSolids().isEmpty());
    ASSERT_EQ(1, scene.getProblems().size());
    EXPECT_EQ(id, scene.getProblems().get(0).getSolidId());
}

TEST(SketchpadSolidTest, given_aBoxThroughOther_when_theyAreOneSolid_then_theCrossingIsFound)
{
    // 1. Arrange: the faces of two boxes that cross
    SpaceDocument d;
    ASSERT_TRUE(C::createBox(d.document, Vector3Dd(0, 0, 0), 2, 2, 2).isOk());
    ASSERT_TRUE(C::createBox(d.document, Vector3Dd(0.3, 0.4, 0.5), 4, 0.5, 0.5).isOk());
    const java::ArrayList<int> faces = d.model().getEntities(d.picture, K::FACE3);
    SketchpadSolidCheck check;

    // Action
    const SketchpadResult result = C::createSolid(d.document, faces, true, check);

    // Assert
    EXPECT_FALSE(result.isOk());
    EXPECT_EQ(P::SELF_INTERSECTION, check.getProblem());
    EXPECT_EQ(2, d.count(K::SOLID3));
}

TEST(SketchpadSolidTest, given_instancesOfASolid_when_expanded_then_eachOneIsInItsPlace)
{
    // 1. Arrange: a box inside an instance of an instance
    SpaceDocument d;
    ASSERT_TRUE(C::createBox(d.document, Vector3Dd(0, 0, 0), 1, 1, 1).isOk());
    const int middle = d.model().createPicture("middle", true);
    const int outer = d.model().createPicture("outer", true);
    const double inner[7] = {1, 0, 0, 0, 0, 1.5707963267948966, 0};
    const double twice[7] = {0, 0, 5, 0, 0, 0, std::log(2.0)};
    d.model().addInstance3(middle, d.picture, inner);
    d.model().addInstance3(middle, middle, inner);
    const int instance = d.model().addInstance3(outer, middle, twice);
    SketchpadSolidScene scene;

    // Action: the picture that shows itself does not go on for ever
    scene.addPicture(d.model(), outer);

    // Assert
    ASSERT_EQ(1, scene.getSolids().size());
    const SketchpadPolyhedron &solid = scene.getSolids().get(0);
    EXPECT_EQ(instance, solid.getInstanceId());
    EXPECT_NEAR(2.0 * std::sqrt(3.0), solid.getScale(), 1e-9);
    // (-0.5, -0.5, 0) turns to (0.5, -0.5, 0), goes to (1.5, -0.5, 0), and doubles
    bool found = false;
    for ( long i = 0; i < solid.getPositions().size(); i++ ) {
        found = found || solid.getPositions().get(i).distance(Vector3Dd(3, -1, 5)) < 1e-9;
    }
    EXPECT_TRUE(found);
}

TEST(SketchpadSolidTest, given_aBooleanResultWithAHole_when_imported_then_itIsExternalAndItsSeamsAreNotDrawn)
{
    // 1. Arrange: a plate with a square hole; two of its faces have a ring
    SpaceDocument d;
    PolyhedralBoundedSolid *plate = Box(4, 4, 1).exportToPolyhedralBoundedSolid();
    PolyhedralBoundedSolid *bar = Box(1, 1, 3).exportToPolyhedralBoundedSolid();
    PolyhedralBoundedSolid *result = PolyhedralBoundedSolidModeler::setOp(plate, bar,
        PolyhedralBoundedSolidModeler::SUBTRACT);
    ASSERT_NE(nullptr, result);

    // Action
    const SketchpadResult imported = C::importSolid(d.document, result);

    // Assert
    ASSERT_TRUE(imported.isOk()) << imported.getMessage().c_str();
    d.expectValid();
    EXPECT_EQ(16, d.count(K::POINT3));
    EXPECT_EQ(24, d.count(K::LINE3));
    EXPECT_GT(d.count(K::FACE3), 10);
    const int limit = d.model().getIdLimit();
    for ( int id = 1; id < limit; id++ ) {
        const SketchpadEntity *entityRef = d.model().get(id);
        EXPECT_TRUE(entityRef == nullptr || entityRef->getPictureId() != d.picture || entityRef->isExternal());
    }
    SketchpadSolidScene scene;
    scene.addPicture(d.model(), d.picture);
    SketchpadAppelBackend backend;
    SketchpadSolidDrawing drawing;
    SketchpadView3 view(SketchpadView3::TOP);
    drawing.build(scene, view, backend, false);
    EXPECT_EQ(8, drawing.getSegments().size());
    d.document.setMode(SketchpadMode::SYNTHESIS_1963);
    EXPECT_EQ(SketchpadResult::NOT_IN_THIS_MODE, C::importSolid(d.document, result).getCode());
    delete result;
    delete bar;
    delete plate;
}

TEST(SketchpadSolidTest, given_solids_when_savedAndLoaded_then_theyAreTheSame)
{
    // 1. Arrange
    SpaceDocument d;
    java::ArrayList<int> solids;
    ASSERT_TRUE(C::createHouse(d.document, Vector3Dd(0, 0, 0), 3, 2, 1.5, 2.6, solids).isOk());
    PolyhedralBoundedSolid *box = Box(1, 1, 1).exportToPolyhedralBoundedSolid();
    const int external = C::importSolid(d.document, box).getId();
    delete box;

    // Action
    const jackson::databind::JsonNode tree = SketchpadPersistence::writeModel(d.model());
    SketchpadModel loaded;
    const SketchpadResult result = SketchpadPersistence::readModel(tree, loaded);

    // Assert
    ASSERT_TRUE(result.isOk()) << result.getMessage().c_str();
    EXPECT_STREQ(JsonWriter::toString(tree).c_str(),
        JsonWriter::toString(SketchpadPersistence::writeModel(loaded)).c_str());
    EXPECT_TRUE(loaded.get(external)->isExternal());
    EXPECT_FALSE(loaded.get(solids.get(0L))->isExternal());
    EXPECT_TRUE(B::check(loaded, solids.get(1L), true).isOk());
}
