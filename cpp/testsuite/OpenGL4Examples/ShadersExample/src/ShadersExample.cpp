#include "vsdk/toolkit/media/image/NormalMapTexture.h"
#include "java/lang/Runnable.h"
#include "java/lang/RuntimeException.h"
#include "java/util/concurrent/atomic/AtomicLong.h"
#include "java/lang/Thread.h"
#include "java/lang/Exception.h"
#include "java/lang/Math.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>

#include <java/lang/Math.h>
#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include <glad/gl.h>
#include "vsdk/toolkit/render/opengl4/OpenGL4Loader.h"
#include <GL/gl.h>
#include <unistd.h>
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/background/SimpleBackground.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"
#include "vsdk/toolkit/environment/light/Light.h"
#include "vsdk/toolkit/environment/light/AmbientLight.h"
#include "vsdk/toolkit/environment/light/PointLight.h"
#include "vsdk/toolkit/environment/material/RendererConfiguration.h"
#include "vsdk/toolkit/environment/material/MicroFacetedMaterial.h"
#include "vsdk/toolkit/environment/material/SimpleMaterial.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/environment/scene/SimpleSceneSnapshot.h"
#include "vsdk/toolkit/gui/camera/CameraControllerAquynza.h"
#include "vsdk/toolkit/gui/GlfwSystem.h"
#include "vsdk/toolkit/gui/RendererConfigurationController.h"
#include "vsdk/toolkit/io/image/ImagePersistence.h"
#include "java/io/File.h"
#include "vsdk/toolkit/media/image/RGBImageUncompressed.h"
#include "vsdk/toolkit/media/image/IndexedColorImageUncompressed.h"
#include "vsdk/toolkit/media/image/NormalMap.h"
#include "vsdk/toolkit/render/raytracing/SimpleRaytracer.h"
#include "vsdk/toolkit/render/raytracing/RasterTileArea.h"
#include "vsdk/toolkit/render/raytracing/RasterTileGenerator.h"
#include "vsdk/toolkit/render/shaders/CpuTextureSamplingConfig.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4CameraRenderer.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4ImageRenderer.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4MatrixRenderer.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4GeometryRenderer.h"
#include "vsdk/toolkit/render/opengl4/volume/OpenGL4SphereRenderer.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMesh.h"
#include "model/ShadersGeometryFixture.h"
#include "options/ShadersExampleOptions.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineParser.h"
#include "vsdk/toolkit/gui/WindowSystemOptions.h"
#include "OfflineControl.h"
#include "gui/Animation.h"
#include "gui/ShadersKeyboardInteractionTechniques.h"
#include "gui/ShadersMouseInteractionTechniques.h"
#include "render/JogHudRenderer.h"

static const Vector3Dd DEFAULT_BUMP_SCALE(1.0, 1.0, 1.0);

static int detectCpuCount()
{
    const long hc = sysconf(_SC_NPROCESSORS_ONLN);
    if ( hc > 0 ) return (int)hc;
    return 1;
}

static RGBImageUncompressed* loadRgbByCandidates(const java::ArrayList<java::String>& candidates)
{
    for (long int i = 0; i < candidates.size(); i++) {
        java::String candidate = candidates.get(i);
        java::File f(candidate.c_str());
        if (!f.exists() || !f.canRead()) continue;
        RGBImageUncompressed* img = ImagePersistence::importRGB(f);
        if (img != 0 && img->getXSize() > 0 && img->getYSize() > 0) return img;
        if (img != 0) delete img;
    }
    return 0;
}

static NormalMap* loadBumpNormalMapByCandidates(const java::ArrayList<java::String>& candidates)
{
    for (long int i = 0; i < candidates.size(); i++) {
        java::String candidate = candidates.get(i);
        java::File f(candidate.c_str());
        if (!f.exists() || !f.canRead()) continue;
        IndexedColorImageUncompressed* bump = ImagePersistence::importIndexedColor(f);
        if (bump == 0 || bump->getXSize() <= 0 || bump->getYSize() <= 0) {
            if (bump != 0) delete bump;
            continue;
        }
        NormalMap* nm = new NormalMap();
        nm->importBumpMap(bump, DEFAULT_BUMP_SCALE);
        delete bump;
        return nm;
    }
    return 0;
}

static void applyOptionsToQuality(const ShadersExampleOptions& options, RendererConfiguration& quality)
{
    if (options.isFeatureGiven(ShadersExampleOptions::Feature::TEXTURE)) {
        quality.setTexture(options.isFeatureEnabled(ShadersExampleOptions::Feature::TEXTURE));
    }
    if (options.isFeatureGiven(ShadersExampleOptions::Feature::BUMP_MAP)) {
        quality.setBumpMap(options.isFeatureEnabled(ShadersExampleOptions::Feature::BUMP_MAP));
    }
    if (options.isShadingTypeGiven()) quality.setShadingType(options.getShadingType());
    if (options.isCpuTextureOffsetGiven()) {
        CpuTextureSamplingConfig::setTextureOffsetTexels(
            options.getCpuTextureOffsetUTexels(), options.getCpuTextureOffsetVTexels());
    }
    if (options.isTextureFilterGiven()) {
        OpenGL4ImageRenderer::setTextureFilterMode(
            options.getTextureFilter() == ShadersExampleOptions::TextureFilterOption::NEAREST
                ? OpenGL4ImageRenderer::TextureFilterMode::NEAREST
                : OpenGL4ImageRenderer::TextureFilterMode::LINEAR);
    }
}

static void applyLightRotationIfAny(const ShadersExampleOptions& options, Light* light)
{
    if (!options.isLightRotationGiven() || light == 0) return;
    const double radians = options.getLightRotationDegrees() * M_PI / 180.0;
    Matrix4x4d rotation = Matrix4x4d().axisRotation(radians, 0.0, -1.0, 0.0);
    Vector3Dd baseLightPosition(1.0, -3.0, 1.0);
    light->setPosition(rotation.multiply(baseLightPosition));
}

class App {
public:
    GLFWwindow* window;
    Camera* camera;
    CameraControllerAquynza* controller;
    RendererConfigurationController* qualityController;
    Sphere* sphere;
    Light* light;
    RendererConfiguration quality;
    SimpleMaterial material;
    MicroFacetedMaterial* cookTorranceMaterial;
    java::ArrayList<java::String> cookTorranceMaterialNames;
    int cookTorranceMaterialIndex;
    RGBImageUncompressed* textureMap;
    RGBImageUncompressed* bumpMap;
    NormalMap* bumpNormalMap;
    int meridians;
    int parallels;
    double angle;
    bool animationEnabled;
    bool lightAnimationEnabled;
    bool showHud;
    // The HUD writes its state in the title, unless -title gives one
    bool hudInTitle;
    ShaderOperationMode renderingMode;
    ShadersGeometry geometry;
    ShadersGeometryFixture* geometryFixture;
    double lastHudTitleTickSeconds;
    RGBImageUncompressed* softwareFrameImage;
    JogHudRenderer* hudRenderer;
    int softwareThreadCount;
    bool softwareThreadInfoPrinted;
    Animation animation;
    ShadersKeyboardInteractionTechniques keyboardInteractionTechniques;
    ShadersMouseInteractionTechniques mouseInteractionTechniques;

    App()
        : window(0), camera(0), controller(0), qualityController(0), sphere(0), light(0),
          cookTorranceMaterial(0), cookTorranceMaterialIndex(0),
          textureMap(0), bumpMap(0), bumpNormalMap(0), meridians(100), parallels(50), angle(0.0),
          animationEnabled(false), lightAnimationEnabled(false), showHud(true), hudInTitle(true),
          renderingMode(ShaderOperationMode::OPENGL_4_1),
          geometry(ShadersGeometry::SPHERE), geometryFixture(0),
          lastHudTitleTickSeconds(-1.0), softwareFrameImage(0), hudRenderer(0),
          softwareThreadCount(java::Math::max(1, detectCpuCount())),
          softwareThreadInfoPrinted(false) {}

    void updateHudTitle()
    {
        if (!showHud || !hudInTitle || window == 0) return;
        const double now = nowSeconds();
        if (lastHudTitleTickSeconds > 0.0 && (now - lastHudTitleTickSeconds) < 0.20) return;
        lastHudTitleTickSeconds = now;

        const int triangles = java::Math::max(0, (parallels - 1) * meridians * 2);
        const char* modeText = renderingMode == ShaderOperationMode::OPENGL_4_1 ? "GPU" : "CPU";
        char title[512];
        if (geometryFixture != 0) {
            std::snprintf(title, sizeof(title),
                "VITRAL ShadersExample | Mode: %s [.] | Geometry: %s [o] | Mesh triangles: %d | HUD [h]",
                modeText, ShadersGeometryFixture::nameOf(geometry),
                geometryFixture->getDrawableMesh() ? geometryFixture->getDrawableMesh()->getNumTriangles() : 0);
        }
        else {
            std::snprintf(title, sizeof(title),
                "VITRAL ShadersExample | Mode: %s [.] | Geometry: sphere [o] | Meridians: %d | Parallels: %d | Triangles: %d | HUD [h]",
                modeText, meridians, parallels, triangles);
        }
        glfwSetWindowTitle(window, title);
    }

    bool ensureSoftwareFrameImageForViewport()
    {
        int w = 1;
        int h = 1;
        glfwGetFramebufferSize(window, &w, &h);
        w = java::Math::max(1, w);
        h = java::Math::max(1, h);
        if (softwareFrameImage != 0 && softwareFrameImage->getXSize() == w && softwareFrameImage->getYSize() == h) {
            return true;
        }
        if (softwareFrameImage != 0) {
            OpenGL4ImageRenderer::unload(softwareFrameImage);
            delete softwareFrameImage;
            softwareFrameImage = 0;
        }
        softwareFrameImage = new RGBImageUncompressed();
        if (!softwareFrameImage->init(w, h)) {
            delete softwareFrameImage;
            softwareFrameImage = 0;
            return false;
        }
        return true;
    }

    void renderSoftwareFrame(const Matrix4x4d& modelRotation)
    {
        if (!ensureSoftwareFrameImageForViewport()) return;

        java::ArrayList<SimpleBody*> bodies;
        java::ArrayList<Light*> lights;
        SimpleBackground* background = 0;
        SimpleSceneSnapshot* snapshot = 0;

        try {
            camera->updateViewportResize(softwareFrameImage->getXSize(), softwareFrameImage->getYSize());

            // The frame's body shares the application's geometries and maps.
            if (geometryFixture != 0) {
                bodies.add(geometryFixture->createBody(createActiveMaterialCopy(), modelRotation));
            }
            else {
                SimpleBody* sphereBody = new SimpleBody();
                sphereBody->setGeometryReference(sphere);
                sphereBody->setMaterial(createActiveMaterialCopy());
                if (textureMap != 0 && quality.isTextureSet()) {
                    sphereBody->setTextureReference(textureMap);
                }
                if (bumpNormalMap != 0 && quality.isBumpMapSet()) {
                    sphereBody->setNormalMapReference(bumpNormalMap);
                }
                sphereBody->setRotation(modelRotation);
                bodies.add(sphereBody);
            }

            Light* ambientLight = new AmbientLight(ColorRgb(1, 1, 1));
            ambientLight->setId(0);
            lights.add(ambientLight);

            Light* pointLight = light->copy();
            pointLight->setId(1);
            lights.add(pointLight);

            background = new SimpleBackground();
            background->setColor(0, 0, 0);

            snapshot = new SimpleSceneSnapshot(
                bodies,
                lights,
                background,
                camera->exportToCameraSnapshot(softwareFrameImage->getXSize(), softwareFrameImage->getYSize()));

            if (!softwareThreadInfoPrinted) {
                std::fprintf(stderr, "ShadersExample CPU parallel threads: %d\n", softwareThreadCount);
                softwareThreadInfoPrinted = true;
            }

            RasterTileGenerator tileGenerator(
                RasterTileGenerationStrategy::LINEAR,
                softwareFrameImage,
                softwareFrameImage->getXSize(),
                softwareFrameImage->getYSize(),
                softwareThreadCount);
            const java::ArrayList<RasterTileArea>& tiles = tileGenerator.getTiles();
            java::AtomicLong nextTileIndex;
            java::AtomicLong failed;
            // As a Future of Java, the first failure is given again as an
            // exception with its message
            java::String firstError;
            java::Runnable work([&]() {
                    SimpleRaytracer raytracer;
                    try {
                        while (true) {
                            long long tileIndex = nextTileIndex.getAndIncrement();
                            if ((long int)tileIndex >= tiles.size()) break;
                            RasterTileArea tile = tiles.get((long int)tileIndex);
                            raytracer.execute(
                                softwareFrameImage,
                                &quality,
                                snapshot,
                                0,
                                0,
                                tile.getStartX(),
                                tile.getStartY(),
                                tile.getEndX(),
                                tile.getEndY());
                        }
                    }
                    catch (const java::Exception& e) {
                        if (failed.compareAndSet(0, 1)) {
                            firstError = e.getMessage();
                        }
                    }
                    catch (...) {
                        if (failed.compareAndSet(0, 1)) {
                            firstError = "Raytracer worker failed";
                        }
                    }
                });
            java::ArrayList<java::Thread*> workers;
            for (int w = 0; w < softwareThreadCount; w++) {
                workers.add(new java::Thread(&work));
                workers.get(w)->start();
            }
            for (int i = 0; i < softwareThreadCount; i++) {
                workers.get(i)->join();
                delete workers.get(i);
            }
            if (failed.get() != 0) throw java::RuntimeException(firstError);
        }
        catch (...) {
            if (snapshot != 0) delete snapshot;
            if (background != 0) delete background;
            for (long int i = 0; i < lights.size(); i++) delete lights.get(i);
            for (long int i = 0; i < bodies.size(); i++) delete bodies.get(i);
            throw;
        }

        delete snapshot;
        delete background;
        for (long int i = 0; i < lights.size(); i++) delete lights.get(i);
        for (long int i = 0; i < bodies.size(); i++) delete bodies.get(i);

        OpenGL4ImageRenderer::unload(softwareFrameImage);
        OpenGL4ImageRenderer::draw(softwareFrameImage);
    }

    static double nowSeconds()
    {
        return glfwGetTime();
    }

    void cycleCookTorranceMaterial()
    {
        if (cookTorranceMaterialNames.size() == 0) return;
        cookTorranceMaterialIndex = (cookTorranceMaterialIndex + 1) % (int)cookTorranceMaterialNames.size();
        delete cookTorranceMaterial;
        cookTorranceMaterial = new MicroFacetedMaterial(
            "../../../../etc/materials/microFacetMAterials.csv",
            cookTorranceMaterialNames.get((long int)cookTorranceMaterialIndex));
    }

    const SimpleMaterial* activeMaterial() const
    {
        if (quality.getShadingType() == RendererConfiguration::SHADING_TYPE_COOK_TERRANCE &&
            cookTorranceMaterial != 0) {
            return cookTorranceMaterial;
        }
        return &material;
    }

    java::String getCookTorranceMaterialLabel() const
    {
        if (!cookTorranceMaterial || cookTorranceMaterial->getName().isEmpty()) return "Copper";
        return cookTorranceMaterial->getName();
    }

    void selectGeometry(ShadersGeometry selected)
    {
        if (selected == geometry) return;
        delete geometryFixture;
        geometryFixture = 0;
        geometry = selected;
        if (geometry != ShadersGeometry::SPHERE) geometryFixture = new ShadersGeometryFixture(geometry);
    }

    SimpleMaterial* createActiveMaterialCopy() const
    {
        if (quality.getShadingType() == RendererConfiguration::SHADING_TYPE_COOK_TERRANCE &&
            cookTorranceMaterial != 0) {
            return new MicroFacetedMaterial(*cookTorranceMaterial);
        }
        return new SimpleMaterial(material);
    }

    ~App() {
        const bool sharedBumpTexture = (bumpMap != 0 && bumpMap == textureMap);
        if (textureMap) {
            OpenGL4ImageRenderer::unload(textureMap);
            delete textureMap;
            textureMap = 0;
        }
        if (bumpMap && !sharedBumpTexture) {
            OpenGL4ImageRenderer::unload(bumpMap);
            delete bumpMap;
            bumpMap = 0;
        }
        if (bumpNormalMap) {
            delete bumpNormalMap;
            bumpNormalMap = 0;
        }
        delete cookTorranceMaterial;
        cookTorranceMaterial = 0;
        if (softwareFrameImage) {
            OpenGL4ImageRenderer::unload(softwareFrameImage);
            delete softwareFrameImage;
            softwareFrameImage = 0;
        }
        if (hudRenderer) {
            delete hudRenderer;
            hudRenderer = 0;
        }
        delete light;
        delete sphere;
        delete geometryFixture;
        delete qualityController;
        delete controller;
        delete camera;
        OpenGL4SphereRenderer::dispose();
        OpenGL4GeometryRenderer::dispose();
        OpenGL4ImageRenderer::dispose();
        OpenGL4CameraRenderer::dispose();
        OpenGL4MatrixRenderer::release();
        if (window) glfwDestroyWindow(window);
        glfwTerminate();
    }

    bool initFromOptions(const ShadersExampleOptions& options, const WindowSystemOptions& windowOptions) {
        GlfwSystem::prepareInitialization(windowOptions);
        if (!glfwInit()) return false;
        glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
        glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 1);
        glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
        glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GLFW_TRUE);

        window = GlfwSystem::createWindow(windowOptions);
        if (!window) return false;
        glfwMakeContextCurrent(window);
        glfwSetWindowUserPointer(window, this);
        glfwSwapInterval(1);

        if (!OpenGL4Loader::load(glfwGetProcAddress)) return false;

        glEnable(GL_DEPTH_TEST);
        glEnable(GL_CULL_FACE);
        glCullFace(GL_BACK);
        glClearColor(0, 0, 0, 1);

        camera = new Camera();
        camera->setPosition(Vector3Dd(0, -4, 0));
        camera->setRotation(Matrix4x4d().eulerAnglesRotation(M_PI / 2.0, 0.0, 0.0));
        camera->setFov(30.0);
        camera->updateViewportResize(windowOptions.getWindowWidth(), windowOptions.getWindowHeight());

        controller = new CameraControllerAquynza(camera);
        qualityController = new RendererConfigurationController(&quality);
        hudRenderer = new JogHudRenderer();
        sphere = new Sphere(1.0);
        light = new PointLight(Vector3Dd(1, -3, 1), ColorRgb(1, 1, 1));
        light->setId(0);
        applyLightRotationIfAny(options, light);

        quality.setTexture(true);
        quality.setBumpMap(true);
        quality.setShadingType(RendererConfiguration::SHADING_TYPE_PHONG);
        applyOptionsToQuality(options, quality);

        material = material.withAmbient(ColorRgb(0.1, 0.1, 0.1));
        material = material.withDiffuse(ColorRgb(1.0, 1.0, 1.0));
        material = material.withSpecular(ColorRgb(1.0, 1.0, 1.0));
        material = material.withPhongExponent(40.0);
        cookTorranceMaterial = new MicroFacetedMaterial(
            "../../../../etc/materials/microFacetMAterials.csv",
            "Copper");
        FILE* csv = fopen("../../../../etc/materials/microFacetMAterials.csv", "r");
        if (csv) {
            char lineStr[4096];
            if (fgets(lineStr, sizeof(lineStr), csv)) {
                while (fgets(lineStr, sizeof(lineStr), csv)) {
                    java::String line(lineStr);
                    if (line.isEmpty()) continue;
                    java::ArrayList<java::String> cols;
                    int prev = 0;
                    for (int i = 0; i <= (int)line.length(); i++) {
                        if (i == (int)line.length() || line.charAt(i) == ',') {
                            cols.add(line.substring(prev, prev + (i - prev)));
                            prev = i + 1;
                        }
                    }
                    if (cols.size() == 0 || cols.get(0).isEmpty()) continue;
                    cookTorranceMaterialNames.add(cols.get(0));
                    if (cols.get(0).equals("Copper")) cookTorranceMaterialIndex = (int)cookTorranceMaterialNames.size() - 1;
                }
            }
            fclose(csv);
        }

        java::ArrayList<java::String> textureCandidates;
        textureCandidates.add("../../../../etc/textures/miniearth.png");
        textureCandidates.add("../etc/textures/miniearth.png");
        textureCandidates.add("../../etc/textures/miniearth.png");
        textureMap = loadRgbByCandidates(textureCandidates);

        java::ArrayList<java::String> bumpCandidates;
        bumpCandidates.add("../../../../etc/bumpmaps/earth.bw");
        bumpCandidates.add("../etc/bumpmaps/earth.bw");
        bumpNormalMap = loadBumpNormalMapByCandidates(bumpCandidates);
        if (bumpNormalMap != 0) {
            bumpMap = new NormalMapTexture(*bumpNormalMap);
        }
        if (textureMap == 0) {
            std::fprintf(stderr, "ShadersExample: textureMap not loaded\n");
        }
        if (bumpNormalMap == 0 || bumpMap == 0) {
            std::fprintf(stderr, "ShadersExample: bumpMap not loaded (bump pass disabled)\n");
        }

        if (options.isMeridiansGiven()) meridians = options.getMeridians();
        if (options.isParallelsGiven()) parallels = options.getParallels();
        if (options.isRotationGiven()) angle = options.getRotationDegrees() * M_PI / 180.0;
        if (options.isShapeGiven()) selectGeometry(options.getShape());
        if (options.isMethodGiven()) renderingMode = options.getMethod();
        showHud = options.isHudShown();
        hudInTitle = !windowOptions.isTitleGiven();

        glfwSetFramebufferSizeCallback(window, [](GLFWwindow* w, int width, int height) {
            glViewport(0, 0, width, height);
            App* app = reinterpret_cast<App*>(glfwGetWindowUserPointer(w));
            if (app && app->camera) app->camera->updateViewportResize(width, height);
        });

        glfwSetKeyCallback(window, [](GLFWwindow* w, int key, int, int action, int mods) {
            App* app = reinterpret_cast<App*>(glfwGetWindowUserPointer(w));
            if (!app) return;
            if (action == GLFW_PRESS || action == GLFW_REPEAT) {
                KeyEvent ev = GlfwSystem::glfw2vsdkKeyEvent(key, mods);
                class CallbackActions : public ShadersKeyboardInteractionTechniques::Actions {
                public:
                    explicit CallbackActions(GLFWwindow* inWindow) : window(inWindow) {}
                    void requestExit() override { glfwSetWindowShouldClose(window, GLFW_TRUE); }
                    void animationStateChanged() override {}
                private:
                    GLFWwindow* window;
                } actions(w);
                app->keyboardInteractionTechniques.processPressedForApp(
                    ev,
                    app->controller,
                    app->qualityController,
                    app->light,
                    &app->quality,
                    &app->meridians,
                    &app->parallels,
                    &app->showHud,
                    &app->animationEnabled,
                    &app->lightAnimationEnabled,
                    &app->renderingMode,
                    &actions);
                if (ev.getKeycode() == KeyEvent::KEY_m || ev.getKeycode() == KeyEvent::KEY_M) {
                    app->cycleCookTorranceMaterial();
                }
                if (ev.getKeycode() == KeyEvent::KEY_o || ev.getKeycode() == KeyEvent::KEY_O) {
                    app->selectGeometry(ShadersGeometryFixture::next(app->geometry));
                }
            } else if (action == GLFW_RELEASE) {
                KeyEvent ev = GlfwSystem::glfw2vsdkKeyEvent(key, mods);
                app->keyboardInteractionTechniques.processReleasedForApp(
                    ev,
                    app->controller);
            }
        });

        glfwSetMouseButtonCallback(window, [](GLFWwindow* w, int button, int action, int) {
            App* app = reinterpret_cast<App*>(glfwGetWindowUserPointer(w));
            if (!app) return;
            double x, y;
            glfwGetCursorPos(w, &x, &y);
            MouseEvent e = GlfwSystem::glfw2vsdkMouseEvent(button, action, x, y);
            if (action == GLFW_PRESS) app->mouseInteractionTechniques.processMousePressedForApp(app->controller, e);
            if (action == GLFW_RELEASE) app->mouseInteractionTechniques.processMouseReleasedForApp(app->controller, e);
        });

        glfwSetCursorPosCallback(window, [](GLFWwindow* w, double x, double y) {
            App* app = reinterpret_cast<App*>(glfwGetWindowUserPointer(w));
            if (!app) return;
            MouseEvent e = GlfwSystem::glfw2vsdkMotionEvent(x, y);
            int l = glfwGetMouseButton(w, GLFW_MOUSE_BUTTON_LEFT);
            int m = glfwGetMouseButton(w, GLFW_MOUSE_BUTTON_MIDDLE);
            int r = glfwGetMouseButton(w, GLFW_MOUSE_BUTTON_RIGHT);
            int evMods = 0;
            if (l == GLFW_PRESS) evMods |= MouseEvent::BUTTON1_DOWN_MASK;
            if (m == GLFW_PRESS) evMods |= MouseEvent::BUTTON2_DOWN_MASK;
            if (r == GLFW_PRESS) evMods |= MouseEvent::BUTTON3_DOWN_MASK;
            e.setModifiers(evMods);
            if (l == GLFW_PRESS || m == GLFW_PRESS || r == GLFW_PRESS) {
                app->mouseInteractionTechniques.processMouseDraggedForApp(app->controller, e);
            }
            else {
                app->mouseInteractionTechniques.processMouseMovedForApp(app->controller, e);
            }
        });

        glfwSetScrollCallback(window, [](GLFWwindow* w, double xoff, double yoff) {
            App* app = reinterpret_cast<App*>(glfwGetWindowUserPointer(w));
            if (!app) return;
            MouseEvent e = GlfwSystem::glfw2vsdkWheelEvent(xoff, yoff);
            app->mouseInteractionTechniques.processMouseWheelMovedForApp(app->controller, e);
        });

        return true;
    }

    void run() {
        while (!glfwWindowShouldClose(window)) {
            glfwPollEvents();
            glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

            animation.tickForApp(
                &angle,
                animationEnabled,
                light,
                lightAnimationEnabled,
                nowSeconds());
            Matrix4x4d modelRotation = Matrix4x4d().axisRotation(angle, 0, 0, 1);
            Matrix4x4d worldTransform = Matrix4x4d::identityMatrix().multiply(modelRotation);

            if (renderingMode == ShaderOperationMode::SOFTWARE) {
                renderSoftwareFrame(worldTransform);
            }
            else if (geometryFixture != 0) {
                // The drawable mesh of the geometry the software path traces,
                // under its lights: a white ambient light and the point light
                AmbientLight ambientLight(ColorRgb(1, 1, 1));
                java::ArrayList<Light*> lights;
                lights.add(&ambientLight);
                lights.add(light);
                OpenGL4GeometryRenderer::draw(
                    geometryFixture->getDrawableMesh(),
                    camera,
                    &lights,
                    activeMaterial(),
                    &quality,
                    0,
                    0,
                    worldTransform);
            }
            else {
                // The lights of the software path: a white ambient light and the point light
                AmbientLight ambientLight(ColorRgb(1, 1, 1));
                java::ArrayList<Light*> lights;
                lights.add(&ambientLight);
                lights.add(light);
                OpenGL4SphereRenderer::draw(
                    sphere,
                    camera,
                    &lights,
                    activeMaterial(),
                    &quality,
                    textureMap,
                    bumpMap,
                    worldTransform,
                    meridians,
                    parallels);
            }

            if (showHud) {
                if (hudRenderer) {
                    int vx = 0;
                    int vy = 0;
                    int vw = 1;
                    int vh = 1;
                    GLint vp[4] = {0, 0, 1, 1};
                    glGetIntegerv(GL_VIEWPORT, vp);
                    vx = vp[0];
                    vy = vp[1];
                    vw = vp[2];
                    vh = vp[3];
                    hudRenderer->draw(
                        true,
                        vx,
                        vy,
                        vw,
                        vh,
                        renderingMode == ShaderOperationMode::OPENGL_4_1,
                        meridians,
                        parallels,
                        &quality,
                        getCookTorranceMaterialLabel());
                }
            }

            updateHudTitle();

            glfwSwapBuffers(window);
        }
    }
};

int main(int argc, char** argv)
{
    ShadersExampleOptions options;
    WindowSystemOptions windowOptions(1100, 900, "VITRAL OpenGL4 Shaders Example", false);
    CommandLineParser parser("ShadersExample", "[options]");
    options.configure(parser);
    parser.addGroup(windowOptions);
    CommandLineParseResult result = parser.parse(argc, argv);
    options.checkCombinations(result);
    int exitCode = 0;
    if (CommandLineParser::reportOutcome(parser, result, &exitCode)) {
        return exitCode;
    }

    try {
        if (options.isOffline()) {
            return OfflineControl::run(options);
        }

        App app;
        if (!app.initFromOptions(options, windowOptions)) {
            fprintf(stderr, "Failed to initialize ShadersExample\n");
            return 1;
        }
        app.run();
        return 0;
    }
    catch (const java::Exception& e) {
        fprintf(stderr, "%s\n", e.getMessage().c_str());
        return 1;
    }
}
