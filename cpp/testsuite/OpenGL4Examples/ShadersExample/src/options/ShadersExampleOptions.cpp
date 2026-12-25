#include "java/lang/String.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineParser.h"
#include "vsdk/toolkit/environment/material/RendererConfiguration.h"
#include "ShadersExampleOptions.h"

const CommandLineChoice ShadersExampleOptions::METHODS[] = {
    {"opengl", (int)ShaderOperationMode::OPENGL_4_1, "OpenGL 4.1 shaders"},
    {"software", (int)ShaderOperationMode::SOFTWARE, "Software raycaster (CPU)"}
};

// The values are RendererConfiguration::SHADING_TYPE_*
const CommandLineChoice ShadersExampleOptions::SHADING_TYPES[] = {
    {"constant", RendererConfiguration::SHADING_TYPE_NOLIGHT, "No lighting: the plain color"},
    {"flat", RendererConfiguration::SHADING_TYPE_FLAT, "One color per face"},
    {"gouraud", RendererConfiguration::SHADING_TYPE_GOURAUD, "Colors interpolated from the vertices"},
    {"phong", RendererConfiguration::SHADING_TYPE_PHONG, "Normals interpolated, lit per pixel"},
    {"cook-torrance", RendererConfiguration::SHADING_TYPE_COOK_TERRANCE, "Cook-Torrance microfacet model"}
};

const CommandLineChoice ShadersExampleOptions::TEXTURE_FILTERS[] = {
    {"linear", (int)TextureFilterOption::LINEAR, "Bilinear filtering"},
    {"nearest", (int)TextureFilterOption::NEAREST, "Nearest texel"}
};

const CommandLineChoice ShadersExampleOptions::FEATURES[] = {
    {"texture", (int)Feature::TEXTURE, "Texture map of the sphere"},
    {"bump-map", (int)Feature::BUMP_MAP, "Bump map of the sphere"}
};

// The names are those of ShadersGeometryFixture::nameOf
const CommandLineChoice ShadersExampleOptions::SHAPES[] = {
    {"sphere", (int)ShadersGeometry::SPHERE, "Textured, bump mapped sphere"},
    {"quartic", (int)ShadersGeometry::QUARTIC, "Quartic surface"},
    {"blob", (int)ShadersGeometry::BLOB, "Blob (metaballs)"},
    {"heightfield", (int)ShadersGeometry::HEIGHT_FIELD, "Height field"},
    {"csg", (int)ShadersGeometry::CSG, "Constructive solid geometry"},
    {"patch", (int)ShadersGeometry::PATCH, "Parametric patch"}
};

const double ShadersExampleOptions::DEFAULT_CPU_TEXTURE_OFFSET_TEXELS = -0.5;

ShadersExampleOptions::ShadersExampleOptions():
    CommandLineOptionGroup("shaders", "Shaders example options"),
    offline("offline", "Render one image to the --output file, without a window, and exit.", false, false),
    output("output", "Image file written by --offline (.png).", nullptr),
    method("method", "METHOD", "Rendering method.", METHODS, METHOD_COUNT,
        (int)ShaderOperationMode::OPENGL_4_1),
    shape("shape", "SHAPE", "Geometry shown.", SHAPES, SHAPE_COUNT, (int)ShadersGeometry::SPHERE),
    rotation("rotation", "DEGREES", "Rotation of the geometry about the z axis.", 0.0),
    lightRotation("light-rotation", "DEGREES", "Rotation of the light about the view axis.", 0.0),
    with("with", "FEATURES", "Features to switch on (comma separated).", FEATURES, FEATURE_COUNT),
    without("without", "FEATURES", "Features to switch off (comma separated).", FEATURES, FEATURE_COUNT),
    shading("shading", "TYPE", "Shading model.", SHADING_TYPES, SHADING_TYPE_COUNT,
        RendererConfiguration::SHADING_TYPE_PHONG),
    textureFilter("texture-filter", "FILTER", "Filter of the OpenGL textures.", TEXTURE_FILTERS,
        TEXTURE_FILTER_COUNT, (int)TextureFilterOption::LINEAR),
    meridians("meridians", "N", "Meridians of the sphere mesh.", DEFAULT_MERIDIANS),
    parallels("parallels", "N", "Parallels of the sphere mesh.", DEFAULT_PARALLELS),
    cpuTextureOffsetU("cpu-texture-offset-u", "TEXELS", "Offset of the texture lookups of the software path along u.",
        DEFAULT_CPU_TEXTURE_OFFSET_TEXELS),
    cpuTextureOffsetV("cpu-texture-offset-v", "TEXELS", "Offset of the texture lookups of the software path along v.",
        DEFAULT_CPU_TEXTURE_OFFSET_TEXELS),
    hud("hud", "Show the heads-up display in the window (key h toggles it).", true, true),
    width("width", "N", "Width of the --offline image, in pixels.", DEFAULT_WIDTH),
    height("height", "N", "Height of the --offline image, in pixels.", DEFAULT_HEIGHT)
{
    meridians.setMinimum(MINIMUM_MERIDIANS);
    parallels.setMinimum(MINIMUM_PARALLELS);
    width.setMinimum(1);
    height.setMinimum(1);
    addOption(offline);
    addOption(output);
    addOption(method);
    addOption(shape);
    addOption(rotation);
    addOption(lightRotation);
    addOption(with);
    addOption(without);
    addOption(shading);
    addOption(textureFilter);
    addOption(meridians);
    addOption(parallels);
    addOption(cpuTextureOffsetU);
    addOption(cpuTextureOffsetV);
    addOption(hud);
    addOption(width);
    addOption(height);
}

void
ShadersExampleOptions::configure(CommandLineParser &parser) {
    parser.setDescription("Shows a textured, bump mapped sphere and other geometries with the OpenGL 4.1 shaders of "
        "VITRAL or its software raycaster; with --offline, renders one image to a file.");
    parser.enablePrintConfiguration();
    parser.addGroup(*this);
}

void
ShadersExampleOptions::checkCombinations(CommandLineParseResult &result) const {
    if ( result.getStatus() != CommandLineParseResult::OK ) {
        return;
    }
    bool wrong = false;
    if ( offline.getValue() && !output.isGiven() ) {
        result.getDiagnostics().addError("option '--offline' needs option '--output FILE'");
        wrong = true;
    }
    for ( int i = 0; i < FEATURE_COUNT; i++ ) {
        if ( with.containsValue(FEATURES[i].getValue()) && without.containsValue(FEATURES[i].getValue()) ) {
            result.getDiagnostics().addError(java::String("feature '") + FEATURES[i].getName() +
                "' given both in '--with' and in '--without'");
            wrong = true;
        }
    }
    if ( wrong ) {
        result.setStatus(CommandLineParseResult::ERROR_FOUND);
    }
}

bool
ShadersExampleOptions::isOffline() const {
    return offline.getValue();
}

const java::String &
ShadersExampleOptions::getOutputFile() const {
    return output.getValue();
}

bool
ShadersExampleOptions::isMethodGiven() const {
    return method.isGiven();
}

ShaderOperationMode
ShadersExampleOptions::getMethod() const {
    return (ShaderOperationMode)method.getValue();
}

bool
ShadersExampleOptions::isShapeGiven() const {
    return shape.isGiven();
}

ShadersGeometry
ShadersExampleOptions::getShape() const {
    return (ShadersGeometry)shape.getValue();
}

bool
ShadersExampleOptions::isRotationGiven() const {
    return rotation.isGiven();
}

double
ShadersExampleOptions::getRotationDegrees() const {
    return rotation.getValue();
}

bool
ShadersExampleOptions::isLightRotationGiven() const {
    return lightRotation.isGiven();
}

double
ShadersExampleOptions::getLightRotationDegrees() const {
    return lightRotation.getValue();
}

bool
ShadersExampleOptions::isFeatureGiven(Feature feature) const {
    return with.containsValue((int)feature) || without.containsValue((int)feature);
}

bool
ShadersExampleOptions::isFeatureEnabled(Feature feature) const {
    return with.containsValue((int)feature);
}

bool
ShadersExampleOptions::isShadingTypeGiven() const {
    return shading.isGiven();
}

int
ShadersExampleOptions::getShadingType() const {
    return shading.getValue();
}

bool
ShadersExampleOptions::isTextureFilterGiven() const {
    return textureFilter.isGiven();
}

ShadersExampleOptions::TextureFilterOption
ShadersExampleOptions::getTextureFilter() const {
    return (TextureFilterOption)textureFilter.getValue();
}

bool
ShadersExampleOptions::isMeridiansGiven() const {
    return meridians.isGiven();
}

int
ShadersExampleOptions::getMeridians() const {
    return meridians.getValue();
}

bool
ShadersExampleOptions::isParallelsGiven() const {
    return parallels.isGiven();
}

int
ShadersExampleOptions::getParallels() const {
    return parallels.getValue();
}

bool
ShadersExampleOptions::isCpuTextureOffsetGiven() const {
    return cpuTextureOffsetU.isGiven() || cpuTextureOffsetV.isGiven();
}

double
ShadersExampleOptions::getCpuTextureOffsetUTexels() const {
    return cpuTextureOffsetU.getValue();
}

double
ShadersExampleOptions::getCpuTextureOffsetVTexels() const {
    return cpuTextureOffsetV.getValue();
}

bool
ShadersExampleOptions::isHudShown() const {
    return hud.getValue();
}

int
ShadersExampleOptions::getWidth() const {
    return width.getValue();
}

int
ShadersExampleOptions::getHeight() const {
    return height.getValue();
}
