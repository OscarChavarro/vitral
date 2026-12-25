#include <math.h>

#include "java/lang/Double.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/VSDKFatalException.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/common/statistics/RaytraceStatistics.h"
#include "vsdk/toolkit/environment/geometry/RayQueryWorkspace.h"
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
#include "vsdk/toolkit/environment/scene/PreparedSimpleScene.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/environment/scene/SimpleSceneSnapshot.h"
#include "vsdk/toolkit/render/raytracing/RasterTileArea.h"
#include "vsdk/toolkit/render/raytracing/RasterTileGenerator.h"
#include "vsdk/toolkit/render/raytracing/SimpleRaytracer.h"
#include "vsdk/toolkit/render/raytracing/SnellRefraction.h"
#include "vsdk/toolkit/render/shaders/Shader.h"
#include "vsdk/toolkit/render/shaders/ShaderSelector.h"

// Not a static member with its initializer in the class, that Turbo C++ 3.0
// does not take
static const RasterTileGenerationStrategy::Value TILE_STRATEGY = RasterTileGenerationStrategy::SERIAL;
SimpleRaytracer::SimpleRaytracer() : workspace(MAX_RECURSION_LEVEL)
{
}

const RenderRayStatistics& SimpleRaytracer::getRayStatistics() const
{
    return workspace.getRayStatistics();
}

void SimpleRaytracer::clearRayStatistics()
{
    workspace.getRayStatistics().clear();
}

BOOLEAN SimpleRaytracer::hasNonAmbientLights(ArrayList<Light*>& lights)
{ for (long int i=0;i<lights.size();i++) if (lights.get(i) && !lights.get(i)->isAmbient()) return TRUE; return FALSE; }

BOOLEAN SimpleRaytracer::isReflective(SimpleMaterial* material)
{ return material != 0 && material->getReflectionCoefficient() > 0; }

BOOLEAN SimpleRaytracer::isTransmissive(SimpleMaterial* material)
{ return material != 0 && material->getRefractionCoefficient() > 0; }

RenderContext SimpleRaytracer::buildRenderContext(const RendererConfiguration* qualitySelection,ArrayList<Light*>& lights)
{
    Shader* localShader = ShaderSelector::select(qualitySelection);
    BOOLEAN localLightingEnabled =
        qualitySelection->getShadingType() != RendererConfiguration::SHADING_TYPE_NOLIGHT &&
        hasNonAmbientLights(lights);
    return RenderContext(localLightingEnabled, qualitySelection->isTextureSet(), qualitySelection->isBumpMapSet(), localShader);
}

int SimpleRaytracer::buildSurfaceDetailMask(const SurfaceAppearance& appearance, const RenderContext& renderContext)
{
    const BOOLEAN needsPoint = renderContext.isLocalLightingEnabled() ||
        isReflective(appearance.getMaterial()) || isTransmissive(appearance.getMaterial());
    const BOOLEAN needsTangent = needsPoint && renderContext.isBumpMappingEnabled() && appearance.getNormalMap() != 0;
    const BOOLEAN needsUv = needsTangent || (renderContext.isTextureEnabled() && appearance.getTexture() != 0);
    int detailMask = RayHit::DETAIL_NONE;
    if (needsPoint) detailMask |= RayHit::DETAIL_POINT | RayHit::DETAIL_NORMAL;
    if (needsUv) detailMask |= RayHit::DETAIL_UV;
    if (needsTangent) detailMask |= RayHit::DETAIL_TANGENT;
    return detailMask;
}

SimpleRaytracer::RenderPass::RenderPass(const PreparedSimpleScene* scene, ArrayList<Light*>* lights,
    Background* background, const RenderContext& context)
    : scene(scene), lights(lights), background(background), context(context)
{
}

void SimpleRaytracer::assertSceneUnmodifiedDuringRender(const PreparedSimpleScene& scene,ArrayList<SimpleBody*>& bodies)
{
    if ( !scene.isUpToDate(bodies) ) {
        Logger::reportMessage("SimpleRaytracer", Logger::ERROR, "assertSceneUnmodifiedDuringRender", "Scene bodies modified while raytracing");
        throw VSDKFatalException("Scene bodies modified while raytracing");
    }
}

ColorRgb SimpleRaytracer::evaluateIlluminationModel(RayHit* info,double viewX,double viewY,double viewZ,const SurfaceAppearance& surface,const RenderPass& pass,int recursions,int recursionLevel)
{
    SimpleMaterial* material = surface.getMaterial();
    Shader::LocalShadingResult localShading = pass.context.getLocalShader()->shadeLocal(info, viewX, viewY, viewZ, *pass.lights, *pass.scene, surface, &workspace);
    Vector3Dd surfaceNormal = localShading.getNormal();
    double outR = localShading.getColor().r(), outG = localShading.getColor().g(), outB = localShading.getColor().b();
    double nx = surfaceNormal.x(), ny = surfaceNormal.y(), nz = surfaceNormal.z();

    double kr = material->getReflectionCoefficient();
    if ( kr > 0 && recursions > 0 ) {
        double t = viewX*nx + viewY*ny + viewZ*nz;
        if ( t > 0 ) {
            double twoT = 2*t;
            double rx = twoT*nx - viewX, ry = twoT*ny - viewY, rz = twoT*nz - viewZ;
            Vector3Dd reflect(rx, ry, rz);
            Vector3Dd poffset(info->getPoint().x() + VSDK::EPSILON*rx, info->getPoint().y() + VSDK::EPSILON*ry, info->getPoint().z() + VSDK::EPSILON*rz);
            Ray reflectedRay(poffset, reflect);
            workspace.getRayStatistics().recordReflectedRay();
            ColorRgb rcolor = shadeSecondaryRay(reflectedRay, pass, recursions, recursionLevel);
            outR += rcolor.r() * kr; outG += rcolor.g() * kr; outB += rcolor.b() * kr;
        }
    }

    double kt = material->getRefractionCoefficient();
    if ( kt > 0 && recursions > 0 ) {
        ColorRgb tcolor = shadeTransmission(info, viewX, viewY, viewZ, surfaceNormal, material, pass, recursions, recursionLevel);
        outR += tcolor.r() * kt; outG += tcolor.g() * kt; outB += tcolor.b() * kt;
    }

    return ColorRgb(outR > 1 ? 1 : outR, outG > 1 ? 1 : outG, outB > 1 ? 1 : outB);
}

ColorRgb SimpleRaytracer::shadeHit(const Ray& ray,const RayHit& firstHit,const RenderPass& pass,int recursions,int recursionLevel)
{
    RayHit* info = &workspace.getShadingHits().get(recursionLevel);
    pass.scene->resolveSurface(ray.withT(firstHit.getHitDistance()), firstHit, pass.detailMasks.get(firstHit.getInstanceIndex()), info);
    // The maps are only read with the surface data they need
    const SurfaceAppearance& appearance = pass.scene->getAppearance(info->getMaterialIndex());
    const BOOLEAN hasUv = info->needsTextureCoordinates();
    const SurfaceAppearance surface(appearance.getMaterial(), hasUv ? appearance.getTexture() : 0,
        hasUv && info->needsNormal() && info->needsTangent() ? appearance.getNormalMap() : 0);
    return evaluateIlluminationModel(info, -ray.getDirection().x(), -ray.getDirection().y(), -ray.getDirection().z(), surface, pass, recursions, recursionLevel);
}

ColorRgb SimpleRaytracer::shadeSecondaryRay(const Ray& ray,const RenderPass& pass,int recursions,int recursionLevel)
{
    RayHit* secondaryHit = &workspace.getReflectionHits().get(recursionLevel);
    if ( !findNearestHit(ray, pass, secondaryHit) ) return pass.background->colorInDireccion(ray.getDirection());
    return shadeHit(ray, *secondaryHit, pass, recursions - 1, recursionLevel + 1);
}

/**
Transmitted branch of the illumination model [WHIT1980]: the direction comes
from Snell's law, n1 sin(i) = n2 sin(t), with n1 the index of the medium the
ray travels in and n2 that of the medium past the surface. A ray arriving on
the side opposite to the surface normal leaves the solid, so n2 is the index
of the enclosing medium (`TraceWorkspace::mediumIndices`). Without a real
solution the light is totally reflected inside the current medium.
*/
ColorRgb SimpleRaytracer::shadeTransmission(RayHit* info,double viewX,double viewY,double viewZ,const Vector3Dd& surfaceNormal,SimpleMaterial* material,const RenderPass& pass,int recursions,int recursionLevel)
{
    ArrayList<double>& media = workspace.getMediumIndices();
    double nx = surfaceNormal.x(), ny = surfaceNormal.y(), nz = surfaceNormal.z();
    double length = sqrt(nx*nx + ny*ny + nz*nz);
    double vlength = sqrt(viewX*viewX + viewY*viewY + viewZ*viewZ);
    if ( length <= 0 || vlength <= 0 ) return ColorRgb(0, 0, 0);
    nx /= length; ny /= length; nz /= length;
    double vx = viewX/vlength, vy = viewY/vlength, vz = viewZ/vlength;
    double cosI = vx*nx + vy*ny + vz*nz;
    BOOLEAN entering = cosI > 0;
    if ( !entering ) { nx = -nx; ny = -ny; nz = -nz; cosI = -cosI; }

    double currentIndex = media.size() > 0 ? media.get(media.size() - 1) : 1.0;
    double materialIndex = material->getIndexOfRefraction();
    double n1, n2;
    if ( entering ) { n1 = currentIndex; n2 = materialIndex; }
    else { n1 = materialIndex; n2 = media.size() > 1 ? media.get(media.size() - 2) : 1.0; }
    Vector3Dd towardViewer(vx, vy, vz);
    Vector3Dd normal(nx, ny, nz);
    Vector3Dd direction;
    BOOLEAN totalInternalReflection = !SnellRefraction::refract(towardViewer, normal, n1 / n2, &direction);
    if ( totalInternalReflection ) {
        direction = SnellRefraction::reflect(towardViewer, normal);
        workspace.getRayStatistics().recordReflectedRay();
    } else if ( n1 != n2 ) {
        workspace.getRayStatistics().recordRefractedRay();
    } else {
        workspace.getRayStatistics().recordTransmittedRay();
    }
    double dx = direction.x(), dy = direction.y(), dz = direction.z();
    Vector3Dd origin(info->getPoint().x() + VSDK::EPSILON*dx, info->getPoint().y() + VSDK::EPSILON*dy, info->getPoint().z() + VSDK::EPSILON*dz);
    Ray transmittedRay(origin, Vector3Dd(dx, dy, dz));

    // The medium stack follows the ray: entering pushes the solid's index,
    // leaving pops it; both are undone once the branch is traced.
    double removedIndex = 0;
    BOOLEAN pushed = FALSE, popped = FALSE;
    if ( !totalInternalReflection ) {
        if ( entering ) { media.add(materialIndex); pushed = TRUE; }
        else if ( media.size() > 0 ) { removedIndex = media.get(media.size() - 1); media.remove(media.size() - 1); popped = TRUE; }
    }
    ColorRgb color = shadeSecondaryRay(transmittedRay, pass, recursions, recursionLevel);
    if ( pushed ) media.remove(media.size() - 1);
    if ( popped ) media.add(removedIndex);
    return color;
}

BOOLEAN SimpleRaytracer::findNearestHit(const Ray& ray,const RenderPass& pass,RayHit* outHit)
{
    workspace.getRayStatistics().recordRay();
    return pass.scene->closestHit(ray, VSDK::EPSILON, outHit, &workspace.getTraversalCandidateHit(), workspace.getRayQuery());
}

ColorRgb SimpleRaytracer::followRayPath(const Ray& ray,const RenderPass& pass)
{
    RayHit* hitInfo = &workspace.getNearestHit();
    if ( findNearestHit(ray, pass, hitInfo) ) return shadeHit(ray, *hitInfo, pass, MAX_RECURSION_LEVEL, 0);
    // No hit: the primary distance is read to export depth buffers
    hitInfo->setHitDistance(Double::POSITIVE_INFINITY);
    return pass.background->colorInDireccion(ray.getDirection());
}

void SimpleRaytracer::execute(RGBImageUncompressed* inoutViewport,const RendererConfiguration* q,SimpleSceneSnapshot* sceneSnapshot,ProgressMonitor* report)
{ execute(inoutViewport, q, sceneSnapshot, report, 0, 0, 0, inoutViewport->getXSize(), inoutViewport->getYSize()); }

void SimpleRaytracer::execute(RGBImageUncompressed* inoutViewport,const RendererConfiguration* q,SimpleSceneSnapshot* sceneSnapshot,ProgressMonitor* report,ZBuffer* depthmap)
{ execute(inoutViewport, q, sceneSnapshot, report, depthmap, 0, 0, inoutViewport->getXSize(), inoutViewport->getYSize()); }

void SimpleRaytracer::execute(RGBImageUncompressed* inoutViewport,const RendererConfiguration* q,SimpleSceneSnapshot* sceneSnapshot,ProgressMonitor* liveReport,ZBuffer* outDepthmap,int limx1,int limy1,int limx2,int limy2)
{ execute(inoutViewport, q, sceneSnapshot, liveReport, outDepthmap, DepthBufferMode::RAY_DISTANCE, limx1, limy1, limx2, limy2); }

void SimpleRaytracer::execute(RGBImageUncompressed* inoutViewport,const RendererConfiguration* q,SimpleSceneSnapshot* sceneSnapshot,ProgressMonitor* liveReport,ZBuffer* outDepthmap,DepthBufferMode depthMode,int limx1,int limy1,int limx2,int limy2)
{
    if ( outDepthmap != 0 && depthMode != DepthBufferMode::NONE ) {
        DepthBufferEncoder depthEncoder(depthMode, sceneSnapshot->getCameraSnapshot());
        execute(inoutViewport, q, sceneSnapshot, liveReport, outDepthmap, &depthEncoder, limx1, limy1, limx2, limy2);
        return;
    }
    execute(inoutViewport, q, sceneSnapshot, liveReport, outDepthmap, (const DepthBufferEncoder*)0, limx1, limy1, limx2, limy2);
}

void SimpleRaytracer::execute(RGBImageUncompressed* inoutViewport,const RendererConfiguration* q,SimpleSceneSnapshot* sceneSnapshot,ProgressMonitor* liveReport,ZBuffer* outDepthmap,const DepthBufferEncoder* depthEncoder,int limx1,int limy1,int limx2,int limy2)
{
    ArrayList<SimpleBody*>& bodies = sceneSnapshot->getSimpleBodies();
    if ( depthEncoder == 0 ) outDepthmap = 0;
    prepareAccelerationStructures(bodies, q);
    // The tables of the snapshot when it was prepared; otherwise, tables of this call
    const PreparedSimpleScene* scene = sceneSnapshot->getPreparedScene();
    PreparedSimpleScene* ownScene = 0;
    if ( scene == 0 ) { ownScene = new PreparedSimpleScene(bodies); scene = ownScene; }
    RenderPass pass(scene, &sceneSnapshot->getLights(), sceneSnapshot->getBackground(), buildRenderContext(q, sceneSnapshot->getLights()));
    // C++ port note: done by the constructor of RenderPass in the cpp port, but
    // in C++98 a nested class has no access to the private members of this one
    for ( int i = 0; i < scene->getNumberOfBodies(); i++ ) {
        pass.detailMasks.add(buildSurfaceDetailMask(scene->getBodyAppearance(i), pass.context));
    }

    RasterTileGenerator tileGenerator(TILE_STRATEGY, inoutViewport, limx1, limy1, limx2 - limx1, limy2 - limy1, TILE_WORKERS_HINT);
    const ArrayList<RasterTileArea>& tiles = tileGenerator.getTiles();
    RGBPixel outputPixel;
    const CameraRaySampler raySampler(*sceneSnapshot->getCameraSnapshot());

    if ( liveReport ) liveReport->begin();
    for ( long int ti=0; ti<tiles.size(); ti++ ) {
        const RasterTileArea& tile = tiles.get(ti);
        Image* tileImage = tile.getImage();
        for ( int y = tile.getStartY(); y < tile.getEndY(); y++ ) {
            assertSceneUnmodifiedDuringRender(*scene, bodies);
            if ( liveReport ) liveReport->update(0, inoutViewport->getYSize(), y);
            for ( int x = tile.getStartX(); x < tile.getEndX(); x++ ) {
                workspace.getRayQuery()->getStatistics().recordPrimaryRay();
                // Through the pixel center
                Ray ray = raySampler.generateRay(x + 0.5, y + 0.5);
                ColorRgb color = followRayPath(ray, pass);
                if ( outDepthmap ) outDepthmap->setDepth(x, y, depthEncoder->encode(ray.getOrigin(), ray.getDirection(), workspace.getNearestHit().getHitDistance()));
                outputPixel.r = (char)(255 * color.r()); outputPixel.g = (char)(255 * color.g()); outputPixel.b = (char)(255 * color.b());
                tileImage->putPixelRgb(x, y, &outputPixel);
            }
        }
    }
    // The counts of this thread reach the totals once per call
    RaytraceStatistics::merge(workspace.getRayQuery()->getStatistics());
    if ( liveReport ) liveReport->end();
    delete pass.context.getLocalShader();
    delete ownScene;
}

void SimpleRaytracer::prepareAccelerationStructures(ArrayList<SimpleBody*>& bodies, const RendererConfiguration* q)
{
    // Turbo C++ 3.0 cannot destroy class temporaries of a conditional expression
    TriangleMeshAccelerationMethod::Value method;
    if ( q != 0 ) {
        method = q->getMeshAccelerationMethod();
    }
    else {
        RendererConfiguration defaults;
        method = defaults.getMeshAccelerationMethod();
    }
    for ( long int i=0; i<bodies.size(); i++ ) {
        Geometry* geometry = bodies.get(i)->getGeometry();
        if ( geometry != NULL && geometry->instanceOf(TriangleMesh::CLASS) ) {
            ((TriangleMesh*)geometry)->prepareAccelerationStructure(method);
            continue;
        }
        if ( geometry != NULL && geometry->instanceOf(TriangleMeshGroup::CLASS) ) {
            ((TriangleMeshGroup*)geometry)->prepareAccelerationStructures(method);
        }
    }
}

// Integral constants bound to references (i.e. by `?:`) need a
// definition out of the class in C++98
