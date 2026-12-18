package vsdk.toolkit.media.music;

import java.util.ArrayList;

import org.junit.jupiter.api.Test;

import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectFalse;
import static vsdk.toolkit.GTestAssertions.expectTrue;

class MidiAccompanimentTest
{
    /**
    Keeps where it was asked to play from, and is where the test says
    */
    private static final class AskedEngine implements MidiEngine
    {
        ArrayList<Double> starts = new ArrayList<Double>();
        boolean working = true;
        boolean playing = false;
        double position = 0.0;

        @Override
        public boolean play(double second)
        {
            starts.add(second);
            position = second;
            playing = working;
            return working;
        }

        @Override
        public void stop()
        {
            playing = false;
        }

        @Override
        public boolean isPlaying()
        {
            return playing;
        }

        @Override
        public double getPosition()
        {
            return position;
        }

        @Override
        public void setVolume(int channel, int volume)
        {
        }

        @Override
        public void setPan(int channel, int pan)
        {
        }

        @Override
        public void setAudible(int channel, boolean audible)
        {
        }
    }

    /**
    A music of 2 seconds
    */
    private static MidiAccompaniment accompanimentOf(AskedEngine engine)
    {
        MidiTrack track = new MidiTrack();
        track.addEvent(MidiEvent.ofChannel(200, MidiEventCommand.NOTE_OFF, 0, 60, 0));
        ArrayList<MidiTrack> tracks = new ArrayList<MidiTrack>();
        tracks.add(track);
        return new MidiAccompaniment(new MidiPlayer(new MidiSequence(MidiSequence.ONE_TRACK, 50, tracks),
            new MidiOutput() {
                @Override
                public String getName()
                {
                    return "asked";
                }

                @Override
                public MidiEngine createEngine(MidiSequence sequence)
                {
                    return engine;
                }
            }));
    }

    @Test
    void startsAndGoesOnWhereTheOtherOneIs()
    {
        // Arrange
        final AskedEngine engine = new AskedEngine();
        final MidiAccompaniment accompaniment = accompanimentOf(engine);

        // Action and assert
        accompaniment.follow(0.0);
        accompaniment.follow(0.5);
        expectEq(1, engine.starts.size());
        expectTrue(engine.playing);
        accompaniment.pause();
        expectFalse(engine.playing);
        accompaniment.follow(5.5);
        expectEq(2, engine.starts.size());
        expectEq(1.5, engine.starts.get(1));
        accompaniment.dispose();
        expectFalse(engine.playing);
    }

    @Test
    void startsAgainWhenItEnds()
    {
        // Arrange
        final AskedEngine engine = new AskedEngine();
        final MidiAccompaniment accompaniment = accompanimentOf(engine);

        // Action
        accompaniment.follow(1.0);
        engine.position = 2.01;
        accompaniment.follow(2.0);

        // Assert
        expectEq(2, engine.starts.size());
        expectEq(0.0, engine.starts.get(1));
    }

    @Test
    void doesNotAskAgainInEachFrameWhenNothingPlaysIt()
    {
        // Arrange
        final AskedEngine engine = new AskedEngine();
        engine.working = false;
        final MidiAccompaniment accompaniment = accompanimentOf(engine);

        // Action
        accompaniment.follow(0.0);
        accompaniment.follow(0.1);

        // Assert
        expectEq(1, engine.starts.size());
    }
}
