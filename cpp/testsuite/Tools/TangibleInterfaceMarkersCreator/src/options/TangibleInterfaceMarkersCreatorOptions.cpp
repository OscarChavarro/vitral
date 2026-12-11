#include <cstdio>

#include "vsdk/toolkit/common/commandLineOptions/CommandLineParser.h"
#include "options/TangibleInterfaceMarkersCreatorOptions.h"

const double TangibleInterfaceMarkersCreatorOptions::DEFAULT_MARKER_SIZE_MM = 40.0;

TangibleInterfaceMarkersCreatorOptions::TangibleInterfaceMarkersCreatorOptions():
    CommandLineOptionGroup("markers", "Marker options"),
    firstMarkerId("first-marker-id", "ID", "First AprilTag id of the page; the other markers take the next ids "
        "(tag36h11 ids go from 0 to 586).", 0),
    markerSizeMm("marker-size-mm", "SIZE", "Side length of the red marker frame, in millimeters.",
        DEFAULT_MARKER_SIZE_MM),
    output("output", "PDF file to write; without it, markers_<FIRST>_<LAST>_a4.pdf.", nullptr)
{
    output.setShortName('o');
    addOption(firstMarkerId);
    addOption(markerSizeMm);
    addOption(output);
}

void
TangibleInterfaceMarkersCreatorOptions::configure(CommandLineParser &parser) {
    parser.setDescription("Writes an A4 PDF sheet of AprilTag (tag36h11) markers in red frames, as many as fit on "
        "the page.");
    parser.enablePrintConfiguration();
    parser.addGroup(*this);
}

int
TangibleInterfaceMarkersCreatorOptions::getStartId() const {
    return firstMarkerId.getValue();
}

double
TangibleInterfaceMarkersCreatorOptions::getMarkerSizeMm() const {
    return markerSizeMm.getValue();
}

const char *
TangibleInterfaceMarkersCreatorOptions::getOutputPdf(int endId) const {
    if ( output.isGiven() && !output.getValue().isEmpty() ) {
        return output.getValue().c_str();
    }

    char buffer[256];
    snprintf(buffer, sizeof(buffer), "markers_%d_%d_a4.pdf", firstMarkerId.getValue(), endId);
    generatedOutputPdf = buffer;
    return generatedOutputPdf.c_str();
}
