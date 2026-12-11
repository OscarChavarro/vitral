#ifndef __TANGIBLE_INTERFACE_MARKERS_CREATOR_OPTIONS__
#define __TANGIBLE_INTERFACE_MARKERS_CREATOR_OPTIONS__

#include "java/lang/String.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineOptionGroup.h"
#include "vsdk/toolkit/common/commandLineOptions/DoubleOption.h"
#include "vsdk/toolkit/common/commandLineOptions/FileOption.h"
#include "vsdk/toolkit/common/commandLineOptions/IntegerOption.h"

class CommandLineParser;

/**
The options of the markers creator: the first AprilTag id, the size of the
markers and the PDF file it writes
*/
class TangibleInterfaceMarkersCreatorOptions : public CommandLineOptionGroup {
  private:
    static const double DEFAULT_MARKER_SIZE_MM;

    IntegerOption firstMarkerId;
    DoubleOption markerSizeMm;
    FileOption output;
    mutable java::String generatedOutputPdf;

  public:
    TangibleInterfaceMarkersCreatorOptions();

    /**
    Declares the command line of the program on `parser` (not copied: the
    options must outlive it)
    */
    void configure(CommandLineParser &parser);

    int getStartId() const;
    double getMarkerSizeMm() const;

    /**
    The file given, or `markers_<first>_<last>_a4.pdf`
    @param endId the id of the last marker of the page
    */
    const char *getOutputPdf(int endId) const;
};

#endif
