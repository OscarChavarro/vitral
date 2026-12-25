#ifndef __PUSH_CONSTANT_DECAY__
#define __PUSH_CONSTANT_DECAY__

#include <cstdint>

/** Push constants of phosphorDecay.comp, 48 bytes */
class PushConstantDecay {
  public:
    /** Flags, same values as `phosphor.glsl` */
    static const uint32_t ERASE = 1u;
    static const uint32_t ERASE_BURN = 2u;
    static const uint32_t APPLY_BURN_DOSE = 4u;
    static const uint32_t ERASE_HISTORY = 8u;
    static const uint32_t STORAGE_MODE = 16u;

    int32_t extent[2];
    uint32_t flags;
    float fastDecay;
    float slowDecay;
    float eyeKeep;
    float eyeGain;
    float historyKeep;
    float slowLuminanceScale;
    float burnDose;
    float storeLevel;
    float padding;

    PushConstantDecay()
        : flags(0), fastDecay(0.0f), slowDecay(0.0f), eyeKeep(0.0f),
          eyeGain(0.0f), historyKeep(1.0f), slowLuminanceScale(0.0f),
          burnDose(0.0f), storeLevel(1.0f), padding(0.0f)
    {
        extent[0] = 0;
        extent[1] = 0;
    }
};

#endif
