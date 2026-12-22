// Java classes
import java.io.File;
import java.io.FileInputStream;
import java.io.InputStream;

// VSDK classes
import vsdk.toolkit.common.commandLineOptions.CommandLineParseResult;
import vsdk.toolkit.common.commandLineOptions.CommandLineParser;
import vsdk.toolkit.environment.material.RendererConfiguration;
import vsdk.toolkit.processing.StopWatch;
import vsdk.toolkit.common.VSDK;
import vsdk.toolkit.media.image.RGBImageUncompressed;
import vsdk.toolkit.environment.scene.SimpleScene;
import vsdk.toolkit.gui.feedback.ProgressMonitorConsole;
import vsdk.toolkit.io.image.ImagePersistence;
import vsdk.toolkit.io.geometry.mit.ReaderMitScene;

/**
This is a parallel / distributed application. Do not confuse this with
an stochastic raytracer (it is not).
*/
public class RaytracerDistributed {
    // Application model
    private SimpleScene theScene;
    private RGBImageUncompressed theResultingImage;
    private DistributerByArea visualizationClient;

    public RaytracerDistributed()
    {
        theScene = new SimpleScene();
        visualizationClient = new DistributerByArea();
    }

    private void
    offlineExecution(String nombre_de_archivo, boolean save)
    {
        //- 1. Import the scene from an scene description file to RAM -----
        System.out.println("Loading scene from " + nombre_de_archivo + ": ");
        InputStream is = null;
        try {
            is = new FileInputStream(new File(nombre_de_archivo));
            ReaderMitScene sceneReader = new ReaderMitScene();
            sceneReader.importEnvironment(is, theScene);
            is.close();
          }
          catch ( Exception e ) {
            System.err.println("Error reading " + nombre_de_archivo);
            System.err.println("There are scene samples on ../../../../etc/geometry/mitscenes/");
            System.exit(-1);
        }
        System.out.println("Scene loaded OK!");

        //- 2. Create an empty image --------------------------------------
        theResultingImage = new RGBImageUncompressed();
        if ( !theResultingImage.initNoFill(
                  (int)theScene.getActiveCamera().getViewportXSize(),
                  (int)theScene.getActiveCamera().getViewportYSize()) ) {
            System.err.println("Error creando la imagen!!");
            System.exit(1);
        }

        //- 3. Process the image from the escene data structure -----------
        ProgressMonitorConsole reporter = new ProgressMonitorConsole();
        RendererConfiguration rendererConfiguration = new RendererConfiguration();

        theScene.getActiveCamera().updateViewportResize(
            theResultingImage.getXSize(), theResultingImage.getYSize());

        StopWatch clock = new StopWatch();

        clock.start();
        visualizationClient.distributedControl(
            theResultingImage, rendererConfiguration,
            theScene, reporter);
        clock.stop();

        System.out.println("Image generated in " + VSDK.formatDouble(clock.getElapsedRealTime(), 3) + " seconds.");

        //- 4. Export resulting image to an image file --------------------
        if ( save == true ) {
            File fd = new File("./output.bmp");

            System.out.print("Exporting result image to file \"output.bmp\": ");
            if ( !ImagePersistence.exportBMP(fd, theResultingImage) ) {
                System.err.println("Error grabando la imagen!!");
                System.exit(1);
            }
            System.out.println(" OK!");
        }
        //- 5. Destruir las estructuras de datos --------------------------
        // 5.1. Free image reference
        theResultingImage.dettach();
        theResultingImage = null;

        // 5.2. Free scene references
        theScene = null;

        // 5.3. Suggest the garbage collector to free unused memory
        System.gc();
        System.exit(0);
    }

    public static void
    main(String args[])
    {
        RaytracerDistributedOptions options = new RaytracerDistributedOptions();
        CommandLineParser parser = new CommandLineParser("RaytracerDistributed", "[options] [SCENE.ray]");
        options.configure(parser);
        CommandLineParseResult result = parser.parse(args);
        int[] exitCode = {0};
        if ( CommandLineParser.reportOutcome(parser, result, exitCode) ) {
            System.exit(exitCode[0]);
        }
        options.takeOperands(result);

        RaytracerDistributed instance = new RaytracerDistributed();
        instance.offlineExecution(options.getSceneFile(), options.isSaveRequested());
    }

}
