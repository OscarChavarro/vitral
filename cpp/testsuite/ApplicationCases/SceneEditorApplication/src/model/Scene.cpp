#include <cfloat>
#include <cmath>
#include <typeinfo>

#include "java/util/TreeSet.txx"
#include "java/io/File.h"
#include "java/lang/System.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/background/CubeMapBackground.h"
#include "vsdk/toolkit/environment/background/FixedBackground.h"
#include "vsdk/toolkit/environment/background/SimpleBackground.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/camera/CameraSnapshot.h"
#include "vsdk/toolkit/environment/geometry/Geometry.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/light/Light.h"
#include "vsdk/toolkit/environment/material/RendererConfiguration.h"
#include "vsdk/toolkit/environment/material/SimpleMaterial.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/environment/scene/SimpleBodyGroup.h"
#include "vsdk/toolkit/environment/scene/SimpleScene.h"
#include "vsdk/toolkit/environment/scene/SimpleSceneSnapshot.h"
#include "vsdk/toolkit/io/image/ImagePersistence.h"
#include "vsdk/toolkit/io/geometry/EnvironmentPersistence.h"
#include "vsdk/toolkit/io/geometry/mit/ReaderMitScene.h"
#include "vsdk/toolkit/media/image/RGBAImageUncompressed.h"
#include "vsdk/toolkit/media/image/RGBImageUncompressed.h"
#include "vsdk/toolkit/media/image/ZBuffer.h"
#include "vsdk/toolkit/gui/viewport/Viewport.h"
#include "vsdk/toolkit/render/raymarching/RaymarchingIntersector.h"
#include "vsdk/toolkit/render/raymarching/ParallelRaymarcher.h"
#include "vsdk/toolkit/render/raymarching/SimpleRaymarcher.h"
#include "vsdk/toolkit/render/raytracing/DepthBufferMode.h"
#include "vsdk/toolkit/render/raytracing/ParallelRaytracer.h"

#include "model/Scene.h"
#include "render/GpuSceneRaytracer.h"
#include "model/selection/SelectionSet.h"
#include "model/BodyPlacement.h"

namespace {
double toRadians(double degrees)
{
    return degrees * M_PI / 180.0;
}

/// Distance of a hit along its ray (the Java version reads the ray stored
/// in the hit)
double hitDistance(const RayHit& hit)
{
    if ( hit.hasHitDistance() ) {
        return hit.getHitDistance();
    }
    if ( hit.getRay() != nullptr ) {
        return hit.getRay()->getT();
    }
    return DBL_MAX;
}

RGBAImageUncompressed* importCubemapFace(const char* fileName)
{
    return ImagePersistence::importRGBA(java::File(fileName));
}

// The groups only refer to their bodies (see `ProjectedViewsDebugger`)
/// BORROW: `groupRef`: group whose bodies are deleted; the caller deletes the group.
void deleteBodies(SimpleBodyGroup* groupRef)
{
    java::ArrayList<SimpleBody*>& bodies = groupRef->getBodies();
    for ( long i = 0; i < bodies.size(); i++ ) {
        delete bodies.get(i);
    }
    bodies.clear();
}
}

ParallelRaytracer* Scene::getRaytracer()
{
    static ParallelRaytracer raytracer;
    return &raytracer;
}

ParallelRaymarcher* Scene::getRaymarcher()
{
    static ParallelRaymarcher raymarcher;
    return &raymarcher;
}

GpuSceneRaytracer* Scene::gpuRaytracer = nullptr;
RaymarchingConfiguration Scene::raymarchingConfiguration;

void Scene::setRaymarchingMethod(RaymarchingMethod method)
{
    raymarchingConfiguration.setMethod(method);
}

RaymarchingMethod Scene::getRaymarchingMethod()
{
    return raymarchingConfiguration.getMethod();
}

void Scene::setRaymarchingRegionLevels(int levels)
{
    raymarchingConfiguration.setRegionLevels(levels);
}

int Scene::getRaymarchingRegionLevels()
{
    return raymarchingConfiguration.getRegionLevels();
}

void Scene::setGpuRaytracer(GpuSceneRaytracer* raytracer)
{
    gpuRaytracer = raytracer;
}

GpuSceneRaytracer* Scene::getGpuRaytracer()
{
    return gpuRaytracer;
}

void Scene::setImageRenderMode(int renderMode, long long generation)
{
    const bool possible = Viewport::isImageRenderMode(renderMode) &&
        ((renderMode != Viewport::RENDER_MODE_GPU_RAYTRACING &&
          renderMode != Viewport::RENDER_MODE_GPU_SDF) ||
         gpuRaytracer != nullptr);
    imageRenderMode = possible ? renderMode :
        renderMode == Viewport::RENDER_MODE_GPU_SDF ?
            Viewport::RENDER_MODE_CPU_SDF : Viewport::RENDER_MODE_RAYTRACING;
    gpuGeneration = generation;
}

int Scene::getImageRenderMode() const
{
    return imageRenderMode;
}

/**
Tells in the console the bodies without a signed distance, once per list.
*/
void Scene::reportBodiesNotMarched(const java::ArrayList<SimpleBody*>& bodies)
{
    java::String names;
    for ( long i = 0; i < bodies.size(); i++ ) {
        if ( !RaymarchingIntersector::canMarch(*bodies.get(i)) ) {
            // The bodies of an imported scene may have no name
            const java::String& name = bodies.get(i)->getName();
            names = names + (names.isEmpty() ? "" : ", ") +
                (name.isEmpty() ? java::String("body ") +
                    java::String::valueOf((int)i) : name);
        }
    }
    if ( !names.isEmpty() && !names.equals(bodiesNotMarched) ) {
        java::System::err.println((java::String(
            "Not drawn by raymarching, without a signed distance: ") +
            names).c_str());
    }
    bodiesNotMarched = names;
}

Scene::Scene() : acumObject(1), importedMitScene(false),
    importedSceneBackground(false), lightGizmoScale(1.0),
    imageRenderMode(Viewport::RENDER_MODE_RAYTRACING), gpuGeneration(0)
{
    scene = new SimpleScene();

    //-----------------------------------------------------------------
    Matrix4x4d R;
    camera = new Camera();

    R = R.eulerAnglesRotation(toRadians(45), toRadians(-35), 0);
    camera->setPosition(Vector3Dd(-5, -5, 5));
    camera->setRotation(R);

    activeCamera = camera;
    selectedThings = new SelectionSet(&scene->getSimpleBodies());
    selectedLights = new SelectionSet(&scene->getLights());
    selectedDebugThingGroups = new SelectionSet(&debugThingGroups);

    //-----------------------------------------------------------------
    simpleBackground = new SimpleBackground();
    simpleBackground->setColor(0.49, 0.49, 0.49);

    cubeMapBackground = nullptr;
    fixedBackground = nullptr;
    fixedImage = nullptr;

    selectedBackground = 0;

    //-----------------------------------------------------------------
    showCorridor = false;

    qualityTemplate = new RendererConfiguration();
    qualityTemplate->setSurfaces(true);
    qualityTemplate->setWires(false);
}

Scene::~Scene()
{
    delete selectedThings;
    delete selectedLights;
    delete selectedDebugThingGroups;

    detachEditorBackgrounds();
    delete scene;
    delete camera;
    delete simpleBackground;
    deleteEditorBackgrounds();
    for ( long i = 0; i < cubemapImages.size(); i++ ) {
        delete cubemapImages.get(i);
    }
    delete fixedImage;
    deleteDebugThingGroups();
    for ( long i = 0; i < retiredElements.size(); i++ ) {
        /// ARENA: element of `retiredElements`, or null when it is not a group; deleted below.
        SimpleBodyGroup* groupRef =
            dynamic_cast<SimpleBodyGroup*>(retiredElements.get(i));
        if ( groupRef != nullptr ) {
            deleteBodies(groupRef);
        }
        delete retiredElements.get(i);
    }
    delete qualityTemplate;
}

void Scene::retire(Entity* element)
{
    retiredElements.add(element);
}

bool Scene::isEditorBackground(const Background* backgroundRef) const
{
    return backgroundRef == simpleBackground ||
        backgroundRef == cubeMapBackground || backgroundRef == fixedBackground;
}

void Scene::detachEditorBackgrounds()
{
    java::ArrayList<Background*>& current = scene->getBackgrounds();
    for ( long i = current.size() - 1; i >= 0; i-- ) {
        if ( isEditorBackground(current.get(i)) ) {
            current.remove(i);
        }
    }
}

void Scene::deleteEditorBackgrounds()
{
    delete cubeMapBackground;
    cubeMapBackground = nullptr;
    delete fixedBackground;
    fixedBackground = nullptr;
}

void Scene::deleteDebugThingGroups()
{
    for ( long i = 0; i < debugThingGroups.size(); i++ ) {
        deleteBodies(debugThingGroups.get(i));
        delete debugThingGroups.get(i);
    }
    debugThingGroups.clear();
}

double Scene::getLightGizmoScale() const
{
    return lightGizmoScale;
}

void Scene::setLightGizmoScale(double lightGizmoScale)
{
    this->lightGizmoScale = lightGizmoScale;
}

bool Scene::buildCubemap()
{
    RGBAImageUncompressed* front;
    RGBAImageUncompressed* right;
    RGBAImageUncompressed* back;
    RGBAImageUncompressed* left;
    RGBAImageUncompressed* down;
    RGBAImageUncompressed* up;

    if ( cubemapImages.size() == 6 ) {
        cubeMapBackground = new CubeMapBackground(camera,
            cubemapImages.get(0), cubemapImages.get(1), cubemapImages.get(2),
            cubemapImages.get(3), cubemapImages.get(4), cubemapImages.get(5));
        return true;
    }

    java::System::out.print("Loading background: 1");
    front = importCubemapFace("../../../../etc/cubemaps/dorise1/entorno0.jpg");
    java::System::out.print("2");
    right = importCubemapFace("../../../../etc/cubemaps/dorise1/entorno1.jpg");
    java::System::out.print("3");
    back = importCubemapFace("../../../../etc/cubemaps/dorise1/entorno2.jpg");
    java::System::out.print("4");
    left = importCubemapFace("../../../../etc/cubemaps/dorise1/entorno3.jpg");
    java::System::out.print("5");
    down = importCubemapFace("../../../../etc/cubemaps/dorise1/entorno4.jpg");
    java::System::out.print("6");
    up = importCubemapFace("../../../../etc/cubemaps/dorise1/entorno5.jpg");

    if ( front == nullptr || right == nullptr || back == nullptr ||
         left == nullptr || down == nullptr || up == nullptr ) {
        java::System::err.println(" Error loading cubemap images");
        delete front;
        delete right;
        delete back;
        delete left;
        delete down;
        delete up;
        return false;
    }
    java::System::out.println(" OK!");

    // C++ port note: the background only refers to the images
    cubemapImages.add(front);
    cubemapImages.add(right);
    cubemapImages.add(back);
    cubemapImages.add(left);
    cubemapImages.add(down);
    cubemapImages.add(up);
    cubeMapBackground =
        new CubeMapBackground(camera, front, right, back, left, down, up);
    return true;
}

bool Scene::buildFixedmap()
{
    RGBAImageUncompressed* img;

    if ( fixedImage != nullptr ) {
        fixedBackground = new FixedBackground(camera, fixedImage);
        return true;
    }

    java::System::out.print("Loading background: ");
    img = importCubemapFace("../../../../etc/cubemaps/dorise1/entorno0.jpg");
    if ( img == nullptr ) {
        java::System::err.println("Error loading background image");
        return false;
    }
    java::System::out.println("OK!");

    fixedImage = img;
    fixedBackground = new FixedBackground(camera, img);
    return true;
}

SimpleMaterial Scene::defaultMaterial()
{
    SimpleMaterial m;

/*
    m = m.withAmbient(ColorRgb(0.2, 0.2, 0.2));
    m = m.withDiffuse(ColorRgb(0.5, 0.9, 0.5));
    m = m.withSpecular(ColorRgb(1, 1, 1));
    m = m.withDoubleSided(false);
    m = m.withPhongExponent(100.0);
*/

    m = m.withAmbient(ColorRgb(0, 0, 0));
    m = m.withDiffuse(ColorRgb(1, 1, 1));
    m = m.withSpecular(ColorRgb(1, 1, 1));
    m = m.withDoubleSided(false);
    m = m.withPhongExponent(40.0);

    return m;
}

SimpleBody* Scene::addThing(Geometry* g)
{
    SimpleBody* thing;

    thing = new SimpleBody();
    thing->setGeometry(g);
    thing->setPosition(Vector3Dd());
    thing->setRotation(Matrix4x4d());
    thing->setRotationInverse(Matrix4x4d());
    thing->setMaterial(new SimpleMaterial(defaultMaterial()));
    thing->setName(java::String("Geometric object ") +
                   java::String::valueOf(acumObject));
    scene->getSimpleBodies().add(thing);

    acumObject++;
    selectedThings->sync();
    return thing;
}

bool Scene::isHidden(SimpleBody* body) const
{
    return hiddenBodies.contains(body);
}

void Scene::setHidden(SimpleBody* body, bool hidden)
{
    if ( hidden ) {
        hiddenBodies.add(body);
    }
    else {
        hiddenBodies.remove(body);
    }
}

bool Scene::doIntersectionFirstHit(const Ray& inRay, RayHit* info)
{
    int i;
    double nearestDistance = FLT_MAX;
    java::ArrayList<SimpleBody*>& things = scene->getSimpleBodies();
    bool intersected = false;
    SimpleBody* gi;
    RayHit ii;
    Ray r(inRay);

    for ( i = 0; i < things.size(); i++ ) {
        gi = things.get(i);
        if ( isHidden(gi) ) continue;
        RayHit hit;
        hit.setStoreRay(true);
        if ( gi->doIntersectionFirstHit(r, &hit) ) {
            double t = hitDistance(hit);
            if ( t < nearestDistance ) {
                ii.clone(hit);
                nearestDistance = t;
                r = r.withT(t);
                intersected = true;
            }
        }
    }
    if ( intersected ) {
        info->clone(ii);
        return true;
    }
    return false;
}

void Scene::rotateBackground()
{
    // An explicit editor background choice takes precedence over `.ray`.
    importedSceneBackground = false;
    selectedBackground++;
    if ( selectedBackground > 2 ) {
        selectedBackground = 0;
    }
}

void Scene::activateSelectedBackground()
{
    Background* currentBackground;

    if ( importedSceneBackground && scene->getBackgrounds().size() > 0 ) {
        return;
    }

    currentBackground = simpleBackground;
    switch ( selectedBackground ) {
      case 2:
        if ( cubeMapBackground == nullptr ) {
            buildCubemap();
        }
        if ( cubeMapBackground != nullptr ) {
            cubeMapBackground->setCamera(activeCamera);
            currentBackground = cubeMapBackground;
        }
        break;
      case 1:
        if ( fixedBackground == nullptr ) {
            buildFixedmap();
        }
        if ( fixedBackground != nullptr ) {
            currentBackground = fixedBackground;
        }
        break;
    }

    java::ArrayList<Background*>& list = scene->getBackgrounds();
    if ( list.size() < 1 ) {
        list.add(currentBackground);
    }
    else {
        if ( !isEditorBackground(list.get(0)) ) {
            // An imported one, that no list will refer any more
            retire(list.get(0));
        }
        list.remove((long)0);
        list.add((long)0, currentBackground);
    }
    scene->setActiveBackgroundIndex(0);
}

void Scene::importMitScene(const java::File& file)
{
    SimpleScene imported;
    ReaderMitScene reader;
    reader.importEnvironment(file.getPath().c_str(), &imported);

    // Do not replace `scene`: OpenGL renderers own a reference to this
    // instance for their complete lifetime.  Transfer the imported elements
    // instead, carefully detaching them from the temporary owner.
    detachEditorBackgrounds();
    scene->clearOwnedElements();
    int activeCameraIndex = imported.getActiveCameraIndex();
    int activeBackgroundIndex = imported.getActiveBackgroundIndex();
    // With the images and normal maps that textured, bump mapped and cube
    // map elements reference: `imported` would delete them on return
    imported.transferOwnedElementsTo(scene);
    scene->setActiveCameraIndex(activeCameraIndex);
    scene->setActiveBackgroundIndex(activeBackgroundIndex);
    hiddenBodies.clear();

    activeCamera = scene->getActiveCamera();
    deleteEditorBackgrounds();
    importedMitScene = true;
    importedSceneBackground = scene->getBackgrounds().size() > 0;
    selectedBackground = 0;
    // Debug groups are editor-owned, unlike bodies owned by SimpleScene.
    // Release them before replacing their selection domain.
    deleteDebugThingGroups();
    selectedThings->sync(); selectedThings->unselectAll();
    selectedLights->sync(); selectedLights->unselectAll();
    selectedDebugThingGroups->sync(); selectedDebugThingGroups->unselectAll();
    acumObject = scene->getSimpleBodies().size() + 1;
    optimizeRendererConfigurationForImportedScene();
}

bool Scene::importEnvironment(const java::File& file,
                              java::ArrayList<java::String>* messages)
{
    long camerasBefore = scene->getCameras().size();
    long backgroundsBefore = scene->getBackgrounds().size();

    long bodiesBefore = scene->getSimpleBodies().size();
    EnvironmentPersistence::importEnvironment(file, scene, messages);
    // VRML shapes come with affine placements: the ones without a shear
    // get a rotation and a scale, for the gizmos
    for ( long i = bodiesBefore; i < scene->getSimpleBodies().size(); i++ ) {
        SimpleBody* body = scene->getSimpleBodies().get(i);
        BodyPlacement::decomposeIfPossible(body);
        // Show the textures the file brought
        if ( body->getTexture() != nullptr ) {
            qualityTemplate->setTexture(true);
        }
    }

    bool withCamera = scene->getCameras().size() > camerasBefore;
    if ( withCamera ) {
        // VRML 97, 4.6.10: the first Viewpoint of the file is the bound one
        scene->setActiveCameraIndex((int)camerasBefore);
        activeCamera = scene->getActiveCamera();
    }
    if ( scene->getBackgrounds().size() > backgroundsBefore ) {
        // The importer made it the active one
        importedSceneBackground = true;
        CubeMapBackground* cubemap =
            dynamic_cast<CubeMapBackground*>(scene->getActiveBackground());
        if ( cubemap != nullptr ) {
            cubemap->setCamera(activeCamera);
        }
    }
    return withCamera;
}

void Scene::optimizeRendererConfigurationForImportedScene()
{
    bool hasTextures = false;
    bool hasNormalMaps = false;
    java::ArrayList<SimpleBody*>& bodies = scene->getSimpleBodies();
    for ( long i = 0; i < bodies.size(); i++ ) {
        hasTextures = hasTextures || bodies.get(i)->getTexture() != nullptr;
        hasNormalMaps = hasNormalMaps || bodies.get(i)->getNormalMap() != nullptr;
        if ( hasTextures && hasNormalMaps ) break;
    }
    qualityTemplate->setTexture(hasTextures);
    qualityTemplate->setBumpMap(hasNormalMaps);
    // As RaytracingOfflineExample: Gouraud shading does not perturb the
    // normals, Phong shading applies the bump maps
    if ( hasNormalMaps ) {
        qualityTemplate->setShadingType(RendererConfiguration::SHADING_TYPE_PHONG);
    }
}

void Scene::print()
{
    java::ArrayList<SimpleBody*>& things = scene->getSimpleBodies();
    int i;

    java::System::out.println("= SCENE REPORT ============================================================");
    java::System::out.println((java::String("Current camera:\n") +
                               activeCamera->toString()).c_str());
    java::System::out.println((java::String("Things in scene: ") +
        java::String::valueOf((long)things.size())).c_str());
    for ( i = 0; i < things.size(); i++ ) {
        Geometry* g = things.get(i)->getGeometry();
        java::String msg = java::String("  - Thing[") +
            java::String::valueOf(i) + "]: " +
            (g != nullptr ? typeid(*g).name() : "null");
        java::System::out.println(msg.c_str());
    }
    java::System::out.println("= END OF REPORT ===========================================================");
}

void Scene::raytrace(RGBImageUncompressed* outViewport)
{
    raytrace(outViewport, nullptr, true);
}

void Scene::raytraceViewport(RGBImageUncompressed* outViewport)
{
    raytrace(outViewport, nullptr, false);
}

void Scene::raytraceViewport(RGBImageUncompressed* outViewport,
                             ZBuffer* outDepth)
{
    raytrace(outViewport, outDepth, false);
}

void Scene::raytrace(RGBImageUncompressed* outViewport, ZBuffer* outDepth,
                     bool interactiveReport)
{
    int originalWidth;
    int originalHeight;

    originalWidth = (int)activeCamera->getViewportXSize();
    originalHeight = (int)activeCamera->getViewportYSize();
    if ( importedMitScene ) optimizeRendererConfigurationForImportedScene();
    CameraSnapshot* cameraSnapshot = activeCamera->exportToCameraSnapshot(
        outViewport->getXSize(), outViewport->getYSize());

    //-----------------------------------------------------------------

    Background* activeBackground;
    if ( importedSceneBackground && scene->getBackgrounds().size() > 0 ) {
        activeBackground = scene->getActiveBackground();
    }
    else switch ( selectedBackground ) {
      case 2:
        if ( cubeMapBackground == nullptr ) {
            buildCubemap();
        }
        if ( cubeMapBackground != nullptr ) {
            activeBackground = cubeMapBackground;
        }
        else {
            activeBackground = simpleBackground;
        }
        break;
      case 1:
        if ( fixedBackground == nullptr ) {
            buildFixedmap();
        }
        if ( fixedBackground != nullptr ) {
            activeBackground = fixedBackground;
        }
        else {
            activeBackground = simpleBackground;
        }
        break;
      case 0: default:
        activeBackground = simpleBackground;
        break;
    }

    // The snapshot owns the camera snapshot
    java::ArrayList<SimpleBody*> visibleBodies;
    java::ArrayList<SimpleBody*>& bodies = scene->getSimpleBodies();
    for ( long i = 0; i < bodies.size(); i++ ) {
        if ( !isHidden(bodies.get(i)) ) {
            visibleBodies.add(bodies.get(i));
        }
    }
    SimpleSceneSnapshot* sceneSnapshot = new SimpleSceneSnapshot(
        visibleBodies, scene->getLights(), activeBackground, cameraSnapshot);
    long long initialTime = java::System::currentTimeMillis();
    bool raytraced = false;
    const bool raymarched = imageRenderMode == Viewport::RENDER_MODE_CPU_SDF ||
        imageRenderMode == Viewport::RENDER_MODE_GPU_SDF;
    if ( raymarched ) {
        SimpleRaymarcher::prepareSignedDistances(visibleBodies, raymarchingConfiguration);
        reportBodiesNotMarched(visibleBodies);
    }
    if ( imageRenderMode == Viewport::RENDER_MODE_GPU_RAYTRACING ||
         imageRenderMode == Viewport::RENDER_MODE_GPU_SDF ) {
        raytraced = raymarched ?
            gpuRaytracer->raymarch(outViewport, outDepth, qualityTemplate,
                raymarchingConfiguration, sceneSnapshot, gpuGeneration) :
            gpuRaytracer->execute(outViewport, outDepth, qualityTemplate,
                sceneSnapshot, gpuGeneration);
        java::String failure =
            raytraced ? java::String("") : gpuRaytracer->getFailure();
        if ( !raytraced && !failure.equals(gpuFailure) ) {
            java::System::err.println((java::String(
                "Rendering in the processor, not in the GPU: ") +
                failure).c_str());
        }
        gpuFailure = failure;
    }
    const DepthBufferMode depthMode = outDepth != nullptr ?
        DepthBufferMode::OPENGL_DEPTH : DepthBufferMode::NONE;
    if ( raymarched && !raytraced ) {
        getRaymarcher()->setConfiguration(raymarchingConfiguration);
        getRaymarcher()->execute(outViewport, qualityTemplate, sceneSnapshot,
            interactiveReport, outDepth, depthMode);
        raytraced = true;
    }
    if ( !raytraced ) {
        getRaytracer()->execute(outViewport, outDepth, depthMode,
            qualityTemplate, sceneSnapshot, interactiveReport);
    }
    long long finalTime = java::System::currentTimeMillis();
    delete sceneSnapshot;

    if ( interactiveReport ) {
        java::String msg = java::String("Image generated in ") +
            java::String::valueOf(finalTime-initialTime) + " miliseconds.";
        java::System::out.println(msg.c_str());

        java::File fd("./output.jpg");

        java::System::out.print("Exporting result image to file: ");
        // The image stays in the viewport when it can not be written: the editor goes on
        if ( !ImagePersistence::exportJPEG(fd, outViewport) ) {
            java::System::err.println("Error grabando la imagen!!");
        }
        else {
            java::System::out.println(" OK!");
            java::System::out.println("An image has been created in the file output.jpg");
        }
    }

    //-----------------------------------------------------------------
    activeCamera->updateViewportResize(originalWidth, originalHeight);
}
