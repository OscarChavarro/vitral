package vsdk.toolkit.media.music.synthesis;

/**
A voice of a synthesizer, which plays a note, or a part of it: `MidiNotes` gives it the notes and the changes of their
channel.
*/
public abstract class PlayedVoice
{
    private boolean released;
    private int channel;
    private int key;
    private int velocity;
    /// The order in which the notes started
    private int order;
    /// Whether it plays the second voice of its instrument
    private boolean second;

    protected PlayedVoice()
    {
        released = true;
        channel = 0;
        key = 0;
        velocity = 0;
        order = 0;
        second = false;
    }

    /**
    Gives it a note, which the synthesizer starts then
    */
    final void take(int inChannel, int inKey, int inVelocity, int inOrder, boolean inSecond)
    {
        released = false;
        channel = inChannel;
        key = inKey;
        velocity = inVelocity;
        order = inOrder;
        second = inSecond;
    }

    /**
    The key of the note is released: it ends with its envelopes
    */
    final void release()
    {
        released = true;
        releaseSound();
    }

    /**
    What `release` does to the sound
    */
    protected abstract void releaseSound();

    /**
    Ends the note at once
    */
    protected abstract void silence();

    /**
    Whether the note is heard yet, or may be
    */
    public abstract boolean isActive();

    /**
    @param bend the semitones of the pitch bend of the channel
    */
    protected abstract void setBend(double bend);

    /**
    The decibels that the velocity and the channel take from the note
    */
    protected abstract void setLoss(double decibels);

    /**
    @param pan from 0 (left) to 127 (right)
    @param audible whether the channel is heard: the note goes on in any case
    */
    protected abstract void setPlace(int pan, boolean audible);

    public final boolean isReleased()
    {
        return released;
    }

    public final int getChannel()
    {
        return channel;
    }

    public final int getKey()
    {
        return key;
    }

    public final int getVelocity()
    {
        return velocity;
    }

    final int getOrder()
    {
        return order;
    }

    final boolean isSecond()
    {
        return second;
    }
}
