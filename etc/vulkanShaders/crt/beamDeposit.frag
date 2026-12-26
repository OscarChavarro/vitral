#version 450
#extension GL_GOOGLE_include_directive : require

// Energy that a Gaussian beam spot leaves on one texel of the phosphor
// while it traces its segment during the time window of this draw:
//
//   E(x) = I * integral over the window of exp(-|x - beam(t)|^2 / 2 sigma^2) dt
//
// For a beam moving at constant speed v along the segment the integral
// separates into the perpendicular Gaussian and an erf difference along the
// segment; while it dwells at the first end point it is the Gaussian times
// the dwell time. Slow lines are brighter than fast ones, as on a real
// vector display.
//
// The texel also gets the time the beam went by, so the energy is aged to
// the end of the frame with the decay of each phosphor component: what is
// already emitted goes to the eye (frame image), what is left stays in the
// phosphor (stored image). Both attachments blend additively.

#include "crt/beam.glsl"

layout(location = 0) flat in vec4 inEndpointsPixels;
layout(location = 1) flat in vec4 inTiming;

layout(location = 0) out vec4 outStored;
layout(location = 1) out vec4 outFrame;

void main()
{
    vec2 x = gl_FragCoord.xy;
    vec2 p0 = inEndpointsPixels.xy;
    vec2 p1 = inEndpointsPixels.zw;
    float t0 = inTiming.x;
    float t1 = inTiming.y;
    float intensity = inTiming.z;
    float dwell = inTiming.w;
    float sigma = beam.sigma;
    float inverseTwoSigmaSquared = 0.5 / (sigma * sigma);

    float energy = 0.0;
    float weightedTime = 0.0;

    if (t1 >= beam.windowStart && t0 <= beam.windowEnd) {
        float ta = max(t0, beam.windowStart);
        float tb = min(t1, beam.windowEnd);
        vec2 d = p1 - p0;
        float len = length(d);
        if (len > 1.0e-3 && t1 > t0) {
            float duration = t1 - t0;
            float speed = len / duration;
            vec2 direction = d / len;
            vec2 relative = x - p0;
            float u = dot(relative, direction);
            float perpendicular = dot(relative, vec2(-direction.y, direction.x));
            float a = (ta - t0) * speed;
            float b = (tb - t0) * speed;
            float k = 0.70710678 / sigma;
            float along = 0.5 * (erfApproximation((b - u) * k) -
                erfApproximation((a - u) * k));
            float e = exp(-perpendicular * perpendicular * inverseTwoSigmaSquared) *
                along * sigma * 2.50662827 / speed;
            energy += e;
            weightedTime += e * (t0 + clamp(u, a, b) / speed);
        }
        else {
            vec2 r = x - p0;
            float e = (tb - ta) * exp(-dot(r, r) * inverseTwoSigmaSquared);
            energy += e;
            weightedTime += e * 0.5 * (ta + tb);
        }
    }

    if (dwell > 0.0 && t0 >= beam.windowStart && t0 - dwell <= beam.windowEnd) {
        float ta = max(t0 - dwell, beam.windowStart);
        float tb = min(t0, beam.windowEnd);
        vec2 r = x - p0;
        float e = max(tb - ta, 0.0) * exp(-dot(r, r) * inverseTwoSigmaSquared);
        energy += e;
        weightedTime += e * 0.5 * (ta + tb);
    }

    if (energy <= 1.0e-14) {
        discard;
    }
    float passTime = weightedTime / energy;
    energy *= intensity * beam.energyScale;

    float age = max(beam.frameEnd - passTime, 0.0);
    float fastLeft = exp(-age / beam.tauFast);
    float slowLeft = beam.tauSlow > 0.0 ? exp(-age / beam.tauSlow) : 1.0;
    float fastEnergy = energy * beam.fastFraction;
    float slowEnergy = energy * beam.slowFraction * slowLeft;

    outStored = vec4(fastEnergy * fastLeft, slowEnergy, 0.0, 0.0);
    outFrame = vec4(fastEnergy * (1.0 - fastLeft) * beam.eyeGain, slowEnergy, 0.0, 0.0);
}
