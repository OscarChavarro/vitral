#include "vsdk/toolkit/environment/scene/csg/CsgRegionGrid.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineParser.h"
#include "vsdk/toolkit/render/raymarching/SurfaceOctree.h"
#include "RaytracingOfflineOptions.h"

const char *const RaytracingOfflineOptions::DEFAULT_SCENE_FILE = "../../../../etc/geometry/mitscenes/balls.ray";
const char *const RaytracingOfflineOptions::DEFAULT_OUTPUT_FILE_NAME = "./output.png";

// Values are the codes of TriangleMeshAccelerationMethodUtil::fromCode, names those of its name()
const CommandLineChoice RaytracingOfflineOptions::MESH_ACCELERATION_METHODS[] = {
    {"bruteforce", 0, "No acceleration structure: every triangle is tested"},
    {"wald2007", 1, "Binned SAH bounding volume hierarchy"},
    {"voxel", 2, "Uniform grid (RenderPark's voxel grid)"}
};

// Values are the bits of IndirectIlluminationModelUtil, names those of its name()
const CommandLineChoice RaytracingOfflineOptions::INDIRECT_ILLUMINATION_MODELS[] = {
    {"constantAmbient", 1, "Ambient coefficient of the material times the ambient lights"},
    {"none", 0, "No indirect illumination: only the direct lights"}
};

// Values are 0 for raytracing, or 1 + the code of a RaymarchingMethod
const CommandLineChoice RaytracingOfflineOptions::RAYMARCHING_METHODS[] = {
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

RaytracingOfflineOptions::RaytracingOfflineOptions():
    CommandLineOptionGroup("raytracing", "Raytracing options"),
    output("output", "Image file to write (.png, .ppm or .jpg); a .png name is written as .ppm when PNG export is "
        "not available.", DEFAULT_OUTPUT_FILE_NAME),
    save("save", "Write the image file (--no-save only renders).", true, true),
    parallel("parallel", "Render the tiles in parallel.", false, false),
    threads("threads", "N", "Threads of --parallel (0: one per processor).", 0),
    meshAcceleration("mesh-acceleration", "METHOD", "Ray acceleration of the triangle meshes.",
        MESH_ACCELERATION_METHODS, MESH_ACCELERATION_METHOD_COUNT, 1),
    statistics("statistics", "Count the rays and the work of the acceleration structures, and print a summary.",
        false, false),
    indirectIllumination("indirect-illumination", "SCHEME", "Indirect illumination added to the direct lights.",
        INDIRECT_ILLUMINATION_MODELS, INDIRECT_ILLUMINATION_MODEL_CHOICE_COUNT, 1),
    reference("reference", "Image to compare the result with, pixel by pixel; the program ends with code 2 when "
        "they differ.", ""),
    secondaryRays("secondary-rays", "Trace shadows, reflections and refractions.",
        true, true),
    shadows("shadows", "Trace shadows, when there are secondary rays.", true, true),
    reflection("reflection", "Trace reflections, when there are secondary rays.", true, true),
    refraction("refraction", "Trace refractions, when there are secondary rays.", true, true),
    raymarching("raymarching", "METHOD", "Find the bodies by advancing along the rays with their signed distances. "
        "The bodies without a distance are not drawn, and are listed.", RAYMARCHING_METHODS, RAYMARCHING_METHOD_COUNT,
        0),
    raymarchingStep("raymarching-step", "SIZE", "Size of the steps of fixed-step, in world units (0: from the size of "
        "the smallest body).", 0),
    raymarchingSteps("raymarching-max-steps", "N", "Steps after which a ray abandons a body.",
        RaymarchingConfiguration::DEFAULT_MAXIMUM_STEPS),
    raymarchingClarity("raymarching-clarity", "ALPHA", "Tolerance of unbounding-spheres and enhanced-sphere-tracing "
        "at a distance of 1 from the eye (0: a tenth and a half of a pixel).", 0),
    raymarchingClarityExponent("raymarching-clarity-exponent", "DELTA", "Exponent of the distance to the eye in that "
        "tolerance: 0 is constant, 1 linear, 2 quadratic.", 1),
    raymarchingPruning("raymarching-pruning", "N", "Initial subdivisions of the box of each body, to discard empty "
        "space in guaranteed-intersections and interval-arithmetic. The image does not depend on it.",
        RaymarchingConfiguration::DEFAULT_PRUNING_LEVELS),
    raymarchingPrecision("raymarching-precision", "EPSILON", "Distance to a surface that is a hit in sphere-tracing, "
        "planar-sphere-tracing and segment-tracing, "
        "at a distance of 1 from the eye.", RaymarchingConfiguration::DEFAULT_PRECISION),
    raymarchingConvexity("raymarching-convexity", "Make longer steps towards convex solids in sphere-tracing, "
        "enhanced-sphere-tracing, planar-sphere-tracing and segment-tracing; the last three also find their exits from "
        "outside. Only the image of enhanced-sphere-tracing depends on it.", true, true),
    raymarchingRelaxation("raymarching-relaxation", "OMEGA", "Size of the steps of enhanced-sphere-tracing, relative "
        "to the distance (1: no relaxation).", RaymarchingConfiguration::DEFAULT_RELAXATION),
    raymarchingPlanarRelaxation("raymarching-planar-relaxation", "OMEGA", "Part of the next distance that "
        "planar-sphere-tracing adds to a step (0: none).", RaymarchingConfiguration::DEFAULT_PLANAR_RELAXATION),
    raymarchingAmplification("raymarching-amplification", "KAPPA", "Length of the next segment of segment-tracing, "
        "relative to the last step.", RaymarchingConfiguration::DEFAULT_AMPLIFICATION),
    raymarchingRegions("raymarching-regions", "N", "Levels of the grid that simplifies the constructive solids by "
        "regions: 4, 16 or 64 cells in the longest side of each one (0: no grid).", 0),
    sceneFile(DEFAULT_SCENE_FILE)
{
    output.setShortName('o');
    addOption(output);
    addOption(save);
    threads.setMinimum(0);
    addOption(parallel);
    addOption(threads);
    addOption(meshAcceleration);
    addOption(statistics);
    addOption(indirectIllumination);
    addOption(reference);
    raymarchingStep.setMinimum(0);
    raymarchingSteps.setMinimum(1);
    addOption(secondaryRays);
    addOption(shadows);
    addOption(reflection);
    addOption(refraction);
    addOption(raymarching);
    addOption(raymarchingStep);
    addOption(raymarchingSteps);
    raymarchingClarity.setMinimum(0);
    raymarchingClarityExponent.setMinimum(0);
    addOption(raymarchingClarity);
    addOption(raymarchingClarityExponent);
    raymarchingPruning.setRange(0, SurfaceOctree::MAXIMUM_INITIAL_LEVELS);
    addOption(raymarchingPruning);
    raymarchingPrecision.setMinimum(0);
    addOption(raymarchingPrecision);
    addOption(raymarchingConvexity);
    raymarchingRelaxation.setRange(1, 1.99);
    addOption(raymarchingRelaxation);
    raymarchingPlanarRelaxation.setRange(0, 1);
    addOption(raymarchingPlanarRelaxation);
    raymarchingAmplification.setMinimum(1.01);
    addOption(raymarchingAmplification);
    raymarchingRegions.setRange(0, CsgRegionGrid::MAXIMUM_LEVELS);
    addOption(raymarchingRegions);
}

void
RaytracingOfflineOptions::configure(CommandLineParser &parser) {
    parser.setDescription("Renders the MIT scene SCENE.ray (by default etc/geometry/mitscenes/balls.ray) with the "
        "VITRAL raytracer, without a window.");
    parser.setOperandCount(0, 1);
    parser.enablePrintConfiguration();
    parser.addGroup(*this);
}

void
RaytracingOfflineOptions::takeOperands(const CommandLineParseResult &result) {
    if ( result.getOperandCount() > 0 ) {
        sceneFile = result.getOperand(0);
    }
}

const java::String &
RaytracingOfflineOptions::getSceneFile() const {
    return sceneFile;
}

const java::String &
RaytracingOfflineOptions::getOutputFile() const {
    return output.getValue();
}

bool
RaytracingOfflineOptions::shouldSave() const {
    return save.getValue();
}

bool
RaytracingOfflineOptions::shouldUseParallelExecutor() const {
    return parallel.getValue();
}

int
RaytracingOfflineOptions::getThreadCount() const {
    return threads.getValue();
}

bool
RaytracingOfflineOptions::shouldPrintStatistics() const {
    return statistics.getValue();
}

TriangleMeshAccelerationMethod
RaytracingOfflineOptions::getMeshAccelerationMethod() const {
    return TriangleMeshAccelerationMethodUtil::fromCode(meshAcceleration.getValue());
}

int
RaytracingOfflineOptions::getIndirectIlluminationModels() const {
    return indirectIllumination.getValue();
}

const java::String &
RaytracingOfflineOptions::getReferenceFile() const {
    return reference.getValue();
}

bool
RaytracingOfflineOptions::shouldTraceShadows() const {
    return secondaryRays.getValue() && shadows.getValue();
}

bool
RaytracingOfflineOptions::shouldTraceReflection() const {
    return secondaryRays.getValue() && reflection.getValue();
}

bool
RaytracingOfflineOptions::shouldTraceRefraction() const {
    return secondaryRays.getValue() && refraction.getValue();
}

bool
RaytracingOfflineOptions::shouldRaymarch() const {
    return raymarching.getValue() != 0;
}

RaymarchingConfiguration
RaytracingOfflineOptions::getRaymarchingConfiguration() const {
    RaymarchingConfiguration configuration;
    if ( shouldRaymarch() ) {
        configuration.setMethod(static_cast<RaymarchingMethod>(raymarching.getValue() - 1));
    }
    configuration.setStepSize(raymarchingStep.getValue());
    configuration.setMaximumSteps(raymarchingSteps.getValue());
    configuration.setClarityProportion(raymarchingClarity.getValue());
    configuration.setClarityExponent(raymarchingClarityExponent.getValue());
    configuration.setPruningLevels(raymarchingPruning.getValue());
    configuration.setPrecision(raymarchingPrecision.getValue());
    configuration.setConvexityUsed(raymarchingConvexity.getValue());
    configuration.setRelaxation(raymarchingRelaxation.getValue());
    configuration.setPlanarRelaxation(raymarchingPlanarRelaxation.getValue());
    configuration.setAmplification(raymarchingAmplification.getValue());
    configuration.setRegionLevels(raymarchingRegions.getValue());
    return configuration;
}
