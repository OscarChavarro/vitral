#ifndef __SKETCHPAD_VISIBILITY__
#define __SKETCHPAD_VISIBILITY__

/**
How an entity is shown: `CONSTRUCTION` ("transparent") geometry can be
switched on and off for the whole drawing, `HIDDEN` is never drawn.
*/
class SketchpadVisibility {
  public:
    enum Value { VISIBLE = 0, CONSTRUCTION = 1, HIDDEN = 2 };
};

#endif
