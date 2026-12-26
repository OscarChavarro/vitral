#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"

#include "vsdk/toolkit/media/crt/BeamDisplayFile.h"
#include "vsdk/toolkit/media/crt/DisplayProcessor.h"

/** One stroke that takes the whole duration */
static BeamDisplayFile *
makeFile(double duration)
{
    BeamDisplayFile *file = new BeamDisplayFile();
    BeamSegment s;
    s.endX = 1.0f;
    s.endTime = static_cast<float>(duration);
    s.intensity = 1.0f;
    file->getSegments().add(s);
    file->setDuration(duration);
    return file;
}

TEST(DisplayProcessorTest, given_shortFile_when_refreshed_then_onePassPerPeriodOfTheClock) {
    DisplayProcessor processor;
    processor.setMaxRefreshRate(100.0);
    processor.submit(makeFile(0.001), 0.0);
    java::ArrayList<BeamDraw> draws;

    processor.execute(0.0, 0.0495, draws);

    EXPECT_EQ(draws.size(), 5);
    EXPECT_DOUBLE_EQ(processor.getPassPeriod(), 0.01);
}

TEST(DisplayProcessorTest, given_newFile_when_aPassIsNotFinished_then_itWaits) {
    DisplayProcessor processor;
    processor.setMaxRefreshRate(1000.0);
    BeamDisplayFile *first = makeFile(0.1);
    BeamDisplayFile *second = makeFile(0.2);
    processor.submit(first, 0.0);
    java::ArrayList<BeamDraw> draws;
    processor.execute(0.0, 0.05, draws);

    processor.submit(second, 0.05);
    EXPECT_EQ(processor.getActiveFile(), first);
    EXPECT_EQ(processor.getNewestFile(), second);
    EXPECT_DOUBLE_EQ(processor.getNewestPassPeriod(), 0.2);

    processor.execute(0.05, 0.15, draws);
    ASSERT_EQ(draws.size(), 2);
    EXPECT_EQ(draws.get(0).getFile(), first);
    EXPECT_EQ(draws.get(1).getFile(), second);
    EXPECT_NEAR(draws.get(1).getWindowEnd(), 0.05, 1.0e-12);
}

TEST(DisplayProcessorTest, given_stolenShare_when_refreshed_then_thePassesAreLonger) {
    DisplayProcessor processor;
    processor.setMaxRefreshRate(1000.0);
    processor.submit(makeFile(0.03), 0.0);

    processor.setStolenShare(0.25);

    EXPECT_NEAR(processor.getPassPeriod(), 0.04, 1.0e-12);
}

TEST(DisplayProcessorTest, given_storageTube_when_filesAreAppended_then_eachOneIsWrittenOnceInOrder) {
    DisplayProcessor processor;
    processor.setModel(DisplayModel::STORAGE);
    BeamDisplayFile *first = makeFile(0.1);
    BeamDisplayFile *second = makeFile(0.1);
    processor.submit(first, 0.0);
    processor.append(second, 0.0);
    java::ArrayList<BeamDraw> draws;

    processor.execute(0.0, 0.05, draws);
    ASSERT_EQ(draws.size(), 1);
    EXPECT_EQ(draws.get(0).getFile(), first);

    processor.execute(0.05, 0.15, draws);
    ASSERT_EQ(draws.size(), 2);
    EXPECT_EQ(draws.get(1).getFile(), second);
    EXPECT_NEAR(draws.get(1).getWindowEnd(), 0.05, 1.0e-12);

    processor.execute(0.15, 0.25, draws);
    EXPECT_EQ(draws.size(), 1);
    processor.execute(0.25, 0.35, draws);
    EXPECT_EQ(draws.size(), 0);

    // The tube is idle: it starts at once
    BeamDisplayFile *third = makeFile(0.1);
    processor.append(third, 0.35);
    processor.execute(0.35, 0.40, draws);
    ASSERT_EQ(draws.size(), 1);
    EXPECT_EQ(draws.get(0).getFile(), third);
    EXPECT_NEAR(draws.get(0).getWindowStart(), 0.0, 1.0e-12);
}
