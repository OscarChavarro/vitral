#include "vsdk/toolkit/common/VSDK.h"
#include <ctype.h>

#include "java/lang/String.h"
#include "model/PolygonClippingFixtures.h"
#include "options/PolygonClippingExampleOptions.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineParser.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineValueParser.h"

const CommandLineChoice PolygonClippingExampleOptions::TESSELLATION_MODES[] = {
    CommandLineChoice("glu", (int)PolygonSurfaceTessellationMode::GLU, "GLU tessellator"),
    CommandLineChoice("monotone-decomposition", (int)PolygonSurfaceTessellationMode::MONOTONE_DECOMPOSITION,
        "Decomposition in monotone polygons (VITRAL)")
};

const char *const PolygonClippingExampleOptions::DEFAULT_OUTPUT_FILE = "output.png";

PolygonClippingExampleOptions::PolygonClippingExampleOptions():
    CommandLineOptionGroup("polygon-clipping", "Polygon clipping example options"),
    offline("offline", "Render one image to the --output file and exit (GLUT has no hidden windows: a "
        "window shows while it renders).", FALSE, FALSE),
    output("output", "Image file written by --offline (.png).", DEFAULT_OUTPUT_FILE),
    fixture("fixture", "FIXTURE", "Clipping case shown first: its number (1 to the number of cases) or its name "
        "(TRIANGLE_VS_QUAD...), as listed above.", NULL),
    wires("wires", "Draw the edges of the polygons.", TRUE, TRUE),
    surfaces("surfaces", "Fill the polygons.", TRUE, TRUE),
    points("points", "Draw the vertices of the polygons.", TRUE, TRUE),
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
    String description("Clips pairs of polygons with the Weiler-Atherton algorithm and shows the inner and "
        "outer results. Clipping cases:");
    for ( int i = 0; i < PolygonClippingFixtures::COUNT; i++ ) {
        description = description + " " + String::valueOf(i + 1) + "=" + PolygonClippingFixtures::CASES[i].name +
            (i + 1 < PolygonClippingFixtures::COUNT ? "," : ".");
    }
    parser.setDescription(description.c_str());
    parser.enablePrintConfiguration();
    parser.addGroup(*this);
}

BOOLEAN
PolygonClippingExampleOptions::isNumber(const String &text) {
    if ( text.isEmpty() ) {
        return FALSE;
    }
    for ( int i = 0; i < (int)text.length(); i++ ) {
        if ( !isdigit((unsigned char)text.charAt(i)) ) {
            return FALSE;
        }
    }
    return TRUE;
}

int
PolygonClippingExampleOptions::findFixtureByName(const String &name) {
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
    const String &value = fixture.getValue();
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
        result.getDiagnostics().addError(String("option '--fixture': '") + value +
            "' is neither a case number from 1 to " + String::valueOf(PolygonClippingFixtures::COUNT) +
            " nor the name of a case");
        result.setStatus(CommandLineParseResult::ERROR_FOUND);
        return;
    }
    fixtureIndex = index;
}

BOOLEAN
PolygonClippingExampleOptions::isOffline() const {
    return offline.getValue();
}

const String &
PolygonClippingExampleOptions::getOutputFile() const {
    return output.getValue();
}

BOOLEAN
PolygonClippingExampleOptions::isFixtureGiven() const {
    return fixture.isGiven();
}

int
PolygonClippingExampleOptions::getFixtureIndex() const {
    return fixtureIndex;
}

BOOLEAN
PolygonClippingExampleOptions::isWiresGiven() const {
    return wires.isGiven();
}

BOOLEAN
PolygonClippingExampleOptions::getWires() const {
    return wires.getValue();
}

BOOLEAN
PolygonClippingExampleOptions::isSurfacesGiven() const {
    return surfaces.isGiven();
}

BOOLEAN
PolygonClippingExampleOptions::getSurfaces() const {
    return surfaces.getValue();
}

BOOLEAN
PolygonClippingExampleOptions::isPointsGiven() const {
    return points.isGiven();
}

BOOLEAN
PolygonClippingExampleOptions::getPoints() const {
    return points.getValue();
}

BOOLEAN
PolygonClippingExampleOptions::isTessellationModeGiven() const {
    return tessellationMode.isGiven();
}

PolygonSurfaceTessellationMode
PolygonClippingExampleOptions::getTessellationMode() const {
    return PolygonSurfaceTessellationMode((PolygonSurfaceTessellationMode::Value)tessellationMode.getValue());
}
