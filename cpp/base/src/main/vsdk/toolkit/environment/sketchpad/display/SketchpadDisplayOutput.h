#ifndef __SKETCHPAD_DISPLAY_OUTPUT__
#define __SKETCHPAD_DISPLAY_OUTPUT__

#include "vsdk/toolkit/environment/sketchpad/display/SketchpadOutputCapabilities.h"

class SketchpadDisplayChange;
class SketchpadDisplayFile;

/**
A device that shows the display file. It does not know the drawing: it neither
changes it nor asks for solutions.
*/
class SketchpadDisplayOutput {
  public:
    virtual ~SketchpadDisplayOutput() = default;

    virtual const SketchpadOutputCapabilities &getCapabilities() const = 0;
    /**
    @param file the complete display file
    @param change from the file of the previous call
    */
    virtual void present(const SketchpadDisplayFile &file, const SketchpadDisplayChange &change) = 0;
};

#endif
