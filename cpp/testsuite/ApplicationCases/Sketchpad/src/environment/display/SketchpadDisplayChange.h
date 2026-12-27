#ifndef __SKETCHPAD_DISPLAY_CHANGE__
#define __SKETCHPAD_DISPLAY_CHANGE__

#include "java/util/ArrayList.h"

class SketchpadDisplayFile;

/**
Difference of two display files, for the outputs that keep their image.
*/
class SketchpadDisplayChange {
  private:
    java::ArrayList<int> added;
    java::ArrayList<int> removed;

  public:
    SketchpadDisplayChange() {}
    SketchpadDisplayChange(const SketchpadDisplayFile &previous, const SketchpadDisplayFile &current);

    /** @return indexes in the current file */
    const java::ArrayList<int> &getAdded() const { return added; }
    /** @return indexes in the previous file */
    const java::ArrayList<int> &getRemoved() const { return removed; }
    bool isEmpty() const { return added.isEmpty() && removed.isEmpty(); }
};

#endif
