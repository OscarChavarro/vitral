package vsdk.toolkit.media.music.synthesis;

import vsdk.toolkit.media.music.GeneralMidi;

/**
A note of `SampledSynthesizer`, played with one of the regions of its instrument
*/
final class SampledSynthesizerVoice extends PlayedVoice
{
    private static final double KEYS_OF_OCTAVE = 12.0;
    /// The steps of a sample of 16 bits at each side of the silence
    private static final double FULL_SCALE = 32768.0;

    /// BORROW: region of an instrument of the bank, or null; must live while the note is heard.
    private SampledRegion regionRef;
    private final SampledEnvelopeState envelope;
    private double sampleRate;
    private boolean active;
    /// Whether the release of the key is heard: a percussion without a loop sounds until its end
    private boolean endsWithKey;
    private double pan;
    private boolean audible;
    /// The semitones from the pitch of the samples to what sounds, without the bend
    private double transposition;
    private double bend;
    /// The frame of the region that sounds, and the seconds since the start
    private double position;
    private double time;
    private double loss;
    /// The gain at the end of the last block
    private double gain;

    SampledSynthesizerVoice()
    {
        regionRef = null;
        envelope = new SampledEnvelopeState();
        sampleRate = 1.0;
        active = false;
        endsWithKey = true;
        pan = GeneralMidi.CENTERED_PAN;
        audible = true;
        transposition = 0.0;
        bend = 0.0;
        position = 0.0;
        time = 0.0;
        loss = 0.0;
        gain = 0.0;
    }

    private static double amplitudeOf(double decibels)
    {
        return decibels >= SampledEnvelope.SILENCE ? 0.0 : Math.pow(10.0, -decibels / 20.0);
    }

    private double sampleAt(double place)
    {
        final int frame = (int)place;
        final double part = place - frame;
        final double before = neighbourAt(frame - 1);
        final double here = neighbourAt(frame);
        final double next = neighbourAt(frame + 1);
        final double later = neighbourAt(frame + 2);
        final double slope = 0.5 * (next - before);
        final double nextSlope = 0.5 * (later - here);
        final double difference = here - next;
        return (((2.0 * difference + slope + nextSlope) * part - 3.0 * difference - 2.0 * slope - nextSlope) * part +
            slope) * part + here;
    }

    private double neighbourAt(int frame)
    {
        final short[] samples = regionRef.getSamples();
        final int place = Math.max(0, frame);
        return place < samples.length ? samples[place] : regionRef.getPlayedSample(place);
    }

    void setSampleRate(double value)
    {
        sampleRate = value;
    }

    /**
    Starts the note, instead of the one that it had
    @param pitch the one of the key, in semitones from the key 0, without the bend
    @param inBend the semitones of the pitch bend of the channel
    @param percussion whether it is a note of the percussion channel
    */
    void start(SampledRegion inRegion, double pitch, double inBend, boolean percussion)
    {
        regionRef = inRegion;
        envelope.start(inRegion.getEnvelope());
        active = true;
        endsWithKey = SampledVoiceMonitor.endsWithKey(inRegion, percussion);
        transposition = pitch - inRegion.getRootPitch();
        bend = inBend;
        position = 0.0;
        time = 0.0;
        loss = 0.0;
        gain = 0.0;
    }

    @Override
    protected void releaseSound()
    {
        if ( endsWithKey ) {
            envelope.release();
        }
    }

    @Override
    protected void silence()
    {
        active = false;
    }

    @Override
    public boolean isActive()
    {
        return active;
    }

    @Override
    protected void setBend(double value)
    {
        bend = value;
    }

    @Override
    protected void setLoss(double decibels)
    {
        loss = decibels;
    }

    @Override
    protected void setPlace(int inPan, boolean inAudible)
    {
        final double balance = regionRef == null ? 0.0 : regionRef.getBalance();
        final double place = inPan + balance * GeneralMidi.CENTERED_PAN;
        pan = Math.max(0.0, Math.min(GeneralMidi.LAST_VALUE, place));
        audible = inAudible;
    }

    /**
    The place of the channel and of the region, from 0 (left) to 127 (right)
    */
    double getPan()
    {
        return pan;
    }

    boolean isAudible()
    {
        return audible;
    }

    /**
    Adds a block of samples of the note to the ones of both sides
    */
    /// BORROW: `leftSideRef`, `rightSideRef`: valid during the call.
    void addTo(double[] leftSideRef, double[] rightSideRef, int samples, double left, double right)
    {
        final double seconds = samples / sampleRate;
        envelope.advance(seconds);
        active = active && !envelope.isEnded();
        final SampledOscillation tremolo = regionRef.getTremolo();
        final SampledOscillation vibrato = regionRef.getVibrato();
        double nextGain = active ? amplitudeOf(envelope.getLoss() + loss) / FULL_SCALE : 0.0;
        if ( !tremolo.isStill() ) {
            nextGain *= 1.0 - 0.5 * tremolo.getDepth() * (1.0 + tremolo.valueAt(time));
        }
        final double moved = vibrato.isStill() ? 0.0 : vibrato.getDepth() * vibrato.valueAt(time);
        final double step = regionRef.getSampleRate() / sampleRate *
                            Math.pow(2.0, (transposition + bend + moved) / KEYS_OF_OCTAVE);
        final double gainStep = (nextGain - gain) / samples;
        final double loopStart = regionRef.getLoopStart();
        final double loopLength = regionRef.getLoopLength();
        final double turn = regionRef.isLoopedBothWays() ? loopStart + 0.5 * loopLength : loopStart + loopLength;
        final double end = loopLength > 0.0 ? loopStart + loopLength : regionRef.getSamples().length;

        for ( int i = 0; i < samples; i++ ) {
            while ( position >= end ) {
                if ( loopLength <= 0.0 ) {
                    active = false;
                    return;
                }
                position -= loopLength;
            }
            final double place = position >= turn && loopLength > 0.0 ? 2.0 * turn - position : position;
            gain += gainStep;
            final double sample = sampleAt(place) * gain;
            leftSideRef[i] += sample * left;
            rightSideRef[i] += sample * right;
            position += step;
        }
        gain = nextGain;
        time += seconds;
    }
}
