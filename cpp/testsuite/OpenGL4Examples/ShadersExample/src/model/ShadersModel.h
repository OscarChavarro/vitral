#ifndef __SHADERS_MODEL__
#define __SHADERS_MODEL__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "java/util/ArrayList.txx"
#include "ShaderOperationMode.h"
#include "ShadersGeometry.h"
#include "ShadersGeometryFixture.h"
#include "vsdk/toolkit/media/image/NormalMap.h"
#include "vsdk/toolkit/media/image/RGBImageUncompressed.h"
#include "vsdk/toolkit/environment/material/MicroFacetedMaterial.h"
#include "vsdk/toolkit/environment/material/RendererConfiguration.h"
#include "vsdk/toolkit/environment/material/SimpleMaterial.h"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/light/Light.h"
#include "vsdk/toolkit/gui/camera/CameraControllerAquynza.h"
#include "vsdk/toolkit/gui/RendererConfigurationController.h"
class ShadersModel {
public:
    static ShadersModel createDefault();

    Camera* camera;
    CameraControllerAquynza* cameraController;
    RendererConfiguration quality;
    RendererConfigurationController* qualityController;
    Sphere* sphere;
    Light* light;
    SimpleMaterial material;
    MicroFacetedMaterial* cookTorranceMaterial;
    java::ArrayList<java::String> cookTorranceMaterialNames;
    int cookTorranceMaterialIndex;
    RGBImageUncompressed* textureMap;
    RGBImageUncompressed* bumpMapHeightRgb;
    NormalMap* bumpNormalMap;
    RGBImageUncompressed* softwareFrameImage;
    ShaderOperationMode renderingMode;
    bool showHud;
    bool animationEnabled;
    bool lightAnimationEnabled;
    double sphereRotationAngleRadians;
    int sphereMeridians;
    int sphereParallels;
    /// Selected geometry; its fixture is null for the sphere
    ShadersGeometry geometry;
    ShadersGeometryFixture* geometryFixture;

    ShadersModel();
    ~ShadersModel();

    void rotateRenderingMode();
    void toggleShowHud();
    void toggleAnimationEnabled();
    void toggleLightAnimationEnabled();
    void updateSoftwareViewportAndCamera(int width, int height);
    void changeSphereMeridians(int delta);
    void changeSphereParallels(int delta);
    void setSphereRotationAngleRadians(double angle);
    void advanceSphereRotationRadians(double delta);
    const SimpleMaterial& getActiveMaterialForCurrentShading() const;
    SimpleMaterial* createActiveMaterialCopy() const;
    java::String getCookTorranceMaterialLabel() const;
    void cycleCookTorranceMaterial();
    void selectGeometry(ShadersGeometry selected);
    void cycleGeometry();
};

#endif
