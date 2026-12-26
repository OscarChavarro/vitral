#ifndef __SKETCHPAD_PICKER__
#define __SKETCHPAD_PICKER__

#include "java/util/ArrayList.h"

#include "vsdk/toolkit/environment/sketchpad/display/SketchpadPick.h"

class SketchpadDisplayFile;
class SketchpadModel;
class SketchpadStroke;

/**
Finds what is near the pen, with the tags of the display file and a grid over
the scope. The moving parts are not found.
*/
class SketchpadPicker {
  private:
    static const int CELLS = 64;

    /// BORROW: display file of the last `build`, that must stay alive and unchanged; never deleted here.
    const SketchpadDisplayFile *fileRef;
    // Strokes of each cell, one cell after the other; and points
    java::ArrayList<int> strokeStarts;
    java::ArrayList<int> cellStrokes;
    java::ArrayList<int> pointStarts;
    java::ArrayList<int> cellPoints;

    static int toCell(double coordinate);
    const SketchpadStroke &getStroke(long index) const;

  public:
    SketchpadPicker() : fileRef(nullptr) {}

    void build(const SketchpadDisplayFile &file);
    /**
    @param model of the display file
    @param tolerance in scope units
    @param view of a drawing in space, or -1. There, of the things at the same
    place the best is one that is seen, and then the nearest to the eye; the
    depths of the result are those of the strokes
    @param ignoredRef entities that are not found, or null
    */
    /// BORROW: `ignoredRef`: only read in the call.
    SketchpadPick pick(const SketchpadModel &model, double x, double y, double tolerance, int view = -1,
        const java::ArrayList<int> *ignoredRef = nullptr) const;
};

#endif
