package vsdk.toolkit.media.music;

import java.util.ArrayList;

import vsdk.toolkit.media.sound.SoundDevice;
import vsdk.toolkit.media.sound.SoundSource;

/**
The `MidiEngine` of a `MidiSynthesizer` and a `SoundDevice`, which it opens
while it plays: it is the source of its samples, and gives each event to the
synthesizer at its frame. The notes that started before the position from which
it plays are not heard.

The thread of the device calls `fill`, so the music does not wait for what the
thread of the player does.
*/
public class MidiSequencer implements MidiEngine, SoundSource
{
    public static final int SAMPLE_RATE = 44100;
    public static final int STEREO = 2;
    /// The periods of a second: how often the device asks for samples
    public static final int PERIODS_PER_SECOND = 50;
    /// The periods given to the device that are not heard yet
    public static final int PERIODS_AHEAD = 2;

    private final MidiSynthesizer synthesizer;
    private final SoundDevice device;
    private final ArrayList<MidiEvent> events;
    /// The second of each event
    private final double[] times;
    private final int[] volumes;
    private final int[] pans;
    private final boolean[] audible;
    private boolean playing;
    /// The first event that was not given to the synthesizer
    private int nextEvent;
    /// Where the samples given to the device start, in seconds, and their frames
    private double start;
    private long framesGiven;
    /// When the device asked for the last ones, in nanoseconds
    private long lastFillTime;

    /**
    The device is of this sequencer, which opens it and closes it
    */
    public MidiSequencer(MidiSequence sequence, MidiSynthesizer inSynthesizer, SoundDevice inDevice)
    {
        synthesizer = inSynthesizer;
        device = inDevice;
        events = sequence.getEventsInOrder();
        times = new double[events.size()];
        final MidiTempoMap map = new MidiTempoMap(sequence);
        for ( int i = 0; i < times.length; i++ ) {
            times[i] = map.getSeconds(events.get(i).getTick());
        }
        volumes = new int[GeneralMidi.CHANNELS];
        pans = new int[GeneralMidi.CHANNELS];
        audible = new boolean[GeneralMidi.CHANNELS];
        for ( int i = 0; i < GeneralMidi.CHANNELS; i++ ) {
            volumes[i] = MidiPlayer.OF_THE_SEQUENCE;
            pans[i] = MidiPlayer.OF_THE_SEQUENCE;
            audible[i] = true;
        }
        playing = false;
        nextEvent = 0;
        start = 0.0;
        framesGiven = 0;
        lastFillTime = 0;
    }

    @Override
    public boolean play(double second)
    {
        goTo(second);
        if ( isPlaying() ) {
            return true;
        }
        playing = device.open(SAMPLE_RATE, STEREO, SAMPLE_RATE / PERIODS_PER_SECOND, this);
        return playing;
    }

    /**
    The synthesizer is silenced too: the one of another program goes on with its
    notes when nobody asks for samples
    */
    @Override
    public void stop()
    {
        if ( playing ) {
            start = getPosition();
            playing = false;
            device.close();
            synthesizer.reset(SAMPLE_RATE);
        }
    }

    @Override
    public boolean isPlaying()
    {
        return playing && device.isOpen();
    }

    @Override
    public double getPosition()
    {
        return playing ? start + getHeardSeconds() : start;
    }

    /**
    The samples given without the ones that wait in the device, and what passed
    since they were given, so that the position does not go from period to period
    */
    private synchronized double getHeardSeconds()
    {
        if ( framesGiven == 0 ) {
            return 0.0;
        }
        final double rate = Math.max(1, device.getSampleRate());
        final double period = device.getFramesPerPeriod() / rate;
        final double since = (System.nanoTime() - lastFillTime) * 1.0e-9;
        return Math.max(0.0, framesGiven / rate - PERIODS_AHEAD * period + Math.min(period, since));
    }

    @Override
    public synchronized void setVolume(int channel, int volume)
    {
        volumes[channel] = volume;
        changeMixerValue(channel, MidiEventController.VOLUME, volume, GeneralMidi.DEFAULT_VOLUME);
    }

    @Override
    public synchronized void setPan(int channel, int pan)
    {
        pans[channel] = pan;
        changeMixerValue(channel, MidiEventController.PAN, pan, GeneralMidi.CENTERED_PAN);
    }

    private void changeMixerValue(int channel, MidiEventController controller, int value, int defaultValue)
    {
        if ( playing ) {
            synthesizer.processEvent(MidiEvent.ofController(0, channel, controller,
                value == MidiPlayer.OF_THE_SEQUENCE ? findValue(channel, controller, defaultValue) : value));
        }
    }

    @Override
    public synchronized void setAudible(int channel, boolean inAudible)
    {
        audible[channel] = inAudible;
        synthesizer.setChannelAudible(channel, inAudible);
    }

    /**
    The value that the events given before left in a controller
    */
    private int findValue(int channel, MidiEventController controller, int defaultValue)
    {
        for ( int i = nextEvent - 1; i >= 0; i-- ) {
            final MidiEvent event = events.get(i);
            if ( event.getChannel() == channel && event.getController() == controller ) {
                return event.getData(1);
            }
        }
        return defaultValue;
    }

    private synchronized void goTo(double seconds)
    {
        start = seconds;
        framesGiven = 0;
        nextEvent = 0;
        prepare();
    }

    /**
    The synthesizer as the events before the position leave it
    */
    private void prepare()
    {
        synthesizer.reset(device.isOpen() ? device.getSampleRate() : SAMPLE_RATE);
        for ( int channel = 0; channel < GeneralMidi.CHANNELS; channel++ ) {
            synthesizer.setChannelAudible(channel, audible[channel]);
            giveMixerValue(channel, MidiEventController.VOLUME, volumes[channel]);
            giveMixerValue(channel, MidiEventController.PAN, pans[channel]);
        }
        while ( nextEvent < times.length && times[nextEvent] < start ) {
            final MidiEvent event = events.get(nextEvent);
            if ( !event.isKeyPress() && !event.isKeyRelease() ) {
                give(event);
            }
            nextEvent++;
        }
    }

    private void giveMixerValue(int channel, MidiEventController controller, int value)
    {
        if ( value != MidiPlayer.OF_THE_SEQUENCE ) {
            synthesizer.processEvent(MidiEvent.ofController(0, channel, controller, value));
        }
    }

    /**
    Gives an event to the synthesizer, but a volume or a pan of a channel that
    has its own
    */
    private void give(MidiEvent event)
    {
        if ( !event.isOfChannel() ) {
            return;
        }
        final int channel = event.getChannel();
        if ( event.getController() == MidiEventController.VOLUME && volumes[channel] != MidiPlayer.OF_THE_SEQUENCE ||
             event.getController() == MidiEventController.PAN && pans[channel] != MidiPlayer.OF_THE_SEQUENCE ) {
            return;
        }
        synthesizer.processEvent(event);
    }

    /**
    The next frames: the ones up to each event, and the event
    */
    @Override
    public synchronized void fill(short[] samples, int frames)
    {
        final int rate = device.getSampleRate();
        if ( framesGiven == 0 ) {
            // The rate of the device is known only after it is open
            nextEvent = 0;
            prepare();
        }
        int given = 0;
        while ( given < frames ) {
            while ( nextEvent < times.length && frameOf(nextEvent, rate) <= framesGiven + given ) {
                give(events.get(nextEvent));
                nextEvent++;
            }
            int count = frames - given;
            if ( nextEvent < times.length ) {
                count = (int)Math.min(count, frameOf(nextEvent, rate) - framesGiven - given);
            }
            synthesizer.render(samples, given, count);
            given += count;
        }
        framesGiven += frames;
        lastFillTime = System.nanoTime();
    }

    private double frameOf(int event, int rate)
    {
        return Math.ceil((times[event] - start) * rate);
    }

    /**
    The channels change while they are heard
    */
    @Override
    public boolean isLive()
    {
        return true;
    }
}
