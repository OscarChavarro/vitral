#version 450
#extension GL_GOOGLE_include_directive : require

// One instance per beam segment of the display file (BeamSegment.h): a
// quad that covers the part of the segment the beam traces during the
// time window of this draw, widened by the beam spot. Instances outside the
// window collapse to a degenerate quad.

#include "crt/beam.glsl"

layout(location = 0) in vec4 inEndpoints;   // x0, y0, x1, y1 (calligraphic)
layout(location = 1) in vec4 inTiming;      // t0, t1, intensity, dwell

layout(location = 0) flat out vec4 outEndpointsPixels;
layout(location = 1) flat out vec4 outTiming;

const vec2 CORNERS[6] = vec2[6](
    vec2(0.0, -1.0), vec2(1.0, -1.0), vec2(1.0, 1.0),
    vec2(0.0, -1.0), vec2(1.0, 1.0), vec2(0.0, 1.0));

void main()
{
    vec2 p0 = calligraphicToPixels(inEndpoints.xy);
    vec2 p1 = calligraphicToPixels(inEndpoints.zw);
    float t0 = inTiming.x;
    float t1 = inTiming.y;
    float dwell = inTiming.w;
    outEndpointsPixels = vec4(p0, p1);
    outTiming = inTiming;

    bool moving = t1 >= beam.windowStart && t0 <= beam.windowEnd;
    bool dwelling = dwell > 0.0 && t0 >= beam.windowStart &&
        t0 - dwell <= beam.windowEnd;
    if (!(moving || dwelling) || inTiming.z <= 0.0) {
        gl_Position = vec4(-2.0, -2.0, 0.0, 1.0);
        return;
    }

    vec2 d = p1 - p0;
    float len = length(d);
    vec2 direction = len > 1.0e-4 ? d / len : vec2(1.0, 0.0);
    vec2 normal = vec2(-direction.y, direction.x);
    float duration = max(t1 - t0, 1.0e-12);
    float a = clamp((beam.windowStart - t0) / duration, 0.0, 1.0) * len;
    float b = clamp((beam.windowEnd - t0) / duration, 0.0, 1.0) * len;
    if (dwelling) {
        a = 0.0;
    }
    if (!moving) {
        b = 0.0;
    }
    float radius = 3.5 * beam.sigma + 1.0;
    vec2 corner = CORNERS[gl_VertexIndex];
    float along = mix(a - radius, b + radius, corner.x);
    vec2 position = p0 + direction * along + normal * (corner.y * radius);
    gl_Position = vec4(position / beam.extent * 2.0 - 1.0, 0.0, 1.0);
}
