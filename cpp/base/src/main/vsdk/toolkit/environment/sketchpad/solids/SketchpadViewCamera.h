#ifndef __SKETCHPAD_VIEW_CAMERA__
#define __SKETCHPAD_VIEW_CAMERA__

class Camera;
class SketchpadView3;

/**
The camera of Vitral that gives the same picture as a view of a drawing in
space: its normalized device coordinates are the coordinates -1..1 of the
view.
*/
class SketchpadViewCamera {
  public:
    /**
    @param reach half the depth that is seen around the origin (orthographic)
    or the farthest distance from the eye (perspective)
    */
    static void configure(const SketchpadView3 &view, double reach, Camera &outCamera);
};

#endif
