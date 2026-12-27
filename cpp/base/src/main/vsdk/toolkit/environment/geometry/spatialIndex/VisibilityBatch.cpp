#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/spatialIndex/VisibilityBatch.h"

VisibilityBatch::VisibilityBatch() : nodes(), requests(), wanted(), visible(), numberOfPairs(0) {
}

void
VisibilityBatch::clear() {
    nodes.clear();
    requests.clear();
    wanted.clear();
    visible.clear();
    numberOfPairs = 0;
}

int
VisibilityBatch::addNode(const Vector3Dd &position) {
    nodes.add(position);
    return static_cast<int>(nodes.size()) - 1;
}

int
VisibilityBatch::getNumberOfNodes() const {
    return static_cast<int>(nodes.size());
}

int
VisibilityBatch::addRequest(const VisibilityRequest &request) {
    VisibilityRequest placed = request;
    placed.setFirstPair(numberOfPairs);
    requests.add(placed);
    numberOfPairs += request.getNumberOfPairs();
    while ( wanted.size() * BITS_PER_WORD < numberOfPairs ) {
        wanted.add(0);
        visible.add(0);
    }
    return static_cast<int>(requests.size()) - 1;
}

int
VisibilityBatch::getNumberOfRequests() const {
    return static_cast<int>(requests.size());
}

const VisibilityRequest &
VisibilityBatch::getRequest(const int index) const {
    return requests.get(index);
}

int
VisibilityBatch::getNumberOfPairs() const {
    return numberOfPairs;
}

const java::ArrayList<int> &
VisibilityBatch::getWantedWords() const {
    return wanted;
}

java::ArrayList<int> &
VisibilityBatch::getVisibleWords() {
    return visible;
}
