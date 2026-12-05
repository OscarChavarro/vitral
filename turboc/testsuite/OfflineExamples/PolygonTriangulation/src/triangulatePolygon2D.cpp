#include "java/io/File.h"
#include "java/lang/Exception.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/PolygonTriangulator.h"
#include "vsdk/toolkit/environment/geometry/surface/polygon/Polygon2D.h"
<<<<<<< Updated upstream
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
=======
#include "vsdk/toolkit/environment/geometry/surface/polygon/_Polygon2DContour.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/MonotoneDecompositionTriangulator.h"
#include "vsdk/toolkit/io/image/ImagePersistence.h"
#include "vsdk/toolkit/render/raster/Rasterizer2D.h"
#include "java/lang/Exception.h"
const char* const DEFAULT_INPUT_FILE =
    "../../../../etc/polygons/example01.polygon";
// Two 160 pixel zones are rendered side by side, producing a 320x240 image.
const int DEFAULT_ZONE_WIDTH = 160;
const int DEFAULT_ZONE_HEIGHT = 240;
const double EPSILON = 1e-9;
const int DEFAULT_IMAGE_MARGIN = 10;

static void fail(const char* method, const String& message)
{
    Logger::reportMessage("PolygonTriangulation", Logger::ERROR, method, message);
    throw VSDKFatalException(message);
}

struct PolygonModel {
    Polygon2D* polygon2D;
    String inputFileName;
    String outputFileName;
    int zoneWidth;
    int zoneHeight;

    int getImageWidth() const { return zoneWidth * 2; }
    int getImageHeight() const { return zoneHeight; }
};

struct RenderTransform {
    double minX;
    double minY;
    double scale;
    double offsetX;
    double offsetY;
};

struct CommandLineOptions {
    String inputFileName;
    String outputFileName;
    int zoneWidth;
    int zoneHeight;
    BOOLEAN showHelp;

    CommandLineOptions()
        : inputFileName(DEFAULT_INPUT_FILE)
        , outputFileName()
        , zoneWidth(DEFAULT_ZONE_WIDTH)
        , zoneHeight(DEFAULT_ZONE_HEIGHT)
        , showHelp(FALSE)
    {
    }

    PolygonModel toPolygonModel(Polygon2D& polygon2D) const
    {
        PolygonModel model;
        model.polygon2D = &polygon2D;
        model.inputFileName = inputFileName;
        model.outputFileName = outputFileName;
        model.zoneWidth = zoneWidth;
        model.zoneHeight = zoneHeight;
        return model;
    }
};

String basenameOf(const String& path)
{
    const int slash = path.lastIndexOf('/');
    const int backslash = path.lastIndexOf('\\');
    const int separator = slash > backslash ? slash : backslash;
    if (separator == -1) {
        return path;
    }
    return path.substring(separator + 1);
}

BOOLEAN startsWith(const String& value, const String& prefix)
{
    return value.startsWith(prefix.c_str());
}

BOOLEAN endsWith(const String& value, const String& suffix)
{
    return value.length() >= suffix.length() &&
        value.substring(value.length() - suffix.length()).equals(suffix);
}

String deriveOutputFileName(const String& inputFileName)
{
    const String inputBaseName = basenameOf(inputFileName);
    const String prefix = "example";
    const String suffix = ".polygon";

    if (startsWith(inputBaseName, prefix) && endsWith(inputBaseName, suffix)) {
        const String number = inputBaseName.substring(
            prefix.length(),
            inputBaseName.length() - suffix.length());
        BOOLEAN allDigits = !number.isEmpty();
        for (int i = 0; allDigits && i < number.length(); ++i) {
            const char c = number.charAt(i);
            if (c < '0' || c > '9') {
                allDigits = FALSE;
            }
        }
        if (allDigits) {
            return String("output").concat(number).concat(".ppm");
        }
    }
    return String("output.ppm");
}

// By value: Turbo C++ 3.0 does not deduce `const T &` from a value
template <class T>
T minValue(T a, T b)
{
    return (b < a) ? b : a;
}

template <class T>
T maxValue(T a, T b)
{
    return (a < b) ? b : a;
}

String requireValue(int argc, char* argv[], int index, const String& option)
{
    if (index >= argc) {
        fail("requireValue", String("Missing value for ").concat(option));
    }
    return String(argv[index]);
}

int parsePositiveInt(const String& value, const String& option)
{
    errno = 0;
    char* endPointer = 0;
    const long parsed = strtol(value.c_str(), &endPointer, 10);
    if (errno != 0 || endPointer == value.c_str() || *endPointer != '\0' ||
        parsed <= 0 || parsed > INT_MAX) {
        fail("parsePositiveInt",
            String(option).concat(" must be a positive integer: ").concat(value));
    }
    return ((int)(parsed));
}

void printUsage()
{
    printf("Usage: PolygonTriangulation [options] [input_file] [output_file]\n");
    printf("Options:\n");
    printf("  --input, -i <file>       Polygon input file (.polygon)\n");
    printf("  --output, -o <file>      PPM output file\n");
    printf("  --zone-width <pixels>    Width of each image zone (default 160)\n");
    printf("  --zone-height <pixels>   Height of each image zone (default 240)\n");
    printf("  --help, -h               Show this help\n");
}

CommandLineOptions parseCommandLineOptions(int argc, char* argv[])
{
    CommandLineOptions options;
    int positionalIndex = 0;

    for (int i = 1; i < argc; ++i) {
        const String argument(argv[i]);

        if (argument.equals("--help") || argument.equals("-h")) {
            options.showHelp = TRUE;
            continue;
        }

        if (argument.equals("--input") || argument.equals("-i")) {
            options.inputFileName = requireValue(argc, argv, ++i, argument);
            continue;
        }

        if (argument.equals("--output") || argument.equals("-o")) {
            options.outputFileName = requireValue(argc, argv, ++i, argument);
            continue;
        }

        if (argument.equals("--zone-width")) {
            options.zoneWidth = parsePositiveInt(
                requireValue(argc, argv, ++i, argument), argument);
            continue;
        }

        if (argument.equals("--zone-height")) {
            options.zoneHeight = parsePositiveInt(
                requireValue(argc, argv, ++i, argument), argument);
            continue;
        }

        if (!argument.isEmpty() && argument.charAt(0) == '-') {
            fail("parseCommandLineOptions", String("Unknown option: ").concat(argument));
        }

        if (positionalIndex == 0) {
            options.inputFileName = argument;
        }
        else if (positionalIndex == 1) {
            options.outputFileName = argument;
        }
        else {
            fail("parseCommandLineOptions",
                String("Unexpected positional argument: ").concat(argument));
        }
        positionalIndex++;
    }

    if (options.outputFileName.isEmpty()) {
        options.outputFileName = deriveOutputFileName(options.inputFileName);
    }

    return options;
}

void clearPolygonLoops(Polygon2D& polygon)
{
    for (long int i = 0; i < polygon.loops.size(); ++i) {
        delete polygon.loops.get(i);
    }
    polygon.loops.clear();
}

static void failReadPolygon(FILE* input, const String& fileName, const char* reason)
{
    if (input != 0) {
        fclose(input);
    }
    fail("failReadPolygon", String(reason).concat(fileName));
}

void readPolygon(const String& fileName, Polygon2D& polygon)
{
    const String platformName = File::toPlatformName(fileName);
    FILE* input = fopen(platformName.c_str(), "r");
    if (!input) {
        fail("readPolygon", String("failed reading polygon file: ").concat(fileName));
    }

    int contourCount = 0;
    if (fscanf(input, "%d", &contourCount) != 1) {
        failReadPolygon(input, fileName, "Invalid or missing contour count in polygon file: ");
    }

    clearPolygonLoops(polygon);
    for (int contourIndex = 0; contourIndex < contourCount; ++contourIndex) {
        polygon.nextLoop();
        int pointCount = 0;
        if (fscanf(input, "%d", &pointCount) != 1) {
            failReadPolygon(input, fileName, "Invalid or missing point count in polygon file: ");
        }
        for (int pointIndex = 0; pointIndex < pointCount; ++pointIndex) {
            double x = 0.0;
            double y = 0.0;
            if (fscanf(input, "%lf %lf", &x, &y) != 2) {
                failReadPolygon(input, fileName, "Invalid or missing coordinate data in polygon file: ");
            }
            polygon.addVertex(x, y);
        }
    }

    fclose(input);

    if (polygon.loops.size() > 0 && polygon.loops.get(0)->vertices.size() == 0) {
        delete polygon.loops.get(0);
        polygon.loops.remove(0L);
    }
}

void triangulatePolygon(
    const Polygon2D& inputPolygon,
    ArrayList<MonotoneDecompositionTriangulator::Triangle>& triangles,
    int& triangleCount)
{
    MonotoneDecompositionTriangulator triangulator;
    triangulator.triangulate(inputPolygon, triangles, triangleCount);
}

void printTriangles(
    const ArrayList<MonotoneDecompositionTriangulator::Triangle>& triangles,
    int triangleCount)
{
    for (int triangleIndex = 0; triangleIndex < triangleCount; ++triangleIndex) {
        const MonotoneDecompositionTriangulator::Triangle triangle =
            triangles.get(triangleIndex);
        printf("triangle #%d: %d %d %d\n",
            triangleIndex,
            triangle.get(0),
            triangle.get(1),
            triangle.get(2));
    }
}

RenderTransform computeRenderTransform(const Polygon2D& polygon,
    const PolygonModel& model)
{
    double minX = DBL_MAX;
    double minY = DBL_MAX;
    double maxX = -DBL_MAX;
    double maxY = -DBL_MAX;

    for (long int i = 0; i < polygon.loops.size(); ++i) {
        _Polygon2DContour* contour = polygon.loops.get(i);
        for (long int j = 0; j < contour->vertices.size(); ++j) {
            const Vertex2D& vertex = contour->vertices.get(j);
            minX = minValue(minX, vertex.x);
            minY = minValue(minY, vertex.y);
            maxX = maxValue(maxX, vertex.x);
            maxY = maxValue(maxY, vertex.y);
        }
    }

    const double polygonWidth = maxX - minX;
    const double polygonHeight = maxY - minY;
    const double usableWidth =
        model.zoneWidth - 1.0 - 2.0 * DEFAULT_IMAGE_MARGIN;
    const double usableHeight =
        model.zoneHeight - 1.0 - 2.0 * DEFAULT_IMAGE_MARGIN;
    const double scale =
        (polygonWidth < EPSILON || polygonHeight < EPSILON) ? 1.0 :
        minValue(usableWidth / polygonWidth, usableHeight / polygonHeight);
    const double scaledWidth = polygonWidth * scale;
    const double scaledHeight = polygonHeight * scale;

    RenderTransform transform;
    transform.minX = minX;
    transform.minY = minY;
    transform.scale = scale;
    transform.offsetX = DEFAULT_IMAGE_MARGIN + (usableWidth - scaledWidth) / 2.0;
    transform.offsetY = DEFAULT_IMAGE_MARGIN + (usableHeight - scaledHeight) / 2.0;
    return transform;
}

void projectPolygon(const Polygon2D& sourcePolygon, double minX, double minY,
    double scale, double offsetX, double offsetY, Polygon2D& projectedPolygon)
{
    clearPolygonLoops(projectedPolygon);

    for (long int i = 0; i < sourcePolygon.loops.size(); ++i) {
        _Polygon2DContour* contour = sourcePolygon.loops.get(i);
        projectedPolygon.nextLoop();
        for (long int j = 0; j < contour->vertices.size(); ++j) {
            const Vertex2D& vertex = contour->vertices.get(j);
            const double projectedX = offsetX + (vertex.x - minX) * scale;
            const double projectedY = offsetY + (vertex.y - minY) * scale;
            projectedPolygon.addVertex(projectedX, projectedY, 0.2, 0.6, 1.0);
        }
    }
}

void renderSmoothFilledPolygon(RGBImageUncompressed& image,
    const PolygonModel& model, double minX, double minY, double scale,
    double offsetX, double offsetY, const RGBPixel& borderColor)
{
    Polygon2D projectedPolygon;
    projectPolygon(*model.polygon2D, minX, minY, scale, offsetX, offsetY,
        projectedPolygon);

>>>>>>> Stashed changes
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
<<<<<<< Updated upstream
=======

    Rasterizer2D::drawPolygon(&image, projectedPolygon, borderColor);
}

void renderPolygonBorder(RGBImageUncompressed& image, const PolygonModel& model,
    double minX, double minY, double scale, double offsetX, double offsetY,
    const RGBPixel& borderColor)
{
    Polygon2D projectedPolygon;
    projectPolygon(*model.polygon2D, minX, minY, scale, offsetX, offsetY,
        projectedPolygon);
    Rasterizer2D::drawPolygon(&image, projectedPolygon, borderColor);
}

ArrayList<Vertex2D> flattenVertices(const Polygon2D& polygon)
{
    ArrayList<Vertex2D> vertices;
    for (long int i = 0; i < polygon.loops.size(); ++i) {
        _Polygon2DContour* contour = polygon.loops.get(i);
        for (long int j = 0; j < contour->vertices.size(); ++j) {
            vertices.add(contour->vertices.get(j));
        }
    }
    return vertices;
>>>>>>> Stashed changes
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
<<<<<<< Updated upstream
    if (!options.getOutputDirectory().isEmpty()) {
        createDirectory(options.getOutputDirectory());
=======
    const int palette[][3] = {
        {210, 90, 90},
        {90, 200, 90},
        {90, 90, 220},
        {210, 200, 80},
        {80, 200, 200},
        {200, 80, 200},
        {200, 140, 60},
        {140, 80, 200},
    };
    const ArrayList<Vertex2D> polygonVertices = flattenVertices(*model.polygon2D);

    RGBPixel edgeColor;
    edgeColor.r = ((char)(255));
    edgeColor.g = ((char)(255));
    edgeColor.b = ((char)(255));

    RGBPixel fillColor;

    for (int i = 0; i < triangleCount; ++i) {
        const MonotoneDecompositionTriangulator::Triangle triangle = triangles.get(i);
        if (!isValidTriangleIndex(triangle, polygonVertices.size())) {
            continue;
        }

        const Vertex2D& vertexA = polygonVertices.get(triangle.get(0));
        const Vertex2D& vertexB = polygonVertices.get(triangle.get(1));
        const Vertex2D& vertexC = polygonVertices.get(triangle.get(2));

        const int ax = projectCoordinate(vertexA.x, minX, scale, offsetX);
        const int ay = projectCoordinate(vertexA.y, minY, scale, offsetY);
        const int bx = projectCoordinate(vertexB.x, minX, scale, offsetX);
        const int by = projectCoordinate(vertexB.y, minY, scale, offsetY);
        const int cx = projectCoordinate(vertexC.x, minX, scale, offsetX);
        const int cy = projectCoordinate(vertexC.y, minY, scale, offsetY);

        const int* paletteEntry = palette[i % (sizeof(palette) / sizeof(palette[0]))];
        fillColor.r = ((char)(paletteEntry[0]));
        fillColor.g = ((char)(paletteEntry[1]));
        fillColor.b = ((char)(paletteEntry[2]));

        fillTriangle(image, ax, ay, bx, by, cx, cy, fillColor);
        Rasterizer2D::drawLine(&image, ax, ay, bx, by, edgeColor);
        Rasterizer2D::drawLine(&image, bx, by, cx, cy, edgeColor);
        Rasterizer2D::drawLine(&image, cx, cy, ax, ay, edgeColor);
>>>>>>> Stashed changes
    }

    Polygon2D inputPolygon;
    PolygonReader::read(options.getInputFileName(), inputPolygon);
    const PolygonModel model = options.toPolygonModel(inputPolygon);

    const PolygonTriangulation triangulation = computeTriangulation(inputPolygon, options);
    TriangulationPrinter::printAddedVertices(triangulation);
    TriangulationPrinter::printTriangles(triangulation);
    TriangulationPrinter::printQuality(triangulation, options.getAlgorithmName());

<<<<<<< Updated upstream
    RGBImageUncompressed image;
    TriangulationImageRenderer::render(model, triangulation, image);
    ImageExporter::exportImage(image, model.getOutputFileName());
=======
void exportImage(RGBImageUncompressed& image, const String& outputFileName)
{
    if (!ImagePersistence::exportPPM(File(outputFileName.c_str()), &image)) {
        fail("exportImage", String("failed writing PPM file: ").concat(outputFileName));
    }
    printf("Image written to: %s\n", outputFileName.c_str());
>>>>>>> Stashed changes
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
