#include "vsdk/toolkit/common/commandLineOptions/CommandLineParser.h"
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

RaytracingOfflineOptions::RaytracingOfflineOptions():
    CommandLineOptionGroup("raytracing", "Raytracing options"),
    output("output", "Image file to write (.png, .ppm or .jpg); a .png name is written as .ppm when PNG export is "
        "not available.", DEFAULT_OUTPUT_FILE_NAME),
    save("save", "Write the image file (--no-save only renders).", true, true),
    parallel("parallel", "Render the tiles in parallel.", false, false),
    meshAcceleration("mesh-acceleration", "METHOD", "Ray acceleration of the triangle meshes.",
        MESH_ACCELERATION_METHODS, MESH_ACCELERATION_METHOD_COUNT, 1),
    statistics("statistics", "Count the rays and the work of the acceleration structures, and print a summary.",
        false, false),
    indirectIllumination("indirect-illumination", "SCHEME", "Indirect illumination added to the direct lights.",
        INDIRECT_ILLUMINATION_MODELS, INDIRECT_ILLUMINATION_MODEL_CHOICE_COUNT, 1),
    reference("reference", "Image to compare the result with, pixel by pixel; the program ends with code 2 when "
        "they differ.", ""),
    sceneFile(DEFAULT_SCENE_FILE)
{
    output.setShortName('o');
    addOption(output);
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
