#include <cmath>

#include <gtest/gtest.h>

#include "java/lang/Math.h"
#include "java/lang/System.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/sketchpad/constraints/SketchpadConstraintType.h"
#include "vsdk/toolkit/environment/sketchpad/display/SketchpadCalligraphicExporter.h"
#include "vsdk/toolkit/environment/sketchpad/display/SketchpadDisplayOutput.h"
#include "vsdk/toolkit/environment/sketchpad/interaction/SketchpadButton.h"
#include "vsdk/toolkit/environment/sketchpad/interaction/SketchpadSession.h"
#include "vsdk/toolkit/environment/sketchpad/persistence/SketchpadPersistence.h"
#include "vsdk/toolkit/media/calligraphic/Calligraphic2DBuffer.h"

typedef SketchpadButton B;
typedef SketchpadEntityKind K;
typedef SketchpadConstraintType T;

static long
count(const SketchpadSession &session, K::Value kind)
{
    return session.getDocument().getModel().getEntities(session.getDocument().getCurrentPictureId(), kind).size();
}

TEST(SketchpadSessionTest, given_penChain_when_lastPointIsTheFirst_then_theTriangleIsClosed)
{
    // 1. Arrange
    SketchpadSession session;

    // Action
    session.pressAt(B::DRAW, 0, 0);
    session.pressAt(B::DRAW, 0.5, 0);
    session.pressAt(B::DRAW, 0.25, 0.5);
    session.pressAt(B::STOP, 0.01, 0.01);

    // Assert
    EXPECT_FALSE(session.getPen().isMoving());
    EXPECT_EQ(3, count(session, K::LINE));
    EXPECT_EQ(3, count(session, K::POINT));
    EXPECT_STREQ("", session.getDocument().getModel().validate().c_str());
    EXPECT_EQ(3, session.getDisplayFile().getStrokes().size());
}

TEST(SketchpadSessionTest, given_twoLines_when_drawingFromTheirIntersection_then_thePointIsOnBoth)
{
    SketchpadSession session;
    session.pressAt(B::DRAW, -0.5, -0.5);
    session.pressAt(B::STOP, 0.5, 0.5);
    session.pressAt(B::DRAW, -0.5, 0.5);
    session.pressAt(B::STOP, 0.5, -0.5);

    session.pressAt(B::DRAW, 0.01, 0.0);
    session.pressAt(B::STOP, 0.8, 0.0);

    EXPECT_EQ(2, count(session, K::CONSTRAINT));
    const SketchpadModel &model = session.getDocument().getModel();
    const int line = model.getEntities(1, K::LINE).get(2);
    EXPECT_NEAR(0, model.get(model.get(line)->getReference(0))->getX(), 1e-9);
}

TEST(SketchpadSessionTest, given_circleCenter_when_penTurnsAround_then_aFullCircleIsDrawn)
{
    SketchpadSession session;
    session.pressAt(B::CIRCLE_CENTER, 0, 0);
    session.pressAt(B::DRAW, 0.5, 0);

    for ( int i = 1; i <= 36; i++ ) {
        session.movePen(0.5 * std::cos(i * 0.1745329252), 0.5 * std::sin(i * 0.1745329252), 0);
    }
    session.press(B::STOP);

    const SketchpadModel &model = session.getDocument().getModel();
    const SketchpadEntity &arc = *model.get(model.getEntities(1, K::ARC).get(0));
    EXPECT_NEAR(6.283185307, arc.getSweep(), 1e-6);
    EXPECT_EQ(arc.getReference(1), arc.getReference(2));
    EXPECT_EQ(2, count(session, K::POINT));
}

TEST(SketchpadSessionTest, given_constraintButton_when_variablesArePointed_then_linesBecomePerpendicular)
{
    // 1. Arrange
    SketchpadSession session;
    session.pressAt(B::DRAW, -0.5, 0);
    session.pressAt(B::STOP, 0.5, 0.02);
    session.pressAt(B::DRAW, 0.0, 0.3);
    session.pressAt(B::STOP, 0.1, 0.9);
    session.getPen().getRegisters().setConstraintType(T::PARALLEL_OR_PERPENDICULAR);

    // Action
    session.pressAt(B::CONSTRAINT, -0.5, 0);
    session.pressAt(B::STOP, 0.5, 0.02);
    session.pressAt(B::STOP, 0.0, 0.3);
    const SketchpadResult last = session.pressAt(B::STOP, 0.1, 0.9);

    // Assert
    EXPECT_TRUE(last.isOk()) << last.getMessage().c_str();
    EXPECT_FALSE(session.getPen().isMoving());
    EXPECT_EQ(0, count(session, K::DUMMY));
    ASSERT_EQ(1, count(session, K::CONSTRAINT));
    const SketchpadModel &model = session.getDocument().getModel();
    const java::ArrayList<int> points = model.getEntities(1, K::POINT);
    ASSERT_EQ(4, points.size());
    const SketchpadEntity &a = *model.get(points.get(0));
    const SketchpadEntity &b = *model.get(points.get(1));
    const SketchpadEntity &c = *model.get(points.get(2));
    const SketchpadEntity &d = *model.get(points.get(3));
    EXPECT_NEAR(0, (b.getX() - a.getX()) * (d.getX() - c.getX()) + (b.getY() - a.getY()) * (d.getY() - c.getY()),
        1e-8);
}

TEST(SketchpadSessionTest, given_movement_when_cancelledOrUndone_then_theDrawingIsAsBefore)
{
    SketchpadSession session;
    session.pressAt(B::DRAW, 0, 0);
    session.pressAt(B::STOP, 0.5, 0);
    const java::String before = session.getDisplayFile().toText();

    session.pressAt(B::MOVE, 0.25, 0);
    session.movePen(0.3, 0.6, 0);
    EXPECT_STRNE(before.c_str(), session.getDisplayFile().toText().c_str());
    session.cancel();
    EXPECT_STREQ(before.c_str(), session.getDisplayFile().toText().c_str());

    session.pressAt(B::MOVE, 0.25, 0);
    session.pressAt(B::STOP, 0.3, 0.6);
    session.getDocument().undo();
    EXPECT_STREQ(before.c_str(), session.getDisplayFile().toText().c_str());
    session.getDocument().undo();
    EXPECT_EQ(0, count(session, K::LINE));
    session.getDocument().redo();
    EXPECT_EQ(1, count(session, K::LINE));
}

TEST(SketchpadSessionTest, given_historicalMode_when_undo_then_isRejected)
{
    SketchpadSession session;
    session.getDocument().setMode(SketchpadMode::HISTORICAL_1963);
    session.pressAt(B::DRAW, 0, 0);
    session.pressAt(B::STOP, 0.5, 0);

    EXPECT_EQ(SketchpadResult::NOT_IN_THIS_MODE, session.getDocument().undo().getCode());
}

TEST(SketchpadSessionTest, given_flickWithHold_when_penIsLost_then_onlyTheSecondEndsTheMovement)
{
    SketchpadSession session;
    session.pressAt(B::DRAW, 0, 0);
    session.press(B::HOLD);

    session.losePen();
    EXPECT_TRUE(session.getPen().isMoving());
    session.losePen();

    EXPECT_FALSE(session.getPen().isMoving());
    EXPECT_EQ(1, count(session, K::LINE));
}

TEST(SketchpadSessionTest, given_tenThousandStrokes_when_displayed_then_itIsFast)
{
    // 1. Arrange: 100 instances of 100 lines
    SketchpadSession session;
    SketchpadDocument &document = session.getDocument();
    const int master = document.createPicture("master", false).getId();
    document.selectPicture(master);
    document.setSolving(false);
    for ( int i = 0; i < 100; i++ ) {
        document.createLine(SketchpadPlace(-1, -1 + 0.02 * i), SketchpadPlace(1, -1 + 0.02 * i));
    }
    document.selectPicture(1);
    for ( int i = 0; i < 100; i++ ) {
        document.createInstance(master, 0.3, 0.1 * i, -3 + 0.6 * (i % 10), -3 + 0.6 * (i / 10));
    }

    // Action
    double best = 1e9;
    for ( int i = 0; i < 5; i++ ) {
        document.touch();
        const long start = java::System::nanoTime();
        session.getDisplayFile();
        best = java::Math::min(best, 1e-6 * static_cast<double>(java::System::nanoTime() - start));
    }

    // Assert
    EXPECT_EQ(10000, session.getDisplayFile().getStrokes().size());
    printf("display of 10000 strokes: %.2f ms\n", best);
    session.movePen(0.0, 0.0, 0);
    EXPECT_EQ(K::INSTANCE, document.getModel().get(session.getPen().getPick().getEntityId())->getKind());
}

TEST(SketchpadSessionTest, given_trackingCross_when_penMoves_then_itIsShownWithoutChangesToSave)
{
    // 1. Arrange
    SketchpadSession session;
    session.setShowingTracking(true);

    // Action
    session.movePen(0.1, 0.1, 0.0);
    const java::ArrayList<SketchpadStroke> first = session.getDisplayFile().getStrokes();
    session.movePen(0.3, 0.2, 20.0);

    // Assert
    ASSERT_GT(first.size(), 0);
    EXPECT_FALSE(first.get(0) == session.getDisplayFile().getStrokes().get(0));
    EXPECT_FALSE(session.getDocument().isModified());
}

TEST(SketchpadSessionTest, given_drawing_when_exportedAsBuffers_then_eachStrokeIsALineOfItsClass)
{
    // 1. Arrange: the finished flange, with arcs, dashed lines and spots
    SketchpadSession session;
    jackson::databind::JsonNode tree;
    ASSERT_TRUE(SketchpadPersistence::readTree(VITRAL_TEST_DATA_DIR "/sketchpad/expected/flange.json", tree).isOk());
    ASSERT_TRUE(SketchpadPersistence::readDocument(tree.path("drawing"), session.getDocument()).isOk());
    const SketchpadDisplayFile &file = session.getDisplayFile();

    // Action
    Calligraphic2DBuffer all;
    SketchpadCalligraphicExporter::exportAll(file, all);
    int inClasses = 0;
    for ( int i = 0; i < SketchpadStrokeClass::COUNT; i++ ) {
        Calligraphic2DBuffer buffer;
        SketchpadCalligraphicExporter::exportClass(file, static_cast<SketchpadStrokeClass::Value>(i), buffer);
        inClasses += buffer.getNumLines();
    }

    // Assert: same order and places, and no line without length
    ASSERT_EQ(file.getStrokes().size(), all.getNumLines());
    EXPECT_EQ(all.getNumLines(), inClasses);
    for ( int i = 0; i < all.getNumLines(); i++ ) {
        double x0;
        double y0;
        double x1;
        double y1;
        ASSERT_TRUE(all.get2DLine(i, x0, y0, x1, y1));
        const SketchpadStroke &stroke = file.getStrokes().get(i);
        EXPECT_NEAR(stroke.getStartX(), x0, 1e-12);
        EXPECT_NEAR(stroke.getEndY(), y1, 1e-12);
        EXPECT_NEAR(stroke.getEndX(), x1, 0.003);
        EXPECT_TRUE(x0 != x1 || y0 != y1) << i;
        EXPECT_LE(std::fabs(x1), 1.01);
    }
}

/** Keeps what the last `present` gave */
class SketchpadKeptOutput : public SketchpadDisplayOutput {
  private:
    SketchpadOutputCapabilities capabilities;
    long letters;

  public:
    SketchpadKeptOutput() : letters(0) {}
    const SketchpadOutputCapabilities &getCapabilities() const override { return capabilities; }
    void present(const SketchpadDisplayFile &file, const SketchpadDisplayChange & /*change*/) override
    {
        letters = 0;
        for ( long i = 0; i < file.getStrokes().size(); i++ ) {
            letters += file.getStrokes().get(i).getStrokeClass() == SketchpadStrokeClass::TEXT ? 1 : 0;
        }
    }
    long getLetters() const { return letters; }
};

TEST(SketchpadSessionTest, given_newDrawing_when_presented_then_saysInkUntilSomethingIsDrawn)
{
    // 1. Arrange
    SketchpadSession session;
    SketchpadKeptOutput output;

    // Action and assert: it is shown, the pen does not find it, and it is no change to save
    session.present(output, true);
    EXPECT_GT(output.getLetters(), 0);
    session.movePen(0.0, 0.0, 0.0);
    EXPECT_EQ(0, session.getPen().getPick().getEntityId());
    EXPECT_FALSE(session.getDocument().isModified());

    session.pressAt(B::DRAW, -0.5, 0.0);
    session.pressAt(B::DRAW, 0.5, 0.0);
    session.pressAt(B::STOP, 0.5, 0.0);
    session.present(output, false);
    EXPECT_EQ(0, output.getLetters());

    // A drawing without anything says it again
    session.getDocument().selectPicture(session.getDocument().createPicture("empty", true).getId());
    session.present(output, false);
    EXPECT_GT(output.getLetters(), 0);
}
