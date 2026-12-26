#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"

#include "vsdk/toolkit/media/crt/BeamDisplayFile.h"
#include "vsdk/toolkit/media/crt/BeamScheduler.h"
#include "vsdk/toolkit/media/crt/CrtSettings.h"

/** Separate horizontal strokes, from top to bottom; the number i is at y = 1 - i / 100 */
static java::ArrayList<BeamLine>
makeRows(int count)
{
    java::ArrayList<BeamLine> lines;
    for (int i = 0; i < count; i++) {
        lines.add(BeamLine(-0.5, 1.0 - i / 100.0, 0.5, 1.0 - i / 100.0, 1.0f));
    }
    return lines;
}

static int
getRow(const BeamDisplayFile &file, int i)
{
    return static_cast<int>((1.0f - file.getSegments().get(i).startY) * 100.0f + 0.5f);
}

static BeamDisplayFile *
schedule(const java::ArrayList<BeamLine> &lines, BeamOrder::Value order, int seed = 1)
{
    CrtSettings settings;
    settings.setBeamOrder(order);
    settings.setTwinkleSeed(seed);
    BeamScheduler scheduler;
    scheduler.configure(settings, DisplayModel::REFRESH);
    return scheduler.schedule(lines, true);
}

TEST(BeamSchedulerTest, given_shuffledSquare_when_greedy_then_theBeamFollowsTheSharedPoints) {
    java::ArrayList<BeamLine> lines;
    lines.add(BeamLine(-0.5, 0.5, 0.5, 0.5, 1.0f));
    lines.add(BeamLine(-0.5, -0.5, 0.5, -0.5, 1.0f));
    lines.add(BeamLine(0.5, 0.5, 0.5, -0.5, 1.0f));
    lines.add(BeamLine(-0.5, -0.5, -0.5, 0.5, 1.0f));

    BeamDisplayFile *file = schedule(lines, BeamOrder::GREEDY);

    ASSERT_EQ(file->getSegments().size(), 4);
    for (int i = 1; i < 4; i++) {
        EXPECT_EQ(file->getSegments().get(i).startX, file->getSegments().get(i - 1).endX);
        EXPECT_EQ(file->getSegments().get(i).startY, file->getSegments().get(i - 1).endY);
    }
    // Only the way back to the first point
    EXPECT_EQ(file->getMoveCount(), 1);
    delete file;
}

TEST(BeamSchedulerTest, given_rows_when_givenOrder_then_orderAndDirectionStay) {
    java::ArrayList<BeamLine> lines = makeRows(5);
    lines.add(BeamLine(0.5, 0.0, -0.5, 0.0, 1.0f));
    lines.add(BeamLine(0.1, 0.1, 0.1, 0.1, 1.0f));
    lines.add(BeamLine(0.1, 0.1, 0.2, 0.1, 0.0f));

    BeamDisplayFile *file = schedule(lines, BeamOrder::GIVEN);

    // Without the point and the line without intensity
    ASSERT_EQ(file->getSegments().size(), 6);
    for (int i = 0; i < 5; i++) {
        EXPECT_EQ(getRow(*file, i), i);
    }
    EXPECT_EQ(file->getSegments().get(5).startX, 0.5f);
    EXPECT_EQ(file->getMoveCount(), 6);
    delete file;
}

TEST(BeamSchedulerTest, given_rows_when_interlaced_then_oneOfEightAndThenTheNextOnes) {
    BeamDisplayFile *file = schedule(makeRows(20), BeamOrder::INTERLACED);

    const int expected[20] = {
        0, 8, 16, 1, 9, 17, 2, 10, 18, 3, 11, 19, 4, 12, 5, 13, 6, 14, 7, 15};
    ASSERT_EQ(file->getSegments().size(), 20);
    for (int i = 0; i < 20; i++) {
        EXPECT_EQ(getRow(*file, i), expected[i]);
    }
    delete file;
}

TEST(BeamSchedulerTest, given_rows_when_twinkle_then_aPermutationFixedByTheSeed) {
    const int COUNT = 50;
    BeamDisplayFile *file = schedule(makeRows(COUNT), BeamOrder::TWINKLE, 7);
    BeamDisplayFile *same = schedule(makeRows(COUNT), BeamOrder::TWINKLE, 7);
    BeamDisplayFile *other = schedule(makeRows(COUNT), BeamOrder::TWINKLE, 8);

    int times[COUNT] = {0};
    int inPlace = 0;
    int equalToOther = 0;
    ASSERT_EQ(file->getSegments().size(), 50);
    for (int i = 0; i < COUNT; i++) {
        const int row = getRow(*file, i);
        ASSERT_TRUE(row >= 0 && row < COUNT);
        times[row]++;
        inPlace += row == i ? 1 : 0;
        equalToOther += row == getRow(*other, i) ? 1 : 0;
        EXPECT_EQ(row, getRow(*same, i));
    }
    for (int i = 0; i < COUNT; i++) {
        EXPECT_EQ(times[i], 1);
    }
    EXPECT_LT(inPlace, 10);
    EXPECT_LT(equalToOther, 10);
    delete file;
    delete same;
    delete other;
}

TEST(BeamSchedulerTest, given_spotRate_when_scheduled_then_theTimeOfAStrokeIsThatOfItsSpots) {
    CrtSettings settings;
    settings.setSpotRateLimited(true);
    BeamScheduler scheduler;
    scheduler.configure(settings, DisplayModel::REFRESH);
    java::ArrayList<BeamLine> lines;
    // The whole height: 1024 spots at 100,000 per second
    lines.add(BeamLine(0.0, 1.0, 0.0, -1.0, 1.0f));

    BeamDisplayFile *file = scheduler.schedule(lines, true);

    const BeamSegment &s = file->getSegments().get(0);
    EXPECT_NEAR(s.endTime - s.startTime, 0.01024, 1.0e-6);
    delete file;
}
