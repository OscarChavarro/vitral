#ifndef __RECEIVER_SIGNALS__
#define __RECEIVER_SIGNALS__

#include "java/util/ArrayList.txx"

class ImpulseResponse;
class PcmSound;

/**
What some receivers hear, in pascals, with a channel for each one. Each sound that arrives is added to what
the channel had. Nothing is adjusted nor cut before `toSound`.
*/
class ReceiverSignals final {
  private:
    int sampleRate;
    java::ArrayList<java::ArrayList<double>> channels;

  public:
    /** In silence */
    ReceiverSignals(int channelCount, int sampleRate);

    int getSampleRate() const { return sampleRate; }
    int getChannelCount() const { return (int)channels.size(); }
    /** Without the silence after the last sound */
    const java::ArrayList<double> &getChannel(int channel) const { return channels.get(channel); }

    /**
    Adds a sound through a response
    @param samples from -1 to 1, with the sample rate of the signals
    @param response with its gains in pascals for a sample of 1, as `AcousticSynthesizer` gives it
    */
    void add(int channel, const java::ArrayList<float> &samples, const ImpulseResponse &response);

    /** The largest absolute value of all the channels */
    double getPeakPressure() const;
    /**
    A sound of 16 bits
    @param fullScalePressure the pascals of the largest sample
    @param clippedCount the samples that did not fit, and were cut
    @throws IllegalArgumentException if the pressure is not positive
    */
    /// OWN (return): new object; the caller deletes it.
    PcmSound *toSound(double fullScalePressure, long &clippedCount) const;
};

#endif
