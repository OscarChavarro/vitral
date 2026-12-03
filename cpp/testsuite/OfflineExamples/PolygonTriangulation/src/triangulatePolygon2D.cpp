#include "java/io/File.h"
#include "java/lang/Exception.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/PolygonTriangulator.h"
#include "vsdk/toolkit/environment/geometry/surface/polygon/Polygon2D.h"
#include "vsdk/toolkit/media/RGBImageUncompressed.h"
#include "ErrorReporter.h"
#include "io/ImageExporter.h"
#include "io/PolygonReader.h"
#include "io/TriangulationPrinter.h"
#include "model/PolygonModel.h"
#include "options/CommandLineOptions.h"
#include "options/CommandLineParser.h"
#include "options/TriangulatorFactory.h"
#include "render/TriangulationImageRenderer.h"

static PolygonTriangulation
computeTriangulation(const Polygon2D& polygon, const CommandLineOptions& options)
{
    const PolygonTriangulator* triangulator = TriangulatorFactory::create(
        options.getAlgorithmName(), options.getEdgeLength(), options.getTriangleCount());
    try {
        const PolygonTriangulation triangulation = triangulator->triangulate(polygon);
        delete triangulator;
        return triangulation;
    }
    catch (...) {
        delete triangulator;
        throw;
    }
}

static void
createDirectory(const java::String& directory)
{
    if (!java::File(directory).mkdirs()) {
        ErrorReporter::fail("createDirectory", java::String("failed creating directory: ").concat(directory));
    }
}

static void
triangulatePolygon(const CommandLineOptions& options)
{
    if (!options.getOutputDirectory().isEmpty()) {
        createDirectory(options.getOutputDirectory());
    }

    Polygon2D inputPolygon;
    PolygonReader::read(options.getInputFileName(), inputPolygon);
    const PolygonModel model = options.toPolygonModel(inputPolygon);

    const PolygonTriangulation triangulation = computeTriangulation(inputPolygon, options);
    TriangulationPrinter::printAddedVertices(triangulation);
    TriangulationPrinter::printTriangles(triangulation);
    TriangulationPrinter::printQuality(triangulation, options.getAlgorithmName());

    RGBImageUncompressed image;
    TriangulationImageRenderer::render(model, triangulation, image);
    ImageExporter::exportImage(image, model.getOutputFileName());
}

int
main(int argc, char* argv[])
{
    const CommandLineOptions* options = nullptr;
    try {
        options = new CommandLineOptions(CommandLineParser::parse(argc, argv));
    }
    catch (const java::Exception& exception) {
        Logger::reportMessageWithException("PolygonTriangulation", Logger::ERROR, "main",
            "invalid command line argument", &exception);
        CommandLineParser::printUsage();
        return 1;
    }

    int exitCode = 0;
    if (options->shouldShowHelp()) {
        CommandLineParser::printUsage();
    }
    else {
        try {
            triangulatePolygon(*options);
        }
        catch (const java::Exception& exception) {
            Logger::reportMessageWithException("PolygonTriangulation", Logger::ERROR, "main",
                "PolygonTriangulation failed", &exception);
            exitCode = 1;
        }
    }
    delete options;
    return exitCode;
}
