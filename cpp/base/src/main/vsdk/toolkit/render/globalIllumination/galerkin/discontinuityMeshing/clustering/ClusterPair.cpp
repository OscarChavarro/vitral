#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/clustering/ClusterPair.h"

ClusterPair::ClusterPair(): receiver(), source() {}
ClusterPair::ClusterPair(const ClusterEndpoint &inReceiver, const ClusterEndpoint &inSource):
    receiver(inReceiver), source(inSource) {}
const ClusterEndpoint &ClusterPair::getReceiver() const { return receiver; }
const ClusterEndpoint &ClusterPair::getSource() const { return source; }

void ClusterPair::appendDisjoint(const ClusterEndpoint &receiver, const ClusterEndpoint &source,
    java::ArrayList<ClusterPair> *outputRef)
{
    if ( receiver.getLastFace() < source.getFirstFace() || source.getLastFace() < receiver.getFirstFace() ) {
        outputRef->add(ClusterPair(receiver, source));
        return;
    }
    // Both endpoints are triangles on the same patch: phase 1 excludes them.
    if ( receiver.getTriangle() != nullptr && source.getTriangle() != nullptr ) return;
    if ( receiver.getCluster() != nullptr ) {
        for ( int i = 0; i < receiver.getNumberOfChildren(); i++ ) {
            appendDisjoint(receiver.getChild(i), source, outputRef);
        }
    } else {
        for ( int i = 0; i < source.getNumberOfChildren(); i++ ) {
            appendDisjoint(receiver, source.getChild(i), outputRef);
        }
    }
}

void ClusterPair::buildInitial(ClusterNode *rootRef, java::ArrayList<ClusterPair> *outputRef) {
    outputRef->clear();
    if ( rootRef != nullptr ) appendDisjoint(ClusterEndpoint(rootRef), ClusterEndpoint(rootRef), outputRef);
}
