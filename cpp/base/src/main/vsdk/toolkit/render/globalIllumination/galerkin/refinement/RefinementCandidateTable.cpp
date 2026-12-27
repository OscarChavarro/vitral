#include "java/lang/Integer.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/refinement/RefinementCandidateTable.h"

RefinementCandidateTable::RefinementCandidateTable() : chunks(), numberOfCandidates(0) {
}

RefinementCandidateTable::~RefinementCandidateTable() {
    for ( long int i = 0; i < chunks.size(); i++ ) {
        delete[] chunks.get(i);
    }
}

int
RefinementCandidateTable::size() const {
    return numberOfCandidates;
}

int
RefinementCandidateTable::append(const long int count) {
    const int first = numberOfCandidates;
    if ( count > java::Integer::MAX_VALUE - first ) {
        Logger::reportMessage("RefinementCandidateTable", Logger::FATAL_ERROR, "append", "Too many Galerkin refinement candidates");
    }
    numberOfCandidates += static_cast<int>(count);
    while ( chunks.size() * CHUNK_SIZE < numberOfCandidates ) {
        chunks.add(new RefinementCandidate[CHUNK_SIZE]);
    }
    return first;
}
