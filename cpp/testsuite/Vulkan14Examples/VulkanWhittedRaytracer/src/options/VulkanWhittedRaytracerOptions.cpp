#include "options/VulkanWhittedRaytracerOptions.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineParseResult.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineParser.h"

const char *const VulkanWhittedRaytracerOptions::DEFAULT_OUTPUT_FILE =
    "./output/screenshot.ppm";

const CommandLineChoice VulkanWhittedRaytracerOptions::METHODS[] = {
    {"auto", RaytracingMethod::AUTO, "rtx when a device offers it, gpu-compute otherwise"},
    {"rtx", RaytracingMethod::RTX, "Hardware ray tracing"},
    {"gpu-compute", RaytracingMethod::GPU_COMPUTE, "Compute shaders over a software hierarchy"}
};

VulkanWhittedRaytracerOptions::VulkanWhittedRaytracerOptions():
    CommandLineOptionGroup("vulkanWhittedRaytracer", "Raytracer options"),
    offline("offline", "Render one frame without a window, save it and exit.", false, false),
    method("method", "METHOD", "Ray tracing backend on the GPU.", METHODS, METHOD_COUNT,
        RaytracingMethod::AUTO),
    parametric("parametric", "Start in the parametric mode: spheres and an infinite plane by "
        "explicit intersections in compute shaders, not as meshes (key P toggles it).", false, false),
    parametricTile("parametric-tile", "N", "Parametric mode: trace the image in tiles of N x N "
        "pixels, one after another (0: the whole image at once).", DEFAULT_PARAMETRIC_TILE_SIZE),
    bounces("bounces", "N", "Depth of the secondary rays (keys 1 and 2).", DEFAULT_BOUNCES),
    timing("timing", "N", "Offline: after saving the image, time the trace of N frames on the GPU "
        "and print it.", 0),
    output("output", "Image file to write (.ppm, .png or .jpg).", DEFAULT_OUTPUT_FILE),
    statistics("statistics", "Count the traversal work on the GPU (gpu-compute) and print it: the "
        "last frame offline, on exit otherwise.", false, false),
    compare("compare", "Scene files: write to this folder the images of the GPU, of the CPU and "
        "their difference, and print how much they differ.", ""),
    doublePrecision("double-precision", "Scene files: compute in double precision, as the CPU "
        "does.", false, false),
    polygonal("polygonal", "Scene files: trace the solids that can be exported as polygons as those "
        "polygons, not by their own surfaces.", false, false)
{
    output.setShortName('o');
    parametricTile.setMinimum(0);
    bounces.setMinimum(0);
    timing.setMinimum(0);
    addOption(offline);
    addOption(method);
    addOption(parametric);
    addOption(parametricTile);
    addOption(bounces);
    addOption(timing);
    addOption(output);
    addOption(statistics);
    addOption(compare);
    addOption(doublePrecision);
    addOption(polygonal);
}

void
VulkanWhittedRaytracerOptions::configure(CommandLineParser &parser)
{
    parser.setDescription("Whitted raytracer on the GPU with Vulkan 1.4. Without scene files it "
        "shows its own animated scene; with them it renders each one without a window, with the "
        "geometry and the illumination of the raytracer of the CPU.");
    parser.setOperandCount(0, MAXIMUM_SCENES);
    parser.enablePrintConfiguration();
    parser.addGroup(*this);
}

void
VulkanWhittedRaytracerOptions::takeOperands(const CommandLineParseResult &result)
{
    for (int i = 0; i < result.getOperandCount(); i++) {
        sceneFiles.add(result.getOperand(i));
    }
}

const java::ArrayList<java::String> &
VulkanWhittedRaytracerOptions::getSceneFiles() const
{
    return sceneFiles;
}

const java::String &
VulkanWhittedRaytracerOptions::getComparisonDirectory() const
{
    return compare.getValue();
}

bool
VulkanWhittedRaytracerOptions::isDoublePrecision() const
{
    return doublePrecision.getValue();
}

bool
VulkanWhittedRaytracerOptions::isOffline() const
{
    return offline.getValue();
}

bool
VulkanWhittedRaytracerOptions::shouldPrintStatistics() const
{
    return statistics.getValue();
}

bool
VulkanWhittedRaytracerOptions::isParametric() const
{
    return parametric.getValue();
}

int
VulkanWhittedRaytracerOptions::getTimingFrames() const
{
    return timing.getValue();
}

int
VulkanWhittedRaytracerOptions::getBounces() const
{
    return bounces.getValue();
}

int
VulkanWhittedRaytracerOptions::getParametricTileSize() const
{
    return parametricTile.getValue();
}

bool
VulkanWhittedRaytracerOptions::isPolygonal() const
{
    return polygonal.getValue();
}

RaytracingMethod::Value
VulkanWhittedRaytracerOptions::getMethod() const
{
    return static_cast<RaytracingMethod::Value>(method.getValue());
}

const java::String &
VulkanWhittedRaytracerOptions::getOutputFile() const
{
    return output.getValue();
}
