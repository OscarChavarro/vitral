#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Math.h"
#include "vsdk/toolkit/media/music/synthesis/FmOperator.h"
#include "vsdk/toolkit/media/music/synthesis/FmSynthesizer.h"
#include "vsdk/toolkit/media/music/synthesis/FmSynthesizerOperator.h"
#include "vsdk/toolkit/media/music/synthesis/FmVoice.h"
#include "vsdk/toolkit/media/music/synthesis/OplChip.h"
#include "vsdk/toolkit/media/music/synthesis/OplRegisters.h"
#include "vsdk/toolkit/media/music/synthesis/OplSynthesizerVoice.h"

/// The decibels of each step of the level of an operator, and its last step
static const double LEVEL_STEP = 0.75;
static const int LAST_LEVEL = 0x3F;
static const int SCALING = 0xC0;
static const int FASTEST_RELEASE = 0x0F;
static const int LAST_FREQUENCY = 1023;
static const int LAST_BLOCK = 7;
/// The bits of the phase of the chip, with the ones that a block moves
static const double PHASE = 1048576.0;
/// A channel of the chip is at one side or at both: the pans from which the driver of Doom leaves one
static const int LAST_LEFT_PAN = 48;
static const int FIRST_RIGHT_PAN = 96;

OplSynthesizerVoice::OplSynthesizerVoice(OplChip &inChip, int inPlace)
    : chip(inChip), place(inPlace), data(), pitch(0.0), blockAndFrequency(0), connection(0), sides(0), loss(0),
      heard(TRUE)
{
}

void OplSynthesizerVoice::start(const FmVoice &inData, double inPitch, double bend)
{
    data = inData;
    pitch = inPitch;
    // The chip starts a note only when its key goes down
    writeToChannel(OplChip::KEY_AND_BLOCK, blockAndFrequency);
    writeOperator(data.getModulator(), FALSE);
    writeOperator(data.getCarrier(), TRUE);
    connection = OplRegisters::connectionOf(data);
    writePitch(bend, OplChip::PRESSED);
}

void OplSynthesizerVoice::writeOperator(const FmOperator &source, BOOLEAN carrier)
{
    writeToOperator(OplChip::FLAGS, carrier, OplRegisters::flagsOf(source));
    writeToOperator(OplChip::LEVELS, carrier, OplRegisters::levelsOf(source));
    writeToOperator(OplChip::ATTACK_AND_DECAY, carrier, OplRegisters::attackAndDecayOf(source));
    writeToOperator(OplChip::SUSTAIN_AND_RELEASE, carrier, OplRegisters::sustainAndReleaseOf(source));
    writeToOperator(OplChip::WAVEFORM, carrier, OplRegisters::waveformOf(source));
}

void OplSynthesizerVoice::releaseOperators()
{
    writeToChannel(OplChip::KEY_AND_BLOCK, blockAndFrequency);
}

void OplSynthesizerVoice::silence()
{
    writeToOperator(OplChip::SUSTAIN_AND_RELEASE, FALSE, FASTEST_RELEASE);
    writeToOperator(OplChip::SUSTAIN_AND_RELEASE, TRUE, FASTEST_RELEASE);
    releaseOperators();
}

BOOLEAN OplSynthesizerVoice::isActive() const
{
    return !chip.isSilent(place);
}

void OplSynthesizerVoice::setBend(double bend)
{
    writePitch(bend, isReleased() ? 0 : OplChip::PRESSED);
}

void OplSynthesizerVoice::writePitch(double bend, int key)
{
    const double steps = FmSynthesizer::frequencyOf(pitch + bend) * PHASE / OplChip::SAMPLE_RATE;
    int block = 0;
    while (block < LAST_BLOCK && Math::round(steps / (1 << block)) > LAST_FREQUENCY)
    {
        block++;
    }
    const int frequency = Math::min(LAST_FREQUENCY, (int)Math::round(steps / (1 << block)));
    blockAndFrequency = (block << 2) | (frequency >> 8);
    writeToChannel(OplChip::FREQUENCY, frequency & 0xFF);
    writeToChannel(OplChip::KEY_AND_BLOCK, blockAndFrequency | key);
}

void OplSynthesizerVoice::setLoss(double decibels)
{
    loss = Math::min(LAST_LEVEL, (int)Math::round(decibels / LEVEL_STEP));
    writeLevels();
    // The last level of the chip is not the silence
    heard = decibels < FmSynthesizerOperator::SILENCE;
    writeSides();
}

void OplSynthesizerVoice::writeLevels()
{
    const int steps = sides != 0 || chip.isOpl3() ? loss : LAST_LEVEL;
    const int carrierLevels = OplRegisters::levelsOf(data.getCarrier());
    writeToOperator(OplChip::LEVELS, TRUE,
                    (carrierLevels & SCALING) | Math::min(LAST_LEVEL, (carrierLevels & LAST_LEVEL) + steps));
    if (data.isAdditive())
    {
        const int modulatorLevels = OplRegisters::levelsOf(data.getModulator());
        writeToOperator(OplChip::LEVELS, FALSE,
                        (modulatorLevels & SCALING) | Math::max(modulatorLevels & LAST_LEVEL, steps));
    }
}

void OplSynthesizerVoice::setPlace(int pan, BOOLEAN audible)
{
    sides = 0;
    if (audible)
    {
        sides |= pan < FIRST_RIGHT_PAN ? OplChip::LEFT : 0;
        sides |= pan > LAST_LEFT_PAN ? OplChip::RIGHT : 0;
    }
    if (!chip.isOpl3())
    {
        writeLevels();
    }
    writeSides();
}

void OplSynthesizerVoice::writeSides()
{
    writeToChannel(OplChip::CONNECTION, connection | (heard ? sides : 0));
}

void OplSynthesizerVoice::writeToChannel(int first, int value)
{
    chip.write(OplChip::channelRegisterOf(first, place), value);
}

void OplSynthesizerVoice::writeToOperator(int first, BOOLEAN carrier, int value)
{
    chip.write(OplChip::operatorRegisterOf(first, place, carrier), value);
}
