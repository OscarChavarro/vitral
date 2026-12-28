#ifndef SHADING_TABLES_GLSL
#define SHADING_TABLES_GLSL

#include "geometry/geometryTables.glsl"

// Materials, lights, images and background of the scene for the integrator
// `SimpleRaytracer`, written by `VulkanShadingTables`. The geometry modules do
// not see them: a material index is only a number for them.

layout(std430, set = GEOMETRY_SET, binding = 5) readonly buffer FrameTable {
    // Of the ray through the view plane position (u, v), both in [-0.5, 0.5]:
    // origin, direction, and what u and v add to each one, 3 values each
    real frame[];
};
layout(std430, set = GEOMETRY_SET, binding = 6) readonly buffer ShadingNumberTable {
    real shadingNumbers[];
};
layout(std430, set = GEOMETRY_SET, binding = 7) readonly buffer ShadingIntegerTable {
    int shadingIntegers[];
};
// Pixels of all the images, 8 bits per channel, red in the lowest ones
layout(std430, set = GEOMETRY_SET, binding = 8) readonly buffer TexelTable {
    uint texels[];
};
layout(std430, set = GEOMETRY_SET, binding = 9) writeonly buffer OutputTable {
    uint outputPixels[];
};
// Along the ray of each pixel, to its nearest hit; NO_HIT_DISTANCE without it
layout(std430, set = GEOMETRY_SET, binding = 10) writeonly buffer DistanceTable {
    float outputDistances[];
};
const float NO_HIT_DISTANCE = -1.0;

// Header, in shadingIntegers[]
const int SHADING_MODEL = 0;
const int LIGHT_COUNT = 1;
const int LIGHT_INTEGERS = 2;    // Type of each light
const int LIGHT_NUMBERS = 3;     // LIGHT_SIZE numbers each
const int MATERIAL_INTEGERS = 4; // Records of the texture and of the normal map, or -1
const int MATERIAL_NUMBERS = 5;  // MATERIAL_SIZE numbers each
const int BACKGROUND_TYPE = 6;
const int BACKGROUND_INTEGERS = 7; // Records of its images, or -1
const int BACKGROUND_NUMBERS = 8;
const int AMBIENT_NUMBERS = 9;   // Sum of the emission of the ambient lights

// Values of `RendererConfiguration`
const int SHADING_NOLIGHT = 0;
const int SHADING_COOK_TORRANCE = 4;

const int LIGHT_POINT = 0;
const int LIGHT_DIRECTIONAL = 1;
const int LIGHT_SPOT = 2;
// position, emission, axis (towards the lit place), coefficient, radius, falloff
const int LIGHT_SIZE = 12;

const int MATERIAL_AMBIENT = 0;
const int MATERIAL_DIFFUSE = 3;
const int MATERIAL_SPECULAR = 6;
const int MATERIAL_PHONG_EXPONENT = 9;
const int MATERIAL_REFLECTION = 10;
const int MATERIAL_REFRACTION = 11;
const int MATERIAL_INDEX_OF_REFRACTION = 12;
const int MATERIAL_FRESNEL_F0 = 13;
const int MATERIAL_ROUGHNESS = 16;
const int MATERIAL_ALPHA = 17;
const int MATERIAL_KD = 18;
const int MATERIAL_KS = 19;
const int MATERIAL_SIZE = 20;

const int BACKGROUND_COLOR = 0;
const int BACKGROUND_CUBEMAP = 1;
const int BACKGROUND_FIXED = 2;
const int BACKGROUND_SPHERE_MAP = 3;

rvec3 readShading3(int i)
{
    return rvec3(shadingNumbers[i], shadingNumbers[i + 1], shadingNumbers[i + 2]);
}

int materialNumbers(int appearance)
{
    return shadingIntegers[MATERIAL_NUMBERS] + MATERIAL_SIZE * appearance;
}

// The first tolerance of a ray that leaves a surface: `VSDK::EPSILON` in
// double precision. In single precision the point itself is only known with
// an error that grows with its coordinates.
real surfaceTolerance(rvec3 p)
{
#ifdef DOUBLE_PRECISION
    return 1.0e-6LF;
#else
    vec3 a = abs(p);
    return 2.0e-5 * max(1.0, max(a.x, max(a.y, a.z)));
#endif
}

// That of a point of a body: it was computed in the coordinates of the
// geometry, which are large when its origin is far away, as in the spheres
// that are used as a floor
real surfaceTolerance(SurfaceDetail surface)
{
    real tolerance = surfaceTolerance(surface.point);
#ifndef DOUBLE_PRECISION
    tolerance = max(tolerance, 1.0e-6 * surface.placementReach);
#endif
    return tolerance;
}

// Images ---------------------------------------------------------------------
//
// Record of an image, in shadingIntegers[]: place of its first texel, width,
// height. A normal map has its values in shadingNumbers[], three per texel,
// after the three of its scale.

rvec3 texelColor(int image, int i, int j)
{
    uint texel = texels[shadingIntegers[image] + j * shadingIntegers[image + 1] + i];
    return rvec3(texel & 255u, (texel >> 8) & 255u, (texel >> 16) & 255u) / real(255.0);
}

rvec3 texelNormal(int map, int i, int j)
{
    return readShading3(shadingIntegers[map] + 3 + 3 * (j * shadingIntegers[map + 1] + i));
}

// The four texels around (x, y), that repeat outside of [0, 1), as
// `Image::getColorRgbBiLinear`
void locateTexels(int image, real x, real y, out ivec4 place, out rvec2 weight)
{
    ivec2 size = ivec2(shadingIntegers[image + 1], shadingIntegers[image + 2]);
    rvec2 position = fract(rvec2(x, y)) * rvec2(size);
    rvec2 cell = floor(position);
    weight = position - cell;
    ivec2 first = ivec2(cell) % size;
    place = ivec4(first, (first + 1) % size);
}

rvec3 sampleImage(int image, real x, real y)
{
    ivec4 p;
    rvec2 w;
    locateTexels(image, x, y, p, w);
    return mix(mix(texelColor(image, p.x, p.y), texelColor(image, p.z, p.y), w.x),
        mix(texelColor(image, p.x, p.w), texelColor(image, p.z, p.w), w.x), w.y);
}

// Texture coordinates of a surface; the first texel is centered at 0
rvec3 sampleTexture(int image, real u, real v)
{
    return sampleImage(image, u - real(0.5) / real(shadingIntegers[image + 1]),
        real(1.0) - v - real(0.5) / real(shadingIntegers[image + 2]));
}

rvec3 sampleNormalMap(int map, real u, real v)
{
    ivec4 p;
    rvec2 w;
    locateTexels(map, u - real(0.5) / real(shadingIntegers[map + 1]),
        real(1.0) - v - real(0.5) / real(shadingIntegers[map + 2]), p, w);
    return mix(mix(texelNormal(map, p.x, p.y), texelNormal(map, p.z, p.y), w.x),
        mix(texelNormal(map, p.x, p.w), texelNormal(map, p.z, p.w), w.x), w.y);
}

// Background -----------------------------------------------------------------

// `CubeMapBackground`: images front, right, back, left, down, up, with the
// texture coordinates of the faces of a `Box`
rvec3 cubemapColor(rvec3 d)
{
    rvec3 a = abs(d);
    int image;
    real u;
    real v;
    if ( a.z >= a.x && a.z >= a.y ) {
        rvec3 h = real(0.5) * d / a.z;
        image = d.z >= real(0) ? 5 : 4;
        u = h.x - real(0.5);
        v = d.z >= real(0) ? h.y - real(0.5) : real(1.5) - h.y;
    }
    else {
        bool alongY = a.y >= a.x;
        rvec3 h = real(0.5) * d / (alongY ? a.y : a.x);
        image = alongY ? (d.y >= real(0) ? 0 : 2) : (d.x >= real(0) ? 1 : 3);
        u = image == 0 ? h.x - real(0.5) : image == 2 ? real(1.5) - h.x :
            image == 1 ? real(1.5) - h.y : h.y - real(0.5);
        v = real(1.5) - h.z;
    }
    int record = shadingIntegers[shadingIntegers[BACKGROUND_INTEGERS] + image];
    return record < 0 ? rvec3(0) : sampleImage(record, u, v);
}

real toFixedTexel(real position, int size)
{
    return clamp(position, real(0), real(size - 1) / real(size));
}

// `FixedBackground`: an image on the view plane of its camera.
// Numbers: right / (2 right.right), up / (2 up.up), front, 1 / viewport height
rvec3 fixedColor(rvec3 d)
{
    int numbers = shadingIntegers[BACKGROUND_NUMBERS];
    int record = shadingIntegers[shadingIntegers[BACKGROUND_INTEGERS]];
    const real tolerance = real(1.0e-6LF);
    real depth = dot(d, readShading3(numbers + 6));
    if ( depth < tolerance || record < 0 ) return rvec3(0);
    real u = dot(d, readShading3(numbers)) / depth;
    real v = dot(d, readShading3(numbers + 3)) / depth;
    if ( max(abs(u), abs(v)) > real(0.5) + tolerance ) return rvec3(0);
    return sampleImage(record, toFixedTexel(u + real(0.5), shadingIntegers[record + 1]),
        toFixedTexel(real(0.5) - v - shadingNumbers[numbers + 9], shadingIntegers[record + 2]));
}

// `SphereMapBackground`: the image of a mirror ball seen from -y. The ray from
// the center of a sphere of radius 1 hits it at its own direction
rvec3 sphereMapColor(rvec3 d)
{
    int record = shadingIntegers[shadingIntegers[BACKGROUND_INTEGERS]];
    if ( record < 0 ) return rvec3(0);
    int width = shadingIntegers[record + 1];
    int height = shadingIntegers[record + 2];
    real side = length(d.xz);
    real radius = d.y > real(0) ? sqrt(real(0.5) * (real(1) + d.y)) : side / sqrt(real(2) * (real(1) - d.y));
    radius = min(radius, max(real(1) - real(3) / real(min(width, height)), real(0)));
    real right = side > real(0) ? radius * d.x / side : real(0);
    real up = side > real(0) ? radius * d.z / side : (d.y > real(0) ? radius : real(0));
    return sampleImage(record, real(0.5) * (real(1) + right) - real(0.5) / real(width),
        real(0.5) * (real(1) - up) - real(0.5) / real(height));
}

rvec3 backgroundColor(rvec3 d)
{
    int type = shadingIntegers[BACKGROUND_TYPE];
    if ( type == BACKGROUND_COLOR ) return readShading3(shadingIntegers[BACKGROUND_NUMBERS]);
    if ( type == BACKGROUND_SPHERE_MAP ) return sphereMapColor(d);
    return type == BACKGROUND_CUBEMAP ? cubemapColor(d) : fixedColor(d);
}

#endif
