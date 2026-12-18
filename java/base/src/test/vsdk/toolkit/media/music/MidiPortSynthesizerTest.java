package vsdk.toolkit.media.music;

import java.util.ArrayList;

import org.junit.jupiter.api.Test;

import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectNear;

class MidiPortSynthesizerTest
{
    /**
    Keeps the messages that it receives, as numbers, and their times
    */
    private static final class ListeningPort implements MidiOutputPort
    {
        ArrayList<String> messages = new ArrayList<String>();
        ArrayList<Double> times = new ArrayList<Double>();
        double time = 10.0;

        @Override
        public String getName()
        {
            return "test";
        }

        @Override
        public boolean isConnected()
        {
            return true;
        }

        @Override
        public double getTime()
        {
            return time;
        }

        @Override
        public void send(byte[] message, double inTime)
        {
            final StringBuilder text = new StringBuilder();
            for ( int i = 0; i < message.length; i++ ) {
                final int value = message[i] & 0xFF;
                text.append(i == 0 ? "" : " ").append(value);
            }
            messages.add(text.toString());
            times.add(inTime);
        }

        void forget()
        {
            messages.clear();
            times.clear();
        }
    }

    private static MidiEvent note(int velocity)
    {
        return MidiEvent.ofChannel(0, MidiEventCommand.NOTE_ON, 2, 60, velocity);
    }

    @Test
    void sendsTheLastValuesOfAChannelBeforeItsFirstNote()
    {
        // Arrange
        final ListeningPort port = new ListeningPort();
        final MidiPortSynthesizer synthesizer = new MidiPortSynthesizer(port);

        // Action
        synthesizer.reset(1000);
        synthesizer.processEvent(MidiEvent.ofChannel(0, MidiEventCommand.PROGRAM_CHANGE, 2, 10, 0));
        synthesizer.processEvent(MidiEvent.ofChannel(0, MidiEventCommand.PROGRAM_CHANGE, 2, 30, 0));
        synthesizer.processEvent(MidiEvent.ofController(0, 2, MidiEventController.VOLUME, 90));
        final int before = port.messages.size();
        synthesizer.processEvent(note(100));

        // Assert: all the controllers reset, the pan, the volume, the program, the bend and the note
        expectEq(0, before);
        expectEq(6, port.messages.size());
        expectEq("178 121 0", port.messages.get(0));
        expectEq("178 10 64", port.messages.get(1));
        expectEq("178 7 90", port.messages.get(2));
        expectEq("194 30", port.messages.get(3));
        expectEq("226 0 64", port.messages.get(4));
        expectEq("146 60 100", port.messages.get(5));
    }

    @Test
    void eachMessageHasTheTimeOfItsFrame()
    {
        // Arrange
        final ListeningPort port = new ListeningPort();
        final MidiPortSynthesizer synthesizer = new MidiPortSynthesizer(port);
        final short[] samples = new short[2000];
        samples[500] = 7;

        // Action
        synthesizer.reset(1000);
        synthesizer.processEvent(note(100));
        synthesizer.render(samples, 0, 250);
        synthesizer.render(samples, 250, 250);
        port.forget();
        synthesizer.processEvent(note(0));
        port.time = 20.0;
        synthesizer.processEvent(note(50));
        synthesizer.render(samples, 500, 100);
        synthesizer.processEvent(note(0));

        // Assert: the frames that come late move the next ones
        expectEq(0, (int)samples[500]);
        expectNear(10.5, port.times.get(0), 1.0e-9);
        expectNear(20.0, port.times.get(1), 1.0e-9);
        expectNear(20.1, port.times.get(2), 1.0e-9);
    }

    @Test
    void silencesTheChannelsUsedAndMutesWithTheVolume()
    {
        // Arrange
        final ListeningPort port = new ListeningPort();
        final MidiPortSynthesizer synthesizer = new MidiPortSynthesizer(port);
        synthesizer.reset(1000);
        synthesizer.processEvent(note(100));
        port.forget();

        // Action
        synthesizer.setChannelAudible(2, false);
        synthesizer.processEvent(MidiEvent.ofController(0, 2, MidiEventController.VOLUME, 80));
        synthesizer.setChannelAudible(2, true);
        synthesizer.reset(1000);
        synthesizer.reset(1000);

        // Assert: a second reset has nothing to silence
        expectEq(5, port.messages.size());
        expectEq("178 7 0", port.messages.get(0));
        expectEq("178 7 0", port.messages.get(1));
        expectEq("178 7 80", port.messages.get(2));
        expectEq("178 123 0", port.messages.get(3));
        expectEq("178 120 0", port.messages.get(4));
    }
}
