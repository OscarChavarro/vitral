#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"

#include "vsdk/toolkit/media/crt/BeamDisplayFile.h"
#include "vsdk/toolkit/media/crt/CrtDisplay.h"
#include "vsdk/toolkit/media/crt/CrtFrame.h"

static const double FRAME = 1.0 / 60.0;

/** Vertical strokes of the height of the face: 1024 spots each */
static java::ArrayList<BeamLine>
makeColumns(int count)
{
    java::ArrayList<BeamLine> lines;
    for (int i = 0; i < count; i++) {
        lines.add(BeamLine(-0.5 + i / 100.0, 1.0, -0.5 + i / 100.0, -1.0, 1.0f));
    }
    return lines;
}

static java::ArrayList<BeamLine>
makeCross()
{
    java::ArrayList<BeamLine> lines;
    lines.add(BeamLine(-0.05, 0.0, 0.05, 0.0, 1.0f));
    lines.add(BeamLine(0.0, -0.05, 0.0, 0.05, 1.0f));
    return lines;
}

static void
setUp(CrtDisplay &display)
{
    display.getSettings().setSquareFace(true);
    display.getSettings().setSpotRateLimited(true);
    display.setWindowSize(800, 600);
}

TEST(CrtDisplayTest, given_spotRate_when_submitted_then_theRefreshEstimateIsThatOfTheSchedule) {
    CrtDisplay display;
    setUp(display);

    display.submit(makeColumns(1));
    EXPECT_EQ(display.getSpotCount(), 1024);
    // 10.2 ms: the refresh clock is slower
    EXPECT_NEAR(display.getRefreshEstimate(), 60.0, 1.0e-9);

    // The estimate is that of the new picture before it is shown
    display.submit(makeColumns(10));
    EXPECT_EQ(display.getSpotCount(), 10240);
    EXPECT_GT(display.getRefreshEstimate(), 9.6);
    EXPECT_LT(display.getRefreshEstimate(), 100000.0 / 10240.0);

    CrtFrame frame;
    for (int i = 0; i < 10; i++) {
        display.advance(FRAME, frame);
    }
    EXPECT_DOUBLE_EQ(1.0 / display.getPassPeriod(), display.getRefreshEstimate());
}

TEST(CrtDisplayTest, given_movingPart_when_thePictureIsLong_then_itIsTraced100TimesPerSecond) {
    CrtDisplay display;
    setUp(display);
    display.submit(makeColumns(20));
    const double alone = display.getRefreshEstimate();
    display.submitMovingPart(makeCross());
    EXPECT_LT(display.getRefreshEstimate(), alone);

    CrtFrame frame;
    int crossDraws = 0;
    int crossStarts = 0;
    for (int i = 0; i < 60; i++) {
        display.advance(FRAME, frame);
        for (long int j = 0; j < frame.getDraws().size(); j++) {
            const BeamDraw &draw = frame.getDraws().get(j);
            if (draw.getFile()->getSegments().size() == 2) {
                crossDraws++;
                // A pass is in two windows when a frame ends in it: only one
                // of them has this instant
                crossStarts +=
                    draw.getWindowStart() <= 1.0e-6 && draw.getWindowEnd() > 1.0e-6 ? 1 : 0;
            }
        }
    }
    EXPECT_GE(crossDraws, 99);
    EXPECT_NEAR(crossStarts, 100, 1);

    display.submitMovingPart(java::ArrayList<BeamLine>());
    EXPECT_DOUBLE_EQ(display.getRefreshEstimate(), alone);
}

TEST(CrtDisplayTest, given_storageTube_when_movingPart_then_itIsNotStored) {
    CrtDisplay display;
    setUp(display);
    display.setDisplayModel(DisplayModel::STORAGE);
    EXPECT_TRUE(display.needsPicture());
    display.submit(makeColumns(1));
    EXPECT_FALSE(display.needsPicture());
    display.submitMovingPart(makeCross());
    EXPECT_TRUE(display.append(makeColumns(2)));
    EXPECT_DOUBLE_EQ(display.getRefreshEstimate(), 0.0);

    CrtFrame frame;
    display.advance(FRAME, frame);
    int stored = 0;
    int shown = 0;
    for (long int i = 0; i < frame.getDraws().size(); i++) {
        if (frame.getDraws().get(i).isStored()) {
            stored++;
        }
        else {
            shown++;
        }
    }
    EXPECT_EQ(stored, 1);
    EXPECT_GE(shown, 1);
    EXPECT_TRUE((frame.getDecay().flags & CrtDecayParameters::ERASE) != 0u);
}

TEST(CrtDisplayTest, given_phosphorName_when_set_then_onlyKnownOnesChangeIt) {
    CrtDisplay display;

    EXPECT_TRUE(display.setPhosphor("p7"));
    EXPECT_TRUE(display.getPhosphor().getName().equals("P7"));
    EXPECT_FALSE(display.setPhosphor("P99"));
    EXPECT_TRUE(display.getPhosphor().getName().equals("P7"));
    const double afterglow = display.getPhosphor().getTauSlow();
    EXPECT_TRUE(display.setPhosphor("P7-gray"));
    EXPECT_DOUBLE_EQ(display.getPhosphor().getTauSlow(), afterglow / 3.0);
}

TEST(CrtDisplayTest, given_picture_when_theFaceChanges_then_itIsNeededAgain) {
    CrtDisplay display;
    setUp(display);
    display.submit(makeColumns(1));
    CrtFrame frame;
    display.advance(FRAME, frame);
    EXPECT_FALSE(display.needsPicture());

    display.getSettings().setSquareFace(false);
    display.advance(FRAME, frame);
    EXPECT_TRUE(display.needsPicture());
    EXPECT_EQ(frame.getDraws().size(), 0);

    display.submit(makeColumns(1));
    display.eraseAll();
    EXPECT_FALSE(display.needsPicture());
    EXPECT_TRUE(display.getActiveFile() == nullptr);
}
