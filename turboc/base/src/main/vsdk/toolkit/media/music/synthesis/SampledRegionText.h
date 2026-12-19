#ifndef __VSDK_SAMPLED_REGION_TEXT__
#define __VSDK_SAMPLED_REGION_TEXT__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"

class SampledOscillation;

/**
Says in words what the numbers of a `SampledRegion` are

C++ port of Java's `vsdk.toolkit.media.music.synthesis.SampledRegionText`.
*/
class SampledRegionText
{
  private:
    SampledRegionText();

  public:
    /**
    A number with some decimals, as 0.05
    */
    static String describeNumber(double value, int decimals);

    /**
    A time in milliseconds, or in seconds when it is longer than one
    */
    static String describeTime(double seconds);

    /**
    The hertz of a pitch in semitones from the key 0
    */
    static String describeFrequency(double pitch);

    /**
    The nearest note to a pitch, and the cents from it when they are not zero
    */
    static String describePitch(double pitch);

    /**
    A loudness, from the decibels that are lost
    */
    static String describeLoss(double loss);

    /**
    @param balance from -1 (left) to 1 (right)
    */
    static String describeBalance(double balance);

    /**
    @param scale the semitones from a key to the next one
    */
    static String describeScale(double scale);

    /**
    @param vibrato FALSE for a tremolo
    */
    static String describeOscillation(const SampledOscillation &oscillation, BOOLEAN vibrato);
};

#endif
