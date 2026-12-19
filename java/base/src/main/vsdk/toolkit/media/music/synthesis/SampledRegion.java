package vsdk.toolkit.media.music.synthesis;

import vsdk.toolkit.media.music.GeneralMidi;

/**
A recorded sound of a `SampledInstrument` and the keys that play it: its samples (mono, signed, of 16 bits), the pitch
that they have at their sample rate, and how they are played. The pitches are in semitones from the key 0.

The end of a sound with a loop is played again and again while the note is heard, from a frame to another one, which
may be between two samples: so a loop of some waves is in tune. A loop of both ways is played forward and backward in
turns; it is the same as a longer loop of one way, the one of `getLoopLength` and `getPlayedSample`.
*/
public final class SampledRegion
{
    private final short[] samples;
    private final int sampleRate;
    private final double rootPitch;
    private double lowPitch;
    private double highPitch;
    private double loopStart;
    private double loopEnd;
    private boolean loopedBothWays;
    private int scaleKey;
    private double scale;
    private double balance;
    private SampledEnvelope envelope;
    private SampledOscillation tremolo;
    private SampledOscillation vibrato;

    /**
    The sound of a pitch, for every key, without a loop, a tremolo nor a vibrato, at both sides and with the flat
    envelope
    */
    public SampledRegion(short[] inSamples, int inSampleRate, double inRootPitch)
    {
        samples = inSamples;
        sampleRate = inSampleRate;
        rootPitch = inRootPitch;
        lowPitch = 0.0;
        highPitch = GeneralMidi.KEYS;
        loopStart = 0.0;
        loopEnd = 0.0;
        loopedBothWays = false;
        scaleKey = 0;
        scale = 1.0;
        balance = 0.0;
        envelope = SampledEnvelope.flat();
        tremolo = SampledOscillation.still();
        vibrato = SampledOscillation.still();
    }

    public short[] getSamples()
    {
        return samples;
    }

    public int getSampleRate()
    {
        return sampleRate;
    }

    public double getRootPitch()
    {
        return rootPitch;
    }

    public double getLowPitch()
    {
        return lowPitch;
    }

    public double getHighPitch()
    {
        return highPitch;
    }

    /**
    The pitches of the keys that play it
    */
    public void setPitches(double low, double high)
    {
        lowPitch = low;
        highPitch = high;
    }

    public boolean hasLoop()
    {
        return loopEnd > loopStart;
    }

    public double getLoopStart()
    {
        return loopStart;
    }

    public double getLoopEnd()
    {
        return loopEnd;
    }

    public boolean isLoopedBothWays()
    {
        return loopedBothWays;
    }

    /**
    @param start the first frame of the loop, and the parts of one
    @param end the frame after the last one of the loop; the loop of both ways turns there
    */
    public void setLoop(double start, double end, boolean bothWays)
    {
        loopStart = start;
        loopEnd = Math.min(end, samples.length);
        loopedBothWays = bothWays;
    }

    /**
    The frames that are played before the loop starts again, 0 without a loop
    */
    public double getLoopLength()
    {
        if ( !hasLoop() ) {
            return 0.0;
        }
        return loopedBothWays ? 2.0 * (loopEnd - loopStart) : loopEnd - loopStart;
    }

    /**
    The frame of the samples that is heard at a frame since the start of the note, as if the loops were not there
    */
    public int getPlayedFrame(int frame)
    {
        if ( !hasLoop() ) {
            return frame;
        }
        int place = frame;
        final int start = (int)Math.round(loopStart);
        final int length = Math.max(1, (int)Math.round(getLoopLength()));
        if ( place >= start + length ) {
            place = start + (place - start) % length;
        }
        if ( loopedBothWays && place >= start + length / 2 ) {
            place = 2 * start + length - 1 - place;
        }
        return place;
    }

    /**
    The sample of a frame of `getPlayedFrame`: silence after the end of a sound without a loop
    */
    public int getPlayedSample(int frame)
    {
        final int place = getPlayedFrame(frame);
        return place < 0 || place >= samples.length ? 0 : samples[place];
    }

    /**
    The key that sounds with its own pitch, whatever the scale is
    */
    public int getScaleKey()
    {
        return scaleKey;
    }

    /**
    The semitones from a key to the next one: 1 in a musical instrument, and 0 in a percussion that has always the same
    pitch
    */
    public double getScale()
    {
        return scale;
    }

    public void setScale(int key, double semitones)
    {
        scaleKey = key;
        scale = semitones;
    }

    /**
    The pitch that a key gives to it
    */
    public double pitchOf(int key)
    {
        return scaleKey + (key - scaleKey) * scale;
    }

    /**
    Where it is heard, from -1 (left) to 1 (right), around the place of its channel
    */
    public double getBalance()
    {
        return balance;
    }

    public void setBalance(double value)
    {
        balance = value;
    }

    public SampledEnvelope getEnvelope()
    {
        return envelope;
    }

    public void setEnvelope(SampledEnvelope value)
    {
        envelope = value;
    }

    public SampledOscillation getTremolo()
    {
        return tremolo;
    }

    public void setTremolo(SampledOscillation value)
    {
        tremolo = value;
    }

    public SampledOscillation getVibrato()
    {
        return vibrato;
    }

    public void setVibrato(SampledOscillation value)
    {
        vibrato = value;
    }
}
