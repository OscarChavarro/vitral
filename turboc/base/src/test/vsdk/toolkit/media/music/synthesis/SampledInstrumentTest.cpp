#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/lang/Math.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/media/music/GeneralMidi.h"
#include "vsdk/toolkit/media/music/MidiEvent.h"
#include "vsdk/toolkit/media/music/MidiEventCommand.h"
#include "vsdk/toolkit/media/music/MidiSequence.h"
#include "vsdk/toolkit/media/music/MidiTrack.h"
#include "vsdk/toolkit/media/music/synthesis/SampledInstrument.h"
#include "vsdk/toolkit/media/music/synthesis/SampledInstrumentMap.h"

/**
The tests of SampledInstrument, SampledRegion and SampledInstrumentMap, with their helpers.

C++ port note: the cases of SampledSynthesizerTest of the cpp port that play nothing, since this port has no
SampledSynthesizer.
*/
class SampledInstrumentTest
{
  protected:
    /// The frames of a wave of the sound of the tests
    enum { WAVE = 100 };

    /**
    Some waves of a sine, at the pitch of the A of 440 Hz
    */
    static SampledRegion sine(int waves);

    static SampledInstrumentMap mapOfAll();
};

SampledRegion SampledInstrumentTest::sine(int waves)
{
    ArrayList<short> samples;
    int i;

    for (i = 0; i < waves * WAVE; i++)
    {
        samples.add((short)(20000.0 * Math::sin(2.0 * Math::PI * i / WAVE)));
    }
    return SampledRegion(samples, 440L * WAVE, 69.0);
}

SampledInstrumentMap SampledInstrumentTest::mapOfAll()
{
    SampledInstrumentMap map;
    int i;

    for (i = 0; i < GeneralMidi::PROGRAMS; i++)
    {
        map.setProgramFile(i, i == 5 ? "other" : "sine");
    }
    map.setPercussionFile(40, "drum");
    return map;
}

TEST_F(SampledInstrumentTest, PlaysTheLoopsOfBothWays)
{
    // Arrange: the half of a wave between its highest and its lowest points, forward and backward, is the whole one
    SampledRegion region = sine(2);

    // Action
    region.setLoop(0.25 * WAVE, 0.75 * WAVE, TRUE);

    // Assert
    EXPECT_DOUBLE_EQ((double)WAVE, region.getLoopLength());
    EXPECT_EQ(region.getSamples().get(74), region.getPlayedSample(75));
    EXPECT_EQ(region.getSamples().get(25), region.getPlayedSample(124));
    EXPECT_EQ(region.getSamples().get(25), region.getPlayedSample(125));
}

TEST_F(SampledInstrumentTest, ChoosesTheRegionOfAKey)
{
    // Arrange
    ArrayList<SampledRegion> regions;
    SampledRegion low = sine(1);
    low.setPitches(0.0, 60.0);
    SampledRegion high = sine(2);
    high.setPitches(80.0, 90.0);
    regions.add(high);
    regions.add(low);
    const SampledInstrument instrument("two", regions);

    // Action and assert: the key 70 is of none, and both have the same pitch
    EXPECT_EQ(WAVE, instrument.getRegionOfKey(60).getSamples().size());
    EXPECT_EQ(2 * WAVE, instrument.getRegionOfKey(80).getSamples().size());
    EXPECT_EQ(2 * WAVE, instrument.getRegionOfKey(70).getSamples().size());
}

TEST_F(SampledInstrumentTest, NamesTheFilesOfAMusic)
{
    // Arrange
    SampledInstrumentMap map = mapOfAll();
    MidiTrack track;
    track.addEvent(MidiEvent::ofChannel(0, MidiEventCommand::PROGRAM_CHANGE, 1, 5, 0));
    track.addEvent(MidiEvent::ofChannel(0, MidiEventCommand::NOTE_ON, 1, 60, 100));
    track.addEvent(MidiEvent::ofChannel(1, MidiEventCommand::NOTE_ON, 1, 61, 100));
    track.addEvent(MidiEvent::ofChannel(2, MidiEventCommand::NOTE_ON, 9, 40, 100));
    track.addEvent(MidiEvent::ofChannel(2, MidiEventCommand::NOTE_ON, 9, 41, 100));
    ArrayList<MidiTrack> tracks;
    tracks.add(track);

    // Action
    const ArrayList<String> files = map.getFilesOf(MidiSequence(0, 70, tracks));

    // Assert
    ASSERT_EQ(2, files.size());
    EXPECT_STREQ("other", files.get(0).c_str());
    EXPECT_STREQ("drum", files.get(1).c_str());
    EXPECT_EQ(3, map.getFiles().size());
}

VITRAL_TEST_MAIN()
