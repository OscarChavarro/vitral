#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Math.h"
#include "vsdk/toolkit/media/music/synthesis/FmEnvelope.h"
#include "vsdk/toolkit/media/music/synthesis/FmOperator.h"
#include "vsdk/toolkit/media/music/synthesis/FmVoice.h"
#include "vsdk/toolkit/media/music/synthesis/FmWaveform.h"
#include "vsdk/toolkit/media/music/synthesis/OplRegisters.h"

// The bits of the register 0x20
static const int TREMOLO = 0x80;
static const int VIBRATO = 0x40;
static const int HELD = 0x20;
static const int SCALED_BY_PITCH = 0x10;
// The bit of the register 0xC0
static const int ADDITIVE = 0x01;
/// The decibels of a step of the level and of the sustain level
static const double LEVEL_STEP = 0.75;
static const double SUSTAIN_STEP = 3.0;
/// The last sustain level is much lower than the one before
static const double LAST_SUSTAIN = 93.0;
// The decibels lost in each octave, and the times of the frequency, for each value of their bits
static const double SCALINGS[] = {0.0, 3.0, 1.5, 6.0};
static const double FACTORS[] = {0.5, 1.0, 2.0, 3.0, 4.0, 5.0, 6.0, 7.0, 8.0, 9.0, 10.0, 10.0, 12.0, 12.0, 15.0, 15.0};
static const FmWaveform WAVEFORMS[] = {FmWaveform::SINE, FmWaveform::HALF_SINE, FmWaveform::ABSOLUTE_SINE,
                                       FmWaveform::QUARTER_SINE, FmWaveform::DOUBLE_SINE,
                                       FmWaveform::DOUBLE_ABSOLUTE_SINE, FmWaveform::SQUARE,
                                       FmWaveform::LOGARITHMIC_SAWTOOTH};
static const int WAVEFORM_COUNT = 8;

FmOperator OplRegisters::operatorOf(int flags, int levels, int attackAndDecay, int sustainAndRelease, int waveform)
{
    const int sustain = (sustainAndRelease >> 4) & 0x0F;
    const FmEnvelope envelope((attackAndDecay >> 4) & 0x0F, attackAndDecay & 0x0F,
                              sustain == 0x0F ? LAST_SUSTAIN : sustain * SUSTAIN_STEP, sustainAndRelease & 0x0F,
                              (flags & HELD) != 0, (flags & SCALED_BY_PITCH) != 0);
    return FmOperator(envelope, WAVEFORMS[waveform & 0x07], FACTORS[flags & 0x0F], (levels & 0x3F) * LEVEL_STEP,
                      SCALINGS[(levels >> 6) & 0x03], (flags & TREMOLO) != 0, (flags & VIBRATO) != 0);
}

FmVoice OplRegisters::voiceOf(const FmOperator &modulator, const FmOperator &carrier, int connection, int keyOffset)
{
    return FmVoice(modulator, carrier, (connection >> 1) & 0x07, (connection & ADDITIVE) != 0, keyOffset);
}

int OplRegisters::flagsOf(const FmOperator &source)
{
    const FmEnvelope &envelope = source.getEnvelope();
    return (source.hasTremolo() ? TREMOLO : 0) | (source.hasVibrato() ? VIBRATO : 0) | (envelope.isHeld() ? HELD : 0) |
           (envelope.isScaledByPitch() ? SCALED_BY_PITCH : 0) | indexOf(FACTORS, 16, source.getFrequencyFactor());
}

int OplRegisters::levelsOf(const FmOperator &source)
{
    const int level = (int)(Math::round(source.getLevel() / LEVEL_STEP));
    return (indexOf(SCALINGS, 4, source.getLevelScaling()) << 6) | Math::min(0x3F, level);
}

int OplRegisters::attackAndDecayOf(const FmOperator &source)
{
    return (source.getEnvelope().getAttackRate() << 4) | source.getEnvelope().getDecayRate();
}

int OplRegisters::sustainAndReleaseOf(const FmOperator &source)
{
    const int sustain = (int)(Math::round(source.getEnvelope().getSustainLevel() / SUSTAIN_STEP));
    return (Math::min(0x0F, sustain) << 4) | source.getEnvelope().getReleaseRate();
}

int OplRegisters::waveformOf(const FmOperator &source)
{
    int i;
    int index = 0;
    for (i = 0; i < WAVEFORM_COUNT; i++)
    {
        if (WAVEFORMS[i] == source.getWaveform())
        {
            index = i;
        }
    }
    return index;
}

int OplRegisters::connectionOf(const FmVoice &voice)
{
    return (voice.getFeedback() << 1) | (voice.isAdditive() ? ADDITIVE : 0);
}

int OplRegisters::indexOf(const double *tableRef, long length, double value)
{
    int i;
    int nearest = 0;
    for (i = 1; i < length; i++)
    {
        if (Math::abs(tableRef[i] - value) < Math::abs(tableRef[nearest] - value))
        {
            nearest = i;
        }
    }
    return nearest;
}
