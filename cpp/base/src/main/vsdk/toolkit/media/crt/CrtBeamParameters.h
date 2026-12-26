#ifndef __CRT_BEAM_PARAMETERS__
#define __CRT_BEAM_PARAMETERS__

/** Parameters of the beam deposit, as the push constants of `beam.glsl`:
48 bytes */
class CrtBeamParameters {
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

    CrtBeamParameters()
        : sigma(1.0f), energyScale(1.0f), windowStart(0.0f), windowEnd(0.0f),
          frameEnd(0.0f), eyeGain(0.0f), tauFast(1.0f), tauSlow(1.0f),
          fastFraction(1.0f), slowFraction(0.0f)
    {
        extent[0] = 1.0f;
        extent[1] = 1.0f;
    }
};

#endif
