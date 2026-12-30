import java.io.File;

import model.ShaderOperationMode;
import model.ShadersModel;
import options.ShadersExampleOptions;
import render.OpenGlOfflineSphereRenderer;
import render.SoftwareRaycaster;
import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.io.image.ImagePersistence;
import vsdk.toolkit.media.image.RGBImageUncompressed;
import vsdk.toolkit.render.jogl.Jogl4ImageRenderer;
import vsdk.toolkit.render.shaders.CpuTextureSamplingConfig;

public final class OfflineControl
{
    private OfflineControl()
    {
    }

    public static void run(ShadersExampleOptions options)
    {
        ShadersModel model = ShadersModel.createDefault();
        model.setShowHud(false);
        model.updateSoftwareViewportAndCamera(options.getWidth(), options.getHeight());
        applyModelOptions(model, options);

        Matrix4x4d modelRotation = new Matrix4x4d().axisRotation(
            model.getSphereRotationAngleRadians(),
            0.0,
            0.0,
            1.0);

        RGBImageUncompressed output;
        if ( options.getMethod() == ShaderOperationMode.SOFTWARE ) {
            SoftwareRaycaster raycaster = new SoftwareRaycaster();
            raycaster.render(model, model.getCamera(), modelRotation);
            output = model.getSoftwareFrameImage();
        }
        else {
            OpenGlOfflineSphereRenderer renderer = new OpenGlOfflineSphereRenderer();
            output = renderer.render(
                model,
                modelRotation,
                options.getWidth(),
                options.getHeight());
        }

        File outputFile = new File(options.getOutputFile());
        File parent = outputFile.getParentFile();
        if ( parent != null && !parent.exists() ) {
            parent.mkdirs();
        }
        ImagePersistence.exportPNG(outputFile, output);
        System.out.println("Offline render exported: " + outputFile.getAbsolutePath());
    }

    private static void applyLightRotation(
        ShadersModel model,
        double lightRotationRadians)
    {
        Matrix4x4d rotation = new Matrix4x4d().axisRotation(
            lightRotationRadians,
            0.0,
            -1.0,
            0.0);
        Vector3Dd baseLightPosition = new Vector3Dd(1.0, -3.0, 1.0);
        model.getLight().setPosition(rotation.multiply(baseLightPosition));
    }

    /**
    Gives to the model the settings of the options that were given, for the
    offline image and for the window (the rendering method and the heads-up
    display are set by each one)
    */
    public static void applyModelOptions(
        ShadersModel model,
        ShadersExampleOptions options)
    {
        if ( options.isFeatureGiven(ShadersExampleOptions.Feature.TEXTURE) ) {
            model.getQuality().setTexture(options.isFeatureEnabled(ShadersExampleOptions.Feature.TEXTURE));
        }
        if ( options.isFeatureGiven(ShadersExampleOptions.Feature.BUMP_MAP) ) {
            model.getQuality().setBumpMap(options.isFeatureEnabled(ShadersExampleOptions.Feature.BUMP_MAP));
        }
        if ( options.isShadingTypeGiven() ) {
            model.getQuality().setShadingType(options.getShadingType());
        }
        if ( options.isMeridiansGiven() ) {
            model.setSphereMeridians(options.getMeridians());
        }
        if ( options.isParallelsGiven() ) {
            model.setSphereParallels(options.getParallels());
        }
        if ( options.isShapeGiven() ) {
            model.selectGeometry(options.getShape());
        }
        if ( options.isTextureFilterGiven() ) {
            if ( options.getTextureFilter() == ShadersExampleOptions.TextureFilterOption.NEAREST ) {
                Jogl4ImageRenderer.setTextureFilterMode(
                    Jogl4ImageRenderer.TextureFilterMode.NEAREST);
            }
            else {
                Jogl4ImageRenderer.setTextureFilterMode(
                    Jogl4ImageRenderer.TextureFilterMode.LINEAR);
            }
        }
        if ( options.isCpuTextureOffsetGiven() ) {
            CpuTextureSamplingConfig.setTextureOffsetTexels(
                options.getCpuTextureOffsetUTexels(),
                options.getCpuTextureOffsetVTexels());
        }
        if ( options.isRotationGiven() ) {
            model.setSphereRotationAngleRadians(Math.toRadians(options.getRotationDegrees()));
        }
        if ( options.isLightRotationGiven() ) {
            applyLightRotation(model, Math.toRadians(options.getLightRotationDegrees()));
        }
    }
}
