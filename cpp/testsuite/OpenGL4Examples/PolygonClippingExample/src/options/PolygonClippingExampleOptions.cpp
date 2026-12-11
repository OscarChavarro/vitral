#include <cctype>

#include "java/lang/String.h"
#include "model/PolygonClippingFixtures.h"
#include "options/PolygonClippingExampleOptions.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineParser.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineValueParser.h"

const CommandLineChoice PolygonClippingExampleOptions::TESSELLATION_MODES[] = {
    {"glu", (int)PolygonSurfaceTessellationMode::GLU, "GLU tessellator"},
    {"monotone-decomposition", (int)PolygonSurfaceTessellationMode::MONOTONE_DECOMPOSITION,
        "Decomposition in monotone polygons (VITRAL)"}
};

const char *const PolygonClippingExampleOptions::DEFAULT_OUTPUT_FILE = "output.png";

PolygonClippingExampleOptions::PolygonClippingExampleOptions():
    CommandLineOptionGroup("polygon-clipping", "Polygon clipping example options"),
    offline("offline", "Render one image to the --output file, without a window, and exit.", false, false),
    output("output", "Image file written by --offline (.png).", DEFAULT_OUTPUT_FILE),
    fixture("fixture", "FIXTURE", "Clipping case shown first: its number (1 to the number of cases) or its name "
        "(TRIANGLE_VS_QUAD...), as listed above.", nullptr),
    wires("wires", "Draw the edges of the polygons.", true, true),
    surfaces("surfaces", "Fill the polygons.", true, true),
    points("points", "Draw the vertices of the polygons.", true, true),
    tessellationMode("tessellation-mode", "MODE", "Tessellation of the filled polygons.", TESSELLATION_MODES,
        TESSELLATION_MODE_COUNT, (int)PolygonSurfaceTessellationMode::GLU),
    fixtureIndex(0)
{
    addOption(offline);
    addOption(output);
    addOption(fixture);
    addOption(wires);
    addOption(surfaces);
    addOption(points);
    addOption(tessellationMode);
}

void
PolygonClippingExampleOptions::configure(CommandLineParser &parser) {
    java::String description("Clips pairs of polygons with the Weiler-Atherton algorithm and shows the inner and "
        "outer results. Clipping cases:");
    for ( int i = 0; i < PolygonClippingFixtures::COUNT; i++ ) {
        description = description + " " + java::String::valueOf(i + 1) + "=" + PolygonClippingFixtures::CASES[i].name +
            (i + 1 < PolygonClippingFixtures::COUNT ? "," : ".");
    }
    parser.setDescription(description.c_str());
    parser.enablePrintConfiguration();
    parser.addGroup(*this);
}

bool
PolygonClippingExampleOptions::isNumber(const java::String &text) {
    if ( text.isEmpty() ) {
        return false;
    }
    for ( int i = 0; i < (int)text.length(); i++ ) {
        if ( !std::isdigit((unsigned char)text.charAt(i)) ) {
            return false;
        }
    }
    return true;
}

int
PolygonClippingExampleOptions::findFixtureByName(const java::String &name) {
    for ( int i = 0; i < PolygonClippingFixtures::COUNT; i++ ) {
        if ( name.equalsIgnoreCase(PolygonClippingFixtures::CASES[i].name) ) {
            return i;
        }
    }
    return -1;
}

void
PolygonClippingExampleOptions::resolveFixture(CommandLineParseResult &result) {
    if ( result.getStatus() != CommandLineParseResult::OK || !fixture.isGiven() ) {
        return;
    }
    const java::String &value = fixture.getValue();
    int index = -1;
    if ( isNumber(value) ) {
        int number = 0;
        if ( CommandLineValueParser::parseInteger(value, &number) && number >= 1 &&
             number <= PolygonClippingFixtures::COUNT ) {
            index = number - 1;
        }
    }
    else {
        index = findFixtureByName(value);
    }
    if ( index < 0 ) {
        result.getDiagnostics().addError(java::String("option '--fixture': '") + value +
            "' is neither a case number from 1 to " + java::String::valueOf(PolygonClippingFixtures::COUNT) +
            " nor the name of a case");
        result.setStatus(CommandLineParseResult::ERROR_FOUND);
        return;
    }
    fixtureIndex = index;
}

bool
PolygonClippingExampleOptions::isOffline() const {
    return offline.getValue();
}

const java::String &
PolygonClippingExampleOptions::getOutputFile() const {
    return output.getValue();
}

bool
PolygonClippingExampleOptions::isFixtureGiven() const {
    return fixture.isGiven();
}

int
PolygonClippingExampleOptions::getFixtureIndex() const {
    return fixtureIndex;
}

bool
PolygonClippingExampleOptions::isWiresGiven() const {
    return wires.isGiven();
}

bool
PolygonClippingExampleOptions::getWires() const {
    return wires.getValue();
}

bool
PolygonClippingExampleOptions::isSurfacesGiven() const {
    return surfaces.isGiven();
}

bool
PolygonClippingExampleOptions::getSurfaces() const {
    return surfaces.getValue();
}

bool
PolygonClippingExampleOptions::isPointsGiven() const {
    return points.isGiven();
}

bool
PolygonClippingExampleOptions::getPoints() const {
    return points.getValue();
}

bool
PolygonClippingExampleOptions::isTessellationModeGiven() const {
    return tessellationMode.isGiven();
}

PolygonSurfaceTessellationMode
PolygonClippingExampleOptions::getTessellationMode() const {
    return (PolygonSurfaceTessellationMode)tessellationMode.getValue();
}
