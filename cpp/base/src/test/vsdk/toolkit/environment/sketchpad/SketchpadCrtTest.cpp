#include <cmath>

#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/sketchpad/display/SketchpadCalligraphicExporter.h"
#include "vsdk/toolkit/environment/sketchpad/interaction/SketchpadSession.h"
#include "vsdk/toolkit/environment/sketchpad/persistence/SketchpadPersistence.h"
#include "vsdk/toolkit/media/crt/BeamDisplayFile.h"
#include "vsdk/toolkit/media/crt/CrtDisplay.h"
#include "vsdk/toolkit/media/crt/CrtFrame.h"

static bool
isClose(double a, double b)
{
    return std::fabs(a - b) < 1e-5;
}

/** Shows historical drawings on the simulated tube, in each order of the beam */
class SketchpadCrtTest : public testing::TestWithParam<const char *> {
};

TEST_P(SketchpadCrtTest, given_drawing_when_beamOrderChanges_then_strokesAndPickingAreTheSame)
{
    // 1. Arrange
    SketchpadSession session;
    jackson::databind::JsonNode tree;
    ASSERT_TRUE(SketchpadPersistence::readTree((java::String(VITRAL_TEST_DATA_DIR "/sketchpad/expected/") + GetParam() + ".json").c_str(), tree).isOk());
    ASSERT_TRUE(SketchpadPersistence::readDocument(tree.path("drawing"), session.getDocument()).isOk());
    const java::ArrayList<SketchpadStroke> strokes = session.getDisplayFile().getStrokes();
    java::ArrayList<BeamLine> lines;
    for ( long i = 0; i < strokes.size(); i++ ) {
        lines.add(BeamLine(strokes.get(i).getStartX(), strokes.get(i).getStartY(),
            SketchpadCalligraphicExporter::getVisibleEndX(strokes.get(i)), strokes.get(i).getEndY(), 1.0f));
    }
    // The middle of the first line of the drawing, after those that separate the views
    long first = 0;
    while ( strokes.get(first).getEntityId() == 0 || strokes.get(first).getStartX() == strokes.get(first).getEndX() ) {
        first++;
    }
    const double penX = (strokes.get(first).getStartX() + strokes.get(first).getEndX()) / 2.0;
    const double penY = (strokes.get(first).getStartY() + strokes.get(first).getEndY()) / 2.0;
    session.movePen(penX, penY, 0.0);
    const int pointed = session.getPen().getPick().getEntityId();
    EXPECT_NE(0, pointed);
    const BeamOrder::Value orders[] = {BeamOrder::GIVEN, BeamOrder::INTERLACED, BeamOrder::TWINKLE};

    for ( BeamOrder::Value order : orders ) {
        // Action
        CrtDisplay display;
        display.setPhosphor("P7");
        display.setWindowSize(1024, 1024);
        display.getSettings().setBeamOrder(order);
        display.submit(lines);
        CrtFrame frame;
        display.advance(1.0 / 60.0, frame);

        // Assert: each stroke is traced once, in one direction or the other
        ASSERT_NE(nullptr, display.getActiveFile());
        const java::ArrayList<BeamSegment> &segments = display.getActiveFile()->getSegments();
        for ( long i = 0; i < lines.size(); i++ ) {
            const BeamLine &line = lines.get(i);
            int found = 0;
            for ( long j = 0; j < segments.size(); j++ ) {
                const BeamSegment &s = segments.get(j);
                const bool forward = isClose(s.startX, line.startX) && isClose(s.startY, line.startY) &&
                    isClose(s.endX, line.endX) && isClose(s.endY, line.endY);
                const bool back = isClose(s.startX, line.endX) && isClose(s.startY, line.endY) &&
                    isClose(s.endX, line.startX) && isClose(s.endY, line.startY);
                found += forward || back ? 1 : 0;
            }
            EXPECT_GE(found, 1) << order << ": stroke " << i;
        }
        EXPECT_GT(display.getSpotCount(), 0);
        EXPECT_GT(display.getRefreshEstimate(), 0.0);
        session.movePen(penX, penY, 100.0);
        EXPECT_EQ(pointed, session.getPen().getPick().getEntityId());
    }
}

INSTANTIATE_TEST_SUITE_P(Scenes, SketchpadCrtTest, testing::Values("flange", "hexagons", "johnson-chair"));
