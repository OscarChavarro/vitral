#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/clustering/ClusterEndpoint.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/clustering/ClusterNode.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/hierarchy/PatchMesh.h"

ClusterEndpoint::ClusterEndpoint(): clusterRef(nullptr), triangleRef(nullptr) {}
ClusterEndpoint::ClusterEndpoint(ClusterNode *valueRef): clusterRef(valueRef), triangleRef(nullptr) {}
ClusterEndpoint::ClusterEndpoint(TriangleElement *valueRef): clusterRef(nullptr), triangleRef(valueRef) {}
ClusterNode *ClusterEndpoint::getCluster() const { return clusterRef; }
TriangleElement *ClusterEndpoint::getTriangle() const { return triangleRef; }
int ClusterEndpoint::getFirstFace() const {
    return clusterRef != nullptr ? clusterRef->getFirstFace() : triangleRef->getMesh()->getFaceIndex();
}
int ClusterEndpoint::getLastFace() const {
    return clusterRef != nullptr ? clusterRef->getLastFace() : triangleRef->getMesh()->getFaceIndex();
}
int ClusterEndpoint::getNumberOfChildren() const {
    if ( triangleRef != nullptr ) return triangleRef->getNumberOfChildren();
    if ( clusterRef->getMesh() != nullptr ) return clusterRef->getMesh()->getNumberOfRoots();
    return clusterRef->getNumberOfChildren();
}
ClusterEndpoint ClusterEndpoint::getChild(int index) const {
    if ( triangleRef != nullptr ) return ClusterEndpoint(triangleRef->getChild(index));
    if ( clusterRef->getMesh() != nullptr ) return ClusterEndpoint(clusterRef->getMesh()->getRoot(index));
    return ClusterEndpoint(clusterRef->getChild(index));
}
