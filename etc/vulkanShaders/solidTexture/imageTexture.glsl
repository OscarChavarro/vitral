#ifndef IMAGE_TEXTURE_GLSL
#define IMAGE_TEXTURE_GLSL

#include "solidTexture/solidTextureTables.glsl"

// `ImageTexture` and `SolidTextureCoordinateMapper`: images over solids.
//
// Image, from textureIntegers[image]: width, height, projection,
//     interpolation, 1 when it does not repeat, 1 when a relief takes the
//     colors and not the indices, place of its texels in textureTexels[],
//     place of its table of colors there or -1, place of its gradient (3) in
//     textureNumbers[]
// A color has 16 bits for each component, in units of 1/255: r and g in one
// word, b and a in the next one. With a table of colors a texel is an index.

const int IMAGE_WIDTH = 0;
const int IMAGE_HEIGHT = 1;
const int IMAGE_PROJECTION = 2;
const int IMAGE_INTERPOLATION = 3;
const int IMAGE_ONCE = 4;
const int IMAGE_USES_COLOR = 5;
const int IMAGE_TEXELS = 6;
const int IMAGE_COLORS = 7;
const int IMAGE_GRADIENT = 8;

const int PROJECTION_SPHERICAL = 1;
const int PROJECTION_CYLINDRICAL = 2;
const int PROJECTION_TORUS = 5;

const int INTERPOLATION_NONE = 0;
const int INTERPOLATION_NEAREST = 1;
const int INTERPOLATION_BILINEAR = 2;
const int INTERPOLATION_CUBIC = 3;
const int INTERPOLATION_NORMALIZED_DISTANCE = 4;

struct ImageSample {
    rvec4 color;
    real index; // In the table of colors, or -1
};

// Turns of (x, z), in [0, 1)
real imageLongitude(real x, real z)
{
    if ( z == real(0) ) return x > real(0) ? real(0) : real(0.5);
    real turns = racos(x / length(rvec2(x, z))) / (real(2.0) * REAL_PI);
    return z < real(0) ? real(1.0) - turns : turns;
}

bool projectOnPlane(rvec3 p, rvec3 gradient, rvec2 size, bool isOnce, inout rvec2 uv)
{
    for ( int i = 0; i < 3; i++ ) {
        if ( gradient[i] == real(0) ) continue;
        if ( isOnce && (p[i] < real(0) || p[i] > real(1.0)) ) return false;
        if ( gradient[i] > real(0) ) uv.x = truncatedRemainder(p[i] * size.x, size.x);
        else uv.y = truncatedRemainder(p[i] * size.y, size.y);
    }
    return true;
}

// Position in the image of a point; false where the image is not
bool projectOnImage(int image, rvec3 p, real tolerance, out rvec2 uv)
{
    rvec2 size = rvec2(textureIntegers[image + IMAGE_WIDTH], textureIntegers[image + IMAGE_HEIGHT]);
    rvec3 gradient = readTextureNumbers3(textureIntegers[image + IMAGE_GRADIENT]);
    bool isOnce = textureIntegers[image + IMAGE_ONCE] != 0;
    int projection = textureIntegers[image + IMAGE_PROJECTION];
    uv = rvec2(0);
    if ( projection == PROJECTION_SPHERICAL ) {
        real radius = length(p);
        if ( radius == real(0) ) return false;
        // The arc sine, from the cosine
        uv.y = size.y * (real(1.0) - racos(p.y / radius) / REAL_PI);
        uv.x = p.x == real(0) && p.z == real(0) ? real(0) : size.x * imageLongitude(p.x, p.z);
    }
    else if ( projection == PROJECTION_CYLINDRICAL ) {
        if ( isOnce && (p.y < real(0) || p.y > real(1.0)) ) return false;
        if ( p.x == real(0) && p.z == real(0) ) return false;
        uv = rvec2(size.x * imageLongitude(p.x, p.z), truncatedRemainder(p.y * size.y, size.y));
    }
    else if ( projection == PROJECTION_TORUS ) {
        real distanceToAxis = length(p.xz);
        if ( distanceToAxis == real(0) ) return false;
        rvec2 tube = rvec2(distanceToAxis - gradient.x, p.y);
        real tubeRadius = length(tube);
        real turns = tubeRadius == real(0) ? real(0) : racos(-tube.x / tubeRadius) / (real(2.0) * REAL_PI);
        if ( p.y > real(0) ) turns = real(1.0) - turns;
        uv = size * rvec2(imageLongitude(p.x, p.z), turns);
    }
    else if ( !projectOnPlane(p, gradient, size, isOnce, uv) ) return false;

    uv += tolerance;
    uv.y = size.y - uv.y;
    for ( int i = 0; i < 2; i++ ) {
        if ( uv[i] < real(0) ) uv[i] += size[i];
        else if ( uv[i] >= size[i] ) uv[i] -= size[i];
    }
    return true;
}

rvec4 readImageColor(int place)
{
    uint rg = textureTexels[place];
    uint ba = textureTexels[place + 1];
    return rvec4(rg & 0xFFFFu, rg >> 16, ba & 0xFFFFu, ba >> 16) / real(255.0);
}

ImageSample readImagePixel(int image, rvec2 position)
{
    ivec2 size = ivec2(textureIntegers[image + IMAGE_WIDTH], textureIntegers[image + IMAGE_HEIGHT]);
    rvec2 wrapped = position - rvec2(size) * floor(position / rvec2(size));
    ivec2 pixel = min(ivec2(wrapped), size - 1);
    int texel = pixel.y * size.x + pixel.x;
    int texels = textureIntegers[image + IMAGE_TEXELS];
    int colors = textureIntegers[image + IMAGE_COLORS];
    ImageSample result;
    if ( colors < 0 ) {
        // Without a table of colors an image is opaque
        result.color = rvec4(readImageColor(texels + 2 * texel).rgb, real(0));
        result.index = real(-1.0);
        return result;
    }
    int index = int(textureTexels[texels + texel]);
    result.color = readImageColor(colors + 2 * index);
    result.index = real(index);
    return result;
}

void addImagePixel(int image, rvec2 position, real weight, inout ImageSample total)
{
    ImageSample pixel = readImagePixel(image, position);
    total.color += weight * pixel.color;
    total.index += weight * pixel.index;
}

rvec4 cubicImageWeights(real t)
{
    real t2 = t * t;
    real t3 = t2 * t;
    return real(0.5) * rvec4(real(2.0) * t2 - t - t3, real(2.0) - real(5.0) * t2 + real(3.0) * t3,
        t + real(4.0) * t2 - real(3.0) * t3, t3 - t2);
}

ImageSample sampleImage(int image, rvec2 uv)
{
    int interpolation = textureIntegers[image + IMAGE_INTERPOLATION];
    if ( interpolation == INTERPOLATION_NONE ) return readImagePixel(image, uv);
    rvec2 low = trunc(uv);
    rvec2 f = uv - low;
    ImageSample total;
    total.color = rvec4(0);
    total.index = real(0);
    if ( interpolation == INTERPOLATION_BILINEAR ) {
        addImagePixel(image, low + rvec2(1, 0), f.x * f.y, total);
        addImagePixel(image, low, f.y * (real(1.0) - f.x), total);
        addImagePixel(image, low + rvec2(1, -1), f.x * (real(1.0) - f.y), total);
        addImagePixel(image, low + rvec2(0, -1), (real(1.0) - f.x) * (real(1.0) - f.y), total);
        total.index = floor(total.index + real(0.5));
    }
    else if ( interpolation == INTERPOLATION_NORMALIZED_DISTANCE ) {
        if ( f == rvec2(0) ) return readImagePixel(image, low + rvec2(0, -1));
        rvec2 g = real(1.0) - f;
        rvec4 weights = real(1.0) / rvec4(dot(f, f), g.x * g.x + f.y * f.y, f.x * f.x + g.y * g.y, dot(g, g));
        weights /= weights.x + weights.y + weights.z + weights.w;
        addImagePixel(image, low + rvec2(0, -1), weights.x, total);
        addImagePixel(image, low + rvec2(1, -1), weights.y, total);
        addImagePixel(image, low, weights.z, total);
        addImagePixel(image, low + rvec2(1, 0), weights.w, total);
        total.index = floor(total.index + real(0.5));
    }
    else {
        ImageSample nearest = readImagePixel(image, floor(uv + real(0.5)) - rvec2(0, 1));
        if ( interpolation != INTERPOLATION_CUBIC ) return nearest;
        rvec4 x = cubicImageWeights(f.x);
        rvec4 y = cubicImageWeights(f.y);
        for ( int i = 0; i < 16; i++ ) {
            addImagePixel(image, low + rvec2((i & 3) - 1, (i >> 2) - 2), x[i & 3] * y[i >> 2], total);
        }
        total.color = clamp(total.color, real(0), real(1));
        total.index = nearest.index;
    }
    return total;
}

// `ImageTexture::imageMap`
rvec4 imageMapTexture(int image, rvec3 p, real tolerance)
{
    rvec2 uv;
    return projectOnImage(image, p, tolerance, uv) ? sampleImage(image, uv).color : rvec4(1);
}

// `ImageTexture::materialMap`: one of `count` materials
int selectMappedMaterial(int image, rvec3 p, int count, real tolerance)
{
    rvec2 uv;
    if ( !projectOnImage(image, p, tolerance, uv) ) return 0;
    ImageSample pixel = sampleImage(image, uv);
    int index = textureIntegers[image + IMAGE_COLORS] < 0 ?
        int(pixel.color.r * real(255.0) + real(0.5)) : int(pixel.index);
    return index % count;
}

real imageElevation(int image, rvec2 uv)
{
    ImageSample pixel = sampleImage(image, uv);
    if ( textureIntegers[image + IMAGE_COLORS] >= 0 && textureIntegers[image + IMAGE_USES_COLOR] == 0 ) {
        return pixel.index;
    }
    return dot(pixel.color.rgb, rvec3(real(0.299LF), real(0.587LF), real(0.114LF)));
}

// `ImageTexture::bumpMap`: the normal n, perturbed
rvec3 imageBump(rvec3 n, int image, rvec3 p, real amount, real tolerance)
{
    rvec2 uv;
    if ( !projectOnImage(image, p, tolerance, uv) ) return n;
    real h1 = amount * imageElevation(image, uv);
    // The pixels wrap in `readImagePixel`, and here once for the fractions
    rvec2 size = rvec2(textureIntegers[image + IMAGE_WIDTH], textureIntegers[image + IMAGE_HEIGHT]);
    uv += rvec2(-1, 1);
    if ( uv.x < real(0) ) uv.x += size.x;
    if ( uv.y >= size.y ) uv.y -= size.y;
    real h2 = amount * imageElevation(image, uv);
    uv.x += real(2.0);
    if ( uv.x >= size.x ) uv.x -= size.x;
    real h3 = amount * imageElevation(image, uv);
    rvec3 bump = normalize(cross(rvec3(1, h3 - h2, 0), rvec3(0, h1 - h2, -1)));

    rvec3 y = n;
    rvec3 x = cross(y, rvec3(0, 1, 0));
    real size1 = length(x);
    if ( size1 < real(1.0e-9LF) ) {
        y = rvec3(0, abs(n.y - real(1.0)) < tolerance ? 1 : -1, 0);
        x = rvec3(1, 0, 0);
        size1 = real(1.0);
    }
    x /= size1;
    rvec3 z = normalize(cross(x, y));
    return normalize(bump.x * x + bump.y * y + bump.z * z);
}

#endif
