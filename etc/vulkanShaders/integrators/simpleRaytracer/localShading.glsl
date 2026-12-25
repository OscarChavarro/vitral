#ifndef LOCAL_SHADING_GLSL
#define LOCAL_SHADING_GLSL

#include "integrators/simpleRaytracer/shadingTables.glsl"

// The shaders of `vsdk/toolkit/render/shaders`. The includer defines
//   real transmittance(rvec3 o, rvec3 d, real tMin, real tMax)
// the part of the light that crosses the bodies in that interval of a ray.

// Bump mapping of [BLIN1978b], as `LightingShader`
rvec3 perturbNormal(SurfaceDetail surface, int map)
{
    const real tolerance = real(1.0e-6LF);
    rvec3 n = surface.normal;
    rvec3 variation = sampleNormalMap(map, surface.u, surface.v);
    rvec3 scale = readShading3(shadingIntegers[map]);
    rvec3 tangentU = surface.tangent - n * dot(n, surface.tangent);
    real tangentLength = length(tangentU);
    if ( length(variation) <= tolerance || tangentLength <= tolerance ||
         abs(scale.x) <= tolerance || abs(scale.y) <= tolerance ) return n;
    tangentU /= tangentLength;
    rvec3 tangentV = normalize(cross(n, tangentU));
    real nz = variation.z;
    if ( abs(nz) <= tolerance ) nz = nz < real(0) ? -tolerance : tolerance;
    real derivativeU = -real(2.0) * (scale.z / scale.x) * (variation.x / nz);
    real derivativeV = -real(2.0) * (scale.z / scale.y) * (variation.y / nz);
    return normalize(n + derivativeU * cross(n, tangentV) - derivativeV * cross(n, tangentU));
}

real cubicSpline(real low, real high, real position)
{
    if ( position < low || high == low ) return position > high ? real(1.0) : real(0);
    if ( position > high ) return real(1.0);
    real p = (position - low) / (high - low);
    return (real(3.0) - real(2.0) * p) * p * p;
}

// `Light::getDirectionAndDistance` and `evaluateLightResponseFactor`; false
// when the light does not reach the point
bool sampleLight(int light, rvec3 p, real tolerance, out rvec3 direction, out real distance, out real response)
{
    int numbers = shadingIntegers[LIGHT_NUMBERS] + LIGHT_SIZE * light;
    int type = shadingIntegers[shadingIntegers[LIGHT_INTEGERS] + light];
    response = real(1.0);
    if ( type == LIGHT_DIRECTIONAL ) {
        direction = -readShading3(numbers);
        distance = REAL_MAX;
        return true;
    }
    direction = readShading3(numbers) - p;
    distance = length(direction);
    if ( distance <= tolerance ) return false;
    direction /= distance;
    distance -= tolerance;
    if ( type != LIGHT_SPOT ) return true;
    real cosine = -dot(direction, readShading3(numbers + 6));
    if ( cosine <= real(0) ) return false;
    real radius = shadingNumbers[numbers + 10];
    response = rpow(cosine, shadingNumbers[numbers + 9]);
    if ( radius > real(0) ) response *= cubicSpline(shadingNumbers[numbers + 11], radius, cosine);
    return response > real(0);
}

// [COOK1982] with the terms of `CookTorranceShader`: what multiplies the light
rvec3 evaluateCookTorrance(int material, rvec3 diffuse, rvec3 n, rvec3 view, rvec3 l)
{
    const real epsilon = real(1.0e-8LF);
    const real minimumRoughness = real(0.02LF);
    real nl = dot(n, l);
    real nv = dot(n, view);
    rvec3 h = l + view;
    real size = length(h);
    if ( nl <= real(0) || nv <= real(0) || size <= epsilon ) return rvec3(0);
    h /= size;
    real nh = max(real(0), dot(n, h));
    real vh = max(real(0), dot(view, h));
    real roughness = max(minimumRoughness, shadingNumbers[material + MATERIAL_ROUGHNESS]);
    real alpha = max(minimumRoughness * minimumRoughness, shadingNumbers[material + MATERIAL_ALPHA]);

    // Beckmann distribution
    real distribution = real(0);
    if ( nh > real(0) ) {
        real nh2 = nh * nh;
        real m2 = roughness * roughness;
        // 1 - nh^2, without its cancellation around the highlight
        rvec3 side = cross(n, h);
        distribution = rexp(-dot(side, side) / max(epsilon, nh2) / m2) / (REAL_PI * m2 * nh2 * nh2);
    }
    real k = real(0.5) * alpha;
    real shadowing = nv / (nv * (real(1.0) - k) + k) * nl / (nl * (real(1.0) - k) + k);
    real grazing = max(real(0), real(1.0) - vh);
    real power = grazing * grazing;
    power *= power * grazing;
    rvec3 f0 = readShading3(material + MATERIAL_FRESNEL_F0);
    rvec3 fresnel = f0 + (rvec3(1.0) - f0) * power;
    return shadingNumbers[material + MATERIAL_KD] * nl * diffuse +
        shadingNumbers[material + MATERIAL_KS] * distribution * shadowing /
            max(epsilon, real(4.0) * nl * nv) * fresnel;
}

// Color of a surface without the light that it reflects and transmits from
// other ones. Changes surface.normal when the material has a normal map.
rvec3 shadeLocal(inout SurfaceDetail surface, rvec3 view)
{
    int material = materialNumbers(surface.appearance);
    int maps = shadingIntegers[MATERIAL_INTEGERS] + 2 * surface.appearance;
    int textureMap = shadingIntegers[maps];
    int normalMap = shadingIntegers[maps + 1];
    int model = shadingIntegers[SHADING_MODEL];

    rvec3 diffuse = readShading3(material + MATERIAL_DIFFUSE);
    if ( textureMap >= 0 ) diffuse *= sampleTexture(textureMap, surface.u, surface.v);
    if ( model == SHADING_NOLIGHT ) return diffuse;
    if ( normalMap >= 0 ) surface.normal = perturbNormal(surface, normalMap);

    rvec3 n = surface.normal;
    real tolerance = surfaceTolerance(surface);
    rvec3 color = readShading3(shadingIntegers[AMBIENT_NUMBERS]) *
        readShading3(material + MATERIAL_AMBIENT);
    rvec3 specularColor = readShading3(material + MATERIAL_SPECULAR);
    real specularMean = (specularColor.x + specularColor.y + specularColor.z) / real(3.0);
    int lights = shadingIntegers[LIGHT_COUNT];
    for ( int i = 0; i < lights; i++ ) {
        rvec3 l;
        real distance;
        real response;
        if ( !sampleLight(i, surface.point, tolerance, l, distance, response) ) continue;
        real lambert = dot(n, l);
        if ( lambert <= real(0) ) continue;

        rvec3 reflected;
        if ( model == SHADING_COOK_TORRANCE ) {
            reflected = evaluateCookTorrance(material, diffuse, n, view, l);
        }
        else {
            reflected = lambert * diffuse;
            real highlight = dot(view, real(2.0) * lambert * n - l);
            if ( highlight > real(0) ) {
                reflected += rvec3(specularMean *
                    rpow(highlight, shadingNumbers[material + MATERIAL_PHONG_EXPONENT]));
            }
        }
        if ( reflected == rvec3(0) ) continue;
        real crossing = transmittance(surface.point + tolerance * l, normalize(l), tolerance, distance);
        if ( crossing <= real(0) ) continue;
        color += response * crossing * reflected *
            readShading3(shadingIntegers[LIGHT_NUMBERS] + LIGHT_SIZE * i + 3);
    }
    return color;
}

#endif
