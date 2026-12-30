#include "java/lang/Double.h"
#include <cmath>

#include "java/lang/IllegalStateException.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/mathCore/statistics/RaytraceStatistics.h"
#include "vsdk/toolkit/gui/feedback/ProgressMonitor.h"
#include "vsdk/toolkit/media/image/Image.h"
#include "vsdk/toolkit/media/image/RGBImageUncompressed.h"
#include "vsdk/toolkit/media/image/RGBPixel.h"
#include "vsdk/toolkit/media/image/ZBuffer.h"
#include "vsdk/toolkit/render/raytracing/DepthBufferEncoder.h"
#include "vsdk/toolkit/environment/material/RendererConfiguration.h"
#include "vsdk/toolkit/environment/material/SimpleMaterial.h"
#include "vsdk/toolkit/environment/camera/CameraRaySampler.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMesh.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMeshGroup.h"
#include "vsdk/toolkit/environment/background/Background.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/camera/CameraSnapshot.h"
#include "vsdk/toolkit/environment/light/Light.h"
#include "vsdk/toolkit/environment/scene/PreparedSceneIntersector.h"
#include "vsdk/toolkit/environment/scene/PreparedSimpleScene.h"
#include "vsdk/toolkit/environment/scene/SceneIntersector.h"
#include "vsdk/toolkit/environment/scene/SceneIntersectorFactory.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/environment/scene/SimpleSceneSnapshot.h"
#include "vsdk/toolkit/render/raytracing/RasterTileArea.h"
#include "vsdk/toolkit/render/raytracing/RasterTileGenerator.h"
#include "vsdk/toolkit/render/raytracing/SimpleRaytracer.h"
#include "vsdk/toolkit/render/raytracing/SnellRefraction.h"
#include "vsdk/toolkit/render/shaders/Shader.h"
#include "vsdk/toolkit/render/shaders/ShaderSelector.h"
namespace {

/** What one `execute` call creates; deleted at its end, also when an exception leaves it. */
class RenderPassResources {
  private:
    /// OWN: tables built by the call, or null; deleted in the destructor.
    PreparedSimpleScene* scene;
    /// OWN: intersector of the call; deleted in the destructor.
    SceneIntersector* intersector;
    /// OWN: shader of the render context; deleted in the destructor.
    Shader* shader;

  public:
    /// OWN: `scene`, `intersector`, `shader`: ownership passes to this object; deleted in the destructor.
    RenderPassResources(PreparedSimpleScene* scene, SceneIntersector* intersector, Shader* shader)
        : scene(scene), intersector(intersector), shader(shader) {}
    RenderPassResources(const RenderPassResources&) = delete;
    RenderPassResources& operator=(const RenderPassResources&) = delete;
    ~RenderPassResources()
    {
        delete shader;
        delete intersector;
        delete scene;
    }
};

}

SimpleRaytracer::SimpleRaytracer() : SimpleRaytracer(nullptr)
{
}

SimpleRaytracer::SimpleRaytracer(const SceneIntersectorFactory* intersectorFactoryRef)
    : workspace(MAX_RECURSION_LEVEL), intersectorFactoryRef(intersectorFactoryRef), reflectionEnabled(true),
      refractionEnabled(true)
{
}

void SimpleRaytracer::setShadowsEnabled(bool enabled) { workspace.setShadowsEnabled(enabled); }
bool SimpleRaytracer::areShadowsEnabled() const { return workspace.areShadowsEnabled(); }
void SimpleRaytracer::setReflectionEnabled(bool enabled) { reflectionEnabled = enabled; }
bool SimpleRaytracer::isReflectionEnabled() const { return reflectionEnabled; }
void SimpleRaytracer::setRefractionEnabled(bool enabled) { refractionEnabled = enabled; }
bool SimpleRaytracer::isRefractionEnabled() const { return refractionEnabled; }

const RaymarchingStatistics& SimpleRaytracer::getMarchingStatistics()
{
    return workspace.getRayQuery().getRaymarchingStatistics();
}

const RenderRayStatistics& SimpleRaytracer::getRayStatistics() const
{
    return workspace.getRayStatistics();
}

void SimpleRaytracer::clearRayStatistics()
{
    workspace.getRayStatistics().clear();
    workspace.getRayQuery().getRaymarchingStatistics().clear();
}

bool SimpleRaytracer::hasNonAmbientLights(java::ArrayList<Light*>& lights)
{ for (long int i=0;i<lights.size();i++) if (lights.get(i) && !lights.get(i)->isAmbient()) return true; return false; }

bool SimpleRaytracer::isReflective(SimpleMaterial* materialRef)
{ return materialRef != 0 && materialRef->getReflectionCoefficient() > 0; }

bool SimpleRaytracer::isTransmissive(SimpleMaterial* materialRef)
{ return materialRef != 0 && materialRef->getRefractionCoefficient() > 0; }

RenderContext SimpleRaytracer::buildRenderContext(const RendererConfiguration* qualitySelectionRef,java::ArrayList<Light*>& lights)
{
    /// OWN: handed to `localShaderRef`.
    Shader* localShader = ShaderSelector::select(qualitySelectionRef);
    bool localLightingEnabled =
        qualitySelectionRef->getShadingType() != RendererConfiguration::SHADING_TYPE_NOLIGHT &&
        hasNonAmbientLights(lights);
    return RenderContext(localLightingEnabled, qualitySelectionRef->isTextureSet(), qualitySelectionRef->isBumpMapSet(), localShader);
}

int SimpleRaytracer::buildSurfaceDetailMask(const SurfaceAppearance& appearance, const RenderContext& renderContext)
{
    const bool needsPoint = renderContext.isLocalLightingEnabled() ||
        isReflective(appearance.getMaterial()) || isTransmissive(appearance.getMaterial());
    const bool needsTangent = needsPoint && renderContext.isBumpMappingEnabled() && appearance.getNormalMap() != 0;
    const bool needsUv = needsTangent || (renderContext.isTextureEnabled() && appearance.getTexture() != 0);
    int detailMask = RayHit::DETAIL_NONE;
    if (needsPoint) detailMask |= RayHit::DETAIL_POINT | RayHit::DETAIL_NORMAL;
    if (needsUv) detailMask |= RayHit::DETAIL_UV;
    if (needsTangent) detailMask |= RayHit::DETAIL_TANGENT;
    return detailMask;
}

SimpleRaytracer::RenderPass::RenderPass(const PreparedSimpleScene* sceneRef,
    const SceneIntersector* intersectorRef, java::ArrayList<Light*>* lightsRef, Background* backgroundRef,
    const RenderContext& context)
    : sceneRef(sceneRef), intersectorRef(intersectorRef), lightsRef(lightsRef), backgroundRef(backgroundRef), context(context)
{
    for ( int i = 0; i < sceneRef->getNumberOfBodies(); i++ ) {
        detailMasks.add(buildSurfaceDetailMask(sceneRef->getBodyAppearance(i), context));
    }
}

void SimpleRaytracer::assertSceneUnmodifiedDuringRender(const PreparedSimpleScene& scene,java::ArrayList<SimpleBody*>& bodies)
{
    if ( !scene.isUpToDate(bodies) ) {
        Logger::reportMessage("SimpleRaytracer", Logger::ERROR, "assertSceneUnmodifiedDuringRender", "Scene bodies modified while raytracing");
        throw java::IllegalStateException("Scene bodies modified while raytracing");
    }
}

ColorRgb SimpleRaytracer::evaluateIlluminationModel(RayHit* infoRef,double viewX,double viewY,double viewZ,const SurfaceAppearance& surface,const RenderPass& pass,int recursions,int recursionLevel)
{
    /// BORROW: result of `SurfaceAppearance::getMaterial`; valid in this function; never deleted
    /// here.
    SimpleMaterial* materialRef = surface.getMaterial();
    Shader::LocalShadingResult localShading = pass.context.getLocalShader()->shadeLocal(infoRef, viewX, viewY, viewZ, *pass.lightsRef, *pass.intersectorRef, surface, &workspace);
    Vector3Dd surfaceNormal = localShading.getNormal();
    double outR = localShading.getColor().r(), outG = localShading.getColor().g(), outB = localShading.getColor().b();
    double nx = surfaceNormal.x(), ny = surfaceNormal.y(), nz = surfaceNormal.z();

    double kr = materialRef->getReflectionCoefficient();
    if ( kr > 0 && recursions > 0 && reflectionEnabled ) {
        double t = viewX*nx + viewY*ny + viewZ*nz;
        if ( t > 0 ) {
            double twoT = 2*t;
            double rx = twoT*nx - viewX, ry = twoT*ny - viewY, rz = twoT*nz - viewZ;
            Vector3Dd reflect(rx, ry, rz);
            Vector3Dd poffset(infoRef->getPoint().x() + VSDK::EPSILON*rx, infoRef->getPoint().y() + VSDK::EPSILON*ry, infoRef->getPoint().z() + VSDK::EPSILON*rz);
            Ray reflectedRay(poffset, reflect);
            workspace.getRayStatistics().recordReflectedRay();
            ColorRgb rcolor = shadeSecondaryRay(reflectedRay, pass, recursions, recursionLevel);
            outR += rcolor.r() * kr; outG += rcolor.g() * kr; outB += rcolor.b() * kr;
        }
    }

    double kt = materialRef->getRefractionCoefficient();
    if ( kt > 0 && recursions > 0 && refractionEnabled ) {
        ColorRgb tcolor = shadeTransmission(infoRef, viewX, viewY, viewZ, surfaceNormal, materialRef, pass, recursions, recursionLevel);
        outR += tcolor.r() * kt; outG += tcolor.g() * kt; outB += tcolor.b() * kt;
    }

    return ColorRgb(outR > 1 ? 1 : outR, outG > 1 ? 1 : outG, outB > 1 ? 1 : outB);
}

ColorRgb SimpleRaytracer::shadeHit(const Ray& ray,const RayHit& firstHit,const RenderPass& pass,int recursions,int recursionLevel)
{
    /// BORROW: `get`; valid in this function; never deleted here.
    RayHit* infoRef = &workspace.getShadingHits().get(recursionLevel);
    pass.intersectorRef->resolveSurface(ray.withT(firstHit.getHitDistance()), firstHit, pass.detailMasks.get(firstHit.getInstanceIndex()), infoRef);
    // The maps are only read with the surface data they need
    const SurfaceAppearance& appearance = pass.sceneRef->getAppearance(infoRef->getMaterialIndex());
    const bool hasUv = infoRef->needsTextureCoordinates();
    const SurfaceAppearance surface(appearance.getMaterial(), hasUv ? appearance.getTexture() : 0,
        hasUv && infoRef->needsNormal() && infoRef->needsTangent() ? appearance.getNormalMap() : 0);
    return evaluateIlluminationModel(infoRef, -ray.getDirection().x(), -ray.getDirection().y(), -ray.getDirection().z(), surface, pass, recursions, recursionLevel);
}

ColorRgb SimpleRaytracer::shadeSecondaryRay(const Ray& ray,const RenderPass& pass,int recursions,int recursionLevel)
{
    /// BORROW: `get`; valid in this function; never deleted here.
    RayHit* secondaryHitRef = &workspace.getReflectionHits().get(recursionLevel);
    if ( !findNearestHit(ray, pass, secondaryHitRef) ) return pass.backgroundRef->colorInDireccion(ray.getDirection());
    return shadeHit(ray, *secondaryHitRef, pass, recursions - 1, recursionLevel + 1);
}

/**
Transmitted branch of the illumination model [WHIT1980]: the direction comes
from Snell's law, n1 sin(i) = n2 sin(t), with n1 the index of the medium the
ray travels in and n2 that of the medium past the surface. A ray arriving on
the side opposite to the surface normal leaves the solid, so n2 is the index
of the enclosing medium (`TraceWorkspace::mediumIndices`). Without a real
solution the light is totally reflected inside the current medium.
*/
ColorRgb SimpleRaytracer::shadeTransmission(RayHit* infoRef,double viewX,double viewY,double viewZ,const Vector3Dd& surfaceNormal,SimpleMaterial* materialRef,const RenderPass& pass,int recursions,int recursionLevel)
{
    java::ArrayList<double>& media = workspace.getMediumIndices();
    double nx = surfaceNormal.x(), ny = surfaceNormal.y(), nz = surfaceNormal.z();
    double length = std::sqrt(nx*nx + ny*ny + nz*nz);
    double vlength = std::sqrt(viewX*viewX + viewY*viewY + viewZ*viewZ);
    if ( length <= 0 || vlength <= 0 ) return ColorRgb(0, 0, 0);
    nx /= length; ny /= length; nz /= length;
    double vx = viewX/vlength, vy = viewY/vlength, vz = viewZ/vlength;
    double cosI = vx*nx + vy*ny + vz*nz;
    bool entering = cosI > 0;
    if ( !entering ) { nx = -nx; ny = -ny; nz = -nz; cosI = -cosI; }

    double currentIndex = media.size() > 0 ? media.get(media.size() - 1) : 1.0;
    double materialIndex = materialRef->getIndexOfRefraction();
    double n1, n2;
    if ( entering ) { n1 = currentIndex; n2 = materialIndex; }
    else { n1 = materialIndex; n2 = media.size() > 1 ? media.get(media.size() - 2) : 1.0; }
    Vector3Dd towardViewer(vx, vy, vz);
    Vector3Dd normal(nx, ny, nz);
    Vector3Dd direction;
    bool totalInternalReflection = !SnellRefraction::refract(towardViewer, normal, n1 / n2, &direction);
    if ( totalInternalReflection ) {
        direction = SnellRefraction::reflect(towardViewer, normal);
        workspace.getRayStatistics().recordReflectedRay();
    } else if ( n1 != n2 ) {
        workspace.getRayStatistics().recordRefractedRay();
    } else {
        workspace.getRayStatistics().recordTransmittedRay();
    }
    double dx = direction.x(), dy = direction.y(), dz = direction.z();
    Vector3Dd origin(infoRef->getPoint().x() + VSDK::EPSILON*dx, infoRef->getPoint().y() + VSDK::EPSILON*dy, infoRef->getPoint().z() + VSDK::EPSILON*dz);
    Ray transmittedRay(origin, Vector3Dd(dx, dy, dz));

    // The medium stack follows the ray: entering pushes the solid's index,
    // leaving pops it; both are undone once the branch is traced.
    double removedIndex = 0;
    bool pushed = false, popped = false;
    if ( !totalInternalReflection ) {
        if ( entering ) { media.add(materialIndex); pushed = true; }
        else if ( media.size() > 0 ) { removedIndex = media.get(media.size() - 1); media.remove(media.size() - 1); popped = true; }
    }
    ColorRgb color = shadeSecondaryRay(transmittedRay, pass, recursions, recursionLevel);
    if ( pushed ) media.remove(media.size() - 1);
    if ( popped ) media.add(removedIndex);
    return color;
}

bool SimpleRaytracer::findNearestHit(const Ray& ray,const RenderPass& pass,RayHit* outHitRef)
{
    workspace.getRayStatistics().recordRay();
    return pass.intersectorRef->closestHit(ray, VSDK::EPSILON, outHitRef, &workspace.getTraversalCandidateHit(), &workspace.getRayQuery());
}

ColorRgb SimpleRaytracer::followRayPath(const Ray& ray,const RenderPass& pass)
{
    /// BORROW: `getNearestHit`; valid in this function; never deleted here.
    RayHit* hitInfoRef = &workspace.getNearestHit();
    if ( findNearestHit(ray, pass, hitInfoRef) ) return shadeHit(ray, *hitInfoRef, pass, MAX_RECURSION_LEVEL, 0);
    // No hit: the primary distance is read to export depth buffers
    hitInfoRef->setHitDistance(java::Double::POSITIVE_INFINITY);
    return pass.backgroundRef->colorInDireccion(ray.getDirection());
}

void SimpleRaytracer::execute(RGBImageUncompressed* inoutViewportRef,const RendererConfiguration* qRef,SimpleSceneSnapshot* sceneSnapshotRef,ProgressMonitor* reportRef)
{ execute(inoutViewportRef, qRef, sceneSnapshotRef, reportRef, 0, 0, 0, inoutViewportRef->getXSize(), inoutViewportRef->getYSize()); }

void SimpleRaytracer::execute(RGBImageUncompressed* inoutViewportRef,const RendererConfiguration* qRef,SimpleSceneSnapshot* sceneSnapshotRef,ProgressMonitor* reportRef,ZBuffer* depthmapRef)
{ execute(inoutViewportRef, qRef, sceneSnapshotRef, reportRef, depthmapRef, 0, 0, inoutViewportRef->getXSize(), inoutViewportRef->getYSize()); }

void SimpleRaytracer::execute(RGBImageUncompressed* inoutViewportRef,const RendererConfiguration* qRef,SimpleSceneSnapshot* sceneSnapshotRef,ProgressMonitor* liveReportRef,ZBuffer* outDepthmapRef,int limx1,int limy1,int limx2,int limy2)
{ execute(inoutViewportRef, qRef, sceneSnapshotRef, liveReportRef, outDepthmapRef, DepthBufferMode::RAY_DISTANCE, limx1, limy1, limx2, limy2); }

void SimpleRaytracer::execute(RGBImageUncompressed* inoutViewportRef,const RendererConfiguration* qRef,SimpleSceneSnapshot* sceneSnapshotRef,ProgressMonitor* liveReportRef,ZBuffer* outDepthmapRef,DepthBufferMode depthMode,int limx1,int limy1,int limx2,int limy2)
{
    if ( outDepthmapRef != 0 && depthMode != DepthBufferMode::NONE ) {
        DepthBufferEncoder depthEncoder(depthMode, sceneSnapshotRef->getCameraSnapshot());
        execute(inoutViewportRef, qRef, sceneSnapshotRef, liveReportRef, outDepthmapRef, &depthEncoder, limx1, limy1, limx2, limy2);
        return;
    }
    execute(inoutViewportRef, qRef, sceneSnapshotRef, liveReportRef, outDepthmapRef, (const DepthBufferEncoder*)0, limx1, limy1, limx2, limy2);
}

void SimpleRaytracer::execute(RGBImageUncompressed* inoutViewportRef,const RendererConfiguration* qRef,SimpleSceneSnapshot* sceneSnapshotRef,ProgressMonitor* liveReportRef,ZBuffer* outDepthmapRef,const DepthBufferEncoder* depthEncoderRef,int limx1,int limy1,int limx2,int limy2)
{
    java::ArrayList<SimpleBody*>& bodies = sceneSnapshotRef->getSimpleBodies();
    if ( depthEncoderRef == 0 ) outDepthmapRef = 0;
    prepareAccelerationStructures(bodies, qRef);
    // The tables of the snapshot when it was prepared; otherwise, tables of this call
    /// BORROW: tables of the snapshot, or `ownScene`, deleted at the end of this call; never
    /// deleted through this pointer.
    const PreparedSimpleScene* sceneRef = sceneSnapshotRef->getPreparedScene();
    /// OWN: handed to `resources`, which deletes it at the end of this call.
    PreparedSimpleScene* ownScene = sceneRef == 0 ? new PreparedSimpleScene(bodies) : 0;
    if ( sceneRef == 0 ) sceneRef = ownScene;
    /// OWN: handed to `resources`, which deletes it at the end of this call.
    SceneIntersector* intersector = intersectorFactoryRef != 0 ?
        intersectorFactoryRef->create(*sceneRef) : new PreparedSceneIntersector(*sceneRef);
    const RenderPass pass(sceneRef, intersector, &sceneSnapshotRef->getLights(), sceneSnapshotRef->getBackground(), buildRenderContext(qRef, sceneSnapshotRef->getLights()));
    const RenderPassResources resources(ownScene, intersector, pass.context.getLocalShader());

    RasterTileGenerator tileGenerator(TILE_STRATEGY, inoutViewportRef, limx1, limy1, limx2 - limx1, limy2 - limy1, TILE_WORKERS_HINT);
    const java::ArrayList<RasterTileArea>& tiles = tileGenerator.getTiles();
    RGBPixel outputPixel;
    const CameraRaySampler raySampler(*sceneSnapshotRef->getCameraSnapshot());

    if ( liveReportRef ) liveReportRef->begin();
    for ( long int ti=0; ti<tiles.size(); ti++ ) {
        const RasterTileArea& tile = tiles.get(ti);
        /// BORROW: result of `RasterTileArea::getImage`; valid in this function; never deleted
        /// here.
        Image* tileImageRef = tile.getImage();
        for ( int y = tile.getStartY(); y < tile.getEndY(); y++ ) {
            assertSceneUnmodifiedDuringRender(*sceneRef, bodies);
            if ( liveReportRef ) liveReportRef->update(0, inoutViewportRef->getYSize(), y);
            for ( int x = tile.getStartX(); x < tile.getEndX(); x++ ) {
                workspace.getRayQuery().getStatistics().recordPrimaryRay();
                // Through the pixel center
                Ray ray = raySampler.generateRay(x + 0.5, y + 0.5);
                ColorRgb color = followRayPath(ray, pass);
                if ( outDepthmapRef ) outDepthmapRef->setDepth(x, y, depthEncoderRef->encode(ray.getOrigin(), ray.getDirection(), workspace.getNearestHit().getHitDistance()));
                outputPixel.setR((char)(255 * color.r())); outputPixel.setG((char)(255 * color.g())); outputPixel.setB((char)(255 * color.b()));
                tileImageRef->putPixelRgb(x, y, &outputPixel);
            }
        }
    }
    // The counts of this thread reach the totals once per call
    RaytraceStatistics::merge(workspace.getRayQuery().getStatistics());
    if ( liveReportRef ) liveReportRef->end();
}

void SimpleRaytracer::prepareAccelerationStructures(java::ArrayList<SimpleBody*>& bodies, const RendererConfiguration* qRef)
{
    const TriangleMeshAccelerationMethod method = qRef != 0 ?
        qRef->getMeshAccelerationMethod() : RendererConfiguration().getMeshAccelerationMethod();
    for ( long int i=0; i<bodies.size(); i++ ) {
        /// BORROW: result of `SceneSolid::getGeometry`; valid in this function; never deleted here.
        Geometry* geometryRef = bodies.get(i)->getGeometry();
        /// BORROW: `geometryRef`; valid in this function; never deleted here.
        TriangleMesh* meshRef = dynamic_cast<TriangleMesh*>(geometryRef);
        if ( meshRef != 0 ) { meshRef->prepareAccelerationStructure(method); continue; }
        /// BORROW: `geometryRef`; valid in this function; never deleted here.
        TriangleMeshGroup* groupRef = dynamic_cast<TriangleMeshGroup*>(geometryRef);
        if ( groupRef != 0 ) groupRef->prepareAccelerationStructures(method);
    }
}
