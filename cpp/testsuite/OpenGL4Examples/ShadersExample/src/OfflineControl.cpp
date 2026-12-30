#include <cmath>
#include <cstdio>

#include "java/io/File.h"
#include "OfflineControl.h"
#include "model/ShadersModel.h"
#include "render/OpenGlOfflineSphereRenderer.h"
#include "render/SoftwareRaycaster.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "options/ShadersExampleOptions.h"
#include "vsdk/toolkit/io/image/ImagePersistence.h"
#include "vsdk/toolkit/render/shaders/CpuTextureSamplingConfig.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4ImageRenderer.h"
int OfflineControl::run(const ShadersExampleOptions& options)
{
    ShadersModel model = ShadersModel::createDefault();
    model.showHud = false;
    model.updateSoftwareViewportAndCamera(options.getWidth(), options.getHeight());

    if (options.isFeatureGiven(ShadersExampleOptions::Feature::TEXTURE)) {
        model.quality.setTexture(options.isFeatureEnabled(ShadersExampleOptions::Feature::TEXTURE));
    }
    if (options.isFeatureGiven(ShadersExampleOptions::Feature::BUMP_MAP)) {
        model.quality.setBumpMap(options.isFeatureEnabled(ShadersExampleOptions::Feature::BUMP_MAP));
    }
    if (options.isShadingTypeGiven()) model.quality.setShadingType(options.getShadingType());
    if (options.isMeridiansGiven()) model.sphereMeridians = options.getMeridians();
    if (options.isParallelsGiven()) model.sphereParallels = options.getParallels();
    if (options.isShapeGiven()) model.selectGeometry(options.getShape());
    if (options.isTextureFilterGiven()) {
        OpenGL4ImageRenderer::setTextureFilterMode(
            options.getTextureFilter() == ShadersExampleOptions::TextureFilterOption::NEAREST
                ? OpenGL4ImageRenderer::TextureFilterMode::NEAREST
                : OpenGL4ImageRenderer::TextureFilterMode::LINEAR);
    }
    if (options.isCpuTextureOffsetGiven()) {
        CpuTextureSamplingConfig::setTextureOffsetTexels(
            options.getCpuTextureOffsetUTexels(), options.getCpuTextureOffsetVTexels());
    }
    if (options.isRotationGiven()) model.setSphereRotationAngleRadians(options.getRotationDegrees() * M_PI / 180.0);
    if (options.isLightRotationGiven()) {
        Matrix4x4d rot = Matrix4x4d().axisRotation(options.getLightRotationDegrees() * M_PI / 180.0, 0.0, -1.0, 0.0);
        model.light->setPosition(rot.multiply(Vector3Dd(1.0, -3.0, 1.0)));
    }

    Matrix4x4d modelRotation = Matrix4x4d().axisRotation(model.sphereRotationAngleRadians, 0.0, 0.0, 1.0);
    RGBImageUncompressed* output = 0;

    if (options.getMethod() == ShaderOperationMode::SOFTWARE) {
        SoftwareRaycaster raycaster;
        raycaster.render(&model, model.camera, modelRotation);
        output = model.softwareFrameImage ? model.softwareFrameImage->clone() : 0;
    }
    else {
        OpenGlOfflineSphereRenderer renderer;
        output = renderer.render(&model, modelRotation, options.getWidth(), options.getHeight());
    }

    if (!output) return 1;
    java::File outputFile(options.getOutputFile().c_str());
    bool ok = ImagePersistence::exportPNG(outputFile, output);
    delete output;
    if (!ok) return 1;

    std::printf("Offline render exported: %s\n", options.getOutputFile().c_str());
    return 0;
}
