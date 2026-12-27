#ifndef __SKETCHPAD_SOLID_EDGE__
#define __SKETCHPAD_SOLID_EDGE__

/**
An edge of a `SketchpadPolyhedron`: places of its two points and of its two
faces in the lists of the polyhedron. Its parameter goes from 0 in the start
to 1 in the end, in the sense of its LINE3 when there is one.
*/
class SketchpadSolidEdge {
  private:
    int start;
    int end;
    int face;
    int otherFace;
    // Faces that use it: two, if the boundary is right
    int useCount;
    // The two faces go along it in opposite senses, as they must
    bool opposed;
    int lineId;
    bool seam;

  public:
    SketchpadSolidEdge()
        : start(0), end(0), face(-1), otherFace(-1), useCount(0), opposed(false), lineId(0), seam(false)
    {
    }
    SketchpadSolidEdge(int inStart, int inEnd, int inFace)
        : start(inStart), end(inEnd), face(inFace), otherFace(-1), useCount(1), opposed(false), lineId(0),
          seam(false)
    {
    }

    int getStart() const { return start; }
    int getEnd() const { return end; }
    void setEnds(int inStart, int inEnd) { start = inStart; end = inEnd; }
    int getFace() const { return face; }
    int getOtherFace() const { return otherFace; }
    void setOtherFace(int value, bool inOpposed) { otherFace = value; opposed = inOpposed; }
    int getUseCount() const { return useCount; }
    void addUse() { useCount++; }
    bool isOpposed() const { return opposed; }
    void setOpposed(bool value) { opposed = value; }
    /** @return the LINE3 between the same points, or 0 */
    int getLineId() const { return lineId; }
    void setLineId(int value) { lineId = value; }
    /** @return true if it only divides a flat face of an imported solid: it is not drawn */
    bool isSeam() const { return seam; }
    void setSeam(bool value) { seam = value; }
};

#endif
