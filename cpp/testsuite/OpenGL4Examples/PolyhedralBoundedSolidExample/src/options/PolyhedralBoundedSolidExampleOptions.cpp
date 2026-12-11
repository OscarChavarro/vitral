#include "java/lang/String.h"
#include "options/PolyhedralBoundedSolidExampleOptions.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineParser.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/fixtures/CsgKurlanderBowlFixture.h"
#include "vsdk/toolkit/environment/material/RendererConfiguration.h"

// The names are those of SolidModelNamesUtil::name, in lower case words
const CommandLineChoice PolyhedralBoundedSolidExampleOptions::SOLID_MODELS[] = {
    {"mvfs-smev-sample", (int)SolidModelNames::MVFS_SMEV_SAMPLE, ""},
    {"box", (int)SolidModelNames::BOX, ""},
    {"holed-box", (int)SolidModelNames::HOLED_BOX, ""},
    {"hollow-box", (int)SolidModelNames::HOLLOW_BOX, ""},
    {"arc-sample", (int)SolidModelNames::ARC_SAMPLE, ""},
    {"circular-lamina", (int)SolidModelNames::CIRCULAR_LAMINA, ""},
    {"translational-sweep-extrude-face-planar-arc",
        (int)SolidModelNames::TRANSLATIONAL_SWEEP_EXTRUDE_FACE_PLANAR_ARC, ""},
    {"translational-sweep-extrude-face-planar-circular",
        (int)SolidModelNames::TRANSLATIONAL_SWEEP_EXTRUDE_FACE_PLANAR_CIRCULAR, ""},
    {"sphere", (int)SolidModelNames::SPHERE, ""},
    {"cone", (int)SolidModelNames::CONE, ""},
    {"cylinder", (int)SolidModelNames::CYLINDER, ""},
    {"csg-moon-block", (int)SolidModelNames::CSG_MOON_BLOCK, ""},
    {"csg-lamp-shell", (int)SolidModelNames::CSG_LAMP_SHELL, ""},
    {"arrow", (int)SolidModelNames::ARROW, ""},
    {"lamina-with-two-shells", (int)SolidModelNames::LAMINA_WITH_TWO_SHELLS, ""},
    {"lamina-with-hole", (int)SolidModelNames::LAMINA_WITH_HOLE, ""},
    {"font-block", (int)SolidModelNames::FONT_BLOCK, ""},
    {"glued-cylinders", (int)SolidModelNames::GLUED_CYLINDERS, ""},
    {"euler-operators-test", (int)SolidModelNames::EULER_OPERATORS_TEST, ""},
    {"rotational-sweep", (int)SolidModelNames::ROTATIONAL_SWEEP, ""},
    {"split-test-part-1", (int)SolidModelNames::SPLIT_TEST_PART_1, ""},
    {"split-test-part-2", (int)SolidModelNames::SPLIT_TEST_PART_2, ""},
    {"split-test-part-3", (int)SolidModelNames::SPLIT_TEST_PART_3, ""},
    {"csg-direct", (int)SolidModelNames::CSG_DIRECT, "Result of the CSG operation of --csg-sample"},
    {"csg-operand1-partial", (int)SolidModelNames::CSG_OPERAND1_PARTIAL, "First operand of --csg-sample, split"},
    {"csg-operand2-partial", (int)SolidModelNames::CSG_OPERAND2_PARTIAL, "Second operand of --csg-sample, split"},
    {"featured-object", (int)SolidModelNames::FEATURED_OBJECT, ""},
    {"import-or-featured-object", (int)SolidModelNames::IMPORT_OR_FEATURED_OBJECT, ""},
    {"step-import", (int)SolidModelNames::STEP_IMPORT, "etc/solids/kurlanderBowl.step"}
};

// The names are those of CsgSampleNamesUtil::name, in lower case words
const CommandLineChoice PolyhedralBoundedSolidExampleOptions::CSG_SAMPLES[] = {
    {"mant1986-2", (int)CsgSampleNames::MANT1986_2, ""},
    {"stacked-blocks", (int)CsgSampleNames::STACKED_BLOCKS, ""},
    {"moon-block", (int)CsgSampleNames::MOON_BLOCK, ""},
    {"cross-pair", (int)CsgSampleNames::CROSS_PAIR, ""},
    {"hollow-brick", (int)CsgSampleNames::HOLLOW_BRICK, ""},
    {"mant1988-6-13", (int)CsgSampleNames::MANT1988_6_13, ""},
    {"mant1988-15-1", (int)CsgSampleNames::MANT1988_15_1, ""},
    {"mant1988-3", (int)CsgSampleNames::MANT1988_3, ""},
    {"mant1988-15-2-holed", (int)CsgSampleNames::MANT1988_15_2_HOLED, ""},
    {"mant1988-15-2-limit-difference", (int)CsgSampleNames::MANT1988_15_2_LIMIT_DIFFERENCE, ""},
    {"mant1988-15-2-open-difference", (int)CsgSampleNames::MANT1988_15_2_OPEN_DIFFERENCE, ""},
    {"kurlander-bowl-single-motif", (int)CsgSampleNames::KURLANDER_BOWL_SINGLE_MOTIF,
        "One motif of the Kurlander bowl (--motif-index)"}
};

// The values are RendererConfiguration::SHADING_TYPE_*, the names those of ShadersExample
const CommandLineChoice PolyhedralBoundedSolidExampleOptions::SHADING_TYPES[] = {
    {"constant", RendererConfiguration::SHADING_TYPE_NOLIGHT, "No lighting: the plain color"},
    {"flat", RendererConfiguration::SHADING_TYPE_FLAT, "One color per face"},
    {"gouraud", RendererConfiguration::SHADING_TYPE_GOURAUD, "Colors interpolated from the vertices"},
    {"phong", RendererConfiguration::SHADING_TYPE_PHONG, "Normals interpolated, lit per pixel"},
    {"cook-torrance", RendererConfiguration::SHADING_TYPE_COOK_TERRANCE, "Cook-Torrance microfacet model"}
};

const CommandLineChoice PolyhedralBoundedSolidExampleOptions::APPEL_DISPLAY_MODES[] = {
    {"off", (int)AppelDisplayMode::OFF, "No hidden line drawing"},
    {"edges-visible-hidden", (int)AppelDisplayMode::EDGES_VISIBLE_HIDDEN, "Contour, visible and hidden lines"},
    {"edges-visible", (int)AppelDisplayMode::EDGES_VISIBLE, "Contour and visible lines"},
    {"edges-only", (int)AppelDisplayMode::EDGES_ONLY, "Contour lines only"}
};

const char *const PolyhedralBoundedSolidExampleOptions::DEFAULT_OUTPUT_FILE = "output.png";
const double PolyhedralBoundedSolidExampleOptions::DEFAULT_NORMAL_THRESHOLD_DEGREES = 15.0;

PolyhedralBoundedSolidExampleOptions::PolyhedralBoundedSolidExampleOptions():
    CommandLineOptionGroup("polyhedral-bounded-solid", "Polyhedral bounded solid example options"),
    offline("offline", "Render one image to the --output file, without a window, and exit.", false, false),
    motifSweep("motif-sweep", "Render every motif of the Kurlander bowl (csg-direct), each to a file named after "
        "--output with the motif appended, report the result of each one, and exit (implies --offline).",
        false, false),
    output("output", "Image file written by --offline (.png).", DEFAULT_OUTPUT_FILE),
    solidModel("solid-model", "MODEL", "Solid shown.", SOLID_MODELS, SOLID_MODEL_COUNT,
        (int)SolidModelNames::STEP_IMPORT),
    csgSample("csg-sample", "SAMPLE", "Operands of the CSG models (csg-direct, csg-operand1-partial, "
        "csg-operand2-partial).", CSG_SAMPLES, CSG_SAMPLE_COUNT, (int)CsgSampleNames::KURLANDER_BOWL_SINGLE_MOTIF),
    motifIndex("motif-index", "N", "Motif of the kurlander-bowl-single-motif sample.", DEFAULT_MOTIF_INDEX),
    points("points", "Draw the vertices.", false, true),
    wires("wires", "Draw the edges.", true, true),
    surfaces("surfaces", "Draw the faces.", true, true),
    shading("shading", "TYPE", "Shading model.", SHADING_TYPES, SHADING_TYPE_COUNT,
        RendererConfiguration::SHADING_TYPE_PHONG),
    normalThresholdDegrees("normal-threshold-degrees", "DEGREES", "Largest angle between the faces at an edge that "
        "is smoothed by the vertex normals.", DEFAULT_NORMAL_THRESHOLD_DEGREES),
    faceId("face-id", "ID", "With --offline, the face selected and focused by the camera (-1: none).", NO_FACE_ID),
    edgeIndex("edge-index", "N", "Edge selected for debugging; -3 selects the Appel hidden line algorithm, whose "
        "data --appel-dump writes.", DEFAULT_EDGE_INDEX),
    appelDump("appel-dump", "With --offline and --edge-index -3, JSON file where the data of the Appel hidden line "
        "algorithm is written.", nullptr),
    appelDisplayMode("appel-display-mode", "MODE", "With --offline, the display of the Appel hidden line algorithm "
        "(the state that key 8 cycles in the window).", APPEL_DISPLAY_MODES, APPEL_DISPLAY_MODE_COUNT,
        (int)AppelDisplayMode::OFF)
{
    motifIndex.setRange(0, CsgKurlanderBowlFixture::getSingleMotifCount() - 1);
    faceId.setMinimum(NO_FACE_ID);
    addOption(offline);
    addOption(motifSweep);
    addOption(output);
    addOption(solidModel);
    addOption(csgSample);
    addOption(motifIndex);
    addOption(points);
    addOption(wires);
    addOption(surfaces);
    addOption(shading);
    addOption(normalThresholdDegrees);
    addOption(faceId);
    addOption(edgeIndex);
    addOption(appelDump);
    addOption(appelDisplayMode);
}

void
PolyhedralBoundedSolidExampleOptions::configure(CommandLineParser &parser) {
    parser.setDescription("Interactive debugger of the polyhedral bounded solids (boundary representation) of VITRAL "
        "and of their CSG operations; with --offline, renders one image to a file.");
    parser.enablePrintConfiguration();
    parser.addGroup(*this);
}

bool
PolyhedralBoundedSolidExampleOptions::isOffline() const {
    return offline.getValue() || motifSweep.getValue();
}

bool
PolyhedralBoundedSolidExampleOptions::isMotifSweep() const {
    return motifSweep.getValue();
}

const java::String &
PolyhedralBoundedSolidExampleOptions::getOutputFile() const {
    return output.getValue();
}

bool
PolyhedralBoundedSolidExampleOptions::isSolidModelGiven() const {
    return solidModel.isGiven();
}

SolidModelNames
PolyhedralBoundedSolidExampleOptions::getSolidModel() const {
    return (SolidModelNames)solidModel.getValue();
}

bool
PolyhedralBoundedSolidExampleOptions::isCsgSampleGiven() const {
    return csgSample.isGiven();
}

CsgSampleNames
PolyhedralBoundedSolidExampleOptions::getCsgSample() const {
    return (CsgSampleNames)csgSample.getValue();
}

bool
PolyhedralBoundedSolidExampleOptions::isMotifIndexGiven() const {
    return motifIndex.isGiven();
}

int
PolyhedralBoundedSolidExampleOptions::getMotifIndex() const {
    return motifIndex.getValue();
}

bool
PolyhedralBoundedSolidExampleOptions::isPointsGiven() const {
    return points.isGiven();
}

bool
PolyhedralBoundedSolidExampleOptions::getPoints() const {
    return points.getValue();
}

bool
PolyhedralBoundedSolidExampleOptions::isWiresGiven() const {
    return wires.isGiven();
}

bool
PolyhedralBoundedSolidExampleOptions::getWires() const {
    return wires.getValue();
}

bool
PolyhedralBoundedSolidExampleOptions::isSurfacesGiven() const {
    return surfaces.isGiven();
}

bool
PolyhedralBoundedSolidExampleOptions::getSurfaces() const {
    return surfaces.getValue();
}

bool
PolyhedralBoundedSolidExampleOptions::isShadingTypeGiven() const {
    return shading.isGiven();
}

int
PolyhedralBoundedSolidExampleOptions::getShadingType() const {
    return shading.getValue();
}

bool
PolyhedralBoundedSolidExampleOptions::isNormalThresholdGiven() const {
    return normalThresholdDegrees.isGiven();
}

double
PolyhedralBoundedSolidExampleOptions::getNormalThresholdDegrees() const {
    return normalThresholdDegrees.getValue();
}

bool
PolyhedralBoundedSolidExampleOptions::isFaceIdGiven() const {
    return faceId.isGiven() && faceId.getValue() != NO_FACE_ID;
}

int
PolyhedralBoundedSolidExampleOptions::getFaceId() const {
    return faceId.getValue();
}

bool
PolyhedralBoundedSolidExampleOptions::isEdgeIndexGiven() const {
    return edgeIndex.isGiven();
}

int
PolyhedralBoundedSolidExampleOptions::getEdgeIndex() const {
    return edgeIndex.getValue();
}

bool
PolyhedralBoundedSolidExampleOptions::isAppelDumpGiven() const {
    return appelDump.isGiven();
}

const java::String &
PolyhedralBoundedSolidExampleOptions::getAppelDumpFile() const {
    return appelDump.getValue();
}

bool
PolyhedralBoundedSolidExampleOptions::isAppelDisplayModeGiven() const {
    return appelDisplayMode.isGiven();
}

AppelDisplayMode
PolyhedralBoundedSolidExampleOptions::getAppelDisplayMode() const {
    return (AppelDisplayMode)appelDisplayMode.getValue();
}
