#include <cstdio>

#include "vsdk/toolkit/common/commandLineOptions/CommandLineParser.h"
#include "options/TangibleInterfaceLabelsCreatorOptions.h"

const double TangibleInterfaceLabelsCreatorOptions::DEFAULT_LABEL_SIZE_MM = 40.0;
const double TangibleInterfaceLabelsCreatorOptions::CIRCLE_HOLE_RADIUS_FRACTION = 0.1;

TangibleInterfaceLabelsCreatorOptions::TangibleInterfaceLabelsCreatorOptions():
    CommandLineOptionGroup("labels", "Label options"),
    labelSizeMm("label-size-mm", "SIZE", "Side length of the red label square, in millimeters.",
        DEFAULT_LABEL_SIZE_MM),
    circleHoleRadiusMm("circle-hole-radius-mm", "RADIUS", "Radius of the red circle at the center of each "
        "label, in millimeters; 0 is 10% of the label size.", 0.0),
    output("output", "PDF file to write; without it, labels_<SIZE>mm_a4.pdf.", nullptr)
{
    circleHoleRadiusMm.setMinimum(0.0);
    output.setShortName('o');
    addOption(labelSizeMm);
    addOption(circleHoleRadiusMm);
    addOption(output);
}

void
TangibleInterfaceLabelsCreatorOptions::configure(CommandLineParser &parser) {
    parser.setDescription("Writes an A4 PDF sheet of tangible interface labels: red squares with a red circle at "
        "the center and a black title.");
    parser.enablePrintConfiguration();
    parser.addGroup(*this);
}

double
TangibleInterfaceLabelsCreatorOptions::getLabelSizeMm() const {
    return labelSizeMm.getValue();
}

double
TangibleInterfaceLabelsCreatorOptions::getCircleHoledRadiusMm() const {
    if ( circleHoleRadiusMm.getValue() > 0.0 ) {
        return circleHoleRadiusMm.getValue();
    }
    return labelSizeMm.getValue() * CIRCLE_HOLE_RADIUS_FRACTION;
}

const char *
TangibleInterfaceLabelsCreatorOptions::getOutputPdf() const {
    if ( output.isGiven() && !output.getValue().isEmpty() ) {
        return output.getValue().c_str();
    }

    char buffer[256];
    snprintf(buffer, sizeof(buffer), "labels_%.0fmm_a4.pdf", labelSizeMm.getValue());
    generatedOutputPdf = buffer;
    return generatedOutputPdf.c_str();
}
