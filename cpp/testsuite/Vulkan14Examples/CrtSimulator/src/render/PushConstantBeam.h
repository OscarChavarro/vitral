#ifndef __PUSH_CONSTANT_BEAM__
#define __PUSH_CONSTANT_BEAM__

/** Push constants of beamDeposit.vert / .frag (`beam.glsl`), 48 bytes */
class PushConstantBeam {
  public:
    float extent[2];
    float sigma;
    float energyScale;
    float windowStart;
    float windowEnd;
    float frameEnd;
    float eyeGain;
    float tauFast;
    float tauSlow;
    float fastFraction;
    float slowFraction;

    PushConstantBeam()
        : sigma(1.0f), energyScale(1.0f), windowStart(0.0f), windowEnd(0.0f),
          frameEnd(0.0f), eyeGain(0.0f), tauFast(1.0f), tauSlow(1.0f),
          fastFraction(1.0f), slowFraction(0.0f)
    {
        extent[0] = 1.0f;
        extent[1] = 1.0f;
    }
};

#endif
