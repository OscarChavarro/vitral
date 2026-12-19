#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Math.h"
#include "vsdk/toolkit/media/music/GeneralMidi.h"
#include "vsdk/toolkit/media/music/synthesis/SampledEnvelope.h"
#include "vsdk/toolkit/media/music/synthesis/SampledOscillation.h"
#include "vsdk/toolkit/media/music/synthesis/SampledRegionText.h"

static const double REFERENCE_PITCH = 69.0;
static const double REFERENCE_FREQUENCY = 440.0;
static const double KEYS_OF_OCTAVE = 12.0;
static const double CENTS = 100.0;

/**
As Java, which rounds the halves up
*/
static long roundUp(double value)
{
    return (long)Math::floor(value + 0.5);
}

static String rounded(double value)
{
    return String::valueOf(roundUp(value));
}

String SampledRegionText::describeNumber(double value, int decimals)
{
    long unit = 1;
    int i;

    for (i = 0; i < decimals; i++)
    {
        unit *= 10;
    }
    const long steps = roundUp(Math::abs(value) * unit);
    String text(value < 0.0 && steps > 0 ? "-" : "");
    text += String::valueOf(steps / unit);
    if (decimals == 0)
    {
        return text;
    }
    const String digits = String::valueOf(steps % unit);
    text += ".";
    for (i = digits.length(); i < decimals; i++)
    {
        text += "0";
    }
    text += digits;
    return text;
}

String SampledRegionText::describeTime(double seconds)
{
    String text = seconds < 1.0 ? rounded(1000.0 * seconds) : describeNumber(seconds, 2);

    text += seconds < 1.0 ? " ms" : " s";
    return text;
}

String SampledRegionText::describeFrequency(double pitch)
{
    String text =
        describeNumber(REFERENCE_FREQUENCY * Math::pow(2.0, (pitch - REFERENCE_PITCH) / KEYS_OF_OCTAVE), 1);

    text += " Hz";
    return text;
}

String SampledRegionText::describePitch(double pitch)
{
    const int key = Math::max(0, (int)roundUp(pitch));
    const long cents = roundUp(CENTS * (pitch - key));
    String text = GeneralMidi::getNoteName(key);

    if (cents != 0)
    {
        text += cents > 0 ? " +" : " ";
        text += String::valueOf(cents);
        text += " cents";
    }
    return text;
}

String SampledRegionText::describeLoss(double loss)
{
    if (loss >= SampledEnvelope::UNHEARD)
    {
        return "silence";
    }
    String text = describeNumber(-loss, 1);
    text += " dB";
    return text;
}

String SampledRegionText::describeBalance(double balance)
{
    const long part = roundUp(100.0 * Math::abs(balance));

    if (part == 0)
    {
        return "center";
    }
    String text = String::valueOf(part);
    text += " % to the ";
    text += balance < 0.0 ? "left" : "right";
    return text;
}

String SampledRegionText::describeScale(double scale)
{
    if (scale == 0.0)
    {
        return "every key has the same pitch";
    }
    String text = rounded(CENTS * scale);
    text += " cents from key to key";
    return text;
}

String SampledRegionText::describeOscillation(const SampledOscillation &oscillation, BOOLEAN vibrato)
{
    if (oscillation.isStill())
    {
        return "none";
    }
    String text = describeNumber(oscillation.getFrequency(), 1);
    text += " Hz, ";
    text += rounded((vibrato ? CENTS : 100.0) * oscillation.getDepth());
    text += vibrato ? " cents" : " % of the loudness";
    if (oscillation.getSweep() > 0.0)
    {
        text += ", whole in ";
        text += describeTime(oscillation.getSweep());
    }
    return text;
}
