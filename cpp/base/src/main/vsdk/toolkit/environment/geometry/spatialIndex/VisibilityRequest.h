#ifndef __VISIBILITY_REQUEST__
#define __VISIBILITY_REQUEST__

/**
One question of a VisibilityBatch: which of the points of a source see which of
the points of a receiver. The points are two runs of the node table of the
batch, and the answer has one bit for each pair, in the order (receiver point,
source point), from `getFirstPair` on.

The faces that are ignored are up to four faces, given by their index (-1 for
none), and up to two intervals of face indices (empty when first > last), as
the ones below a cluster. The record is flat, so that a device can read it.
*/
class VisibilityRequest {
  public:
    static constexpr int NUMBER_OF_EXCLUDED_FACES = 4;
    static constexpr int NUMBER_OF_EXCLUDED_INTERVALS = 2;

  private:
    int firstReceiverNode;
    int numberOfReceiverNodes;
    int firstSourceNode;
    int numberOfSourceNodes;
    int firstPair;
    int excludedFace[NUMBER_OF_EXCLUDED_FACES];
    int excludedFirstFace[NUMBER_OF_EXCLUDED_INTERVALS];
    int excludedLastFace[NUMBER_OF_EXCLUDED_INTERVALS];

  public:
    /** Excludes nothing */
    inline VisibilityRequest();
    inline VisibilityRequest(
        int inFirstReceiverNode,
        int inNumberOfReceiverNodes,
        int inFirstSourceNode,
        int inNumberOfSourceNodes);

    inline int getFirstReceiverNode() const;
    inline int getNumberOfReceiverNodes() const;
    inline int getFirstSourceNode() const;
    inline int getNumberOfSourceNodes() const;
    inline int getNumberOfPairs() const;
    inline int getFirstPair() const;
    inline void setFirstPair(int value);
    inline int getExcludedFace(int index) const;
    inline void setExcludedFace(int index, int face);
    inline int getExcludedFirstFace(int interval) const;
    inline int getExcludedLastFace(int interval) const;
    inline void setExcludedInterval(int interval, int firstFace, int lastFace);
};

inline
VisibilityRequest::VisibilityRequest() : VisibilityRequest(0, 0, 0, 0) {
}

inline
VisibilityRequest::VisibilityRequest(
    const int inFirstReceiverNode,
    const int inNumberOfReceiverNodes,
    const int inFirstSourceNode,
    const int inNumberOfSourceNodes) :
    firstReceiverNode(inFirstReceiverNode),
    numberOfReceiverNodes(inNumberOfReceiverNodes),
    firstSourceNode(inFirstSourceNode),
    numberOfSourceNodes(inNumberOfSourceNodes),
    firstPair(0),
    excludedFace(),
    excludedFirstFace(),
    excludedLastFace()
{
    for ( int i = 0; i < NUMBER_OF_EXCLUDED_FACES; i++ ) {
        excludedFace[i] = -1;
    }
    for ( int i = 0; i < NUMBER_OF_EXCLUDED_INTERVALS; i++ ) {
        excludedFirstFace[i] = 0;
        excludedLastFace[i] = -1;
    }
}

inline int
VisibilityRequest::getFirstReceiverNode() const {
    return firstReceiverNode;
}

inline int
VisibilityRequest::getNumberOfReceiverNodes() const {
    return numberOfReceiverNodes;
}

inline int
VisibilityRequest::getFirstSourceNode() const {
    return firstSourceNode;
}

inline int
VisibilityRequest::getNumberOfSourceNodes() const {
    return numberOfSourceNodes;
}

inline int
VisibilityRequest::getNumberOfPairs() const {
    return numberOfReceiverNodes * numberOfSourceNodes;
}

inline int
VisibilityRequest::getFirstPair() const {
    return firstPair;
}

inline void
VisibilityRequest::setFirstPair(const int value) {
    firstPair = value;
}

inline int
VisibilityRequest::getExcludedFace(const int index) const {
    return excludedFace[index];
}

inline void
VisibilityRequest::setExcludedFace(const int index, const int face) {
    excludedFace[index] = face;
}

inline int
VisibilityRequest::getExcludedFirstFace(const int interval) const {
    return excludedFirstFace[interval];
}

inline int
VisibilityRequest::getExcludedLastFace(const int interval) const {
    return excludedLastFace[interval];
}

inline void
VisibilityRequest::setExcludedInterval(const int interval, const int firstFace, const int lastFace) {
    excludedFirstFace[interval] = firstFace;
    excludedLastFace[interval] = lastFace;
}

#endif
