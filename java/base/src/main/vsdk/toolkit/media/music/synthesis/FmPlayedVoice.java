package vsdk.toolkit.media.music.synthesis;

/**
A voice of a synthesizer of FM, which plays one of the voices of the instrument of a note: `FmNotes` gives it the notes
and the changes of their channel.
*/
public abstract class FmPlayedVoice
{
    private boolean released;
    private int channel;
    private int key;
    private int velocity;
    /// The order in which the notes started
    private int order;
    /// Whether it plays the second voice of its instrument
    private boolean second;

    protected FmPlayedVoice()
    {
        released = true;
        channel = 0;
        key = 0;
        velocity = 0;
        order = 0;
        second = false;
    }

    /**
    Gives it a note, which `start` plays then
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
        releaseOperators();
    }

    /**
    Starts the note, instead of the one that it had
    @param pitch the semitones from the key 0 to what sounds, with the tuning of the voice and without the bend
    @param bend the semitones of the pitch bend of the channel
    */
    protected abstract void start(FmVoice data, double pitch, double bend);

    protected abstract void releaseOperators();

    /**
    Ends the note at once
    */
    protected abstract void silence();

    /**
    Whether the note is heard yet, or may be
    */
    public abstract boolean isActive();

    protected abstract void setBend(double bend);

    /**
    The decibels that the velocity and the channel take from the note: from the
    operators that are heard, since the level of a modulator is the color of the
    sound. The modulator that is heard loses the greater of its level and this
    loss, not both, as the sound driver of Doom does.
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
