#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/media/sound/PcmSound.h"
#include "NoteSynthesizer.h"

constexpr int NoteSynthesizer::BITS_PER_SAMPLE;
constexpr double NoteSynthesizer::AMPLITUDE;
constexpr double NoteSynthesizer::CONCERT_PITCH;

double
NoteSynthesizer::envelopeAt(double part) {
    const double attack = 3.0 * part;
    const double fade = 3.0 * (1.0 - part);
    return java::Math::max(0.0, java::Math::min(1.0, java::Math::min(attack, fade)));
}

PcmSound *
NoteSynthesizer::synthesize(double frequency, double duration, int sampleRate) {
    const int frames = static_cast<int>(java::Math::floor(duration * sampleRate + 0.5));
    const double radiansPerSample = 2.0 * java::Math::PI * frequency / sampleRate;
    java::ArrayList<unsigned char> data;
    for (int i = 0; i < frames; i++) {
        const double wave = java::Math::sin(radiansPerSample * i);
        const double sample = AMPLITUDE * envelopeAt(static_cast<double>(i) / frames) * wave;
        const int value = static_cast<int>(java::Math::floor(sample + 0.5));
        data.add(static_cast<unsigned char>(value & 0xFF));
        data.add(static_cast<unsigned char>((value >> 8) & 0xFF));
    }
    return new PcmSound(sampleRate, 1, BITS_PER_SAMPLE, data);
}
