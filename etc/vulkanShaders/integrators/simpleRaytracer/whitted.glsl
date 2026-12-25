#ifndef WHITTED_GLSL
#define WHITTED_GLSL

#include "integrators/simpleRaytracer/localShading.glsl"

// The recursive illumination model [WHIT1980] of `SimpleRaytracer`, without
// recursion. The color of every level is limited to 1 before its parent uses
// it, so the levels cannot be reduced to one product of coefficients: each one
// keeps its state in a stack while its reflected and its transmitted rays are
// traced, one after the other.
//
// The includer defines, besides `transmittance`,
//   bool closestHit(rvec3 o, rvec3 d, real tMin, inout BodyHit hit)

const int MAXIMUM_RECURSIONS = 8; // SimpleRaytracer::MAX_RECURSION_LEVEL
const int LEVELS = MAXIMUM_RECURSIONS + 1;

struct WhittedLevel {
    rvec3 color; // What the level has gathered
    rvec3 point;
    real tolerance; // Of the rays that leave the point
    rvec3 view;  // Towards the origin of the ray
    rvec3 normal;
    int material;
    bool transmitting; // The ray below is the transmitted one
    int mediumChange;  // Of that ray: 1 entered a solid, -1 left it
    real leftIndex;    // Index of refraction of the medium it left
};

WhittedLevel levels[LEVELS];
// Indices of refraction of the solids that contain the ray, outermost first
real media[LEVELS + 1];
int mediumCount;

// Direction past a surface by Snell's law, or that of the total reflection
rvec3 transmit(inout WhittedLevel level)
{
    real materialIndex = shadingNumbers[level.material + MATERIAL_INDEX_OF_REFRACTION];
    rvec3 n = normalize(level.normal);
    real cosine = dot(level.view, n);
    bool entering = cosine > real(0);
    real ratio;
    if ( entering ) {
        ratio = (mediumCount > 0 ? media[mediumCount - 1] : real(1.0)) / materialIndex;
    }
    else {
        n = -n;
        cosine = -cosine;
        ratio = materialIndex / (mediumCount > 1 ? media[mediumCount - 2] : real(1.0));
    }
    level.mediumChange = 0;
    real k = real(1.0) - ratio * ratio * (real(1.0) - cosine * cosine);
    if ( k < real(0) ) return real(2.0) * cosine * n - level.view;
    if ( entering ) {
        media[mediumCount++] = materialIndex;
        level.mediumChange = 1;
    }
    else if ( mediumCount > 0 ) {
        level.leftIndex = media[--mediumCount];
        level.mediumChange = -1;
    }
    return (ratio * cosine - sqrt(k)) * n - ratio * level.view;
}

void restoreMedium(WhittedLevel level)
{
    if ( level.mediumChange > 0 ) mediumCount--;
    else if ( level.mediumChange < 0 ) media[mediumCount++] = level.leftIndex;
}

float primaryDistance;

rvec3 followRayPath(rvec3 o, rvec3 d)
{
    primaryDistance = NO_HIT_DISTANCE;
    int depth = 0;
    mediumCount = 0;
    real tMin = surfaceTolerance(o);
    while ( true ) {
        rvec3 color;
        bool finished = true;
        BodyHit hit;
        if ( !closestHit(o, d, tMin, hit) ) {
            color = backgroundColor(d);
        }
        else {
            if ( depth == 0 ) primaryDistance = float(hit.hit.t);
            SurfaceDetail surface = bodySurfaceDetail(hit, o, d);
            color = shadeLocal(surface, -d);
            int material = materialNumbers(surface.appearance);
            bool reflects = shadingNumbers[material + MATERIAL_REFLECTION] > real(0) &&
                dot(surface.normal, d) < real(0);
            bool transmits = shadingNumbers[material + MATERIAL_REFRACTION] > real(0);
            if ( depth < MAXIMUM_RECURSIONS && (reflects || transmits) ) {
                levels[depth].color = color;
                levels[depth].point = surface.point;
                levels[depth].tolerance = surfaceTolerance(surface);
                levels[depth].view = -d;
                levels[depth].normal = surface.normal;
                levels[depth].material = material;
                levels[depth].transmitting = !reflects;
                d = reflects ? real(2.0) * dot(-d, surface.normal) * surface.normal + d :
                    transmit(levels[depth]);
                finished = false;
            }
            else {
                color = min(color, rvec3(1.0));
            }
        }
        // Upwards, to the next ray that a level has to trace
        while ( finished ) {
            if ( depth == 0 ) return color;
            depth--;
            int material = levels[depth].material;
            real refraction = shadingNumbers[material + MATERIAL_REFRACTION];
            if ( !levels[depth].transmitting ) {
                levels[depth].color += shadingNumbers[material + MATERIAL_REFLECTION] * color;
                if ( refraction > real(0) ) {
                    levels[depth].transmitting = true;
                    d = transmit(levels[depth]);
                    break;
                }
            }
            else {
                levels[depth].color += refraction * color;
                restoreMedium(levels[depth]);
            }
            color = min(levels[depth].color, rvec3(1.0));
        }
        d = normalize(d);
        tMin = levels[depth].tolerance;
        o = levels[depth].point + tMin * d;
        depth++;
    }
    return rvec3(0);
}

// The ray through the center of a pixel, as `CameraRaySampler`
rvec3 renderPixel(ivec2 pixel, ivec2 size)
{
    real u = (real(pixel.x) + real(0.5)) / real(size.x) - real(0.5);
    real v = real(0.5) - (real(pixel.y) + real(0.5)) / real(size.y);
    rvec3 values[6];
    for ( int i = 0; i < 6; i++ ) values[i] = rvec3(frame[3 * i], frame[3 * i + 1], frame[3 * i + 2]);
    return followRayPath(values[0] + u * values[2] + v * values[4],
        normalize(values[1] + u * values[3] + v * values[5]));
}

void writePixel(ivec2 pixel, ivec2 size, rvec3 color)
{
    uvec3 c = uvec3(real(255.0) * clamp(color, rvec3(0), rvec3(1.0)));
    outputDistances[pixel.y * size.x + pixel.x] = primaryDistance;
    outputPixels[pixel.y * size.x + pixel.x] = c.r | (c.g << 8) | (c.b << 16) | 0xFF000000u;
}

#endif
