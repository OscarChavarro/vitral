#include "options/VulkanWhittedRaytracerOptions.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/scene/csg/CsgRegionGrid.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineParseResult.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineParser.h"

const char *const VulkanWhittedRaytracerOptions::DEFAULT_OUTPUT_FILE =
    "./output/screenshot.ppm";

const CommandLineChoice VulkanWhittedRaytracerOptions::METHODS[] = {
    {"auto", RaytracingMethod::AUTO, "rtx when a device offers it, gpu-compute otherwise"},
    {"rtx", RaytracingMethod::RTX, "Hardware ray tracing"},
    {"gpu-compute", RaytracingMethod::GPU_COMPUTE, "Compute shaders over a software hierarchy"}
};

// Those of RaytracingOfflineExample: 0, or 1 + the code of a RaymarchingMethod
const CommandLineChoice VulkanWhittedRaytracerOptions::RAYMARCHING_METHODS[] = {
    {"off", 0, "Raytracing: each body solves its intersections"},
    {"fixed-step", 1, "Steps of constant size (Perlin and Hoffert, 1989)"},
    {"unbounding-spheres", 2, "Steps of the size of the distance (Hart, Sandin and Kauffman, 1989)"},
    {"guaranteed-intersections", 3, "Segments with one crossing, by Lipschitz constants (Kalra and Barr, 1989)"},
    {"interval-arithmetic", 4, "Segments with one crossing, by interval arithmetic (Mitchell, 1990)"},
    {"sphere-tracing", 5, "Steps of the size of the distance, up to a precision (Hart, 1996)"},
    {"enhanced-sphere-tracing", 6, "Longer steps that are checked, up to the size of a pixel (Keinert et al., 2014)"},
    {"planar-sphere-tracing", 7, "The best steps towards a plane, up to a precision (Balint and Valasek, 2018)"},
    {"segment-tracing", 8, "Steps by the slope of the field in the next segment (Galin et al., 2020)"},
    {"analytic-voxels", 9, "As segment-tracing, with the voxels solved in their cells (Hansson et al., 2022)"}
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
        "polygons, not by their own surfaces.", false, false),
    raymarching("raymarching", "METHOD", "Scene files: find the bodies by advancing along the rays with their "
        "signed distances, in compute shaders. The bodies without a distance are not drawn, and are listed.",
        RAYMARCHING_METHODS, RAYMARCHING_METHOD_COUNT, 0),
    raymarchingRegions("raymarching-regions", "N", "Levels of the grid that simplifies the constructive solids by "
        "regions, with --raymarching: 4, 16 or 64 cells in the longest side of each one (0: no grid).", 0)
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
    addOption(raymarching);
    raymarchingRegions.setRange(0, CsgRegionGrid::MAXIMUM_LEVELS);
    addOption(raymarchingRegions);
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

bool
VulkanWhittedRaytracerOptions::shouldRaymarch() const
{
    return raymarching.getValue() != 0;
}

RaymarchingMethod
VulkanWhittedRaytracerOptions::getRaymarchingMethod() const
{
    return static_cast<RaymarchingMethod>(raymarching.getValue() - 1);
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

int
VulkanWhittedRaytracerOptions::getRaymarchingRegions() const
{
    return raymarchingRegions.getValue();
}
