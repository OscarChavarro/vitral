#ifndef __TANGIBLE_INTERFACE_LABELS_CREATOR_OPTIONS__
#define __TANGIBLE_INTERFACE_LABELS_CREATOR_OPTIONS__

#include "java/lang/String.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineOptionGroup.h"
#include "vsdk/toolkit/common/commandLineOptions/DoubleOption.h"
#include "vsdk/toolkit/common/commandLineOptions/FileOption.h"

class CommandLineParser;

/**
The options of the labels creator: the size of the labels, the radius of
their center circle and the PDF file it writes
*/
class TangibleInterfaceLabelsCreatorOptions : public CommandLineOptionGroup {
  private:
    static const double DEFAULT_LABEL_SIZE_MM;
    static const double CIRCLE_HOLE_RADIUS_FRACTION;

    DoubleOption labelSizeMm;
    DoubleOption circleHoleRadiusMm;
    FileOption output;
    mutable java::String generatedOutputPdf;

  public:
    TangibleInterfaceLabelsCreatorOptions();

    /**
    Declares the command line of the program on `parser` (not copied: the
    options must outlive it)
    */
    void configure(CommandLineParser &parser);

    double getLabelSizeMm() const;

    /**
    The radius given, or 10% of the label size when it is zero
    */
    double getCircleHoledRadiusMm() const;

    /**
    The file given, or `labels_<size>mm_a4.pdf`
    */
    const char *getOutputPdf() const;
};

#endif
