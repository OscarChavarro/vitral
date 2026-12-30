// Java classes
import java.io.File;
import java.util.ArrayList;

// Vitral classes
import vsdk.toolkit.environment.material.RendererConfiguration;
import vsdk.toolkit.processing.StopWatch;
import vsdk.toolkit.common.VSDK;
import vsdk.toolkit.common.commandLineOptions.CommandLineParseResult;
import vsdk.toolkit.common.commandLineOptions.CommandLineParser;
import vsdk.toolkit.mathCore.statistics.RaytraceStatistics;
import vsdk.toolkit.mathCore.statistics.RenderRayStatistics;
import vsdk.toolkit.io.image.ImagePersistence;
import vsdk.toolkit.media.image.RGBImageUncompressed;
import vsdk.toolkit.media.image.RGBPixel;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.geometry.boundingVolumeHierarchy.TriangleMeshAccelerationMethod;
import vsdk.toolkit.environment.geometry.boundingVolumeHierarchy.TriangleMeshAccelerationMethodUtil;
import vsdk.toolkit.environment.camera.CameraSnapshot;
import vsdk.toolkit.environment.scene.SimpleBody;
import vsdk.toolkit.environment.scene.SimpleScene;
import vsdk.toolkit.environment.scene.SimpleSceneSnapshot;
import vsdk.toolkit.gui.feedback.ProgressMonitorConsole;
import vsdk.toolkit.render.raytracing.ParallelRaytracer;
import vsdk.toolkit.render.raytracing.SimpleRaytracer;
import vsdk.toolkit.io.geometry.mit.ReaderMitScene;

public class RaytracerSimple {
    private static final String SCENE_SAMPLES_PATH = "../../../../etc/geometry/mitscenes/";
    private static final int ELAPSED_TIME_DECIMALS = 3;
    private static final int EXIT_CODE_READ_ERROR = -1;
    private static final int EXIT_CODE_IMAGE_ERROR = 1;
    private static final int EXIT_CODE_REFERENCE_MISMATCH = 2;

    private final SimpleScene scene;

    public RaytracerSimple()
    {
        scene = new SimpleScene();
    }

    /**
    Compares `image` with the image of `referenceFileName`, pixel by pixel.
    @return true when both have the same size and the same pixels
    */
    private static boolean matchesReference(RGBImageUncompressed image, String referenceFileName)
    {
        RGBImageUncompressed reference = null;
        try {
            reference = ImagePersistence.importRGB(new File(referenceFileName));
        }
        catch ( Exception e ) {
            System.err.println("Error reading the reference " + referenceFileName + ": " + e.getMessage());
            System.exit(EXIT_CODE_IMAGE_ERROR);
        }
        if ( reference == null ) {
            System.err.println("Error reading the reference " + referenceFileName);
            System.exit(EXIT_CODE_IMAGE_ERROR);
        }
        if ( reference.getXSize() != image.getXSize() || reference.getYSize() != image.getYSize() ) {
            System.out.println("Reference " + referenceFileName + ": size " + reference.getXSize() + "x" +
                reference.getYSize() + ", the image is " + image.getXSize() + "x" + image.getYSize());
            return false;
        }
        long differentPixels = 0;
        int maximumDifference = 0;
        RGBPixel expected = new RGBPixel();
        RGBPixel actual = new RGBPixel();
        for ( int y = 0; y < image.getYSize(); y++ ) {
            for ( int x = 0; x < image.getXSize(); x++ ) {
                reference.getPixelRgb(x, y, expected);
                image.getPixelRgb(x, y, actual);
                int[] differences = {
                    Byte.toUnsignedInt(expected.getR()) - Byte.toUnsignedInt(actual.getR()),
                    Byte.toUnsignedInt(expected.getG()) - Byte.toUnsignedInt(actual.getG()),
                    Byte.toUnsignedInt(expected.getB()) - Byte.toUnsignedInt(actual.getB())
                };
                boolean different = false;
                for ( int i = 0; i < 3; i++ ) {
                    int difference = differences[i] < 0 ? -differences[i] : differences[i];
                    if ( difference > 0 ) {
                        different = true;
                    }
                    if ( difference > maximumDifference ) {
                        maximumDifference = difference;
                    }
                }
                if ( different ) {
                    differentPixels++;
                }
            }
        }
        System.out.println("Reference " + referenceFileName + ": " + differentPixels + " of " +
            ((long)image.getXSize() * image.getYSize()) + " pixels differ (maximum channel difference " +
            maximumDifference + ")");
        return differentPixels == 0;
    }

    private static void printRayStatistics(RenderRayStatistics statistics)
    {
        System.out.println("Ray statistics:");
        System.out.println(String.format("  Nearest-hit rays: %12d", statistics.getRays()));
        System.out.println(String.format("  Shadow rays:      %12d", statistics.getShadowRays()));
        System.out.println(String.format("  Reflected rays:   %12d", statistics.getReflectedRays()));
        System.out.println(String.format("  Refracted rays:   %12d", statistics.getRefractedRays()));
        System.out.println(String.format("  Transmitted rays: %12d", statistics.getTransmittedRays()));
    }

    private void optimizeRendererConfigurationForScene(RendererConfiguration rendererConfiguration)
    {
        boolean hasTextures = false;
        boolean hasNormalMaps = false;
        ArrayList<SimpleBody> bodies = scene.getSimpleBodies();

        for ( SimpleBody body : bodies ) {
            if ( body.getTexture() != null ) {
                hasTextures = true;
            }
            if ( body.getNormalMap() != null ) {
                hasNormalMaps = true;
            }
            if ( hasTextures && hasNormalMaps ) {
                break;
            }
        }

        rendererConfiguration.setTexture(hasTextures);
        rendererConfiguration.setBumpMap(hasNormalMaps);
        // The default Gouraud selection shades without normal perturbation; the
        // Phong shaders apply the same per-pixel lighting plus the bump map.
        if ( hasNormalMaps ) {
            rendererConfiguration.setShadingType(RendererConfiguration.SHADING_TYPE_PHONG);
        }
    }

    private void
    offlineExecution(
        String fileName,
        boolean save,
        String outputFileName,
        boolean parallel,
        TriangleMeshAccelerationMethod meshAccelerationMethod,
        int indirectIlluminationModels,
        String referenceFileName)
    {
        RGBImageUncompressed resultingImage;

        //- 1. Import the scene from scene description file to RAM -----
        System.out.println("Loading scene from " + fileName + ": ");
        try {
            ReaderMitScene readerMitScene = new ReaderMitScene();
            readerMitScene.importEnvironment(fileName, scene);
        }
        catch ( Exception e ) {
            System.err.println("Error reading " + fileName + ": " + e.getMessage());
            System.err.println("There are scene samples on " + SCENE_SAMPLES_PATH);
            System.exit(EXIT_CODE_READ_ERROR);
        }
        System.out.println("Scene loaded OK!");

        //- 2. Create an empty image --------------------------------------
        resultingImage = new RGBImageUncompressed();
        Camera activeCamera = scene.getActiveCamera();
        if ( !resultingImage.initNoFill(
            (int)activeCamera.getViewportXSize(),
            (int)activeCamera.getViewportYSize()) ) {
            System.err.println("Error creating image!");
            System.exit(EXIT_CODE_IMAGE_ERROR);
        }

        //- 3. Process the image from the scene data structure -----------
        ProgressMonitorConsole reporter = new ProgressMonitorConsole();
        RendererConfiguration rendererConfiguration = new RendererConfiguration();
        optimizeRendererConfigurationForScene(rendererConfiguration);
        rendererConfiguration.setMeshAccelerationMethod(meshAccelerationMethod);
        rendererConfiguration.setIndirectIlluminationModels(indirectIlluminationModels);

        SimpleRaytracer visualizationEngine = new SimpleRaytracer();
        CameraSnapshot cameraSnapshot = activeCamera.exportToCameraSnapshot(
            resultingImage.getXSize(), resultingImage.getYSize());
        SimpleSceneSnapshot sceneSnapshot =
            scene.exportToSimpleSceneSnapshot(
                cameraSnapshot,
                scene.getActiveBackground());

        // Acceleration structures are built here so their time is reported
        // apart; the raytracers find them built and do not rebuild them.
        StopWatch buildClock = new StopWatch();
        buildClock.start();
        SimpleRaytracer.prepareAccelerationStructures(
            sceneSnapshot.getSimpleBodies(), rendererConfiguration);
        buildClock.stop();
        System.out.println(
            "Mesh acceleration \"" +
            TriangleMeshAccelerationMethodUtil.name(meshAccelerationMethod) +
            "\" prepared in " +
            VSDK.formatDouble(buildClock.getElapsedRealTime(), ELAPSED_TIME_DECIMALS) +
            " seconds.");

        StopWatch clock = new StopWatch();
        RenderRayStatistics rayStatistics = new RenderRayStatistics();

        clock.start();
        if ( parallel ) {
            ParallelRaytracer parallelRaytracer = new ParallelRaytracer();
            parallelRaytracer.execute(
                resultingImage,
                rendererConfiguration,
                sceneSnapshot,
                true);
            rayStatistics.add(parallelRaytracer.getRayStatistics());
            parallelRaytracer.dispose();
        }
        else {
            visualizationEngine.execute(
                resultingImage,
                rendererConfiguration,
                sceneSnapshot,
                reporter,
                null);
            rayStatistics.add(visualizationEngine.getRayStatistics());
        }
        clock.stop();

        System.out.println(
            "Image generated in " +
            VSDK.formatDouble(clock.getElapsedRealTime(), ELAPSED_TIME_DECIMALS) +
            " seconds.");
        if ( RaytraceStatistics.isEnabled() ) {
            RaytraceStatistics.printSummary();
        }

        //- 4. Export resulting image to an image file --------------------
        if ( save ) {
            ImageExporter imageExporter = new ImageExporter();
            if ( !imageExporter.export(outputFileName, resultingImage) ) {
                System.err.println("Error saving output image!");
                System.exit(EXIT_CODE_IMAGE_ERROR);
            }
        }
        printRayStatistics(rayStatistics);

        if ( !referenceFileName.isEmpty() && !matchesReference(resultingImage, referenceFileName) ) {
            System.exit(EXIT_CODE_REFERENCE_MISMATCH);
        }
    }

    public static void
    main(String[] args)
    {
        RaytracerSimple instance = new RaytracerSimple();
        RaytracingOfflineOptions options = new RaytracingOfflineOptions();
        CommandLineParser parser = new CommandLineParser("RaytracingOfflineExample", "[options] [SCENE.ray]");
        options.configure(parser);
        CommandLineParseResult result = parser.parse(args);
        int[] exitCode = {0};
        if ( CommandLineParser.reportOutcome(parser, result, exitCode) ) {
            System.exit(exitCode[0]);
        }
        options.takeOperands(result);
        if ( options.shouldPrintStatistics() ) {
            RaytraceStatistics.setEnabled(true);
        }
        instance.offlineExecution(
            options.getSceneFile(),
            options.shouldSave(),
            options.getOutputFile(),
            options.shouldUseParallelExecutor(),
            options.getMeshAccelerationMethod(),
            options.getIndirectIlluminationModels(),
            options.getReferenceFile());
    }
}
