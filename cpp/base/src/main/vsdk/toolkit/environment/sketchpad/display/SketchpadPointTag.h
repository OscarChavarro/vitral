#ifndef __SKETCHPAD_POINT_TAG__
#define __SKETCHPAD_POINT_TAG__

/**
A point that can be picked. Most points draw nothing by themselves, so they
are beside the strokes in the display file.
*/
class SketchpadPointTag {
  private:
    double x;
    double y;
    int entityId;
    // As those of `SketchpadStroke`
    int view;
    double depth;

  public:
    SketchpadPointTag() : x(0.0), y(0.0), entityId(0), view(-1), depth(0.0) {}
    SketchpadPointTag(double inX, double inY, int inEntityId, int inView = -1, double inDepth = 0.0)
        : x(inX), y(inY), entityId(inEntityId), view(inView), depth(inDepth)
    {
    }

    double getX() const { return x; }
    double getY() const { return y; }
    int getEntityId() const { return entityId; }
    int getView() const { return view; }
    double getDepth() const { return depth; }
};

#endif
