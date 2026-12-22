// Java classes
import java.io.File;

// Vitral classes
import vsdk.toolkit.common.commandLineOptions.CommandLineParseResult;
import vsdk.toolkit.common.commandLineOptions.CommandLineParser;
import vsdk.toolkit.common.logging.Logger;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.PolygonTriangulator;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.TriangulationConstraints;
import vsdk.toolkit.environment.geometry.surface.polygon.Polygon2D;
import vsdk.toolkit.media.image.RGBImageUncompressed;

// Application classes
import common.ErrorReporter;
import io.ImageExporter;
import io.PolygonReader;
import io.TriangulationPrinter;
import model.PolygonModel;
import options.CommandLineOptions;
import options.PolygonTriangulationOptions;
import options.TriangulatorFactory;
import render.TriangulationImageRenderer;

/**
The result of the triangulation is a class of the toolkit with the same name as
this one, so its full name is used here.
*/
public class PolygonTriangulation {
    private static vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.PolygonTriangulation
    computeTriangulation(Polygon2D polygon, TriangulationConstraints constraints, CommandLineOptions options)
    {
        PolygonTriangulator triangulator = TriangulatorFactory.create(
            options.getAlgorithmName(), options.getEdgeLength(), options.getTriangleCount());
        return triangulator.triangulate(polygon, constraints);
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
        TriangulationConstraints constraints = new TriangulationConstraints();
        PolygonReader.read(options.getInputFileName(), inputPolygon, constraints);
        PolygonModel model = options.toPolygonModel(inputPolygon, constraints);

        vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.PolygonTriangulation triangulation =
            computeTriangulation(inputPolygon, constraints, options);
        TriangulationPrinter.printConstraintVertices(triangulation);
        TriangulationPrinter.printAddedVertices(triangulation);
        TriangulationPrinter.printTriangles(triangulation);
        TriangulationPrinter.printConstrainedEdges(triangulation);
        TriangulationPrinter.printQuality(triangulation, options.getAlgorithmName());

        RGBImageUncompressed image = new RGBImageUncompressed();
        TriangulationImageRenderer.render(model, triangulation, image);
        ImageExporter.exportImage(image, model.getOutputFileName());
    }

    private static int
    run(String[] args)
    {
        PolygonTriangulationOptions commandLine = new PolygonTriangulationOptions();
        CommandLineParser parser = new CommandLineParser("PolygonTriangulation", "[options] [INPUT.polygon]");
        commandLine.configure(parser);
        CommandLineParseResult result = parser.parse(args);
        int[] exitCode = {0};
        if ( CommandLineParser.reportOutcome(parser, result, exitCode) ) {
            return exitCode[0];
        }

        final CommandLineOptions options = commandLine.toCommandLineOptions(result);
        try {
            triangulatePolygon(options);
        }
        catch ( Exception exception ) {
            Logger.reportMessageWithException(null, Logger.ERROR, "PolygonTriangulation.main",
                "PolygonTriangulation failed", exception);
            return 1;
        }
        return 0;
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
