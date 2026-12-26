#ifndef __CRT_DECAY_PARAMETERS__
#define __CRT_DECAY_PARAMETERS__

/** Parameters of the phosphor decay, as the push constants of
`phosphorDecay.comp`: 48 bytes */
class CrtDecayParameters {
  public:
    /** Flags, same values as `phosphor.glsl` */
    static const unsigned int ERASE = 1u;
    static const unsigned int ERASE_BURN = 2u;
    static const unsigned int APPLY_BURN_DOSE = 4u;
    static const unsigned int ERASE_HISTORY = 8u;
    static const unsigned int STORAGE_MODE = 16u;

    int extent[2];
    unsigned int flags;
    float fastDecay;
    float slowDecay;
    float eyeKeep;
    float eyeGain;
    float historyKeep;
    float slowLuminanceScale;
    float burnDose;
    float storeLevel;
    float padding;

    CrtDecayParameters()
        : flags(0), fastDecay(0.0f), slowDecay(0.0f), eyeKeep(0.0f),
          eyeGain(0.0f), historyKeep(1.0f), slowLuminanceScale(0.0f),
          burnDose(0.0f), storeLevel(1.0f), padding(0.0f)
    {
        extent[0] = 0;
        extent[1] = 0;
    }
};

#endif
