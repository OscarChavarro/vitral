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
#ifndef VSDK_WITHOUT_EXCEPTIONS
    catch (...) {
        delete triangulator;
        throw;
    }
#endif
}

static void
createDirectory(const String& directory)
{
    if (!File(directory).mkdirs()) {
        ErrorReporter::fail("createDirectory", String("failed creating directory: ").concat(directory));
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
    const CommandLineOptions* options = NULL;
    try {
        options = new CommandLineOptions(CommandLineParser::parse(argc, argv));
    }
#ifndef VSDK_WITHOUT_EXCEPTIONS
    catch (const Exception& exception) {
        Logger::reportMessageWithException("PolygonTriangulation", Logger::ERROR, "main",
            "invalid command line argument", &exception);
        CommandLineParser::printUsage();
        return 1;
    }
#endif

    int exitCode = 0;
    if (options->shouldShowHelp()) {
        CommandLineParser::printUsage();
    }
    else {
        try {
            triangulatePolygon(*options);
        }
#ifndef VSDK_WITHOUT_EXCEPTIONS
        catch (const Exception& exception) {
            Logger::reportMessageWithException("PolygonTriangulation", Logger::ERROR, "main",
                "PolygonTriangulation failed", &exception);
            exitCode = 1;
        }
#endif
    }
    delete options;
    return exitCode;
}
