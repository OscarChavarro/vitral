#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineParser.h"
#include "RaytracingOfflineOptions.h"

#ifdef __TURBOC__
// The DOS package is the 8.3-normalized tree under C:\\VITRAL.
const char *const RaytracingOfflineOptions::DEFAULT_SCENE_FILE = "../../../../ETC/GEOMETRY/MITSCENE/BALLS.RAY";
#else
const char *const RaytracingOfflineOptions::DEFAULT_SCENE_FILE = "../../../../etc/geometry/mitscenes/balls.ray";
#endif
const char *const RaytracingOfflineOptions::DEFAULT_OUTPUT_FILE_NAME = "./output.png";

// Values are the codes of TriangleMeshAccelerationMethodUtil::fromCode, names those of its name()
const CommandLineChoice RaytracingOfflineOptions::MESH_ACCELERATION_METHODS[] = {
    CommandLineChoice("bruteforce", 0, "No acceleration structure: every triangle is tested"),
    CommandLineChoice("wald2007", 1, "Binned SAH bounding volume hierarchy"),
    CommandLineChoice("voxel", 2, "Uniform grid (RenderPark's voxel grid)")
};

// Values are the bits of IndirectIlluminationModelUtil, names those of its name()
const CommandLineChoice RaytracingOfflineOptions::INDIRECT_ILLUMINATION_MODELS[] = {
    CommandLineChoice("constantAmbient", 1, "Ambient coefficient of the material times the ambient lights"),
    CommandLineChoice("none", 0, "No indirect illumination: only the direct lights")
};

RaytracingOfflineOptions::RaytracingOfflineOptions():
    CommandLineOptionGroup("raytracing", "Raytracing options"),
    output("output", "Image file to write (.png, .ppm or .jpg); a .png name is written as .ppm when PNG export is "
        "not available.", DEFAULT_OUTPUT_FILE_NAME),
    // turboc runs on less powerful machines, usually with a single thread, so
    // the scene viewport is replaced by a small resolution unless requested
    width("width", "N", "Width of the image in pixels; 0 takes the viewport of the scene file.", 320),
    height("height", "N", "Height of the image in pixels; 0 takes the viewport of the scene file.", 240),
    save("save", "Write the image file (--no-save only renders).", TRUE, TRUE),
    parallel("parallel", "Render the tiles in parallel.", FALSE, FALSE),
    meshAcceleration("mesh-acceleration", "METHOD", "Ray acceleration of the triangle meshes.",
        MESH_ACCELERATION_METHODS, MESH_ACCELERATION_METHOD_COUNT, 1),
    statistics("statistics", "Count the rays and the work of the acceleration structures, and print a summary.",
        FALSE, FALSE),
    indirectIllumination("indirect-illumination", "SCHEME", "Indirect illumination added to the direct lights.",
        INDIRECT_ILLUMINATION_MODELS, INDIRECT_ILLUMINATION_MODEL_CHOICE_COUNT, 1),
    reference("reference", "Image to compare the result with, pixel by pixel; the program ends with code 2 when "
        "they differ.", ""),
    sceneFile(DEFAULT_SCENE_FILE)
{
    output.setShortName('o');
    width.setMinimum(0);
    height.setMinimum(0);
    addOption(output);
    addOption(width);
    addOption(height);
    addOption(save);
    addOption(parallel);
    addOption(meshAcceleration);
    addOption(statistics);
    addOption(indirectIllumination);
    addOption(reference);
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

const String &
RaytracingOfflineOptions::getSceneFile() const {
    return sceneFile;
}

const String &
RaytracingOfflineOptions::getOutputFile() const {
    return output.getValue();
}

BOOLEAN
RaytracingOfflineOptions::shouldSave() const {
    return save.getValue();
}

BOOLEAN
RaytracingOfflineOptions::shouldUseParallelExecutor() const {
    return parallel.getValue();
}

BOOLEAN
RaytracingOfflineOptions::shouldPrintStatistics() const {
    return statistics.getValue();
}

BOOLEAN
RaytracingOfflineOptions::shouldUseSceneResolution() const {
    return width.getValue() <= 0 || height.getValue() <= 0;
}

int
RaytracingOfflineOptions::getXResolution() const {
    return width.getValue();
}

int
RaytracingOfflineOptions::getYResolution() const {
    return height.getValue();
}

TriangleMeshAccelerationMethod::Value
RaytracingOfflineOptions::getMeshAccelerationMethod() const {
    return TriangleMeshAccelerationMethodUtil::fromCode(meshAcceleration.getValue());
}

int
RaytracingOfflineOptions::getIndirectIlluminationModels() const {
    return indirectIllumination.getValue();
}

const String &
RaytracingOfflineOptions::getReferenceFile() const {
    return reference.getValue();
}
