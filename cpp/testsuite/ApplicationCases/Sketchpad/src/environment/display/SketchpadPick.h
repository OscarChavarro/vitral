#ifndef __SKETCHPAD_PICK__
#define __SKETCHPAD_PICK__

#include "java/util/ArrayList.txx"

/**
What the pen points at.
*/
class SketchpadPick {
  private:
    int entityId;
    double x;
    double y;
    double distance;
    java::ArrayList<int> crossed;
    java::ArrayList<int> candidates;
    // Of the candidates: x and y, depth, and if they are not seen
    java::ArrayList<double> candidatePlaces;
    java::ArrayList<double> candidateDepths;
    java::ArrayList<bool> candidateHidden;
    int view;
    double depth;

  public:
    SketchpadPick() : entityId(0), x(0.0), y(0.0), distance(0.0), view(-1), depth(0.0) {}

    bool isEmpty() const { return entityId == 0; }
    /** @return an entity of the current picture, or 0 */
    int getEntityId() const { return entityId; }
    void setEntityId(int value) { entityId = value; }
    /**
    Where the pen is pulled to, in scope coordinates: over the thing pointed
    at, or its own place when there is nothing
    */
    double getX() const { return x; }
    double getY() const { return y; }
    void setPosition(double inX, double inY) { x = inX; y = inY; }
    double getDistance() const { return distance; }
    void setDistance(double value) { distance = value; }
    /**
    @return the lines and arcs under that place: two or more at an
    intersection
    */
    const java::ArrayList<int> &getCrossed() const { return crossed; }
    java::ArrayList<int> &getCrossed() { return crossed; }
    /** @return everything within the tolerance, the best first */
    const java::ArrayList<int> &getCandidates() const { return candidates; }
    java::ArrayList<int> &getCandidates() { return candidates; }
    void addCandidate(int id, double inX, double inY, double inDepth, bool hidden)
    {
        candidates.add(id);
        candidatePlaces.add(inX);
        candidatePlaces.add(inY);
        candidateDepths.add(inDepth);
        candidateHidden.add(hidden);
    }
    /** Points at other of the candidates */
    void choose(long index)
    {
        entityId = candidates.get(index);
        x = candidatePlaces.get(2 * index);
        y = candidatePlaces.get(2 * index + 1);
        depth = candidateDepths.get(index);
    }

    // In the drawings in space
    /** @return the `SketchpadView3::Kind` where the pen is, or -1 */
    int getView() const { return view; }
    void setView(int value) { view = value; }
    /** @return how far from the eye is the place pointed at */
    double getDepth() const { return depth; }
    void setDepth(double value) { depth = value; }
    double getCandidateDepth(long index) const { return candidateDepths.get(index); }
    void setCandidateDepth(long index, double value) { candidateDepths.set(index, value); }
    /** @return true if it is behind a solid */
    bool isCandidateHidden(long index) const { return candidateHidden.get(index); }
};

#endif
