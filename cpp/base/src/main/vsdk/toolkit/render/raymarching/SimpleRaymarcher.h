//= References:                                                             =
//= [HART1989b] Hart, John C., Sandin, Daniel J. and Kauffman, Louis H.     =
//=     "Ray Tracing Deterministic 3-D Fractals", Computer Graphics 23(3),  =
//=     SIGGRAPH '89 Proceedings, 1989.                                     =
//=     PDF: doc/references/[HART1989b]_*.pdf                               =

#ifndef __SIMPLE_RAYMARCHER__
#define __SIMPLE_RAYMARCHER__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/mathCore/statistics/RaymarchingStatistics.h"
#include "vsdk/toolkit/mathCore/statistics/RenderRayStatistics.h"
#include "vsdk/toolkit/render/raymarching/RaymarchingConfiguration.h"
#include "vsdk/toolkit/render/raytracing/DepthBufferMode.h"

class CameraSnapshot;
class ProgressMonitor;
class RendererConfiguration;
class RGBImageUncompressed;
class SimpleBody;
class SimpleSceneSnapshot;
class ZBuffer;

/**
Raymarching of a scene in one thread: `SimpleRaytracer`, with its materials,
lights and shaders, over the hits of a `RaymarchingIntersector`.

It draws the bodies with a signed distance and leaves out the other ones.
*/
class SimpleRaymarcher {
  private:
    RaymarchingConfiguration configuration;
    bool shadowsEnabled;
    bool reflectionEnabled;
    bool refractionEnabled;
    RenderRayStatistics rayStatistics;
    RaymarchingStatistics marchingStatistics;

  public:
    /** Part of a pixel that the automatic tolerance takes as surface: "an order of magnitude smaller than the
    pixel width" ([HART1989b], section 4.2) */
    static constexpr double PIXEL_FRACTION = 0.1;
    /** The same for `ENHANCED_SPHERE_TRACING`: "one half the size of a pixel" ([KEIN2014], section 3.2) */
    static constexpr double ENHANCED_PIXEL_FRACTION = 0.5;

    /**
    @return the configuration with the eye of the camera, and with its automatic clarity replaced by the one of
    the pixels of the camera: proportional to the distance in perspective, and
    constant in an orthogonal projection
    */
    static RaymarchingConfiguration forCamera(const RaymarchingConfiguration& configuration,
        const CameraSnapshot& camera);

    /**
    Prepares the signed distances of the bodies that changed (see
    `Geometry::prepareSignedDistance`), with the regions of the constructive
    solids that the configuration wants. Every rendering does it; a caller that
    asks which bodies can be drawn does it before.
    */
    static void prepareSignedDistances(java::ArrayList<SimpleBody*>& bodies,
        const RaymarchingConfiguration& configuration);

    SimpleRaymarcher() : shadowsEnabled(true), reflectionEnabled(true), refractionEnabled(true) {}
    explicit SimpleRaymarcher(const RaymarchingConfiguration& configuration)
        : configuration(configuration), shadowsEnabled(true), reflectionEnabled(true), refractionEnabled(true) {}

    const RaymarchingConfiguration& getConfiguration() const { return configuration; }
    void setConfiguration(const RaymarchingConfiguration& newConfiguration) { configuration = newConfiguration; }

    /** Shadows are enabled by default; without them every light arrives */
    bool areShadowsEnabled() const { return shadowsEnabled; }
    void setShadowsEnabled(bool enabled) { shadowsEnabled = enabled; }

    /** Reflection is enabled by default; without it its light is missing */
    bool isReflectionEnabled() const { return reflectionEnabled; }
    void setReflectionEnabled(bool enabled) { reflectionEnabled = enabled; }

    /** Refraction is enabled by default; without it its light is missing */
    bool isRefractionEnabled() const { return refractionEnabled; }
    void setRefractionEnabled(bool enabled) { refractionEnabled = enabled; }

    /** Totals of the last image */
    const RenderRayStatistics& getRayStatistics() const { return rayStatistics; }
    const RaymarchingStatistics& getMarchingStatistics() const { return marchingStatistics; }

    /**
    Renders a complete image.
    @param inoutImageRef image to fill; its size gives the resolution
    @param reportRef progress, or null
    @param outDepthRef depth buffer of the size of the image, or null
    @param depthMode content of the depth buffer
    */
    /// BORROW: `inoutImageRef`, `qualityRef`, `sceneSnapshotRef`, `reportRef`, `outDepthRef`: valid
    /// during the call; never deleted here.
    void execute(RGBImageUncompressed* inoutImageRef, const RendererConfiguration* qualityRef,
        SimpleSceneSnapshot* sceneSnapshotRef, ProgressMonitor* reportRef, ZBuffer* outDepthRef = nullptr,
        DepthBufferMode depthMode = DepthBufferMode::NONE);
};

#endif
