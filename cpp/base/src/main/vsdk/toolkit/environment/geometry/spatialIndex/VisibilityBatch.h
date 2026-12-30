#ifndef __VISIBILITY_BATCH__
#define __VISIBILITY_BATCH__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/spatialIndex/VisibilityRequest.h"

/**
Many visibility questions that a BatchedVisibilityQuery answers with one call:
the table of the points, the requests over them, and two bits for each pair of
points of each request: whether its answer is wanted (the caller may know that
it does not need some) and the answer, whether the points see each other.

Workspace: mutable, owned by one thread at a time. `clear` keeps the storage.
*/
class VisibilityBatch {
  private:
    static constexpr int BITS_PER_WORD = 32;

    java::ArrayList<Vector3Dd> nodes;
    java::ArrayList<VisibilityRequest> requests;
    java::ArrayList<int> wantedWords;
    java::ArrayList<int> visibleWords;
    int numberOfPairs;

    /// BORROW: `wordsRef`: valid during the call; never deleted here.
    static inline void setBit(java::ArrayList<int> *wordsRef, int bit);
    static inline bool getBit(const java::ArrayList<int> &words, int bit);

    // Not copyable: declared, not defined
    VisibilityBatch(const VisibilityBatch &);
    VisibilityBatch &operator=(const VisibilityBatch &);

  public:
    VisibilityBatch();

    void clear();

    /** @return the index of the point in the table */
    int addNode(const Vector3Dd &position);
    int getNumberOfNodes() const;
    inline const Vector3Dd &getNode(int index) const;

    /**
    Appends the request, with a run of pairs that are neither wanted nor
    visible.
    @return its index
    */
    int addRequest(const VisibilityRequest &request);
    int getNumberOfRequests() const;
    const VisibilityRequest &getRequest(int index) const;

    int getNumberOfPairs() const;
    inline void setWanted(int pair);
    inline bool isWanted(int pair) const;
    inline void setVisible(int pair);
    inline bool isVisible(int pair) const;

    /** The bits of the pairs, 32 in each word, the first in the lowest bit */
    const java::ArrayList<int> &getWantedWords() const;
    java::ArrayList<int> &getVisibleWords();
};

inline void
VisibilityBatch::setBit(java::ArrayList<int> *wordsRef, const int bit) {
    int &word = wordsRef->get(bit / BITS_PER_WORD);
    word = static_cast<int>(static_cast<unsigned int>(word) | (1U << (bit % BITS_PER_WORD)));
}

inline bool
VisibilityBatch::getBit(const java::ArrayList<int> &words, const int bit) {
    return ((static_cast<unsigned int>(words.get(bit / BITS_PER_WORD)) >> (bit % BITS_PER_WORD)) & 1U) != 0;
}

inline const Vector3Dd &
VisibilityBatch::getNode(const int index) const {
    return nodes.get(index);
}

inline void
VisibilityBatch::setWanted(const int pair) {
    setBit(&wantedWords, pair);
}

inline bool
VisibilityBatch::isWanted(const int pair) const {
    return getBit(wantedWords, pair);
}

inline void
VisibilityBatch::setVisible(const int pair) {
    setBit(&visibleWords, pair);
}

inline bool
VisibilityBatch::isVisible(const int pair) const {
    return getBit(visibleWords, pair);
}

#endif
