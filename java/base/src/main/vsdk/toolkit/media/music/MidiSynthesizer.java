package vsdk.toolkit.media.music;

/**
What gives sound to the messages of the 16 channels of MIDI: a synthesizer
with its instruments. A `MidiPlayer` gives it the messages of a sequence at
their time, and asks for the samples between them.
*/
public interface MidiSynthesizer
{
    /**
    Silence, with the values of General MIDI in every channel: the program 0,
    the default volume, the centered pan... The channels that are not audible
    stay so.
    @param sampleRate the frames of a second of the next samples
    */
    void reset(int sampleRate);

    /**
    Takes a message of a channel; the other events do nothing
    */
    void processEvent(MidiEvent event);

    /**
    Whether a channel is heard: its notes play in any case, so that they are
    heard as soon as it is audible again
    */
    void setChannelAudible(int channel, boolean audible);

    /**
    Writes the next frames, with two samples each one, at the left and at the
    right
    @param firstFrame the first frame of samples to write
    */
    /// BORROW: `samplesRef`: valid during the call.
    void render(short[] samplesRef, int firstFrame, int frames);
}
