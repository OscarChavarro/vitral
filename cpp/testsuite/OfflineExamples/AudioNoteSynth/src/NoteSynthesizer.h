#ifndef __NOTE_SYNTHESIZER__
#define __NOTE_SYNTHESIZER__

class PcmSound;

/**
Makes notes in memory: a sine wave under an envelope of three parts of the same
length, the attack (from silence to the whole amplitude), the sustain (at the
whole amplitude) and the fade (back to silence)
*/
class NoteSynthesizer {
  private:
    static constexpr int BITS_PER_SAMPLE = 16;
    static constexpr double AMPLITUDE = 32767.0;

  public:
    /// The frequency of the note A over the middle C (La), in hertz
    static constexpr double CONCERT_PITCH = 440.0;

    /**
    The amplitude, from 0 to 1, at a part of the note: 0 is its start, 1 its end
    */
    static double envelopeAt(double part);

    /**
    A mono note of signed samples of 16 bits, owned by the caller: frequency in
    hertz, duration in seconds and sample rate in samples per second, positive
    */
    static PcmSound *synthesize(double frequency, double duration, int sampleRate);
};

#endif
