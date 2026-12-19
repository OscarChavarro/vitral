#ifndef __VSDK_FM_PLAYED_VOICE__
#define __VSDK_FM_PLAYED_VOICE__

class FmVoice;

/**
A voice of a synthesizer of FM, which plays one of the voices of the instrument of a note: `FmNotes` gives it the notes
and the changes of their channel.

C++ port of Java's `vsdk.toolkit.media.music.synthesis.FmPlayedVoice`.
*/
class FmPlayedVoice
{
  private:
    bool released;
    int channel;
    int key;
    int velocity;
    /// The order in which the notes started
    int order;
    /// Whether it plays the second voice of its instrument
    bool second;

  protected:
    FmPlayedVoice();

  public:
    virtual ~FmPlayedVoice();

    /**
    Gives it a note, which `start` plays then
    */
    void take(int inChannel, int inKey, int inVelocity, int inOrder, bool inSecond);

    /**
    The key of the note is released: it ends with its envelopes
    */
    void release();

    /**
    Starts the note, instead of the one that it had
    @param pitch the semitones from the key 0 to what sounds, with the tuning of the voice and without the bend
    @param bend the semitones of the pitch bend of the channel
    */
    virtual void start(const FmVoice &data, double pitch, double bend) = 0;

    virtual void releaseOperators() = 0;

    /**
    Ends the note at once
    */
    virtual void silence() = 0;

    /**
    Whether the note is heard yet, or may be
    */
    virtual bool isActive() const = 0;

    virtual void setBend(double bend) = 0;

    /**
    The decibels that the velocity and the channel take from the note: from the
    operators that are heard, since the level of a modulator is the color of the
    sound. The modulator that is heard loses the greater of its level and this
    loss, not both, as the sound driver of Doom does.
    */
    virtual void setLoss(double decibels) = 0;

    /**
    @param pan from 0 (left) to 127 (right)
    @param audible whether the channel is heard: the note goes on in any case
    */
    virtual void setPlace(int pan, bool audible) = 0;

    bool isReleased() const;

    int getChannel() const;

    int getKey() const;

    int getVelocity() const;

    int getOrder() const;

    bool isSecond() const;
};

inline bool FmPlayedVoice::isReleased() const
{
    return released;
}

inline int FmPlayedVoice::getChannel() const
{
    return channel;
}

inline int FmPlayedVoice::getKey() const
{
    return key;
}

inline int FmPlayedVoice::getVelocity() const
{
    return velocity;
}

inline int FmPlayedVoice::getOrder() const
{
    return order;
}

inline bool FmPlayedVoice::isSecond() const
{
    return second;
}

#endif
