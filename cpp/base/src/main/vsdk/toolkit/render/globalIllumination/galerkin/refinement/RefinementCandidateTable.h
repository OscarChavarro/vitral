#ifndef __REFINEMENT_CANDIDATE_TABLE__
#define __REFINEMENT_CANDIDATE_TABLE__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/refinement/RefinementCandidate.h"

/**
The candidates of a parallel Jacobi iteration, one wave after the other. They
live in chunks that never move. One thread makes the table larger, and then
several can write different candidates.
*/
class RefinementCandidateTable {
  private:
    static constexpr int CHUNK_BITS = 16;
    static constexpr int CHUNK_SIZE = 1 << CHUNK_BITS;
    static constexpr int CHUNK_MASK = CHUNK_SIZE - 1;

    /// OWN: elements deleted in `RefinementCandidateTable::~RefinementCandidateTable`.
    java::ArrayList<RefinementCandidate *> chunks;
    int numberOfCandidates;

    // Not copyable: declared, not defined
    RefinementCandidateTable(const RefinementCandidateTable &);
    RefinementCandidateTable &operator=(const RefinementCandidateTable &);

  public:
    RefinementCandidateTable();
    ~RefinementCandidateTable();

    int size() const;

    /**
    Appends candidates without values.
    @return the index of the first one
    */
    int append(long int count);

    inline RefinementCandidate &get(int index);
    inline const RefinementCandidate &get(int index) const;
};

inline RefinementCandidate &
RefinementCandidateTable::get(const int index) {
    return chunks.get(index >> CHUNK_BITS)[index & CHUNK_MASK];
}

inline const RefinementCandidate &
RefinementCandidateTable::get(const int index) const {
    return chunks.get(index >> CHUNK_BITS)[index & CHUNK_MASK];
}

#endif
