#ifndef __VSDK_OPL_REGISTER_TEXT__
#define __VSDK_OPL_REGISTER_TEXT__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"

/**
Tells in words what the registers of the chips of the OPL family say, such as "0x21: factor 1, held", for the tools
that show the bytes of an instrument; `OplRegisters` converts the same registers to the model.

C++ port of Java's `vsdk.toolkit.media.music.synthesis.OplRegisterText`.
*/
class OplRegisterText
{
  private:
    OplRegisterText();

  public:
    /**
    A byte and what it says, such as "0x21: held"
    */
    static String withByte(int value, const String &text);

    /**
    The register at 0x20: the times of the frequency, whether the sound stays while the key is pressed, the tremolo,
    the vibrato, and whether the rates of the envelope grow much with the pitch
    */
    static String describeFlags(int flags);

    /**
    The register at 0x60
    */
    static String describeAttackAndDecay(int attackAndDecay);

    /**
    The register at 0x80: the sustain level, under the maximum, and the rate of the release
    */
    static String describeSustainAndRelease(int sustainAndRelease);

    /**
    The register at 0xE0
    */
    static String describeWaveform(int waveform);

    /**
    The high bits of the register at 0x40: how the level falls with the pitch
    */
    static String describeScaling(int levels);

    /**
    The low bits of the register at 0x40, such as "-12.75 dB"
    */
    static String describeLevel(int levels);

    /**
    The register at 0xC0: what the modulator does, and how much it moves its own phase
    */
    static String describeConnection(int connection);
};

#endif
