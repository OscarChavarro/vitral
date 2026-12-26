#ifndef __SKETCHPAD_VISIBILITY_DIFFERENCE__
#define __SKETCHPAD_VISIBILITY_DIFFERENCE__

/**
A part of an edge where the two algorithms of hidden lines do not say the
same, and why.
*/
class SketchpadVisibilityDifference {
  public:
    enum Reason {
        /** The same is seen, but one says contour and the other not: a face is seen on edge */
        CONTOUR_CLASS = 0,
        /** The edge has only faces seen on edge or that look away: Roberts removes it, and it is seen exactly
        behind other edge */
        FACE_ON_EDGE,
        /** The rays to the eye pass by a surface nearer than the tolerance of the renderer */
        GRAZING,
        /** None of the others: a defect */
        BUG,
        COUNT
    };

  private:
    Reason reason;
    int solid;
    int edge;
    double start;
    double end;
    bool visibleForAppel;
    int otherSolid;
    double viewLength;

  public:
    SketchpadVisibilityDifference()
        : reason(BUG), solid(0), edge(0), start(0.0), end(0.0), visibleForAppel(false), otherSolid(-1),
          viewLength(0.0)
    {
    }
    SketchpadVisibilityDifference(int inSolid, int inEdge, double inStart, double inEnd, bool inVisibleForAppel)
        : reason(BUG), solid(inSolid), edge(inEdge), start(inStart), end(inEnd),
          visibleForAppel(inVisibleForAppel), otherSolid(-1), viewLength(0.0)
    {
    }

    Reason getReason() const { return reason; }
    void setReason(Reason value) { reason = value; }
    int getSolid() const { return solid; }
    int getEdge() const { return edge; }
    double getStart() const { return start; }
    double getEnd() const { return end; }
    /** @return true if Appel sees it and Roberts does not; false for the contrary */
    bool isVisibleForAppel() const { return visibleForAppel; }
    /** @return the solid whose surface is near the rays, or -1 */
    int getOtherSolid() const { return otherSolid; }
    void setOtherSolid(int value) { otherSolid = value; }
    /** @return its length in the view, where the side of the view is 2 */
    double getViewLength() const { return viewLength; }
    void setViewLength(double value) { viewLength = value; }

    static const char *getReasonName(Reason value)
    {
        static const char *const NAMES[] = {"contour_class", "face_on_edge", "grazing", "bug"};
        return NAMES[value];
    }
};

#endif
