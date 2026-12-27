#include <cmath>

#include "SketchpadTestDrawing.h"

typedef SketchpadConstraintType T;
typedef SketchpadEntityKind K;

TEST(SketchpadTopologyTest, given_sixLines_when_endsMerged_then_theHexagonIsClosed)
{
    // 1. Arrange
    SketchpadTestDrawing d;
    int starts[6];
    int ends[6];
    for ( int i = 0; i < 6; i++ ) {
        starts[i] = d.point(std::cos(i), std::sin(i));
        ends[i] = d.point(std::cos(i + 0.9), std::sin(i + 0.9));
        d.line(starts[i], ends[i]);
    }

    // Action
    for ( int i = 0; i < 6; i++ ) {
        ASSERT_TRUE(SketchpadTopologyEditor::merge(d.model, ends[i], starts[(i + 1) % 6]).isOk());
    }

    // Assert
    d.expectValid();
    EXPECT_EQ(6, d.model.getEntities(d.picture, K::POINT).size());
    EXPECT_EQ(6, d.model.getEntities(d.picture, K::LINE).size());
    EXPECT_EQ(2, d.model.get(starts[0])->getDependents().size());
}

TEST(SketchpadTopologyTest, given_twoLines_when_merged_then_theirEndsAndConstraintsAre)
{
    // 1. Arrange: the second line goes in the other sense
    SketchpadTestDrawing d;
    const int a0 = d.point(0, 0);
    const int a1 = d.point(1, 0);
    const int b0 = d.point(1.1, 0.1);
    const int b1 = d.point(0.1, 0.1);
    const int a = d.line(a0, a1);
    const int b = d.line(b0, b1);
    const int ha = d.constrain(T::HORIZONTAL_OR_VERTICAL, 0, a0, a1);
    d.constrain(T::HORIZONTAL_OR_VERTICAL, 0, b1, b0);
    const int wb = d.constrain(T::FIXED_DISTANCE, 0, b0, b1);
    d.model.setFixed(b0, true);
    d.model.setAttacher(b1, true);

    // Action
    const SketchpadResult result = SketchpadTopologyEditor::merge(d.model, b, a);

    // Assert
    ASSERT_TRUE(result.isOk());
    EXPECT_EQ(a, result.getId());
    d.expectValid();
    EXPECT_EQ(nullptr, d.model.get(b));
    EXPECT_EQ(nullptr, d.model.get(b0));
    EXPECT_EQ(0.0, d.x(a0));
    EXPECT_TRUE(d.model.get(a1)->isFixed());
    EXPECT_TRUE(d.model.isAttacher(a0));
    EXPECT_EQ(2, d.model.getEntities(d.picture, K::CONSTRAINT).size());
    EXPECT_NE(nullptr, d.model.get(ha));
    EXPECT_EQ(a1, d.model.get(wb)->getReference(0));
}

TEST(SketchpadTopologyTest, given_differentKinds_when_merged_then_nothingChanges)
{
    SketchpadTestDrawing d;
    const int a = d.point(0, 0);
    const int b = d.point(1, 0);
    const int line = d.line(a, b);
    const long revision = d.model.getStructureRevision();

    const SketchpadResult result = SketchpadTopologyEditor::merge(d.model, a, line);

    EXPECT_EQ(SketchpadResult::INCOMPATIBLE, result.getCode());
    EXPECT_EQ(revision, d.model.getStructureRevision());
}

TEST(SketchpadTopologyTest, given_aScalar_when_deleted_then_itsDigitsAndTheirConstraintsAre)
{
    // 1. Arrange
    SketchpadTestDrawing d;
    const int scalar = d.model.addScalar(d.picture, 1);
    const int digits = d.model.addDigits(d.picture, scalar, 0.2, 0, 1, 1);
    const int point = d.point(0, 0);
    d.constrain(T::NUMBER_GAP, 0, point, digits);
    d.constrain(T::ERECT, 0, digits);

    // Action
    SketchpadTopologyEditor::deleteEntity(d.model, scalar);

    // Assert
    d.expectValid();
    EXPECT_EQ(1, d.model.getPicture(d.picture)->getEntities().size());
    EXPECT_NE(nullptr, d.model.get(point));
}

TEST(SketchpadTopologyTest, given_anArc_when_itsConstraintIsDeleted_then_itKeepsItsRadius)
{
    // 1. Arrange
    SketchpadTestDrawing d;
    const int center = d.point(0, 0);
    const int start = d.point(1, 0);
    const int end = d.point(0, 1);
    const int arc = SketchpadTopologyEditor::createArc(d.model, d.picture, center, start, end, 1.0).getId();
    ASSERT_EQ(1, d.model.getEntities(d.picture, K::CONSTRAINT).size());
    ASSERT_NEAR(1.5707963, d.model.get(arc)->getSweep(), 1e-6);

    // Action
    SketchpadTopologyEditor::deleteEntity(d.model, d.model.getEntities(d.picture, K::CONSTRAINT).get(0));
    d.model.get(start)->setPosition(3, 0);
    d.model.updateArcs(d.picture);

    // Assert
    ASSERT_NE(nullptr, d.model.get(arc));
    EXPECT_EQ(1.0, d.model.get(arc)->getRadius());
}

TEST(SketchpadTopologyTest, given_masterInstances_when_masterIsEdited_then_pointsFollowAtThreeLevels)
{
    // 1. Arrange: a point inside b inside c inside the drawing
    SketchpadTestDrawing d;
    const int a = d.model.createPicture("a");
    const int b = d.model.createPicture("b");
    const int c = d.model.createPicture("c");
    const int corner = d.model.addPoint(a, 1, 0);
    const int other = d.model.addPoint(a, -1, 0);
    d.model.addLine(a, corner, other);
    d.model.setAttacher(corner, true);
    const int inB = SketchpadTopologyEditor::createInstance(d.model, b, a, 0, 0, 1, 0).getId();
    const int pointB = d.model.getEntities(b, K::POINT).get(0);
    d.model.setAttacher(pointB, true);
    SketchpadTopologyEditor::createInstance(d.model, c, b, 0, 1.5707963267948966, 0, 0);
    const int pointC = d.model.getEntities(c, K::POINT).get(0);
    d.model.setAttacher(pointC, true);
    SketchpadTopologyEditor::createInstance(d.model, d.picture, c, 0, 0, 5, 5);
    const int pointD = d.model.getEntities(d.picture, K::POINT).get(0);
    // The second angle turns (2, 0) to (0, -2)
    ASSERT_NEAR(5, d.x(pointD), 1e-12);
    ASSERT_NEAR(3, d.y(pointD), 1e-12);
    const double sizeBefore = d.model.get(inB)->getSize();

    // Action: from the inside to the outside, as each picture is solved
    d.model.get(corner)->setPosition(2, 0);
    java::ArrayList<int> none;
    SketchpadSolver solver;
    solver.solve(d.model, b, none, d.report);
    solver.solve(d.model, c, none, d.report);
    solver.solve(d.model, d.picture, none, d.report);

    // Assert
    EXPECT_EQ(SketchpadSolveReport::SATISFIED, d.report.getStatus());
    EXPECT_NEAR(5, d.x(pointD), 1e-9);
    EXPECT_NEAR(2, d.y(pointD), 1e-9);
    EXPECT_EQ(sizeBefore, d.model.get(inB)->getSize());
    d.expectValid();
}

TEST(SketchpadTopologyTest, given_instance_when_dismembered_then_itsPartsKeepPlaceAndConnections)
{
    // 1. Arrange
    SketchpadTestDrawing d;
    const int master = d.model.createPicture("bar");
    const int m0 = d.model.addPoint(master, -1, 0);
    const int m1 = d.model.addPoint(master, 1, 0);
    d.model.addLine(master, m0, m1);
    java::ArrayList<int> references;
    references.add(m0);
    references.add(m1);
    SketchpadTopologyEditor::createConstraint(d.model, master, T::HORIZONTAL_OR_VERTICAL, references, 0, -1, false);
    d.model.setAttacher(m1, true);
    const int instance = SketchpadTopologyEditor::createInstance(d.model, d.picture, master, 2,
        1.5707963267948966, 3, 3).getId();
    const int host = d.model.getEntities(d.picture, K::POINT).get(0);
    const int wire = d.line(host, d.point(9, 9));

    // Action
    const SketchpadResult result = SketchpadTopologyEditor::dismember(d.model, instance);

    // Assert
    ASSERT_TRUE(result.isOk());
    d.expectValid();
    EXPECT_EQ(nullptr, d.model.get(instance));
    EXPECT_EQ(host, d.model.get(wire)->getReference(0));
    ASSERT_EQ(2, d.model.getEntities(d.picture, K::LINE).size());
    const int line = d.model.getEntities(d.picture, K::LINE).get(1);
    EXPECT_EQ(host, d.model.get(line)->getReference(1));
    EXPECT_NEAR(5, d.y(d.model.get(line)->getReference(0)), 1e-12);
    // The horizontal relation is now vertical
    ASSERT_EQ(1, d.model.getEntities(d.picture, K::CONSTRAINT).size());
    EXPECT_EQ(1, d.model.get(d.model.getEntities(d.picture, K::CONSTRAINT).get(0))->getVariation());
}

TEST(SketchpadTopologyTest, given_definition_when_copied_then_itsAttachersMergeWithTheHost)
{
    // 1. Arrange: "equal length" with dummy lines, attached by its lines
    SketchpadTestDrawing d;
    const int definition = d.model.createPicture("equal length");
    const int p0 = d.model.addPoint(definition, 0, 0);
    const int p1 = d.model.addPoint(definition, 1, 0);
    const int p2 = d.model.addPoint(definition, 0, 1);
    const int p3 = d.model.addPoint(definition, 1, 1);
    const int l0 = d.model.addLine(definition, p0, p1);
    const int l1 = d.model.addLine(definition, p2, p3);
    java::ArrayList<int> references;
    references.add(p0);
    references.add(p1);
    references.add(p2);
    references.add(p3);
    SketchpadTopologyEditor::createConstraint(d.model, definition, T::LENGTH_RATIO, references, 2, -1, false);
    d.model.setAttacher(l0, true);
    d.model.setAttacher(l1, true);
    const int a = d.line(d.point(0, 0), d.point(2, 0));
    const int b = d.line(d.point(0, 1), d.point(1, 1));
    java::ArrayList<int> targets;
    targets.add(a);
    targets.add(b);
    java::ArrayList<int> copies;

    // Action
    const SketchpadResult result = SketchpadTopologyEditor::copyDefinition(d.model, definition, d.picture, targets,
        0, 0, 0.25, copies);
    d.solve();

    // Assert
    ASSERT_TRUE(result.isOk()) << result.getMessage().c_str();
    d.expectValid();
    EXPECT_EQ(2, d.model.getEntities(d.picture, K::LINE).size());
    EXPECT_EQ(1, copies.size());
    EXPECT_NEAR(d.length(d.model.get(b)->getReference(0), d.model.get(b)->getReference(1)),
        d.length(d.model.get(a)->getReference(0), d.model.get(a)->getReference(1)), 1e-8);
    EXPECT_EQ(2, d.model.getEntities(definition, K::LINE).size());
}

TEST(SketchpadTopologyTest, given_modelCopy_when_originalChanges_then_theCopyDoesNot)
{
    SketchpadTestDrawing d;
    const int a = d.point(1, 2);
    const SketchpadModel copy(d.model);

    SketchpadTopologyEditor::deleteEntity(d.model, a);

    EXPECT_EQ(2.0, copy.get(a)->getY());
    EXPECT_STREQ("", copy.validate().c_str());
}
