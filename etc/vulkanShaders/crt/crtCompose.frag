#version 450
#extension GL_GOOGLE_include_directive : require

// Last pass: the phosphor luminance (frame image, see phosphor.glsl) seen
// through the tube. Optics are perceptual, not calibrated: halation around
// bright traces (light scattered in the face plate glass), curved face
// plate and rounded mask, vignetting, tone mapping, the faint glow of the
// unlit phosphor, the burn-in ghost and the storage tube erase flash.
//
// The variant "plain" has no tube: the flat image fills the face, without
// halation, corners, vignette nor bezel. It is a variant and not a branch, so
// that the rounding of the other one does not depend on it.
//
// variant: plain PLAIN_FACE

#include "crt/phosphor.glsl"

layout(location = 0) in vec2 inUV;
layout(location = 0) out vec4 outColor;

layout(set = 0, binding = 0) uniform sampler2D frameImage;

const int HALO_TAPS = 40;
const float HALO_CLAMP = 3.0;

// Mirrors CrtComposeParameters.h (vsdk/toolkit/media/crt)
layout(push_constant) uniform ComposePushConstants
{
    vec4 fastColor;    // rgb: fast component color, a: exposure
    vec4 slowColor;    // rgb: slow component color, a: slow luminance scale
    vec4 ghostColor;   // rgb: burnt phosphor color, a: burn efficiency loss
    vec4 tube;         // x: curvature, y: erase flash, z: time (s), w: storage mode
    vec4 optics;       // x: halation, y: face glow, z: store level, w: unused
} pc;

/** Bilinear read with clamped coordinates (the pass sampler is nearest) */
vec4 readFrame(vec2 pixel)
{
    ivec2 size = textureSize(frameImage, 0);
    vec2 p = clamp(pixel - 0.5, vec2(0.0), vec2(size - 1));
    ivec2 i = ivec2(floor(p));
    vec2 f = p - vec2(i);
    ivec2 j = min(i + 1, size - 1);
    vec4 a = texelFetch(frameImage, i, 0);
    vec4 b = texelFetch(frameImage, ivec2(j.x, i.y), 0);
    vec4 c = texelFetch(frameImage, ivec2(i.x, j.y), 0);
    vec4 d = texelFetch(frameImage, j, 0);
    return mix(mix(a, b, f.x), mix(c, d, f.x), f.y);
}

vec3 phosphorLight(vec4 texel)
{
    bool storageMode = pc.tube.w > 0.5;
    float fast = max(texel.r, 0.0);
    float slow = slowLuminance(texel.g, storageMode, pc.slowColor.a, pc.optics.z);
    float efficiency = 1.0 - pc.ghostColor.a * clamp(texel.b, 0.0, 1.0);
    return (pc.fastColor.rgb * fast + pc.slowColor.rgb * slow) * efficiency;
}

float hash(vec2 p)
{
    return fract(sin(dot(p, vec2(12.9898, 78.233))) * 43758.5453);
}

void main()
{
    vec2 size = vec2(textureSize(frameImage, 0));
    float aspect = size.x / size.y;

    // Curved face plate: the flat phosphor image is seen through a barrel
    // distortion; what falls outside the face is the bezel. Class CrtFace
    // has the same map for the pointer.
    vec2 q = inUV * 2.0 - 1.0;
    float r2 = dot(q * vec2(aspect, 1.0), q * vec2(aspect, 1.0)) /
        (aspect * aspect + 1.0);
#ifdef PLAIN_FACE
    vec2 qd = q;
#else
    vec2 qd = q * (1.0 + pc.tube.x * r2) * 1.03;
#endif
    vec2 uv = qd * 0.5 + 0.5;

#ifdef PLAIN_FACE
    float face = 1.0;
#else
    vec2 corner = max(abs(qd) - (1.0 - 0.09), 0.0) / 0.09;
    float cornerDistance = length(corner);
    float edgeWidth = 2.5 * fwidth(cornerDistance) + 1.0e-4;
    float face = 1.0 - smoothstep(1.0 - edgeWidth, 1.0, cornerDistance);
    face *= step(abs(qd.x), 1.0) * step(abs(qd.y), 1.0);
#endif

    vec2 pixel = uv * size;
    vec4 center = readFrame(pixel);
    vec3 light = phosphorLight(center);

#ifndef PLAIN_FACE
    // Halation: light scattered in the face plate, a wide soft glow. A
    // golden angle spiral of taps (nearest texels) with a per pixel
    // rotation, so no copy of the traces appears at a fixed offset.
    vec3 halo = vec3(0.0);
    float haloWeight = 0.0;
    float scale = size.y / 768.0;
    float rotation = 6.2831853 * hash(floor(pixel));
    ivec2 limit = ivec2(size) - 1;
    for (int i = 0; i < HALO_TAPS; i++) {
        float t = (float(i) + 0.5) / float(HALO_TAPS);
        float radius = (1.5 + 22.0 * t * t) * scale;
        float angle = float(i) * 2.39996323 + rotation;
        ivec2 tap = clamp(ivec2(pixel + radius * vec2(cos(angle), sin(angle))),
            ivec2(0), limit);
        float weight = exp(-t * 2.5);
        // Clamped: a single very bright texel (the beam spot in slow
        // motion) must not speckle the glow
        halo += min(phosphorLight(texelFetch(frameImage, tap, 0)), vec3(HALO_CLAMP)) *
            weight;
        haloWeight += weight;
    }
    light += halo / haloWeight * pc.optics.x;
#endif

    // Tone mapping of the light (film like exposure)
    vec3 color = vec3(1.0) - exp(-light * pc.fastColor.a);

    // Unlit face plate: faint glow of the phosphor grain, burn-in ghost
    // (visible as a darker, brownish pattern in the room light) and the
    // flash of a storage tube erase.
    float grain = hash(floor(pixel) + fract(pc.tube.z) * 97.0) - 0.5;
    vec3 faceGlow = pc.optics.y * vec3(0.55, 0.62, 0.58) * (1.0 + 0.25 * grain);
    float burn = clamp(center.b, 0.0, 1.0);
    color += faceGlow + pc.ghostColor.rgb * burn;
    color += pc.slowColor.rgb * pc.tube.y;

#ifndef PLAIN_FACE
    float vignette = 1.0 - 0.35 * r2;
    color *= vignette;
#endif

    // Bezel, with a soft reflection of the face
    vec3 bezel = vec3(0.0035, 0.0035, 0.004) * (0.6 + 0.4 * (1.0 - inUV.y));
    color = mix(bezel, color, face);

    // The swap chain is UNORM: encode for the display here
    outColor = vec4(pow(clamp(color, 0.0, 1.0), vec3(1.0 / 2.2)), 1.0);
}
