#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/media/music/synthesis/OplRegisterText.h"

/// BORROW: string constants; never deleted.
static const char *const FACTORS[] = {"0.5", "1", "2",  "3",  "4",  "5",  "6",  "7",
                                      "8",   "9", "10", "10", "12", "12", "15", "15"};
/// BORROW: string constants; never deleted.
static const char *const SCALINGS[] = {"the same in every octave", "-3 dB in each octave", "-1.5 dB in each octave",
                                       "-6 dB in each octave"};
/// BORROW: string constants; never deleted.
static const char *const WAVEFORMS[] = {"sine",         "half sine",           "absolute sine",
                                        "quarter sine", "double sine",         "double absolute sine",
                                        "square",       "logarithmic sawtooth"};
static const int HUNDREDTHS_OF_LEVEL = 75;

OplRegisterText::OplRegisterText()
{
}

String OplRegisterText::withByte(int value, const String &text)
{
    static const char DIGITS[] = "0123456789ABCDEF";
    char digits[3];
    String withByte("0x");

    digits[0] = DIGITS[(value >> 4) & 0x0F];
    digits[1] = DIGITS[value & 0x0F];
    digits[2] = '\0';
    withByte += digits;
    withByte += ": ";
    withByte += text;
    return withByte;
}

String OplRegisterText::describeFlags(int flags)
{
    String text("factor ");

    text += FACTORS[flags & 0x0F];
    text += (flags & 0x20) != 0 ? ", held" : ", not held";
    text += (flags & 0x80) != 0 ? ", tremolo" : "";
    text += (flags & 0x40) != 0 ? ", vibrato" : "";
    text += (flags & 0x10) != 0 ? ", rates by pitch" : "";
    return text;
}

String OplRegisterText::describeAttackAndDecay(int attackAndDecay)
{
    String text("attack ");

    text += String::valueOf((attackAndDecay >> 4) & 0x0F);
    text += ", decay ";
    text += String::valueOf(attackAndDecay & 0x0F);
    return text;
}

String OplRegisterText::describeSustainAndRelease(int sustainAndRelease)
{
    const int sustain = (sustainAndRelease >> 4) & 0x0F;
    String text(sustain == 0 ? "sustain " : "sustain -");

    text += String::valueOf(sustain == 0x0F ? 93 : 3 * sustain);
    text += " dB, release ";
    text += String::valueOf(sustainAndRelease & 0x0F);
    return text;
}

String OplRegisterText::describeWaveform(int waveform)
{
    return WAVEFORMS[waveform & 0x07];
}

String OplRegisterText::describeScaling(int levels)
{
    return SCALINGS[(levels >> 6) & 0x03];
}

String OplRegisterText::describeLevel(int levels)
{
    const int hundredths = (levels & 0x3F) * HUNDREDTHS_OF_LEVEL;
    const int rest = hundredths % 100;
    String text("-");

    if (hundredths == 0)
    {
        return "0 dB";
    }
    text += String::valueOf(hundredths / 100);
    if (rest == 50)
    {
        text += ".5";
    }
    else if (rest != 0)
    {
        text += ".";
        text += String::valueOf(rest);
    }
    text += " dB";
    return text;
}

String OplRegisterText::describeConnection(int connection)
{
    String text((connection & 0x01) != 0 ? "both operators heard" : "the modulator moves the carrier");

    text += ", feedback ";
    text += String::valueOf((connection >> 1) & 0x07);
    return text;
}
