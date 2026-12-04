// Java classes
import java.io.File;

// Vitral classes
import vsdk.toolkit.common.logging.Logger;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.PolygonTriangulator;
import vsdk.toolkit.environment.geometry.surface.polygon.Polygon2D;
import vsdk.toolkit.media.RGBImageUncompressed;

// Application classes
import common.ErrorReporter;
import io.ImageExporter;
import io.PolygonReader;
import io.TriangulationPrinter;
import model.PolygonModel;
import options.CommandLineOptions;
import options.CommandLineParser;
import options.TriangulatorFactory;
import render.TriangulationImageRenderer;

/**
The result of the triangulation is a class of the toolkit with the same name as
this one, so its full name is used here.
*/
public class PolygonTriangulation {
    private static vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.PolygonTriangulation
    computeTriangulation(Polygon2D polygon, CommandLineOptions options)
    {
        PolygonTriangulator triangulator = TriangulatorFactory.create(
            options.getAlgorithmName(), options.getEdgeLength(), options.getTriangleCount());
        return triangulator.triangulate(polygon);
    }

    private static void
    createDirectory(String directoryName)
    {
        File directory = new File(directoryName);
        if ( !directory.mkdirs() && !directory.isDirectory() ) {
            ErrorReporter.fail("createDirectory", "failed creating directory: " + directoryName);
        }
    }

    private static void
    triangulatePolygon(CommandLineOptions options)
    {
        if ( !options.getOutputDirectory().isEmpty() ) {
            createDirectory(options.getOutputDirectory());
        }

        Polygon2D inputPolygon = new Polygon2D();
        PolygonReader.read(options.getInputFileName(), inputPolygon);
        PolygonModel model = options.toPolygonModel(inputPolygon);

        vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.PolygonTriangulation triangulation =
            computeTriangulation(inputPolygon, options);
        TriangulationPrinter.printAddedVertices(triangulation);
        TriangulationPrinter.printTriangles(triangulation);
        TriangulationPrinter.printQuality(triangulation, options.getAlgorithmName());

        RGBImageUncompressed image = new RGBImageUncompressed();
        TriangulationImageRenderer.render(model, triangulation, image);
        ImageExporter.exportImage(image, model.getOutputFileName());
    }

    private static int
    run(String[] args)
    {
        CommandLineOptions options;
        try {
            options = CommandLineParser.parse(args);
        }
        catch ( Exception exception ) {
            Logger.reportMessageWithException(null, Logger.ERROR, "PolygonTriangulation.main",
                "invalid command line argument", exception);
            CommandLineParser.printUsage();
            return 1;
        }

        int exitCode = 0;
        if ( options.shouldShowHelp() ) {
            CommandLineParser.printUsage();
        }
        else {
            try {
                triangulatePolygon(options);
            }
            catch ( Exception exception ) {
                Logger.reportMessageWithException(null, Logger.ERROR, "PolygonTriangulation.main",
                    "PolygonTriangulation failed", exception);
                exitCode = 1;
            }
        }
        return exitCode;
    }

    public static void
    main(String[] args)
    {
        int exitCode = run(args);
        if ( exitCode != 0 ) {
            System.exit(exitCode);
        }
    }
}
