#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Math.h"
#include "vsdk/toolkit/media/sound/PcSpeakerSoundSynthesizer.h"
#include "vsdk/toolkit/media/sound/PcmSound.h"

const long PcSpeakerSoundSynthesizer::TIMER_FREQUENCY = 1193181L;
const int PcSpeakerSoundSynthesizer::DIVISORS[PcSpeakerSoundSynthesizer::TONE_COUNT] = {
    0, 6818, 6628, 6449, 6279, 6087, 5906, 5736, 5575, 5423, 5279, 5120, 4971, 4830, 4697, 4554,
    4435, 4307, 4186, 4058, 3950, 3836, 3728, 3615, 3519, 3418, 3323, 3224, 3131, 3043, 2960, 2875,
    2794, 2711, 2633, 2560, 2485, 2415, 2348, 2281, 2213, 2153, 2089, 2032, 1975, 1918, 1864, 1810,
    1757, 1709, 1659, 1612, 1565, 1521, 1478, 1435, 1395, 1355, 1316, 1280, 1242, 1207, 1173, 1140,
    1107, 1075, 1045, 1015, 986, 959, 931, 905, 879, 854, 829, 806, 783, 760, 739, 718,
    697, 677, 658, 640, 621, 604, 586, 570, 553, 538, 522, 507, 493, 479, 465, 452,
    439, 427, 415, 403, 391, 380, 369, 359, 348, 339, 329, 319, 310, 302, 293, 285,
    276, 269, 261, 253, 246, 239, 232, 226, 219, 213, 207, 201, 195, 190, 184, 179
};

long PcSpeakerSoundSynthesizer::getToneCount()
{
    return TONE_COUNT;
}

long PcSpeakerSoundSynthesizer::frequencyOf(long tone)
{
    if (tone < 0 || tone >= TONE_COUNT || DIVISORS[tone] == 0)
    {
        return 0;
    }
    return TIMER_FREQUENCY / DIVISORS[tone];
}

long PcSpeakerSoundSynthesizer::samplesPerTone(long sampleRate)
{
    return (TONE_MILLISECONDS * sampleRate) / 1000;
}

PcmSound *PcSpeakerSoundSynthesizer::toPcmSound(const PcSpeakerSound &sound, long sampleRate)
{
    long i;
    long j;
    const long perTone = samplesPerTone(sampleRate);
    ArrayList<unsigned char> data;
    long currentFrequency = 0;
    double phaseOffset = 0.0;
    for (i = 0; i < sound.getLength(); i++)
    {
        const long frequency = frequencyOf(sound.getTone(i));
        if (frequency != currentFrequency)
        {
            currentFrequency = frequency;
            phaseOffset = 0.0;
        }
        for (j = 0; j < perTone; j++)
        {
            int value = 0;
            if (currentFrequency != 0)
            {
                const double halfWaves = Math::floor((phaseOffset * currentFrequency * 2.0) / sampleRate);
                value = halfWaves - 2.0 * Math::floor(halfWaves / 2.0) == 0.0 ? SQUARE_WAVE_AMPLITUDE : -SQUARE_WAVE_AMPLITUDE;
                phaseOffset += 1.0;
            }
            data.add((unsigned char)(value & 0xFF));
            data.add((unsigned char)((value >> 8) & 0xFF));
        }
    }
    return new PcmSound(sampleRate, 1, BITS_PER_SAMPLE, data);
}
