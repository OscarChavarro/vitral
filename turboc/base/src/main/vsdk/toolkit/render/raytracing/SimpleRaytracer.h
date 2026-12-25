#ifndef __SIMPLE_RAYTRACER__
#define __SIMPLE_RAYTRACER__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/render/RenderContext.h"
#include "vsdk/toolkit/render/RenderingElement.h"
#include "vsdk/toolkit/render/TraceWorkspace.h"
#include "vsdk/toolkit/render/raytracing/RasterTileGenerationStrategy.h"
#include "vsdk/toolkit/render/raytracing/DepthBufferMode.h"
class Ray;
class RayHit;
class ColorRgb;
class Vector3Dd;
class RGBImageUncompressed;
class RGBPixel;
class ZBuffer;
class RendererConfiguration;
class ProgressMonitor;
class SimpleSceneSnapshot;
class SimpleBody;
class Light;
class Background;
class SimpleMaterial;
class Shader;
class SurfaceAppearance;
class PreparedSimpleScene;
class CameraSnapshot;
class DepthBufferEncoder;

class SimpleRaytracer : public RenderingElement {
private:
    enum { MAX_RECURSION_LEVEL = TraceWorkspace::DEFAULT_MAX_RECURSION_LEVEL };
    enum { TILE_WORKERS_HINT = 1 };

    /** What the rays of one `execute` call read; the scene is borrowed */
    struct RenderPass {
        /// BORROW: tables of the snapshot or of the `execute` call; valid during the pass; never
        /// deleted here.
        const PreparedSimpleScene* sceneRef;
        /// BORROW: of the scene snapshot; valid during the pass; never deleted here.
        ArrayList<Light*>* lightsRef;
        /// BORROW: of the scene snapshot; valid during the pass; never deleted here.
        Background* backgroundRef;
        RenderContext context;
        ArrayList<int> detailMasks; // Surface data each body needs
        /// BORROW: `sceneRef`: kept in attribute `sceneRef` (see its owner); never deleted here.
        /// BORROW: `lightsRef`: kept in attribute `lightsRef` (see its owner); never deleted here.
        /// BORROW: `backgroundRef`: kept in attribute `backgroundRef` (see its owner); never
        /// deleted here.
        RenderPass(const PreparedSimpleScene* sceneRef, ArrayList<Light*>* lightsRef, Background* backgroundRef,
            const RenderContext& context);
    };

    TraceWorkspace workspace;

    static BOOLEAN hasNonAmbientLights(ArrayList<Light*>& lights);
    /// BORROW: `materialRef`: valid during the call; never deleted here.
    static BOOLEAN isReflective(SimpleMaterial* materialRef);
    /// BORROW: `materialRef`: valid during the call; never deleted here.
    static BOOLEAN isTransmissive(SimpleMaterial* materialRef);
    /// BORROW: `qualitySelectionRef`: valid during the call; never deleted here.
    static RenderContext buildRenderContext(const RendererConfiguration* qualitySelectionRef,ArrayList<Light*>& lights);
    static int buildSurfaceDetailMask(const SurfaceAppearance& appearance, const RenderContext& renderContext);
    static void assertSceneUnmodifiedDuringRender(const PreparedSimpleScene& scene,ArrayList<SimpleBody*>& bodies);

    ColorRgb shadeHit(const Ray& ray,const RayHit& firstHit,const RenderPass& pass,int recursions,int recursionLevel);
    /// BORROW: `infoRef`: kept in attribute `hitRef` (see its owner); never deleted here.
    ColorRgb evaluateIlluminationModel(RayHit* infoRef,double viewX,double viewY,double viewZ,const SurfaceAppearance& surface,const RenderPass& pass,int recursions,int recursionLevel);
    ColorRgb shadeSecondaryRay(const Ray& ray,const RenderPass& pass,int recursions,int recursionLevel);
    /// BORROW: `infoRef`, `materialRef`: valid during the call; never deleted here.
    ColorRgb shadeTransmission(RayHit* infoRef,double viewX,double viewY,double viewZ,const Vector3Dd& surfaceNormal,SimpleMaterial* materialRef,const RenderPass& pass,int recursions,int recursionLevel);
    /// BORROW: `outHitRef`: valid during the call; never deleted here.
    BOOLEAN findNearestHit(const Ray& ray,const RenderPass& pass,RayHit* outHitRef);
    ColorRgb followRayPath(const Ray& ray,const RenderPass& pass);

public:
    SimpleRaytracer();
    virtual ~SimpleRaytracer() {}

    /**
    Rays traced by the `execute` calls of this raytracer since it was
    created or cleared: nearest-hit rays (camera and secondary), shadow rays
    (one per light sample) and the reflected, refracted and transmitted
    rays spawned at the surfaces.
    */
    const RenderRayStatistics& getRayStatistics() const;
    void clearRayStatistics();

    /**
    Builds (single threaded) the ray acceleration structures of the triangle
    meshes of the bodies for `RendererConfiguration::getMeshAccelerationMethod`
    (null configuration: the default method). `execute` calls it; a
    caller tracing from several threads calls it before starting them, so
    the calls from the threads find everything built and only read.
    */
    /// BORROW: `qualitySelectionRef`: valid during the call; never deleted here.
    static void prepareAccelerationStructures(ArrayList<SimpleBody*>& bodies,
        const RendererConfiguration* qualitySelectionRef);

    /// BORROW: `inoutViewportRef`: kept in attribute `imageRef` (see its owner); never deleted
    /// here.
    /// BORROW: `inQualitySelectionRef`, `sceneSnapshotRef`, `reportRef`: valid during the call;
    /// never deleted here.
    void execute(RGBImageUncompressed* inoutViewportRef,const RendererConfiguration* inQualitySelectionRef,SimpleSceneSnapshot* sceneSnapshotRef,ProgressMonitor* reportRef);
    /// BORROW: `inoutViewportRef`: kept in attribute `imageRef` (see its owner); never deleted
    /// here.
    /// BORROW: `inQualitySelectionRef`, `sceneSnapshotRef`, `reportRef`, `depthmapRef`: valid
    /// during the call; never deleted here.
    void execute(RGBImageUncompressed* inoutViewportRef,const RendererConfiguration* inQualitySelectionRef,SimpleSceneSnapshot* sceneSnapshotRef,ProgressMonitor* reportRef,ZBuffer* depthmapRef);
    /// BORROW: `inoutViewportRef`: kept in attribute `imageRef` (see its owner); never deleted
    /// here.
    /// BORROW: `inQualitySelectionRef`, `sceneSnapshotRef`, `liveReportRef`, `outDepthmapRef`:
    /// valid during the call; never deleted here.
    void execute(RGBImageUncompressed* inoutViewportRef,const RendererConfiguration* inQualitySelectionRef,SimpleSceneSnapshot* sceneSnapshotRef,ProgressMonitor* liveReportRef,ZBuffer* outDepthmapRef,int limx1,int limy1,int limx2,int limy2);

    /**
    Raytraces a rectangular area of the image, optionally exporting a depth
    buffer of the primary rays.
    @param inoutViewportRef image to fill; its size gives the resolution
    @param inQualitySelectionRef quality settings
    @param sceneSnapshotRef scene to render, seen from its camera snapshot
    @param liveReportRef progress monitor, or null
    @param outDepthmapRef depth buffer of the same size as the image, or null
    @param depthMode kind of values written in `outDepthmapRef` (see
    `DepthBufferMode`); `NONE` leaves it untouched
    @param limx1 first column of the area
    @param limy1 first row of the area
    @param limx2 column after the last one of the area
    @param limy2 row after the last one of the area
    */
    /// BORROW: `inoutViewportRef`: kept in attribute `imageRef` (see its owner); never deleted
    /// here.
    /// BORROW: `inQualitySelectionRef`, `sceneSnapshotRef`, `liveReportRef`, `outDepthmapRef`:
    /// valid during the call; never deleted here.
    void execute(RGBImageUncompressed* inoutViewportRef,const RendererConfiguration* inQualitySelectionRef,SimpleSceneSnapshot* sceneSnapshotRef,ProgressMonitor* liveReportRef,ZBuffer* outDepthmapRef,DepthBufferMode depthMode,int limx1,int limy1,int limx2,int limy2);

    /**
    Raytraces a rectangular area of the image, exporting the depth buffer of
    the primary rays with the given encoder (with its own depth range).
    @param outDepthmapRef depth buffer of the same size as the image, or null
    @param depthEncoderRef converts the primary ray distances in depth values,
    or null to not export depth
    (the other parameters as in the overload with `DepthBufferMode`)
    */
    /// BORROW: `inoutViewportRef`: kept in attribute `imageRef` (see its owner); never deleted
    /// here.
    /// BORROW: `inQualitySelectionRef`, `sceneSnapshotRef`, `liveReportRef`, `outDepthmapRef`,
    /// `depthEncoderRef`: valid during the call; never deleted here.
    void execute(RGBImageUncompressed* inoutViewportRef,const RendererConfiguration* inQualitySelectionRef,SimpleSceneSnapshot* sceneSnapshotRef,ProgressMonitor* liveReportRef,ZBuffer* outDepthmapRef,const DepthBufferEncoder* depthEncoderRef,int limx1,int limy1,int limx2,int limy2);
};

#endif
