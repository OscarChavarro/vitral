#ifndef __SKETCHPAD_CALLIGRAPHIC_EXPORTER__
#define __SKETCHPAD_CALLIGRAPHIC_EXPORTER__

#include "vsdk/toolkit/environment/sketchpad/display/SketchpadStrokeClass.h"

class Calligraphic2DBuffer;
class SketchpadDisplayFile;
class SketchpadStroke;

/**
Gives the display file to any renderer of `Calligraphic2DBuffer`: a buffer for
each class of stroke, in the coordinates of the scope.
*/
class SketchpadCalligraphicExporter {
  public:
    /** @return where the stroke ends, or a unit farther for one without length,
    such as a line seen from its end: many devices draw nothing for it */
    static double getVisibleEndX(const SketchpadStroke &stroke);
    /** Adds the strokes of one class to the buffer */
    static void exportClass(const SketchpadDisplayFile &file, SketchpadStrokeClass::Value strokeClass,
        Calligraphic2DBuffer &outBuffer);
    /** Adds all the strokes, in their order */
    static void exportAll(const SketchpadDisplayFile &file, Calligraphic2DBuffer &outBuffer);
};

#endif
