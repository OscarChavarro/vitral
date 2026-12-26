// Beam deposit parameters, shared by beamDeposit.vert and beamDeposit.frag.
// Layout mirrors CrtBeamParameters.h (vsdk/toolkit/media/crt).

#ifndef BEAM_GLSL
#define BEAM_GLSL

layout(push_constant) uniform BeamPushConstants
{
    vec2 extent;          // pixels of the tube face images
    float sigma;          // beam spot standard deviation, pixels
    float energyScale;    // energy units per peak exposure second
    float windowStart;    // simulated time interval drawn by this call,
    float windowEnd;      // relative to the start of the display file pass
    float frameEnd;       // end of the frame, same time origin
    float eyeGain;        // (1 - eyeKeep) / simulated frame duration
    float tauFast;        // fast component decay time (simulated seconds)
    float tauSlow;        // slow component decay time, <= 0: no decay
    float fastFraction;   // share of the deposited energy of each component
    float slowFraction;
} beam;

/** Calligraphic coordinates (-1..1, y up) to pixels (y down) */
vec2 calligraphicToPixels(vec2 p)
{
    return vec2((p.x + 1.0) * 0.5 * beam.extent.x,
                (1.0 - p.y) * 0.5 * beam.extent.y);
}

/** Abramowitz and Stegun 7.1.26, absolute error below 1.5e-7 */
float erfApproximation(float x)
{
    float s = sign(x);
    float a = abs(x);
    float t = 1.0 / (1.0 + 0.3275911 * a);
    float y = 1.0 - (((((1.061405429 * t - 1.453152027) * t) + 1.421413741) * t
        - 0.284496736) * t + 0.254829592) * t * exp(-a * a);
    return s * y;
}

#endif
