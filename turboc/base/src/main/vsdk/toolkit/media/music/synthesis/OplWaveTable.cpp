#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Math.h"
#include "vsdk/toolkit/media/music/synthesis/OplWaveTable.h"

/// A logarithm so great that its sample is 0
static const int SILENCE = 0x1000;
static const int LAST_LOGARITHM = 0x1FFF;

OplWaveTable::OplWaveTable()
{
    int i;

    for (i = 0; i < QUARTER; i++)
    {
        sines[i] = (int)Math::round(-OCTAVE * Math::log(Math::sin((i + 0.5) * Math::PI / HALF)) / Math::log(2.0));
    }
    for (i = 0; i < OCTAVE; i++)
    {
        powers[i] = 2 * (int)Math::round(1024.0 * Math::pow(2.0, (OCTAVE - 1.0 - i) / OCTAVE));
    }
}

const OplWaveTable &OplWaveTable::getTable()
{
    static const OplWaveTable table;
    return table;
}

int OplWaveTable::sampleOf(int waveform, int phase, int attenuation)
{
    const OplWaveTable &table = getTable();
    const int step = phase & (PERIOD - 1);
    const BOOLEAN secondHalf = step >= HALF;
    int logarithm;
    BOOLEAN negative = secondHalf;
    switch (waveform)
    {
    case 1:
        logarithm = secondHalf ? SILENCE : table.sineOf(step);
        negative = FALSE;
        break;
    case 2:
        logarithm = table.sineOf(step);
        negative = FALSE;
        break;
    case 3:
        logarithm = (step & QUARTER) != 0 ? SILENCE : table.sineOf(step);
        negative = FALSE;
        break;
    case 4:
        logarithm = secondHalf ? SILENCE : table.doubleSineOf(step);
        negative = !secondHalf && step >= QUARTER;
        break;
    case 5:
        logarithm = secondHalf ? SILENCE : table.doubleSineOf(step);
        negative = FALSE;
        break;
    case 6:
        logarithm = 0;
        break;
    case 7:
        logarithm = (secondHalf ? PERIOD - 1 - step : step) << 3;
        break;
    default:
        logarithm = table.sineOf(step);
        break;
    }
    logarithm = Math::min(LAST_LOGARITHM, logarithm + (attenuation << 3));
    const int sample = table.powers[logarithm & (OCTAVE - 1)] >> (logarithm >> 8);
    // The chip changes the sign by turning its bits over
    return negative ? ~sample : sample;
}

int OplWaveTable::sineOf(int step) const
{
    return sines[(step & QUARTER) != 0 ? QUARTER - 1 - (step & (QUARTER - 1)) : step & (QUARTER - 1)];
}

int OplWaveTable::doubleSineOf(int step) const
{
    const int part = step & (QUARTER / 2 - 1);
    return sines[2 * ((step & (QUARTER / 2)) != 0 ? QUARTER / 2 - 1 - part : part)];
}
