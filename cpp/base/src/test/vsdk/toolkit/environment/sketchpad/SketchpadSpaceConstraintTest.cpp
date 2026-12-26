#include "SketchpadTestSpace.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/sketchpad/constraints/SketchpadConstraintCatalog.h"

typedef SketchpadConstraintType T;
typedef SketchpadEntityKind K;

TEST(SketchpadSpaceConstraintTest, given_eachType_when_created_then_itsRelationIsTrue)
{
    for ( int type = T::FIXED_DISTANCE3; type <= T::AXIS_ALIGNED3; type++ ) {
        for ( int variation = 0; variation < SketchpadConstraintCatalog::get(type).variationCount; variation++ ) {
            // 1. Arrange: nothing special is true
            SketchpadTestSpace s;
            const int a = s.point(0.1, 0.2, 0.3);
            const int b = s.point(1.4, 0.7, -0.5);
            const int c = s.point(-0.8, 1.1, 0.9);
            const int d = s.point(0.3, -1.3, 1.6);
            const int count = SketchpadConstraintCatalog::getReferenceCount(type);
            const double before = s.at(a).distance(s.at(b));

            // Action
            const int id = s.constrain(type, variation, a, b, count > 2 ? c : 0, count > 3 ? d : 0);
            if ( type == T::FIXED_DISTANCE3 ) {
                s.commands.moveEntity(b, Vector3Dd(3, 1, 1));
            }

            // Assert
            const char *name = SketchpadConstraintCatalog::get(type).nameRef;
            EXPECT_EQ(SketchpadSolveReport::SATISFIED, s.document.getReport().getStatus()) << name << variation;
            EXPECT_LE(s.error(id), 1e-8) << name << variation;
            const Vector3Dd ab = s.at(b).subtract(s.at(a));
            const Vector3Dd cd = s.at(d).subtract(s.at(c));
            const Vector3Dd ac = s.at(c).subtract(s.at(a));
            EXPECT_GT(ab.length(), 0.1) << name;
            switch ( type ) {
              case T::FIXED_DISTANCE3:
                EXPECT_NEAR(before, ab.length(), 1e-7);
                break;
              case T::EQUAL_LENGTH3:
                EXPECT_NEAR(ab.length(), cd.length(), 1e-7);
                break;
              case T::POINT_ON_LINE3:
                EXPECT_NEAR(0, ab.crossProduct(ac).length(), 1e-7);
                break;
              case T::POINT_ON_PLANE3:
                EXPECT_NEAR(0, ab.crossProduct(ac).dotProduct(s.at(d).subtract(s.at(a))), 1e-7);
                break;
              case T::PARALLEL_OR_PERPENDICULAR3:
                EXPECT_NEAR(0, variation == 0 ? ab.crossProduct(cd).length() : ab.dotProduct(cd), 1e-7);
                break;
              case T::AXIS_ALIGNED3:
                EXPECT_NEAR(0, ab.component(variation), 1e-9);
                break;
              default:
                FAIL() << name;
            }
        }
    }
}

TEST(SketchpadSpaceConstraintTest, given_scalarDistance_when_eitherSideChanges_then_theOtherFollows)
{
    SketchpadTestSpace s;
    const int a = s.point(0, 0, 0);
    const int b = s.point(1, 2, 2);
    const int scalar = s.commands.createDistance(a, b).getId();
    EXPECT_NEAR(3, s.model().get(scalar)->getValue(0), 1e-12);
    s.document.setFixed(a, true);

    s.commands.moveEntity(b, Vector3Dd(2, 4, 4));
    EXPECT_NEAR(6, s.model().get(scalar)->getValue(0), 1e-9);
    s.document.setScalar(scalar, 1.5);

    EXPECT_NEAR(1.5, s.at(b).length(), 1e-9);
    s.expectAt(a, 0, 0, 0);
}

TEST(SketchpadSpaceConstraintTest, given_nestedInstances_when_theInnerMasterChanges_then_thePointsFollow)
{
    // 1. Arrange: an arm; an elbow of two arms; and a drawing with two elbows
    SketchpadTestSpace s;
    const int origin = s.point(0, 0, 0);
    const int tip = s.point(1, 0, 0);
    s.line(origin, tip);
    s.document.setAttacher(origin, true);
    s.document.setAttacher(tip, true);
    const int elbow = s.document.createPicture("elbow", true).getId();
    s.document.selectPicture(elbow);
    s.commands.createInstance(s.picture, Vector3Dd(0, 0, 0), 1.0, Vector3Dd(0, 0, 0));
    s.commands.createInstance(s.picture, Vector3Dd(1, 0, 0), 1.0, Vector3Dd(0, 0, 1.5707963267948966));
    const java::ArrayList<int> joints = s.model().getEntities(elbow, K::POINT3);
    ASSERT_EQ(4, joints.size());
    s.expectAt(joints.get(3), 1, 1, 0);
    ASSERT_TRUE(s.document.mergeEntities(joints.get(1), joints.get(2)).isOk());
    s.document.setAttacher(joints.get(0), true);
    s.document.setAttacher(joints.get(3), true);
    const int top = s.document.createPicture("top", true).getId();
    s.document.selectPicture(top);
    const int first = s.commands.createInstance(elbow, Vector3Dd(0, 0, 2), 2.0, Vector3Dd(0, 0, 0)).getId();
    s.commands.createInstance(elbow, Vector3Dd(5, 5, 5), 1.0, Vector3Dd(1.0, 0, 0));
    const java::ArrayList<int> ends = s.model().getEntities(top, K::POINT3);
    ASSERT_EQ(4, ends.size());
    s.expectAt(ends.get(1), 2, 2, 2);

    // Action: the arm is longer
    s.document.selectPicture(s.picture);
    s.commands.moveEntity(tip, Vector3Dd(1, 0, 0.5));
    s.document.selectPicture(top);

    // Assert: at the two levels, with the relations satisfied
    EXPECT_EQ(SketchpadSolveReport::SATISFIED, s.document.getReport().getStatus());
    const java::ArrayList<int> relations = s.model().getEntities(top, K::CONSTRAINT);
    ASSERT_EQ(4, relations.size());
    for ( long i = 0; i < relations.size(); i++ ) {
        EXPECT_LE(s.error(relations.get(i)), 1e-8);
    }
    const java::ArrayList<int> inner = s.model().getEntities(elbow, K::CONSTRAINT);
    for ( long i = 0; i < inner.size(); i++ ) {
        EXPECT_LE(s.error(inner.get(i)), 1e-8);
    }
    // The figure of the first elbow, twice as large
    const double size = std::exp(s.model().get(first)->getValue(6));
    EXPECT_NEAR(size * s.at(joints.get(0)).distance(s.at(joints.get(3))), s.at(ends.get(0)).distance(s.at(ends.get(1))),
        1e-8);

    // Action: joined by the points
    ASSERT_TRUE(s.document.mergeEntities(ends.get(1), ends.get(2)).isOk());
    EXPECT_LE(s.document.getReport().getMaximumResidual(), 1e-8);
    s.expectValid();
}

TEST(SketchpadSpaceConstraintTest, given_solveOff_when_anInstanceMoves_then_itsPointsGoWithIt)
{
    SketchpadTestSpace s;
    const int tip = s.point(1, 0, 0);
    s.document.setAttacher(tip, true);
    s.document.selectPicture(s.document.createPicture("host", true).getId());
    s.document.setSolving(false);
    const int instance = s.commands.createInstance(s.picture, Vector3Dd(0, 0, 0), 1.0, Vector3Dd(0, 0, 0)).getId();
    const int host = s.model().getEntities(s.document.getCurrentPictureId(), K::POINT3).get(0);

    s.commands.moveEntity(instance, Vector3Dd(1, 2, 3));

    s.expectAt(host, 2, 2, 3);
}
