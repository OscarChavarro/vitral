package vsdk.toolkit.media.music;

/**
Plays the messages of MIDI when they are given, as the ones of the keyboard of a piano, and keeps the wave of what is
heard. A `MidiEngine` plays a sequence instead.

Its methods are called from the thread of the user and do not wait for the one of the sound.
*/
public interface MidiLiveEngine
{
    /**
    Gives a message of a channel to the synthesizer now. The first one opens the sound.
    */
    void processEvent(MidiEvent event);

    /**
    Silence, and the sound closed until the next message
    */
    void stop();

    /**
    Takes the last samples that were made, both sides joined, from -1 to 1 and from the oldest one, silence included
    */
    /// BORROW: `samplesRef`: valid during the call.
    void readWave(double[] samplesRef);

    /**
    The frames of a second of the wave
    */
    int getSampleRate();
}
