#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/media/music/MidiAccompaniment.h"
#include "vsdk/toolkit/media/music/MidiEngine.h"
#include "vsdk/toolkit/media/music/MidiEvent.h"
#include "vsdk/toolkit/media/music/MidiOutput.h"
#include "vsdk/toolkit/media/music/MidiPlayer.h"
#include "vsdk/toolkit/media/music/MidiSequence.h"
#include "vsdk/toolkit/media/music/MidiTrack.h"

/**
What an `AskedEngine`, which its player deletes, is asked for: where to play from, and where it is
*/
struct EngineLog
{
    ArrayList<double> starts;
    BOOLEAN working;
    BOOLEAN playing;
    double position;

    EngineLog() : starts(), working(TRUE), playing(FALSE), position(0.0)
    {
    }
};

/**
Keeps where it was asked to play from, and is where the test says
*/
class AskedEngine : public MidiEngine
{
  private:
    EngineLog &log;

  public:
    explicit AskedEngine(EngineLog &inLog) : log(inLog)
    {
    }

    virtual BOOLEAN play(double second)
    {
        log.starts.add(second);
        log.position = second;
        log.playing = log.working;
        return log.working;
    }

    virtual void stop()
    {
        log.playing = FALSE;
    }

    virtual BOOLEAN isPlaying() const
    {
        return log.playing;
    }

    virtual double getPosition() const
    {
        return log.position;
    }

    virtual void setVolume(int, int)
    {
    }

    virtual void setPan(int, int)
    {
    }

    virtual void setAudible(int, BOOLEAN)
    {
    }
};

class AskedOutput : public MidiOutput
{
  private:
    EngineLog &log;

  public:
    explicit AskedOutput(EngineLog &inLog) : log(inLog)
    {
    }

    virtual String getName() const
    {
        return "asked";
    }

    virtual MidiEngine *createEngine(const MidiSequence &)
    {
        return new AskedEngine(log);
    }
};

/**
A music of 2 seconds
*/
static MidiPlayer *playerOf(MidiOutput &output)
{
    MidiTrack track;
    track.addEvent(MidiEvent::ofChannel(200, MidiEventCommand::NOTE_OFF, 0, 60, 0));
    ArrayList<MidiTrack> tracks;
    tracks.add(track);
    return new MidiPlayer(MidiSequence(MidiSequence::ONE_TRACK, 50, tracks), output);
}

TEST(MidiAccompanimentTest, StartsAndGoesOnWhereTheOtherOneIs)
{
    // Arrange
    EngineLog log;
    AskedOutput output(log);
    MidiAccompaniment accompaniment(playerOf(output));

    // Action and assert
    accompaniment.follow(0.0);
    accompaniment.follow(0.5);
    EXPECT_EQ(1, log.starts.size());
    EXPECT_TRUE(log.playing);
    accompaniment.pause();
    EXPECT_FALSE(log.playing);
    accompaniment.follow(5.5);
    ASSERT_EQ(2, log.starts.size());
    EXPECT_NEAR(1.5, log.starts.get(1), 1.0e-9);
    accompaniment.dispose();
    EXPECT_FALSE(log.playing);
}

TEST(MidiAccompanimentTest, StartsAgainWhenItEnds)
{
    // Arrange
    EngineLog log;
    AskedOutput output(log);
    MidiAccompaniment accompaniment(playerOf(output));

    // Action
    accompaniment.follow(1.0);
    log.position = 2.01;
    accompaniment.follow(2.0);

    // Assert
    ASSERT_EQ(2, log.starts.size());
    EXPECT_NEAR(0.0, log.starts.get(1), 1.0e-9);
}

TEST(MidiAccompanimentTest, DoesNotAskAgainInEachFrameWhenNothingPlaysIt)
{
    // Arrange
    EngineLog log;
    log.working = FALSE;
    AskedOutput output(log);
    MidiAccompaniment accompaniment(playerOf(output));

    // Action
    accompaniment.follow(0.0);
    accompaniment.follow(0.1);

    // Assert
    EXPECT_EQ(1, log.starts.size());
}

VITRAL_TEST_MAIN()
