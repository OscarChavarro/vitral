#ifndef __RAYTRACING_SETTINGS__
#define __RAYTRACING_SETTINGS__

/**
User controlled parameters of the Whitted ray tracer: secondary ray depth
(refraction / reflection bounces, limited by the device recursion depth),
the Beer-Lambert absorption of the transmissive materials, and the
geometry: meshes and a BVH, or parametric primitives (explicit ray-surface
intersections, see `VulkanParametricRaytracingRenderer`).
*/
class RaytracingSettings {
  public:
    RaytracingSettings()
        : bounces(5), bouncesLimit(15), beerLambertEnabled(true),
          beerLambertDensity(0.15f), beerLambertPreset(0),
          parametricGeometry(false)
    {
    }

    void
    resetBeerLambert()
    {
        beerLambertEnabled = true;
        beerLambertDensity = 0.15f;
        beerLambertPreset = 0;
    }

    void
    setBouncesLimit(int limit)
    {
        bouncesLimit = limit;
        if (bounces > bouncesLimit) {
            bounces = bouncesLimit;
        }
    }

    int bounces;
    int bouncesLimit;
    bool beerLambertEnabled;
    float beerLambertDensity;
    int beerLambertPreset;
    bool parametricGeometry;
};

#endif
