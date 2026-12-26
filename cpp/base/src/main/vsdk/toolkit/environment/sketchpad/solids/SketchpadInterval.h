#ifndef __SKETCHPAD_INTERVAL__
#define __SKETCHPAD_INTERVAL__

/** Part of an edge, in the parameter of the edge */
class SketchpadInterval {
  private:
    double start;
    double end;

  public:
    SketchpadInterval() : start(0.0), end(0.0) {}
    SketchpadInterval(double inStart, double inEnd) : start(inStart), end(inEnd) {}
    double getStart() const { return start; }
    void setStart(double value) { start = value; }
    double getEnd() const { return end; }
    void setEnd(double value) { end = value; }
    double getLength() const { return end - start; }
};

#endif
