#include "vsdk/toolkit/common/commandLineOptions/CommandLineParser.h"
#include "OfflineRasterizationOptions.h"

const char *const OfflineRasterizationOptions::DEFAULT_SCENE_FILE = "../../../../etc/geometry/mitscenes/balls.ray";
const char *const OfflineRasterizationOptions::DEFAULT_OUTPUT_FILE_NAME = "./output.png";

// Values are the bits of IndirectIlluminationModelUtil, names those of its name()
const CommandLineChoice OfflineRasterizationOptions::INDIRECT_ILLUMINATION_MODELS[] = {
    {"constantAmbient", 1, "Ambient coefficient of the material times the ambient lights"},
    {"none", 0, "No indirect illumination: only the direct lights"}
};

OfflineRasterizationOptions::OfflineRasterizationOptions():
    CommandLineOptionGroup("rasterization", "Rasterization options"),
    output("output", "Image file to write (.png, .ppm or .jpg).", DEFAULT_OUTPUT_FILE_NAME),
    save("save", "Write the image file (--no-save only renders).", true, true),
    indirectIllumination("indirect-illumination", "SCHEME", "Indirect illumination added to the direct lights.",
        INDIRECT_ILLUMINATION_MODELS, INDIRECT_ILLUMINATION_MODEL_CHOICE_COUNT, 1),
    reference("reference", "Image to compare the result with, pixel by pixel; the program ends with code 2 when "
        "they differ.", ""),
    tolerance("tolerance", "LEVELS", "Largest difference of a color channel (0 to 255) that the comparison with "
        "--reference accepts.", 0),
    toleratedPixels("tolerated-pixels", "COUNT", "Pixels that may differ by more than --tolerance and still "
        "pass the comparison with --reference.", 0),
    sceneFile(DEFAULT_SCENE_FILE)
{
    output.setShortName('o');
    tolerance.setRange(0, 255);
    toleratedPixels.setMinimum(0);
    addOption(output);
    addOption(save);
    addOption(indirectIllumination);
    addOption(reference);
    addOption(tolerance);
    addOption(toleratedPixels);
}

void
OfflineRasterizationOptions::configure(CommandLineParser &parser) {
    parser.setDescription("Renders the MIT scene SCENE.ray (by default etc/geometry/mitscenes/balls.ray) with the "
        "VITRAL OpenGL 4 renderers into an offscreen framebuffer, without showing a window: the same shaders "
        "and illumination as the interactive programs, without the shadows and reflections of the raytracer.");
    parser.setOperandCount(0, 1);
    parser.enablePrintConfiguration();
    parser.addGroup(*this);
}

void
OfflineRasterizationOptions::takeOperands(const CommandLineParseResult &result) {
    if ( result.getOperandCount() > 0 ) {
        sceneFile = result.getOperand(0);
    }
}

const java::String &
OfflineRasterizationOptions::getSceneFile() const {
    return sceneFile;
}

const java::String &
OfflineRasterizationOptions::getOutputFile() const {
    return output.getValue();
}

bool
OfflineRasterizationOptions::shouldSave() const {
    return save.getValue();
}

int
OfflineRasterizationOptions::getIndirectIlluminationModels() const {
    return indirectIllumination.getValue();
}

const java::String &
OfflineRasterizationOptions::getReferenceFile() const {
    return reference.getValue();
}

int
OfflineRasterizationOptions::getTolerance() const {
    return tolerance.getValue();
}

int
OfflineRasterizationOptions::getToleratedPixels() const {
    return toleratedPixels.getValue();
}
